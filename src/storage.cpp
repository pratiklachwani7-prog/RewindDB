#include "rewinddb/storage.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <limits>
using namespace std;
namespace rewinddb::storage {
uint32_t crc32(string_view bytes) {
    uint32_t crc = 0xffffffffU;
    for (unsigned char byte : bytes) {
        crc ^= byte;
        for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ ((crc & 1U) ? 0xedb88320U : 0U);
    }
    return crc ^ 0xffffffffU;
}
namespace {
void append_number(string& bytes, uint64_t value, size_t width) {
    for (size_t i = 0; i < width; ++i) bytes.push_back(static_cast<char>((value >> (8 * i)) & 255U));
}
uint64_t number(string_view bytes, size_t offset, size_t width) {
    uint64_t result = 0;
    for (size_t i = 0; i < width; ++i)
        result |= static_cast<uint64_t>(static_cast<unsigned char>(bytes[offset + i])) << (8 * i);
    return result;
}
void corrupt(bool condition) {
    if (condition) throw StorageError(Code::corrupt, "Invalid storage record");
}
}
string header() {
    string bytes = "RWDBWAL1";
    append_number(bytes, 1, 4);
    append_number(bytes, crc32(bytes), 4);
    return bytes;
}
string encode(const Record& record) {
    const auto& event = record.event;
    corrupt(record.key.empty() || record.key.size() > Database::max_key_bytes ||
            event.value.size() > Database::max_value_bytes || event.revision == 0 ||
            (event.kind != VersionKind::put && event.kind != VersionKind::tombstone) ||
            (event.kind == VersionKind::tombstone && !event.value.empty()));
    string bytes;
    append_number(bytes, 33 + record.key.size() + event.value.size(), 4);
    append_number(bytes, event.kind == VersionKind::put ? 1 : 2, 1);
    append_number(bytes, event.revision, 8);
    append_number(bytes, record.key.size(), 4);
    append_number(bytes, event.value.size(), 4);
    bytes += record.key;
    bytes += event.value;
    append_number(bytes, crc32(bytes), 4);
    bytes += "RWCOMMIT";
    return bytes;
}
Log read_log(istream& input, bool allow_tail) {
    auto read = [&](size_t size) {
        string bytes(size, '\0');
        input.read(bytes.data(), static_cast<streamsize>(size));
        if (input.bad()) throw StorageError(Code::io, "Storage read failed");
        bytes.resize(static_cast<size_t>(input.gcount()));
        return bytes;
    };
    const auto file_header = read(16);
    corrupt(file_header.size() != 16 || file_header.substr(0, 8) != "RWDBWAL1");
    corrupt(number(file_header, 12, 4) != crc32(string_view(file_header).substr(0, 12)));
    if (number(file_header, 8, 4) != 1) throw StorageError(Code::unsupported, "Unsupported format version");
    Log log;
    Revision previous = 0;
    auto tail = [&] {
        if (!allow_tail) throw StorageError(Code::incomplete_tail, "Incomplete final record; file preserved");
        log.incomplete_tail = true;
    };
    while (true) {
        auto bytes = read(4);
        if (bytes.empty()) break;
        if (bytes.size() != 4) { tail(); break; }
        const auto size = number(bytes, 0, 4);
        corrupt(size < 34 || size > 33 + Database::max_key_bytes + Database::max_value_bytes);
        bytes += read(static_cast<size_t>(size - 4));
        if (bytes.size() >= 21) {
            const auto key_size = number(bytes, 13, 4), value_size = number(bytes, 17, 4);
            corrupt(key_size == 0 || key_size > Database::max_key_bytes ||
                    value_size > Database::max_value_bytes || size != 33 + key_size + value_size ||
                    (bytes[4] != 1 && bytes[4] != 2) || (bytes[4] == 2 && value_size != 0) ||
                    previous == numeric_limits<Revision>::max() || number(bytes, 5, 8) != previous + 1);
        }
        if (bytes.size() != size) { tail(); break; }
        corrupt(bytes.substr(bytes.size() - 8) != "RWCOMMIT" ||
                number(bytes, bytes.size() - 12, 4) != crc32(string_view(bytes).substr(0, bytes.size() - 12)));
        const auto key_size = static_cast<size_t>(number(bytes, 13, 4));
        const auto value_size = static_cast<size_t>(number(bytes, 17, 4));
        previous = number(bytes, 5, 8);
        log.records.push_back({bytes.substr(21, key_size),
            {previous, bytes[4] == 1 ? VersionKind::put : VersionKind::tombstone,
             bytes.substr(21 + key_size, value_size)}});
        log.valid_bytes += size;
    }
    return log;
}
Log read_log(const filesystem::path& path, bool allow_tail) {
    ifstream input(path, ios::binary);
    if (!input) throw StorageError(Code::io, "Cannot open storage file");
    return read_log(input, allow_tail);
}
unique_ptr<Database> rebuild(const vector<Record>& records) {
    auto db = make_unique<Database>();
    for (const auto& record : records) {
        corrupt(record.event.revision == 0 || db->current_revision() == numeric_limits<Revision>::max() ||
                record.event.revision != db->current_revision() + 1);
        try {
            if (record.event.kind == VersionKind::put) {
                (void)db->put(record.key, record.event.value);
            } else {
                corrupt(record.event.kind != VersionKind::tombstone || !record.event.value.empty());
                corrupt(!db->erase(record.key).has_value());
            }
        } catch (const Error&) { throw StorageError(Code::corrupt, "Invalid replay mutation"); }
    }
    return db;
}
}
namespace rewinddb {
void Database::save(const filesystem::path& path) const {
    shared_lock lock(mutex_);
    vector<storage::Record> records;
    for (const auto& [key, chain] : entries_)
        for (const auto& event : chain) records.push_back({key, event});
    sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
        return a.event.revision < b.event.revision;
    });
#ifdef _MSC_VER
    FILE* raw = nullptr;
    if (_wfopen_s(&raw, path.c_str(), L"wbx") != 0) raw = nullptr;
#elif defined(_WIN32)
    FILE* raw = _wfopen(path.c_str(), L"wbx");
#else
    FILE* raw = fopen(path.c_str(), "wbx");
#endif
    if (!raw) throw storage::StorageError(storage::Code::io, "Cannot exclusively create export file");
    struct FileCloser { void operator()(FILE* handle) const noexcept { (void)fclose(handle); } };
    unique_ptr<FILE, FileCloser> file(raw);
    auto write = [&](string_view bytes) {
        if (fwrite(bytes.data(), 1, bytes.size(), file.get()) != bytes.size())
            throw storage::StorageError(storage::Code::io, "Export write failed; partial file preserved");
    };
    write(storage::header());
    for (const auto& record : records) write(storage::encode(record));
    if (fclose(file.release()) != 0) throw storage::StorageError(storage::Code::io, "Export close failed");
}
unique_ptr<Database> Database::load(const filesystem::path& path) {
    return storage::rebuild(storage::read_log(path).records);
}
}
