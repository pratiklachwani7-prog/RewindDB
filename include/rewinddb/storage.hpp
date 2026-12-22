#pragma once
#include "rewinddb/database.hpp"
#include <istream>

namespace rewinddb::storage {
using namespace std;
enum class Code { io, corrupt, unsupported, incomplete_tail, locked, failed, closed };
class StorageError final : public runtime_error {
public:
    StorageError(Code code, const char* message) : runtime_error(message), code_(code) {}
    Code code() const noexcept { return code_; }
private:
    Code code_;
};
struct Record { string key; Version event; };
struct Log {
    vector<Record> records;
    uint64_t valid_bytes{16};
    bool incomplete_tail{false};
};
uint32_t crc32(string_view bytes);
string header();
string encode(const Record& record);
Log read_log(istream& input, bool allow_tail = false);
Log read_log(const filesystem::path& path, bool allow_tail = false);
unique_ptr<Database> rebuild(const vector<Record>& records);
}
