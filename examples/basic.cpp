#include "rewinddb/database.hpp"

#include <iostream>

int main() {
    rewinddb::Database db;
    std::cout << "RewindDB in-memory core; revision " << db.current_revision() << '\n';
    return db.get("missing") ? 1 : 0;
}
