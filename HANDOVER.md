# Continuation checkpoint

Read [status](PROJECT_STATUS.md), [plan](docs/plans/MASTER_IMPLEMENTATION_PLAN.md)
and the [M3 verification/acceptance report](docs/verification/M3_VERSIONING.md)
before continuing. The [initial core record](docs/verification/INITIAL_CORE.md)
and [initial delivery](docs/verification/INITIAL_DELIVERY.md) remain historical evidence.

Initial mission authorizes M1-M2 and local verification. Additional user instruction
authorizes a new GitHub repository and commit push. Use the supplied existing
folder; do not modify sibling projects. No user data or existing work was present.
The 2026-12-22 continuation explicitly authorizes M3 local implementation and
commits. It does not mark M1-M3 formally accepted or authorize starting M4.

Design: C++20, hash map of append-only owned version vectors, global uint64 revisions,
single-thread confinement. M3 history is implemented; WAL/recovery remain M4-M6. No database
dependency, containers, package downloads or benchmark claims.

Current work: M1-M3 implemented and locally verified, not owner-accepted.
All 18 public API behaviors pass in Debug and Release, including all nine M2
regressions. Both examples now demonstrate history/tombstones/recreation.
No disk or concurrent API exists. Serial builds, bounded 1 MiB fixtures.

API additions: `get_at(key, revision)`, `history(key)`, owned `Version` with
`VersionKind::put/tombstone`, and `ErrorCode::invalid_revision`. Revision zero is
absent; revisions above global head are errors, even for missing keys. Inputs are
validated first. Missing deletes consume no event/revision. Returned data is owned.
User style: `using namespace std;` in all C++ files, scoped inside `rewinddb` in
the public header, with four-space indentation and attached braces.

Resume commands are in README. Publication is blocked: GraphQL createRepository
and REST POST /user/repos both denied the current CLI token. Browser fallback
cannot bind minimized browser windows and the browser host is unavailable.
No remote was added and no source was pushed. The user has been asked to create
an empty private `pratiklachwani7-prog/RewindDB` or refresh CLI authentication.
Inspect remote state before adding origin/pushing; do not generate conflicting
README/license commits remotely. Verify remote main SHA and all four hosted jobs.

GitHub access was not retried during M3. Preserve existing main history and inspect
actual Git state before continuing. The current local commit contains M3 and its
documentation; read `git log -1 --oneline` for the exact SHA.

After owner checkpoint review and explicit M4 authorization, the next three tasks are:

1. Review and freeze the proposed storage format/codec contracts and plan, including
   explicit operation encoding and global ordering across per-key chains.
2. Add independent golden-byte, bounded-length, checksum, unsupported-format and
   truncation tests for the M4 codec before implementation.
3. Implement only the bounded codec/file-validation slice, rerun M2-M3 regressions,
   and produce M4 evidence before WAL/recovery/native durability work.

Known verification limits: overflow guard reviewed, not exhausted at runtime;
allocation-failure injection and sanitizers deferred. No benchmark claims.
