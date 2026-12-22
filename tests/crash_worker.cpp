#include "rewinddb/persistent.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
using namespace std;
using namespace rewinddb;
int main(int argc, char** argv) {
    if (argc != 4) return 2;
    const string mode = argv[1];
    const filesystem::path path = argv[2], marker = argv[3];
    auto pause = [&] {
        { ofstream out(marker); out << "ready"; out.flush(); if (!out) throw runtime_error("marker failed"); }
        while (true) this_thread::sleep_for(chrono::milliseconds(5));
    };
    try {
        if (mode == "init") {
            PersistentDatabase db(path);
            (void)db.put("a", string("one\0x", 5));
            (void)db.put("b", "x");
            (void)db.erase("a");
            (void)db.put("a", "reborn");
            return 0;
        }
        if (mode == "locked") {
            try { PersistentDatabase db(path); return 1; }
            catch (const storage::StorageError& e) { return e.code() == storage::Code::locked ? 0 : 1; }
        }
        if (mode == "repair") {
            const auto info = PersistentDatabase::inspect(path);
            if (!info.incomplete_tail || info.head != 4) return 1;
            (void)PersistentDatabase::repair_tail(path, marker);
        }
        if (mode == "check4" || mode == "check5" || mode == "repair") {
            PersistentDatabase db(path);
            const auto old = db.get_at("a", 1);
            if (!old || old->value != string("one\0x", 5) || db.get_at("a", 3) ||
                db.history("a").size() != 3 || db.current_revision() != (mode == "check5" ? 5U : 4U)) return 1;
            return 0;
        }
        int writes = 0;
        bool snapshot_work = false;
        PersistentDatabase db(path, {[&](IoStage stage) {
            if ((mode == "before" && stage == IoStage::write) ||
                (mode == "partial" && stage == IoStage::write && ++writes == 2) ||
                (mode == "synced" && stage == IoStage::after_sync) ||
                (mode == "snapshot_before" && stage == IoStage::snapshot_replace) ||
                (mode == "snapshot_after" && stage == IoStage::snapshot_published) ||
                (mode == "compact_before" && stage == IoStage::compact_remove) ||
                (mode == "compact_after" && stage == IoStage::compact_removed) ||
                (mode == "snapshot_partial" && snapshot_work && stage == IoStage::write && ++writes == 2)) pause();
        }, 3});
        if (mode == "hold") pause();
        (void)db.put("after", "new");
        if (mode.starts_with("snapshot_")) { snapshot_work = true; db.snapshot(); }
        if (mode.starts_with("compact_")) { db.snapshot(); (void)db.compact(); }
        if (mode == "after") pause();
        return 2;
    } catch (const exception& e) { cerr << e.what() << '\n'; return 1; }
}
