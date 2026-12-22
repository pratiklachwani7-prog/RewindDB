# M9 concurrency and shutdown contract

Database and PersistentDatabase public instance operations are synchronized with
per-instance shared_mutex. Readers take shared ownership; mutations, snapshot and
close take exclusive ownership. Current_revision now locks and is not noexcept.
Database save holds a consistent shared state while exporting. Separate calls do
not form a transaction; use a known global boundary for repeatable historical reads.

Persistent lock precedes its privately owned memory Database lock. No reverse
acquisition exists. Hold the persistent exclusive lock across full candidate
preparation, WAL append/sync, and pointer-swap publication. A normal read cannot
observe an in-flight candidate. Failed I/O still poisons operations until reopen.
Multiple processes remain governed separately by the native file ownership lock.

Fault hooks may read the same instance while its current exclusive owner invokes
the hook. A scoped thread-local owner bypasses only that redundant outer read lock;
the caller already owns it. Mutation/close/snapshot reentry rejects before lock
acquisition. Hooks must not acquire other database objects or invoke maintenance.
Default options contain no hooks. Callback ownership is restored on exceptions.

close() waits for active operations, releases file/state ownership, and is
idempotent; later calls fail with StorageError closed. The object must remain alive
during calls to close/read/write. Destruction cannot race with object access;
caller must join users before destruction. This is an ordinary C++ lifetime rule.

Bounded barrier/promise tests cover 2 writers, 3 readers, unique contiguous global
revisions, immutable histories, tombstones/recreation, snapshot contention, restart
ordering and coordinated close. Existing I/O visibility checks still pass.
shared_mutex fairness is implementation-dependent; no starvation-free or lock-free
claim. Windows MinGW lacks a supported local ThreadSanitizer run; M13 prepares a
supported Linux job. M13 implementation `7bbce3d` actually passed its instrumented
concurrency test after a successful runtime probe; see current delivery evidence.
Passing bounded/instrumented tests is not proof of universal race freedom.
