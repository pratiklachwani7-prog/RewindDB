#include "rewinddb/persistent.hpp"
#include "rewinddb/cli.hpp"

#include <iostream>
#include <sstream>

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return 2;
    }
    try {
        istringstream input("HELP\nEXIT\n");
        ostringstream output;
        if (rewinddb::run_cli(input, output) != 0 || output.str().find("OPEN path") == string::npos) {
            return 1;
        }
        const filesystem::path path = argv[1];
        {
            rewinddb::PersistentDatabase db(path);
            if (db.put("key", "old") != 1 || db.put("key", "new") != 2 ||
                db.erase("key") != optional<rewinddb::Revision>(3)) {
                return 1;
            }
            db.snapshot();
        }
        rewinddb::PersistentDatabase db(path);
        const auto old = db.get_at("key", 1);
        if (!old || old->value != "old" || db.get("key") || db.history("key").size() != 3) {
            return 1;
        }
        const auto result = db.compact();
        if (result.after_bytes >= result.before_bytes || db.current_revision() != 3) {
            return 1;
        }
        cout << "PASS installed public consumer\n";
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
