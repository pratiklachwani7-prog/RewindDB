# ADR 001: lightweight C++20 foundation

Date: 2026-12-21. Status: adopted for initial scope.

Use the existing supplied folder, standalone Git/main, C++20, CMake and a
dependency-free CTest suite. An owned unordered map holds current entries for M2.
The public `Database` API is the test seam explicitly authorized by the mission.
No historical or disk API is exposed before its implementation milestone.

Alternatives: GoogleTest offers richer reporting but adds acquisition/setup;
ordered maps offer stable enumeration but M2 has no scan requirement; a database
dependency defeats the project's purpose. Keep these costs out of the first core.

Consequences: average constant-time key operations, explicit ownership, no network
needed to build, small test runner to maintain. M3 will replace latest-only values
with version chains behind this API. No promise of M2 on-disk compatibility exists.

The mission's publication prohibition is superseded by the user's explicit
instruction to create a repository and push. Choose private visibility because
the user did not request public disclosure; no deployment is included.
