#include "native_file.hpp"
#include <algorithm>
#include <cerrno>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
using namespace std;
namespace rewinddb::detail {
namespace {
[[noreturn]] void io_error() { throw storage::StorageError(storage::Code::io, "Native file I/O failed"); }
}
File::File(const filesystem::path& path, bool create) {
#ifdef _WIN32
    HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                nullptr, create ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    created_ = create && handle != INVALID_HANDLE_VALUE;
    if (handle == INVALID_HANDLE_VALUE && create) {
        const auto reason = GetLastError();
        if (reason != ERROR_FILE_EXISTS && reason != ERROR_ALREADY_EXISTS) {
            if (reason == ERROR_SHARING_VIOLATION)
                throw storage::StorageError(storage::Code::locked, "Database already owned");
            io_error();
        }
        handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                             nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    if (handle == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_SHARING_VIOLATION)
            throw storage::StorageError(storage::Code::locked, "Database already owned");
        io_error();
    }
    handle_ = reinterpret_cast<intptr_t>(handle);
#else
    int handle = open(path.c_str(), create ? O_RDWR | O_CREAT | O_EXCL : O_RDWR, 0600);
    created_ = create && handle >= 0;
    if (handle < 0 && create && errno == EEXIST) handle = open(path.c_str(), O_RDWR);
    if (handle < 0) io_error();
    if (flock(handle, LOCK_EX | LOCK_NB) != 0) {
        const auto reason = errno;
        close(handle);
        if (reason == EWOULDBLOCK || reason == EAGAIN)
            throw storage::StorageError(storage::Code::locked, "Database already owned");
        io_error();
    }
    handle_ = handle;
#endif
}
File::~File() {
#ifdef _WIN32
    if (handle_ != -1) CloseHandle(reinterpret_cast<HANDLE>(handle_));
#else
    if (handle_ != -1) close(static_cast<int>(handle_));
#endif
}
void File::append(string_view bytes, const IoOptions& options) {
    if (options.max_write_chunk == 0) io_error();
#ifdef _WIN32
    LARGE_INTEGER distance{};
    if (!SetFilePointerEx(reinterpret_cast<HANDLE>(handle_), distance, nullptr, FILE_END)) io_error();
#else
    if (lseek(static_cast<int>(handle_), 0, SEEK_END) < 0) io_error();
#endif
    while (!bytes.empty()) {
        if (options.hook) options.hook(IoStage::write);
        const auto size = min(bytes.size(), min(options.max_write_chunk, size_t(65536)));
        size_t written = 0;
#ifdef _WIN32
        DWORD count = 0;
        if (!WriteFile(reinterpret_cast<HANDLE>(handle_), bytes.data(), static_cast<DWORD>(size),
                       &count, nullptr)) io_error();
        written = count;
#else
        const auto count = write(static_cast<int>(handle_), bytes.data(), size);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) io_error();
        written = static_cast<size_t>(count);
#endif
        if (written == 0) io_error();
        bytes.remove_prefix(written);
    }
}
void File::sync(const IoOptions& options) {
    if (options.hook) options.hook(IoStage::sync);
#ifdef _WIN32
    if (!FlushFileBuffers(reinterpret_cast<HANDLE>(handle_))) io_error();
#else
    while (fsync(static_cast<int>(handle_)) != 0) { if (errno != EINTR) io_error(); }
#endif
}
void File::truncate(uint64_t bytes) {
#ifdef _WIN32
    LARGE_INTEGER position{};
    position.QuadPart = static_cast<LONGLONG>(bytes);
    if (position.QuadPart < 0 || !SetFilePointerEx(reinterpret_cast<HANDLE>(handle_), position, nullptr, FILE_BEGIN) ||
        !SetEndOfFile(reinterpret_cast<HANDLE>(handle_))) io_error();
#else
    if (ftruncate(static_cast<int>(handle_), static_cast<off_t>(bytes)) != 0) io_error();
#endif
}
void replace_file(const filesystem::path& from, const filesystem::path& to) {
#ifdef _WIN32
    if (!MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) io_error();
#else
    if (rename(from.c_str(), to.c_str()) != 0) io_error();
    const auto directory = to.parent_path().empty() ? filesystem::path(".") : to.parent_path();
    const int handle = open(directory.c_str(), O_RDONLY | O_DIRECTORY);
    if (handle < 0) io_error();
    const int result = fsync(handle);
    close(handle);
    if (result != 0) io_error();
#endif
}
}
