# M13 automated quality gates

M15 extends normal Windows/Linux Debug/Release jobs with `check_install.py`: owned
prefix installation, fresh external consumer, relocation, local ZIP and confined
removal. No binary upload step or release permission is added. Sanitizer jobs
retain the full engine/CLI/portfolio suite, with no distribution packaging claim.

Workflow: [.github/workflows/ci.yml](../../.github/workflows/ci.yml).
All commands run from checkout root. Checkout is pinned to a reviewed immutable
commit, credentials are not persisted, history depth is zero for historical
hygiene scans, default token permission is contents:read. No PR-target workflow,
deployment, paid service, security-setting change or untrusted event-to-shell input.

## Mandatory jobs

- Windows/MSVC and Ubuntu/GCC, Debug and Release: strict build (one compiler job),
  full CTest including CLI/persistence/recovery/concurrency/maintenance/examples,
  documentation, workflow policy and historical secret-pattern hygiene. Optional
  benchmark code is built but no timing threshold is imposed on shared runners.
- Linux ASan/UBSan: full instrumented suite. CMake sanitizer option is explicit
  and off by default. No warning/test suppression or continue-on-error policy.

## Conditional race detector

Linux TSan first compiles/runs a small separate known race-free startup probe
three times. Only recognized runtime memory-layout incompatibility defers this
optional job's instrumentation steps, with an explicit notice. Compilation,
unknown failures and actual instrumented-test failures remain failures. No sysctl,
ASLR or runner security protection is changed. If supported, build/run the bounded
concurrency contract with TSan; this is not the complete suite under TSan.

A job whose runtime probe defers is not evidence of a clean TSan test. Report that
limitation separately from mandatory CI success. Local Windows MinGW sanitizer
runtime is unsupported by this configuration, not silently emulated.

## Local checks

```powershell
rtk proxy python scripts/check_workflow.py
rtk proxy python scripts/check_docs.py
rtk proxy python scripts/scan_secrets.py --history
rtk proxy ctest --test-dir build --output-on-failure
rtk proxy ctest --test-dir build-release --output-on-failure
```

Workflow policy checks the expected pinned action/permissions/platform/test gates;
it is a targeted policy check, not a general YAML validator. Secret scans print
only identifiers and never matched credential contents; patterns cannot prove
absence of every secret. No third-party scanner download is required.

Hosted results must match the pushed SHA, and are recorded in the
[delivery report](../verification/M9_M13_DELIVERY.md). Workflow existence alone is
not cross-platform or sanitizer verification. Formal owner acceptance is separate.
