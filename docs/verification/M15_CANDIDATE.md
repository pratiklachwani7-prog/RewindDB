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
are recorded below as observed. Candidate engineering verification is complete
within the documented scope; full requirements/release acceptance is unresolved.
No GitHub Release, tag, asset or license selected.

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
qualification is now recorded below for the exact implementation commit.

Learning count: 25, all Not Started. Topics added in M14/M15: executable evidence
and relocatable candidates. No continuation split needed while under 600 lines.

## Independently checked publication and hosted qualification

Implementation commit `ce0f95a5f6ae62e38765f4a7061e2a24f7bb8170` was published normally.
On this documentation continuation, local HEAD and `git ls-remote origin
refs/heads/main` both matched it before editing. GitHub API independently confirmed
[run 51151916771](https://github.com/pratiklachwani7-prog/RewindDB/actions/runs/51151916771)
completed successfully on that exact SHA. Job logs confirmed:

| Job | Observed qualification |
|---|---|
| Windows/MSVC Debug | 28/28 CTest; installed/ZIP consumer, relocation, CLI, removal passed |
| Windows/MSVC Release | 28/28 CTest; installed/ZIP consumer, relocation, CLI, removal passed |
| Ubuntu/GCC Debug | 28/28 CTest; installed/ZIP consumer, relocation, CLI, removal passed |
| Ubuntu/GCC Release | 28/28 CTest; installed/ZIP consumer, relocation, CLI, removal passed |
| Linux ASan/UBSan | Full instrumented suite 28/28 passed |
| Linux TSan | Probe supported=true; instrumented concurrency 1/1 passed, not deferred |

Normal hosted history scans reported 301 unique blobs and zero pattern findings.
These are executed-path results, not universal correctness or secret certification.
Installation evidence was inspected in existing logs; no rebuild, installation,
archive regeneration or engine implementation was repeated for this refresh.

Fresh documentation check: 53 Markdown files before this refresh, longest 483
lines, all local file targets resolve. Learning records: exactly 25 Not Started
topics. Retained local ZIP exists under the ignored build directory; no upload.
Post-edit document counts and documentation-only publication follow below.

Final owner decision is [consolidated separately](../release/OWNER_DECISION.md).
N08 allocation-failure coverage remains open; six green jobs do not resolve it.

## Documentation-only closure refresh

Post-edit validation: **54 Markdown documents, longest 485 lines**, all local file
targets resolve. Anchors/external URLs are not validated by the local checker.
Workflow policy and whitespace checks passed. All **25** learning statuses remain
Not Started; no duplicate topic or continuation file needed. Existing installation
and sanitizer logs were read directly; no engine rebuild or test reimplementation.
Publication of these corrections is a normal source/documentation commit after
ce0f95a; its exact current SHA and Actions result are checked separately at delivery.
