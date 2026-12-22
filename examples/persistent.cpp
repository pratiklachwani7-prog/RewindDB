#include "rewinddb/persistent.hpp"
#include <chrono>
#include <iostream>
using namespace std;
using namespace rewinddb;
struct DemoDirectory {
    filesystem::path path;
    DemoDirectory() {
        path = filesystem::temp_directory_path() / ("rewinddb-demo-" +
            to_string(chrono::steady_clock::now().time_since_epoch().count()));
        if (!filesystem::create_directory(path)) throw runtime_error("Demo fixture collision");
    }
    ~DemoDirectory() { error_code ignored; filesystem::remove_all(path, ignored); }
};
int main() {
    try {
        DemoDirectory fixture;
        const auto path = fixture.path / "demo.wal";
        {
            PersistentDatabase db(path);
            (void)db.put("theme", "dark");
            (void)db.put("theme", "light");
            (void)db.erase("theme");
            (void)db.put("theme", "blue");
            db.snapshot();
            (void)db.put("extra", "suffix");
        }
        PersistentDatabase reopened(path);
        const auto old = reopened.get_at("theme", 1);
        if (reopened.current_revision() != 5 || !old || old->value != "dark" ||
            reopened.get_at("theme", 3) || reopened.history("theme").size() != 4 ||
            !reopened.exists("extra")) return 1;
        cout << "Native WAL reopened at revision " << reopened.current_revision() << '\n';
        cout << "GET theme AT 1 -> " << old->value << "\nGET theme AT 3 -> absent\n";
        cout << "Snapshot history plus WAL suffix verified; owned temporary fixture cleaned on exit.\n";
        return 0;
    } catch (const exception& error) { cerr << error.what() << '\n'; return 1; }
}
