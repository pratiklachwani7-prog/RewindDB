#include "rewinddb/cli.hpp"
#include <iostream>
#include <string_view>
using namespace std;
int main(int argc, char** argv) {
    if (argc == 2 && string_view(argv[1]) == "--help") { rewinddb::cli_help(cout); return 0; }
    if (argc > 2 || (argc == 2 && string_view(argv[1]) != "--interactive")) {
        cerr << "Usage: rewinddb_cli [--interactive|--help]\n"; return 2;
    }
    return rewinddb::run_cli(cin, cout, argc == 2);
}
