# Security and data integrity

M15 candidate packaging performs install/extract/removal only in fresh owned
temporary directories; the complete removal manifest must stay within the prefix.
No privileged installer, binary upload or license grant is supplied. See the
[candidate limits and remaining claim gates](../release/KNOWN_LIMITATIONS.md).

M9-M13 is a local library with synchronized instance operations. It has no listener, authentication,
authorization, encryption or security boundary between callers.
Treat all keys and values as arbitrary binary bytes and never execute their content.

Enforce key/value byte limits at the public API for every operation. Own inputs
and results to avoid aliasing/dangling references. Reject revision overflow before
mutation. Validation errors must not consume revisions or disturb existing values.
Bounded input sizes do not bound total store memory: callers control record count.

Persistent input enforces checked arithmetic and bounded frame lengths before
allocation, strict version/opcode/checksum validation, exclusive process ownership,
and preservation of damaged files. CRCs detect accidental corruption and are not
authentication. Untrusted file tampering is outside the initial threat model.
See [risk register](../feasibility/RISK_REGISTER.md).

Snapshots have an explicit 64 MiB capacity. Default opening preserves incomplete
or corrupt files. Only explicit repair can truncate a short tail after copying/
syncing original evidence. No automatic WAL retirement or destructive maintenance.
OS process ownership excludes cooperating writers, not a malicious same-user
program editing or replacing storage. Native file sync is not power-loss certification.

Never commit credentials, local database data or build products. Review the staged
file list and content before publication. CI uses read-only content permission
and no stored checkout credentials. No third-party runtime package is downloaded.

Private repository visibility is the conservative initial delivery choice, not a
security property of the engine. No claim of production readiness or independent
security audit. Report future issues privately to the repository owner until a
public disclosure policy exists.
