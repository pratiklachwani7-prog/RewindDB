#include "rewinddb/cli.hpp"
#include "rewinddb/persistent.hpp"
#include <charconv>
#include <cctype>
#include <string>
#include <vector>
using namespace std;
namespace rewinddb {
namespace {
constexpr size_t line_limit = 2 * Database::max_value_bytes + 2 * Database::max_key_bytes + 512;
string upper(string text) {
    for (auto& byte : text) byte = static_cast<char>(toupper(static_cast<unsigned char>(byte)));
    return text;
}
vector<string> tokenize(string_view line) {
    vector<string> result;
    size_t cursor = 0;
    while (cursor < line.size()) {
        while (cursor < line.size() && isspace(static_cast<unsigned char>(line[cursor]))) ++cursor;
        if (cursor == line.size()) break;
        if (result.size() == 6) throw runtime_error("Too many arguments");
        string token;
        if (line[cursor] == '"') {
            ++cursor;
            bool closed = false;
            while (cursor < line.size()) {
                const auto byte = line[cursor++];
                if (byte == '"') { closed = true; break; }
                if (byte == '\\' && cursor < line.size() &&
                    (line[cursor] == '\\' || line[cursor] == '"')) token.push_back(line[cursor++]);
                else token.push_back(byte);
            }
            if (!closed || (cursor < line.size() && !isspace(static_cast<unsigned char>(line[cursor]))))
                throw runtime_error("Malformed quoted token");
        } else {
            while (cursor < line.size() && !isspace(static_cast<unsigned char>(line[cursor]))) {
                if (line[cursor] == '"') throw runtime_error("Quote must start a token");
                token.push_back(line[cursor++]);
            }
        }
        result.push_back(move(token));
    }
    return result;
}
void arity(const vector<string>& args, size_t expected) {
    if (args.size() != expected) throw runtime_error("Wrong argument count; see HELP");
}
int digit(char byte) {
    if (byte >= '0' && byte <= '9') return byte - '0';
    if (byte >= 'a' && byte <= 'f') return byte - 'a' + 10;
    if (byte >= 'A' && byte <= 'F') return byte - 'A' + 10;
    throw runtime_error("Invalid hexadecimal byte encoding");
}
string decode(string_view token) {
    if (!token.starts_with("hex:")) return string(token);
    token.remove_prefix(4);
    if (token.size() % 2) throw runtime_error("Hexadecimal data needs pairs of digits");
    string result;
    result.reserve(token.size() / 2);
    for (size_t i = 0; i < token.size(); i += 2)
        result.push_back(static_cast<char>(digit(token[i]) * 16 + digit(token[i + 1])));
    return result;
}
string hex(string_view bytes) {
    constexpr char alphabet[] = "0123456789abcdef";
    string result = "hex:";
    for (unsigned char byte : bytes) { result += alphabet[byte >> 4]; result += alphabet[byte & 15]; }
    return result;
}
Revision revision(string_view text) {
    Revision value = 0;
    const auto parsed = from_chars(text.data(), text.data() + text.size(), value);
    if (text.empty() || parsed.ec != errc{} || parsed.ptr != text.data() + text.size())
        throw runtime_error("Revision must be an unsigned uint64 decimal integer");
    return value;
}
void safe_error(ostream& out, string_view message) {
    out << "ERROR ";
    for (unsigned char byte : message) {
        if (byte >= 32 && byte < 127) out << static_cast<char>(byte);
        else out << '[' << hex(string(1, static_cast<char>(byte))) << ']';
    }
    out << '\n';
}
}
void cli_help(ostream& output) {
    output << "OPEN path | CLOSE | PUT key value | GET key [AT revision] | DELETE key\n"
              "EXISTS key | HISTORY key | SNAPSHOT | COMPACT | INFO | HELP | EXIT\n"
              "Double-quote tokens containing spaces. Keys/values accept hex: byte pairs; output is hexadecimal.\n";
}
int run_cli(istream& input, ostream& output, bool interactive) {
    unique_ptr<PersistentDatabase> db;
    bool failed = false;
    while (true) {
        if (interactive) output << "rewinddb> " << flush;
        string line;
        bool any = false, overflow = false;
        char byte = 0;
        while (input.get(byte)) {
            any = true;
            if (byte == '\n') break;
            if (line.size() < line_limit) line.push_back(byte);
            else overflow = true;
        }
        if (input.bad()) { safe_error(output, "Input stream failure"); return 1; }
        if (!any) break;
        try {
            if (overflow) throw runtime_error("Input line exceeds bounded command capacity");
            const auto args = tokenize(line);
            if (args.empty()) continue;
            const auto command = upper(args[0]);
            if (command == "EXIT") { arity(args, 1); break; }
            if (command == "HELP") { arity(args, 1); cli_help(output); continue; }
            if (command == "OPEN") {
                arity(args, 2);
                if (db) throw runtime_error("CLOSE the current database before OPEN");
                db = make_unique<PersistentDatabase>(filesystem::path(args[1]));
                output << "OPENED\n";
                continue;
            }
            if (!db) throw runtime_error("No open database; use OPEN");
            if (command == "CLOSE") { arity(args, 1); db->close(); db.reset(); output << "CLOSED\n"; }
            else if (command == "PUT") {
                arity(args, 3);
                const auto assigned = db->put(decode(args[1]), decode(args[2]));
                output << "REV " << assigned << '\n';
            } else if (command == "GET") {
                optional<Entry> value;
                if (args.size() == 2) value = db->get(decode(args[1]));
                else {
                    arity(args, 4);
                    if (upper(args[2]) != "AT") throw runtime_error("Expected GET key AT revision");
                    value = db->get_at(decode(args[1]), revision(args[3]));
                }
                if (value) output << "VALUE " << hex(value->value) << " REV " << value->revision << '\n';
                else output << "NOT_FOUND\n";
            } else if (command == "DELETE") {
                arity(args, 2); const auto removed = db->erase(decode(args[1]));
                if (removed) output << "REV " << *removed << '\n'; else output << "NOT_FOUND\n";
            } else if (command == "EXISTS") { arity(args, 2); output << (db->exists(decode(args[1])) ? "TRUE\n" : "FALSE\n"); }
            else if (command == "HISTORY") {
                arity(args, 2); const auto events = db->history(decode(args[1]));
                output << "HISTORY " << events.size() << '\n';
                for (const auto& event : events) {
                    if (event.kind == VersionKind::tombstone) output << "DELETE " << event.revision << '\n';
                    else output << "PUT " << event.revision << ' ' << hex(event.value) << '\n';
                }
            } else if (command == "SNAPSHOT") { arity(args, 1); db->snapshot(); output << "SNAPSHOT OK\n"; }
            else if (command == "COMPACT") {
                arity(args, 1); const auto result = db->compact();
                output << "STORAGE " << result.before_bytes << " -> " << result.after_bytes << '\n';
            } else if (command == "INFO") {
                arity(args, 1); const auto head = db->current_revision(); output << "REV " << head << '\n';
            }
            else throw runtime_error("Unknown command; see HELP");
        } catch (const exception& error) { failed = true; safe_error(output, error.what()); }
        if (!output) return 1;
    }
    return failed ? 1 : 0;
}
}
