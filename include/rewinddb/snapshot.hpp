#pragma once
#include "rewinddb/storage.hpp"
namespace rewinddb::storage {
using namespace std;
inline constexpr size_t max_snapshot_bytes = 64 * 1024 * 1024;
struct Snapshot { Revision head; vector<Record> records; };
string encode_snapshot(const vector<Record>& records);
Snapshot read_snapshot(const filesystem::path& path);
}
