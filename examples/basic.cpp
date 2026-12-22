#include "rewinddb/database.hpp"

#include <exception>
#include <iostream>

using namespace std;

int main() {
    try {
        rewinddb::Database db;
        const auto first = db.put("theme", "dark");
        const auto second = db.put("theme", "light");
        const auto entry = db.get("theme");
        if (!entry || first != 1 || second != 2 || entry->value != "light" ||
            entry->revision != 2) {
            cerr << "Unexpected PUT/GET result\n";
            return 1;
        }
        cout << "PUT theme dark -> revision " << first << '\n';
        cout << "PUT theme light -> revision " << second << '\n';
        cout << "GET theme -> " << entry->value << " @ " << entry->revision << '\n';

        const auto deleted = db.erase("theme");
        if (!deleted || *deleted != 3 || db.exists("theme") || db.get("theme")) {
            cerr << "Unexpected DELETE result\n";
            return 1;
        }
        cout << "DELETE theme -> revision " << *deleted << '\n';
        cout << "EXISTS theme -> false\n";

        const auto historical = db.get_at("theme", 1);
        if (!historical || historical->value != "dark" || historical->revision != 1 ||
            db.get_at("theme", 3)) {
            cerr << "Unexpected historical lookup result\n";
            return 1;
        }
        cout << "GET theme AT 1 -> " << historical->value << " @ "
             << historical->revision << '\n';
        cout << "GET theme AT 3 -> absent\n";

        const auto recreated = db.put("theme", "blue");
        const auto events = db.history("theme");
        if (recreated != 4 || events.size() != 4 || events[0].value != "dark" ||
            events[1].value != "light" || events[2].kind != rewinddb::VersionKind::tombstone ||
            events[3].value != "blue") {
            cerr << "Unexpected history/recreation result\n";
            return 1;
        }
        cout << "PUT theme blue -> revision " << recreated << '\n';
        cout << "HISTORY theme:\n";
        for (const auto& event : events) {
            cout << "  " << event.revision << ' ';
            if (event.kind == rewinddb::VersionKind::tombstone) {
                cout << "DELETE\n";
            } else {
                cout << "PUT " << event.value << '\n';
            }
        }
        cout << "In-memory history only: no restart persistence yet.\n";
        return 0;
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
