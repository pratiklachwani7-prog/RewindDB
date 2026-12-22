#include "rewinddb/database.hpp"

#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace std;

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw runtime_error(message);
    }
}

template <typename Action>
void expect_error(rewinddb::ErrorCode expected, Action action) {
    try {
        action();
    } catch (const rewinddb::Error& error) {
        require(error.code() == expected, "wrong domain error code");
        return;
    }
    throw runtime_error("expected a domain error");
}

void missing() {
    rewinddb::Database db;
    require(!db.get("missing"), "missing key must return absence");
    require(!db.exists("missing"), "missing key must not exist");
    require(!db.erase("missing"), "missing deletion must return absence");
    require(db.current_revision() == 0, "new database must start at zero");
}

void put_get() {
    rewinddb::Database db;
    require(db.put("theme", "dark") == 1, "first PUT must return revision 1");
    const auto entry = db.get("theme");
    require(entry.has_value(), "PUT must make key retrievable");
    require(entry->value == "dark", "GET must return the stored value");
    require(entry->revision == 1, "GET must return the key revision");
    require(db.current_revision() == 1, "head must reflect successful PUT");
}

struct Test {
    string_view name;
    void (*run)();
};

void revisions() {
    rewinddb::Database db;
    require(db.put("a", "one") == 1, "first key must get revision 1");
    require(db.put("b", "other") == 2, "second key must get global revision 2");
    require(db.put("a", "two") == 3, "update must get global revision 3");
    require(db.put("a", "two") == 4, "identical PUT must create revision 4");
    const auto a = db.get("a");
    const auto b = db.get("b");
    require(a && a->value == "two" && a->revision == 4,
            "updated key must have latest value and revision");
    require(b && b->value == "other" && b->revision == 2,
            "other key must keep its own revision");
    require(db.current_revision() == 4, "reads must not consume revisions");
}

void validation() {
    rewinddb::Database db;
    (void)db.put("stable", "original");
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.put("", "bad"); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.get(""); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.erase(""); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.exists(""); });
    const string large_key(1025, 'k');
    expect_error(rewinddb::ErrorCode::invalid_key,
                 [&] { (void)db.put(large_key, "bad"); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.get(large_key); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.erase(large_key); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.exists(large_key); });
    const string large_value(1048577, 'v');
    expect_error(rewinddb::ErrorCode::value_too_large,
                 [&] { (void)db.put("stable", large_value); });
    expect_error(rewinddb::ErrorCode::value_too_large,
                 [&] { (void)db.put("new", large_value); });
    const auto stable = db.get("stable");
    require(stable && stable->value == "original" && stable->revision == 1,
            "failed writes must preserve existing data");
    require(!db.get("new"), "failed new key must remain absent");
    require(db.current_revision() == 1, "errors must not consume revisions");
    require(db.put("next", "ok") == 2, "next write must have contiguous revision");
}

void erase() {
    rewinddb::Database db;
    (void)db.put("key", "value");
    require(db.exists("key"), "stored key must exist");
    const auto removed = db.erase("key");
    require(removed && *removed == 2, "successful DELETE must return revision 2");
    require(!db.get("key") && !db.exists("key"), "deleted key must be absent");
    require(!db.erase("key"), "repeated DELETE must be a no-op");
    require(db.current_revision() == 2, "missing DELETE must not consume revision");
    require(db.put("key", "reborn") == 3, "reinsertion must continue revisions");
    const auto reborn = db.get("key");
    require(reborn && reborn->value == "reborn" && reborn->revision == 3,
            "reinsertion must restore current value");
}

void bytes() {
    rewinddb::Database db;
    const string binary_key("a\0b", 3);
    const string binary_value("\0v\0", 3);
    (void)db.put(binary_key, binary_value);
    const auto binary = db.get(binary_key);
    require(binary && binary->value == binary_value, "binary bytes must round-trip");
    require(!db.get("a"), "embedded NUL key must not alias its prefix");
    require(db.exists(binary_key), "binary key must exist");
    (void)db.put("empty", "");
    const auto empty = db.get("empty");
    require(empty && empty->value.empty(), "empty stored value is present");
    require(db.exists("empty"), "EXISTS must distinguish empty from absent");
    (void)db.put("Case", "upper");
    (void)db.put("case", "lower");
    const auto upper = db.get("Case");
    require(upper && upper->value == "upper", "keys must be case sensitive");
    const auto removed = db.erase(binary_key);
    require(removed && *removed == 5, "binary key must be deletable");
    require(!db.exists(binary_key), "deleted binary key must be absent");
}

void limits() {
    rewinddb::Database db;
    const string key(1024, 'k');
    const string value(1048576, 'v');
    require(db.put(key, value) == 1, "exact key/value limits must be accepted");
    const auto entry = db.get(key);
    require(entry && entry->value == value, "maximum bytes must round-trip");
    require(db.exists(key), "maximum-size key must exist");
    const auto removed = db.erase(key);
    require(removed && *removed == 2, "maximum-size key must be deletable");
}

void owned() {
    rewinddb::Database db;
    string key = "owner";
    string value = "original";
    (void)db.put(key, value);
    key = "changed";
    value = "changed";
    auto copy = db.get("owner");
    require(copy && copy->value == "original", "store must own input bytes");
    copy->value = "local edit";
    const auto fresh = db.get("owner");
    require(fresh && fresh->value == "original", "read copies must not mutate store");
    (void)db.put("owner", "replacement");
    (void)db.erase("owner");
    require(copy->value == "local edit", "read result must outlive mutation/deletion");
}

void independent() {
    rewinddb::Database first;
    (void)first.put("key", "one");
    {
        rewinddb::Database second;
        require(!second.get("key"), "new instance must be empty");
        require(second.put("key", "two") == 1, "revisions must be per database");
    }
    const auto entry = first.get("key");
    require(entry && entry->value == "one" && entry->revision == 1,
            "another instance must not affect first");
    rewinddb::Database third;
    require(third.current_revision() == 0, "new instance starts revision zero");
}

void history_puts() {
    rewinddb::Database db;
    require(db.history("missing").empty(), "never-written key must have empty history");
    (void)db.put("a", "one");
    const auto single = db.history("a");
    require(single.size() == 1, "first PUT must retain one event");
    require(single[0].revision == 1 && single[0].kind == rewinddb::VersionKind::put &&
                single[0].value == "one", "first event must contain the original bytes");

    (void)db.put("b", "other");
    (void)db.put("a", "two");
    (void)db.put("a", "two");
    const auto events = db.history("a");
    require(events.size() == 3, "identical PUT must also be retained");
    require(events[0].revision == 1 && events[0].value == "one",
            "updates must not rewrite the first event");
    require(events[1].revision == 3 && events[1].value == "two" &&
                events[1].kind == rewinddb::VersionKind::put,
            "history must preserve cross-key global revision gaps");
    require(events[2].revision == 4 && events[2].value == "two" &&
                events[2].kind == rewinddb::VersionKind::put,
            "identical update must have a distinct revision");
    const auto other = db.history("b");
    require(other.size() == 1 && other[0].revision == 2 && other[0].value == "other",
            "key histories must remain separate");
    require(single.size() == 1 && single[0].value == "one",
            "previous history result must be a stable copy");
    require(db.current_revision() == 4, "HISTORY must not create revisions");
}

void historical_lookup() {
    rewinddb::Database db;
    require(!db.get_at("a", 0), "empty database revision zero must be absent");
    require(!db.get_at("missing", 0), "missing history at zero must be absent");
    (void)db.put("a", "one");
    (void)db.put("b", "other");
    (void)db.put("a", "two");
    (void)db.put("b", "later");

    require(!db.get_at("a", 0), "revision before creation must be absent");
    require(!db.get_at("b", 1), "key created later must be absent at earlier global revision");
    const auto exact = db.get_at("a", 1);
    const auto between = db.get_at("a", 2);
    const auto updated = db.get_at("a", 3);
    const auto after_key_head = db.get_at("a", 4);
    require(exact && exact->value == "one" && exact->revision == 1,
            "exact historical revision must return originating PUT");
    require(between && between->value == "one" && between->revision == 1,
            "between-key revisions must use the previous key event");
    require(updated && updated->value == "two" && updated->revision == 3,
            "updated value must appear at its exact revision");
    require(after_key_head && after_key_head->value == "two" && after_key_head->revision == 3,
            "valid global boundary above key head must return latest key event");
    require(!db.get_at("missing", 4), "never-written key at valid head must be absent");
    expect_error(rewinddb::ErrorCode::invalid_revision, [&] { (void)db.get_at("a", 5); });
    expect_error(rewinddb::ErrorCode::invalid_revision,
                 [&] { (void)db.get_at("missing", 5); });
    require(db.current_revision() == 4, "historical reads and errors must not advance head");
}

void tombstones() {
    rewinddb::Database db;
    require(!db.erase("missing"), "never-written DELETE must remain a no-op");
    require(db.history("missing").empty(), "missing DELETE must not create history");
    require(db.put("a", "one") == 1, "first revision must be 1");
    require(db.put("b", "x") == 2, "other key must consume revision 2");
    require(db.put("a", "two") == 3, "update must consume revision 3");
    const auto deleted = db.erase("a");
    require(deleted && *deleted == 4, "DELETE must consume revision 4");
    const auto after_delete = db.history("a");
    require(after_delete.size() == 3, "DELETE must append to the existing chain");
    require(after_delete[2].revision == 4 &&
                after_delete[2].kind == rewinddb::VersionKind::tombstone &&
                after_delete[2].value.empty(), "DELETE must retain an explicit tombstone");
    require(!db.get("a") && !db.exists("a"), "tombstone must hide current value");
    require(!db.get_at("a", 4), "key must be historically absent at its deletion");
    require(!db.erase("a"), "DELETE of tombstoned key must remain a no-op");
    require(db.current_revision() == 4 && db.history("a").size() == 3,
            "repeated DELETE must not create an event or revision");
    require(db.put("a", "three") == 5, "recreation must consume revision 5");

    require(!db.get_at("a", 0), "A07: zero must be absent");
    const auto first = db.get_at("a", 1);
    const auto between = db.get_at("a", 2);
    const auto second = db.get_at("a", 3);
    const auto recreated = db.get_at("a", 5);
    require(first && first->value == "one" && first->revision == 1,
            "pre-deletion exact value must survive");
    require(between && between->value == "one" && between->revision == 1,
            "A07: revision 2 must return one at revision 1");
    require(second && second->value == "two" && second->revision == 3,
            "A07: revision 3 must return two");
    require(!db.get_at("a", 4), "recreation must not erase the historical deletion gap");
    require(recreated && recreated->value == "three" && recreated->revision == 5,
            "A07: revision 5 must return three");
    expect_error(rewinddb::ErrorCode::invalid_revision, [&] { (void)db.get_at("a", 6); });
    const auto events = db.history("a");
    require(events.size() == 4, "A07: history must retain all four a events");
    require(events[0].revision == 1 && events[0].value == "one" &&
                events[1].revision == 3 && events[1].value == "two" &&
                events[2].revision == 4 && events[2].kind == rewinddb::VersionKind::tombstone &&
                events[3].revision == 5 && events[3].value == "three" &&
                events[3].kind == rewinddb::VersionKind::put,
            "A07: history order must be PUT 1, PUT 3, tombstone 4, PUT 5");
    require(db.exists("a") && db.current_revision() == 5,
            "historical reads must preserve recreated current state and head");
}

void history_validation() {
    rewinddb::Database db;
    expect_error(rewinddb::ErrorCode::invalid_revision,
                 [&] { (void)db.get_at("missing", 1); });
    require(db.current_revision() == 0 && db.history("missing").empty(),
            "invalid revision on empty database must preserve empty state");
    (void)db.put("stable", "original");
    const string oversized_key(1025, 'k');
    for (const string& key : {string(), oversized_key}) {
        expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.history(key); });
        expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.get_at(key, 0); });
        expect_error(rewinddb::ErrorCode::invalid_key,
                     [&] { (void)db.get_at(key, 2); });
    }
    expect_error(rewinddb::ErrorCode::invalid_revision, [&] {
        (void)db.get_at("stable", numeric_limits<rewinddb::Revision>::max());
    });
    const string oversized_value(1048577, 'v');
    expect_error(rewinddb::ErrorCode::value_too_large,
                 [&] { (void)db.put("stable", oversized_value); });
    expect_error(rewinddb::ErrorCode::value_too_large,
                 [&] { (void)db.put("new", oversized_value); });
    const auto events = db.history("stable");
    const auto before = db.get_at("stable", 1);
    require(events.size() == 1 && events[0].value == "original" &&
                events[0].revision == 1 && before && before->value == "original",
            "rejected operations must preserve all retained history");
    require(db.history("new").empty(), "rejected insertion must not create history");
    require(db.current_revision() == 1 && db.put("next", "ok") == 2,
            "failures must not consume revisions");
}

void history_binary() {
    rewinddb::Database db;
    const string key("a\0b", 3);
    const string value("\0v\0", 3);
    (void)db.put(key, "");
    (void)db.put(key, value);
    (void)db.erase(key);
    (void)db.put("other", "gap");
    const auto empty = db.get_at(key, 1);
    const auto binary = db.get_at(key, 2);
    require(empty && empty->value.empty() && empty->revision == 1,
            "empty PUT must be historically present");
    require(binary && binary->value == value && binary->revision == 2,
            "binary historical bytes must not be truncated");
    require(!db.get_at(key, 3) && !db.get_at(key, 4),
            "tombstone must remain absent through global revision gaps");
    require(db.history("a").empty() && !db.get_at("a", 2),
            "binary key must not alias its prefix");
    (void)db.put(key, "");
    const auto events = db.history(key);
    const auto recreated = db.get_at(key, 5);
    require(events.size() == 4, "binary-key history must retain four events");
    require(events[0].kind == rewinddb::VersionKind::put && events[0].value.empty() &&
                events[1].kind == rewinddb::VersionKind::put && events[1].value == value &&
                events[2].kind == rewinddb::VersionKind::tombstone && events[2].value.empty() &&
                events[3].kind == rewinddb::VersionKind::put && events[3].value.empty(),
            "empty values and tombstones must remain distinct in HISTORY");
    require(recreated && recreated->value.empty() && recreated->revision == 5 && db.exists(key),
            "empty recreation must be a present latest value");
}

void history_owned() {
    rewinddb::Database db;
    string key = "owner";
    string value = "original";
    (void)db.put(key, value);
    key = "edited";
    value = "edited";
    auto events = db.history("owner");
    auto historical = db.get_at("owner", 1);
    require(events.size() == 1 && events[0].value == "original" && historical,
            "history and historical read must own the original input bytes");
    events[0].value = "local edit";
    events[0].kind = rewinddb::VersionKind::tombstone;
    events[0].revision = 999;
    historical->value = "local edit";
    historical->revision = 999;
    const auto fresh = db.get_at("owner", 1);
    const auto fresh_history = db.history("owner");
    require(fresh && fresh->value == "original" && fresh->revision == 1 &&
                fresh_history.size() == 1 && fresh_history[0].revision == 1 &&
                fresh_history[0].kind == rewinddb::VersionKind::put &&
                fresh_history[0].value == "original",
            "editing returned records must not mutate stored events");
    events.clear();
    (void)db.erase("owner");
    (void)db.put("owner", "replacement");
    require(db.history("owner").size() == 3 && historical->value == "local edit" &&
                fresh_history.size() == 1 && fresh_history[0].value == "original",
            "returned records must outlive later writes and tombstones");

    const auto detached = [] {
        rewinddb::Database local;
        (void)local.put("key", "survives");
        return local.history("key");
    }();
    require(detached.size() == 1 && detached[0].value == "survives",
            "history result must outlive database destruction");
}

void history_growth() {
    rewinddb::Database db;
    for (int i = 0; i < 64; ++i) {
        (void)db.put("versions", to_string(i));
    }
    const auto retained = db.history("versions");
    require(retained.size() == 64, "repeated updates must preserve every version");
    require(retained[0].revision == 1 && retained[0].value == "0" &&
                retained[15].revision == 16 && retained[15].value == "15" &&
                retained[63].revision == 64 && retained[63].value == "63",
            "retained values must keep their original revision mapping");
    for (int i = 0; i < 64; ++i) {
        (void)db.put("key" + to_string(i), "other");
    }
    const auto earliest = db.get_at("versions", 1);
    const auto middle = db.get_at("versions", 16);
    const auto at_head = db.get_at("versions", 128);
    require(earliest && earliest->value == "0" && middle && middle->value == "15" &&
                at_head && at_head->value == "63" && at_head->revision == 64,
            "growth across many keys must preserve historical lookups");
    const auto deleted = db.erase("versions");
    const auto events = db.history("versions");
    require(deleted && *deleted == 129 && events.size() == 65 &&
                events.back().kind == rewinddb::VersionKind::tombstone,
            "large chain deletion must preserve all preceding events");
    require(retained.size() == 64 && retained.back().value == "63",
            "older returned history must stay unchanged as the store grows");
}

void historical_state() {
    rewinddb::Database db;
    (void)db.put("left", "old left");
    (void)db.put("right", "old right");
    const auto boundary = db.current_revision();
    (void)db.put("left", "new left");
    (void)db.erase("right");
    (void)db.put("left", "newest left");
    const auto left = db.get_at("left", boundary);
    const auto right = db.get_at("right", boundary);
    require(boundary == 2 && left && left->value == "old left" && left->revision == 1 &&
                right && right->value == "old right" && right->revision == 2,
            "one global boundary must reconstruct both keys before later changes");
    const auto latest_left = db.get("left");
    require(latest_left && latest_left->value == "newest left" && !db.get("right") &&
                db.current_revision() == 5, "historical reads must preserve current state");
    rewinddb::Database independent_db;
    require(independent_db.history("left").empty() && !independent_db.get_at("left", 0),
            "history must not leak into independent instances");
}

void history_limits() {
    rewinddb::Database db;
    const string key(1024, 'k');
    const string value(1048576, 'v');
    (void)db.put(key, value);
    (void)db.erase(key);
    const auto original = db.get_at(key, 1);
    const auto events = db.history(key);
    require(original && original->value == value && original->revision == 1,
            "maximum input sizes must remain retrievable after deletion");
    require(events.size() == 2 && events[0].value == value &&
                events[1].kind == rewinddb::VersionKind::tombstone &&
                !db.get_at(key, 2), "maximum-size key must support complete history");
}

constexpr Test tests[] = {
    {"missing", missing},
    {"put_get", put_get},
    {"revisions", revisions},
    {"validation", validation},
    {"erase", erase},
    {"bytes", bytes},
    {"limits", limits},
    {"owned", owned},
    {"independent", independent},
    {"history_puts", history_puts},
    {"historical_lookup", historical_lookup},
    {"tombstones", tombstones},
    {"history_validation", history_validation},
    {"history_binary", history_binary},
    {"history_owned", history_owned},
    {"history_growth", history_growth},
    {"historical_state", historical_state},
    {"history_limits", history_limits},
};

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        cerr << "Expected one registered test name\n";
        return 2;
    }
    for (const auto& test : tests) {
        if (test.name == argv[1]) {
            try {
                test.run();
                cout << "PASS " << test.name << '\n';
                return 0;
            } catch (const exception& error) {
                cerr << "FAIL " << test.name << ": " << error.what() << '\n';
                return 1;
            }
        }
    }
    cerr << "Unknown test: " << argv[1] << '\n';
    return 2;
}
