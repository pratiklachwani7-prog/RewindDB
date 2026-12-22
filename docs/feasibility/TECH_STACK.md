# Technology stack

- Core: C++20 standard library, standalone library target `rewinddb`.
- Build: CMake >= 3.20, Ninja recommended, one local compiler job.
- Testing: CTest plus a small exception-based assertion executable, no third-party
  dependencies. Existing behaviors are individually registered; storage assertions
  are grouped, and Python standard library orchestrates owned process-kill tests.
- Demonstration: memory/persistent examples plus the real `rewinddb_cli` adapter.
- Version control: independent Git repository on `main`.
- CI: GitHub Actions Windows/MSVC and Linux/GCC configure/build/test/example;
  hosted verification is separate from local evidence.
- Documentation: Markdown and Mermaid; optional Python standard-library checker.
- Persistence: project-owned binary codec/WAL/snapshots and native sync adapter.
- Full tests require installed Python (process harness); library runtime does not.
- Optional Release benchmark target samples bounded latency/files/process memory.
- Instance synchronization uses standard shared_mutex and Threads::Threads.
- Optional Linux ASan/UBSan and supported-runtime TSan jobs; no local Windows
  sanitizer claim. [CI contract](../architecture/CI.md).

No runtime dependency on Python, Docker, network services or another database.
See [ADR 001](../adr/001-foundation.md) for rationale.
