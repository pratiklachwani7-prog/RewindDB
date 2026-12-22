# 0.1.0-rc.1 candidate notes

**Unreleased experimental engineering candidate.** No tag, GitHub Release, binary
upload or license selection authorized. Formal acceptance is pending.

The candidate contains the existing M1-M13 historical engine and M14 reproducible
portfolio, plus M15 static-library/CLI installation, relocatable CMake exports,
exact compatibility-version metadata and local CPack ZIP preparation. It adds no
engine format, retention policy, automatic repair or compatibility migration.

Features/evidence: [README](../../README.md), [M1-M13 review](../verification/OWNER_ACCEPTANCE_REVIEW.md),
[M14](../verification/M14_PORTFOLIO.md), [candidate checks](../verification/M15_CANDIDATE.md).
Build/install and consumer usage: [procedure](BUILD_AND_INSTALL.md).
Support/version boundaries: [policy](VERSION_POLICY.md), [known limits](KNOWN_LIMITATIONS.md).

Persistent writes request native sync before acknowledgement; this is not certified
physical durability. Full history and WAL remain retained. Maintenance removes
redundant snapshots only. There is no production-readiness or cold/large-scale
performance guarantee. No independent security or allocator-failure qualification.

Do not recommend this candidate for financial or other critical production data.
Use owned synthetic fixtures for evaluation; preserve damaged files and require
an explicit evidence-backed repair decision. No system uninstall utility exists.
