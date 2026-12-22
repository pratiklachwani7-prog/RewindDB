#pragma once
#include <istream>
#include <ostream>
namespace rewinddb {
using namespace std;
int run_cli(istream& input, ostream& output, bool interactive = false);
void cli_help(ostream& output);
}
