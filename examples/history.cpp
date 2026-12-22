#include "rewinddb/database.hpp"

#include <iostream>

using namespace std;

int main() {
    rewinddb::Database db;
    const auto first = db.put("theme", "dark");
    const auto second = db.put("theme", "light");
    const auto deleted = db.erase("theme");
    const auto old = db.get_at("theme", first);
    const auto events = db.history("theme");
    if (first != 1 || second != 2 || !deleted || *deleted != 3 ||
        !old || old->value != "dark" || db.get_at("theme", 3) ||
        events.size() != 3 || events.back().kind != rewinddb::VersionKind::tombstone) {
        return 1;
    }
    cout << "theme AT 1 = " << old->value << "; history events = " << events.size() << '\n';
}
