# M15 candidate engineering plan and gates

## Entry review

- Owner explicitly authorized experimental candidate engineering after M14.
- M14 local Debug/Release 28/28, three examples and real CLI replay verified.
- M14 `3d1727d`, exact-SHA run 51149664670, all six jobs passed; remote matched.
- Formal M1-M14 acceptance remains pending. The approved final-phase plan places
  this at release acceptance, not at permission to prepare candidate evidence.
- No Release/tag/binary upload/license choice authorized. No protection bypass.

## Feasibility and design

Installed CMake/CPack/Python and compiler suffice; no fetched dependencies. Keep
serial builds/bounded fixtures (about 1.30 GiB free RAM before entry, 25 GiB disk).
Current CMake has no install/export metadata. Add static library + CLI installation,
export `RewindDB::rewinddb`, discover Threads in the package config and use relative
install interfaces. Do not promise shared-library ABI or cross-toolchain binaries.

Project compatibility version remains 0.1.0; candidate label is 0.1.0-rc.1. No tag
is created. Exact-version CMake matching does not promise API/format stability.
CPack ZIP builds local candidate archives only, with no upload workflow.

## Sequential RED/GREEN slices

1. Installed public consumer: request install into owned space-containing prefix,
   then compile/link/run an independent consumer using only find_package. Observe
   missing install metadata failure before adding install/export/config files.
2. Relocate installation, configure fresh consumer with only relocated prefix,
   run CLI history/snapshot/reopen smoke, package ZIP, extract and run packaged CLI.
3. Validate complete install manifest confinement before any removal; remove only
   its listed files and empty owned directories. Preserve an unrelated sentinel.
   Verify removal and temp-fixture cleanup. No general system uninstall command.
4. Clean serial Debug and Release builds/full CTest, examples, policy/docs/secrets.
   Hosted Windows/Linux and sanitizers qualify the exact pushed revision.

Installed-consumer checks run separately from CTest to avoid recursive builds and
installing instrumented binaries without their matching consumer toolchain. CI
normal platform jobs execute them in each configuration; sanitizer jobs retain
the complete engine/CLI/portfolio suite. No check is suppressed on failure.

## Exit and review

Record observed local/hosted results, notes, support/certification exclusions,
requirements matrix and final acceptance recommendation. No final Accepted state
until owner decides. Additional mandatory tests depend on unresolved stronger
claims, explicitly listed rather than waived. Packaging alone is not a release.
