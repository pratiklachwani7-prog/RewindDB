# Security and data integrity

M3 is a local, single-thread-confined library. It has no listener, authentication,
authorization, encryption, disk format parser or security boundary between callers.
Treat all keys and values as arbitrary binary bytes and never execute their content.

Enforce key/value byte limits at the public API for every operation. Own inputs
and results to avoid aliasing/dangling references. Reject revision overflow before
mutation. Validation errors must not consume revisions or disturb existing values.
Bounded input sizes do not bound total store memory: callers control record count.

Future persistent input needs checked arithmetic and bounded lengths before
allocation, strict version/opcode/checksum validation, exclusive process ownership,
and preservation of damaged files. CRCs detect accidental corruption and are not
authentication. Untrusted file tampering is outside the initial threat model.
See [risk register](../feasibility/RISK_REGISTER.md).

Never commit credentials, local database data or build products. Review the staged
file list and content before publication. CI uses read-only content permission
and no stored checkout credentials. No third-party runtime package is downloaded.

Private repository visibility is the conservative initial delivery choice, not a
security property of the engine. No claim of production readiness or independent
security audit. Report future issues privately to the repository owner until a
public disclosure policy exists.
