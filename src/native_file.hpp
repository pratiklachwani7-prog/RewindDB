#pragma once
#include "rewinddb/persistent.hpp"
namespace rewinddb::detail {
using namespace std;
void replace_file(const filesystem::path& from, const filesystem::path& to);
class File final {
public:
    explicit File(const filesystem::path& path, bool create = true);
    ~File();
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    bool created() const noexcept { return created_; }
    void append(string_view bytes, const IoOptions& options);
    void sync(const IoOptions& options);
    void truncate(uint64_t bytes);
private:
    intptr_t handle_{-1};
    bool created_{false};
};
}
