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

Each row represents a separately built/run public API slice. CTest failure status
was nonzero through RTK; successful build/test invocations exited zero.

| Behavior | Observed RED | Observed GREEN |
|---|---|---|
| PUT/GET | `FAIL put_get: PUT is not implemented` | 2/2 tests passed after owned insertion |
| Replacement/global ordering | `FAIL revisions: updated key must have latest value and revision` | 3/3 passed after candidate replacement |
| Input validation | `FAIL validation: expected a domain error` | 4/4 passed after validation and overflow guard |
| DELETE | `FAIL erase: successful DELETE must return revision 2` | 5/5 passed after removal/no-op semantics |

Additional regression cases (`bytes`, `limits`, `owned`, `independent`) passed on
the already implemented owned-string API; these were not separate RED cycles.
They cover empty values, embedded NULs, case sensitivity, exact size boundaries,
independent results/input lifetime, and isolation between database instances.

## Final local checks

- Debug: serial strict-warning build and CTest, exit 0, **9/9 passed**.
- Release: fresh `cmake -S . -B build-release -G Ninja
  -DCMAKE_BUILD_TYPE=Release`, serial build, CTest, exit 0, **9/9 passed**.
- Both example executables: exit 0; PUT revisions 1 and 2, latest `light @ 2`,
  DELETE revision 3, then EXISTS false. They explicitly state memory-only scope.
- Regression after refactoring EXISTS to avoid copying the stored value: 9/9 passed.
- Documentation checker: 27 documents at this stage, longest 172 lines, no missing
  local file targets. Final delivery report adds one more document.
- `git diff --check`: clean at the foundation checkpoint; recheck before delivery.
- Reviewed source/API/test diff directly; no independent reviewer was used.

## Review findings and limits

- All key-taking methods validate. Missing operations do not advance revisions.
- PUT allocates owned candidate/key before replacement; replacement string swap
  and counter publication cannot allocate. New insertion uses standard container
  exception guarantees. DELETE checks overflow before erasing, then advances head.
- Revision exhaustion guard is reviewed but not driven to uint64 maximum through
  public tests. No allocator fault injection was performed. These are limitations,
  not claimed runtime certifications.
- CI checkout v4 resolved through GitHub API to the immutable SHA in the workflow.
  Hosted Windows/MSVC and Linux/GCC results are blocked pending publication.
- Publication attempts through CLI/GraphQL and REST both returned token permission
  errors. No push succeeded. See [delivery report](INITIAL_DELIVERY.md).

## Scope limits

No crash, disk recovery, history, concurrency, sanitizer, allocator fault-injection
or benchmark qualification is claimed. Owner acceptance is separate from local
verification. No independent reviewer or subagent is used.
