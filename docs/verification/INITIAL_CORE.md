# Initial core verification evidence

Date: 2026-12-21. Evidence belongs to this checkout and its initial commit content.
Results below distinguish finished checks from pending implementation.

## Environment

Windows; GCC 15.2.0 i686 MinGW, CMake 4.1.2, Ninja 1.13.1, GDB 16.3,
Git 2.53.0.windows.1. About 1.30 GiB free RAM at inspection. No dependencies installed.

## M1

- `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`: exit 0.
- `cmake --build build --parallel 1`: exit 0, six build steps, strict warnings.
- `ctest --test-dir build --output-on-failure`: exit 0, 1/1 smoke behavior passed.
- `build/rewinddb_example.exe`: exit 0, empty store revision 0.
- `build/rewinddb_tests.exe unknown`: rejected with nonzero status and
  `Unknown test: unknown`; runner does not silently accept a missing registration.
- `python scripts/check_docs.py`: exit 0, 27 Markdown files, longest 172 lines,
  local file targets resolve. Anchors and external URLs are not checked.

Commands are invoked through `rtk` per workspace instructions. No hosted CI
result is inferred from this local MinGW build.

## M2 RED/GREEN

Behavioral cycles and exact results will be recorded here during implementation.

## Scope limits

No crash, disk recovery, history, concurrency, sanitizer, allocator fault-injection
or benchmark qualification is claimed. Owner acceptance is separate from local
verification. No independent reviewer or subagent is used.
