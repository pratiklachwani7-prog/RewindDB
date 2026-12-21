# Developer stories

Acceptance definitions live in [ACCEPTANCE_CRITERIA.md](ACCEPTANCE_CRITERIA.md).

| Story | Developer outcome | Criteria |
|---|---|---|
| U01 | Store configuration and retrieve its exact bytes and revision. | A01, A02 |
| U02 | Update a key and distinguish the new mutation from the old one. | A03 |
| U03 | Delete a key and distinguish absence from an empty value. | A04 |
| U04 | Reject invalid input without disturbing existing state. | A05 |
| U05 | Use independent databases without global shared state. | A06 |
| U06 | Reconstruct configuration at a prior revision, including deleted keys. | A07 |
| U07 | Restart and recover acknowledged mutations in order. | A08 |
| U08 | Inspect a damaged file and receive an explicit recovery decision. | A09 |
| U09 | Restore a snapshot and obtain the same retained historical answers. | A10 |
| U10 | Read and write from multiple threads with unique revisions. | A11 |
| U11 | Reclaim redundant storage without losing retained history. | A12 |
| U12 | Build and run a local example without installing services. | A13 |
