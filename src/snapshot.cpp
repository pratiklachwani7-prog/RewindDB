#include "rewinddb/snapshot.hpp"
#include <fstream>
#include <sstream>
using namespace std;
namespace rewinddb::storage {
namespace {
void append(string& bytes, uint64_t value, size_t width) {
    for (size_t i = 0; i < width; ++i) bytes.push_back(static_cast<char>((value >> (8 * i)) & 255U));
}
uint64_t integer(string_view bytes, size_t start, size_t width) {
    uint64_t value = 0;
    for (size_t i = 0; i < width; ++i)
        value |= static_cast<uint64_t>(static_cast<unsigned char>(bytes[start + i])) << (8 * i);
    return value;
}
}
string encode_snapshot(const vector<Record>& records) {
    string bytes = "RWDBSNP1";
    append(bytes, 1, 4);
    append(bytes, records.empty() ? 0 : records.back().event.revision, 8);
    append(bytes, 0, 8);
    bytes += header();
    for (const auto& record : records) {
        const auto frame = encode(record);
        if (frame.size() > max_snapshot_bytes - 4 - bytes.size())
            throw StorageError(Code::io, "Snapshot exceeds 64 MiB capacity");
        bytes += frame;
    }
    append(bytes, crc32(bytes), 4);
    return bytes;
}
Snapshot read_snapshot(const filesystem::path& path) {
    error_code error;
    const auto size = filesystem::file_size(path, error);
    if (error) throw StorageError(Code::io, "Cannot size snapshot");
    if (size < 48 || size > max_snapshot_bytes) throw StorageError(Code::corrupt, "Invalid snapshot size");
    ifstream input(path, ios::binary);
    string bytes(static_cast<size_t>(size), '\0');
    if (!input.read(bytes.data(), static_cast<streamsize>(size)))
        throw StorageError(Code::io, "Cannot read snapshot");
    if (bytes.substr(0, 8) != "RWDBSNP1" ||
        integer(bytes, bytes.size() - 4, 4) != crc32(string_view(bytes).substr(0, bytes.size() - 4)))
        throw StorageError(Code::corrupt, "Invalid snapshot checksum/magic");
    if (integer(bytes, 8, 4) != 1) throw StorageError(Code::unsupported, "Unsupported snapshot version");
    if (integer(bytes, 20, 8) != 0) throw StorageError(Code::unsupported, "Unsupported history floor");
    istringstream body(bytes.substr(28, bytes.size() - 32));
    auto log = read_log(body);
    const auto head = integer(bytes, 12, 8);
    if (head != (log.records.empty() ? 0 : log.records.back().event.revision))
        throw StorageError(Code::corrupt, "Snapshot head contradicts events");
    return {head, move(log.records)};
}
}
