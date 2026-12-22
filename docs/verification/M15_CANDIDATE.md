# M15 experimental candidate engineering evidence

## Entry gates and authority

Owner explicitly authorized this plan conditional on verified M14. M14 `3d1727d`
passed local Debug/Release 28/28 and exact-SHA six-job hosted run 51149664670.
[M14 checkpoint](M14_PORTFOLIO.md), [entry/design plan](../plans/M15_ENGINEERING.md).
Engineering entry gates passed. Formal owner acceptance of M1-M14 remains Pending;
final release acceptance, license and publication gates remain unresolved.

## RED/GREEN and review

Observed public install RED: `check_install.py build --config Debug` exited 1,
`Install did not supply the public CLI`. Added relative include interfaces,
static exports, dependency-aware package config, version metadata and local ZIP.
An initial CMake install stanza preceded CLI target declaration; configure rejected
it and it was moved after targets. No stale executable result was substituted.

The first consumer name `installed_consumer.exe` triggered Windows error 740
(installer elevation heuristic in the local 32-bit toolchain). Renamed the owned
fixture `rewinddb_consumer.exe`; it ran without elevation. No UAC setting changed.

Debug installed-consumer check then passed: fresh prefix with spaces, relocation,
external find_package/link/run, native history/snapshot/reopen/maintenance, linked
CLI adapter, installed/packaged CLI replay, manifest-constrained removal and owned
fixture cleanup. All public headers are installed with their implementing static
targets. Direct review checked export dependencies, lifetime/paths and removal-set
validation before mutation. No independent reviewer was used.

## Candidate qualification

Clean Debug/Release builds, full CTest, install checks and hosted exact-SHA results
are recorded below as observed. Until those complete, this is implemented work,
not a verified release. No GitHub Release, tag, asset or license selected.

[Release acceptance matrix](../release/ACCEPTANCE_MATRIX.md),
[final report](../release/FINAL_REPORT.md), [known limits](../release/KNOWN_LIMITATIONS.md).

## Observed local clean qualification

Before configure, `build-candidate-debug` and `build-candidate-release` did not
exist. Measured available RAM about 1.67 GiB; all configurations/builds/checks
were bounded and serial. GCC 15.2.0 i686 Windows toolchain, Ninja, strict warnings;
optional benchmark target compiled but no timing workload rerun.

Both clean builds succeeded; full Debug **28/28** and Release **28/28** CTest passed.
All three C++ examples passed in each build. Each configuration separately passed
installed and extracted-package consumers, prefix relocation, installed/ZIP CLI
replay, manifest-confined removal and owned fixture cleanup. Original 26 cases
remain, including persistence, corruption/recovery/process kills and concurrency.

CPack generated local `build-candidate-release/candidate/RewindDB-0.1.0-rc.1-win32.zip`.
It stays ignored and unpublished. It is a local MinGW 32-bit artifact requiring
matching runtime, not a universal Windows distribution. Clean hosted MSVC/Linux
qualification remains pending the exact implementation commit.

Learning count: 25, all Not Started. Topics added in M14/M15: executable evidence
and relocatable candidates. No continuation split needed while under 600 lines.
