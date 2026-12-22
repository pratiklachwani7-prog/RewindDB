# ADR 004: experimental candidate installation

Status: adopted for authorized candidate engineering, not release acceptance.

Use CMake install/export with relative build/install include interfaces, exported
static targets `RewindDB::rewinddb` and `RewindDB::rewinddb_cli_support`, and a
config that discovers Threads before importing targets. Install the CLI, public
headers, libraries, config/version metadata and candidate VERSION text.

Keep CMake compatibility version 0.1.0 with ExactVersion matching; label candidate
0.1.0-rc.1 separately. No semantic-stability, binary-ABI or migration guarantee is
introduced. Static builds avoid promising unimplemented Windows DLL exports.

CPack ZIP provides a locally reproducible procedure without a new dependency or
installer requiring privileges. No archive upload, tag, GitHub Release, signing
or license grant is authorized. OS/compiler/architecture/runtime compatibility
must match; a Windows MinGW archive is not an MSVC or Linux binary distribution.

Alternatives: a system package/installer would add permission and lifecycle work;
header-only export cannot represent this engine; source-only delivery would not
exercise the approved install/consumer gates. ZIP plus CMake keeps the seam small.

An owned test directory contains every install/extract/remove operation. Validate
the complete manifest inside the prefix before unlinking; preserve an unrelated
sentinel. This is test-fixture removal, not a general-purpose uninstall utility.
No existing installation or database is touched. Final acceptance remains separate.
