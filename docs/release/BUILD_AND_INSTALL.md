# Clean candidate build and isolated installation

Use an unused build directory, installed CMake >= 3.20, C++20 compiler, Python and
CPack (provided with the tested CMake installation). No downloaded dependency or
container is required. Run from checkout root. Use one compiler job.

```powershell
rtk proxy cmake -S . -B build-candidate-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DREWINDDB_BUILD_BENCHMARKS=ON
rtk proxy cmake --build build-candidate-debug --parallel 1
rtk proxy ctest --test-dir build-candidate-debug --output-on-failure
rtk proxy python scripts/check_install.py build-candidate-debug --config Debug
rtk proxy cmake -S . -B build-candidate-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DREWINDDB_BUILD_BENCHMARKS=ON
rtk proxy cmake --build build-candidate-release --parallel 1
rtk proxy ctest --test-dir build-candidate-release --output-on-failure
rtk proxy python scripts/check_install.py build-candidate-release --config Release
rtk proxy cpack --config build-candidate-release/CPackConfig.cmake -C Release -G ZIP -B build-candidate-release/candidate
```

On Linux use the same configure/build/test/Python/CPack commands without `rtk proxy`
when RTK is absent. The CI normal jobs use clean hosted Windows/MSVC and Ubuntu/
GCC Debug/Release builds and `check_install.py`. Visual Studio's generator uses
`--config Debug` and CTest `-C Debug`, similarly Release. The harness reads the
configured generator and builds its independent consumer with that generator.

The harness installs into an owned temporary prefix containing spaces, validates
all manifest paths, moves the prefix, discovers the installed package from a fresh
external consumer and runs history/reopen/maintenance through public APIs. It also
links the installed CLI adapter, replays the installed CLI, builds/extracts a local
ZIP, verifies its public files, compiles/runs another consumer from the extracted
package and replays the packaged CLI. Unix CLI execute-mode metadata is checked
before restoring it (Python ZIP extraction does not restore Unix permissions).
Removal validates the whole manifest before
unlinking, removes empty owned directories and checks an unrelated sentinel.
Temporary package/consumer fixtures are cleaned on exit; no system install path
or user data is used. Run it after building, separately from CTest; never overlap
install/CPack operations against the same build directory.

The final CPack command retains a local archive under the ignored build directory.
Do not upload or tag it. Source, manifest and package metadata contain no license
grant. The ZIP is specific to its platform/compiler/runtime/configuration; this
procedure is not a universal portable binary installer. Matching C++ toolchain
runtime libraries must already be available; they are not bundled or licensed
by this project.

For a consumer, see [the tested standalone CMake project](../../tests/installed/CMakeLists.txt)
and [public API program](../../tests/installed/main.cpp). It uses only package
discovery and exported targets, never source-tree include/library paths.
Sanitizers are separate instrumented qualification builds, not distribution builds.
No general uninstall command is supplied for arbitrary existing installations.
