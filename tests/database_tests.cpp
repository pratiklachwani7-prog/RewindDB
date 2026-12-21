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

template <typename Action>
void expect_error(rewinddb::ErrorCode expected, Action action) {
    try {
        action();
    } catch (const rewinddb::Error& error) {
        require(error.code() == expected, "wrong domain error code");
        return;
    }
    throw std::runtime_error("expected a domain error");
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
    std::string_view name;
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
    const std::string large_key(1025, 'k');
    expect_error(rewinddb::ErrorCode::invalid_key,
                 [&] { (void)db.put(large_key, "bad"); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.get(large_key); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.erase(large_key); });
    expect_error(rewinddb::ErrorCode::invalid_key, [&] { (void)db.exists(large_key); });
    const std::string large_value(1048577, 'v');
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
    const std::string binary_key("a\0b", 3);
    const std::string binary_value("\0v\0", 3);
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
    const std::string key(1024, 'k');
    const std::string value(1048576, 'v');
    require(db.put(key, value) == 1, "exact key/value limits must be accepted");
    const auto entry = db.get(key);
    require(entry && entry->value == value, "maximum bytes must round-trip");
    require(db.exists(key), "maximum-size key must exist");
    const auto removed = db.erase(key);
    require(removed && *removed == 2, "maximum-size key must be deletable");
}

void owned() {
    rewinddb::Database db;
    std::string key = "owner";
    std::string value = "original";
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
