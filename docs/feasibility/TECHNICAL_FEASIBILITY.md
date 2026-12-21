# Technical feasibility

Observed locally on 2026-12-21; these versions are evidence, not minimum versions.

| Tool/resource | Observation |
|---|---|
| Compiler | GCC 15.2.0, MinGW-w64 i686 UCRT POSIX dwarf; C++20 build still to verify |
| CMake | 4.1.2 |
| Build runner | Ninja 1.13.1 |
| Git | 2.53.0.windows.1 |
| GitHub CLI | 2.103.3; authenticated account `pratiklachwani7-prog` |
| Debugger | `gdb.exe` discovered in MinGW bin; version probe recorded in verification |
| Python | Executable discovered; optional documentation checker only |
| Memory | About 1.30 GiB free of 15.83 GiB visible at inspection |
| Existing files | Supplied project directory empty; no ancestor Git repository found |
| GoogleTest | Not adopted; no dependency discovery/download needed for the small first suite |

C++20 provides owned strings, associative containers, fixed-width integers,
threads and filesystem APIs. Standard streams alone do not guarantee durable
storage: later milestones need a small native OS sync adapter. RAII simplifies
resource ownership but does not eliminate exception-safety obligations.

Use serial Ninja builds, tiny deterministic tests and no containers. The detected
compiler targets 32-bit Windows: acceptable for bounded fixtures, unsuitable for
claims about large datasets. A 64-bit toolchain can be evaluated later without
changing language. No package installation is required for this checkpoint.

Feasibility decision: proceed with C++20, subject to real configure/build/test.
Actual results are recorded in [verification](../verification/INITIAL_CORE.md).
