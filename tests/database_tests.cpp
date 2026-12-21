#include "rewinddb/database.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void missing() {
    rewinddb::Database db;
    require(!db.get("missing"), "missing key must return absence");
    require(db.current_revision() == 0, "new database must start at zero");
}

struct Test {
    std::string_view name;
    void (*run)();
};

constexpr Test tests[] = {
    {"missing", missing},
};

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Expected one registered test name\n";
        return 2;
    }
    for (const auto& test : tests) {
        if (test.name == argv[1]) {
            try {
                test.run();
                std::cout << "PASS " << test.name << '\n';
                return 0;
            } catch (const std::exception& error) {
                std::cerr << "FAIL " << test.name << ": " << error.what() << '\n';
                return 1;
            }
        }
    }
    std::cerr << "Unknown test: " << argv[1] << '\n';
    return 2;
}
