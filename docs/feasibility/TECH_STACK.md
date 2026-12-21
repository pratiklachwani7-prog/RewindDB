# Technology stack

- Core: C++20 standard library, standalone library target `rewinddb`.
- Build: CMake >= 3.20, Ninja recommended, one local compiler job.
- Testing: CTest plus a small exception-based assertion executable, no third-party
  dependencies. Each behavioral case is separately registered with CTest.
- Demonstration: native `rewinddb_example`, not an interactive CLI.
- Version control: independent Git repository on `main`.
- CI: GitHub Actions Windows/MSVC and Linux/GCC configure/build/test/example;
  hosted verification is separate from local evidence.
- Documentation: Markdown and Mermaid; optional Python standard-library checker.
- Later persistence: project-owned binary codec/WAL and native sync adapter.

No runtime dependency on Python, Docker, network services or another database.
See [ADR 001](../adr/001-foundation.md) for rationale.
