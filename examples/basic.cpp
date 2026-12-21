#include "rewinddb/database.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        rewinddb::Database db;
        const auto first = db.put("theme", "dark");
        const auto second = db.put("theme", "light");
        const auto entry = db.get("theme");
        if (!entry || first != 1 || second != 2 || entry->value != "light" ||
            entry->revision != 2) {
            std::cerr << "Unexpected PUT/GET result\n";
            return 1;
        }
        std::cout << "PUT theme dark -> revision " << first << '\n';
        std::cout << "PUT theme light -> revision " << second << '\n';
        std::cout << "GET theme -> " << entry->value << " @ " << entry->revision << '\n';

        const auto deleted = db.erase("theme");
        if (!deleted || *deleted != 3 || db.exists("theme") || db.get("theme")) {
            std::cerr << "Unexpected DELETE result\n";
            return 1;
        }
        std::cout << "DELETE theme -> revision " << *deleted << '\n';
        std::cout << "EXISTS theme -> false\n";
        std::cout << "In-memory only: no history or restart persistence yet.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
