# Experimental version and candidate policy

The existing project compatibility version is **0.1.0**. The first engineering
candidate label is **0.1.0-rc.1**, recorded in `cmake/VERSION` and CPack metadata.
This label is not a Git tag or released version. No license has been chosen.

CMake consumers may request `find_package(RewindDB 0.1.0 EXACT CONFIG REQUIRED)`.
The package exports static targets `RewindDB::rewinddb` and
`RewindDB::rewinddb_cli_support`; C++20 and Threads usage requirements propagate.
Binary compatibility across compiler, platform, architecture, runtime or Debug/
Release configurations is not promised. Shared-library ABI is unsupported.

During 0.x development, API and file-format changes require an explicit reviewed
decision, updated tests and notes. Existing versioned WAL/snapshot readers refuse
unsupported versions; there is no automatic migration or repair. This candidate
does not change the v1 formats. Do not infer compatibility from numeric versions.

Reproducibility here means a repeatable clean build/install/check procedure.
Bit-identical binaries, reproducible archive timestamps, signing and provenance
attestation have not been qualified. The exact source SHA and CI run identify
verified source; local archives must not be mistaken for published signed assets.

GitHub Release, tag, binary upload and license selection each require separate
owner approval. Candidate preparation grants none of those permissions.
