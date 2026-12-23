# RewindDB engineering instructions

@C:\Users\FIRST\.codex\RTK.md

- This is an independent C++20 database project. Do not modify sibling projects.
- Read README.md, PROJECT_STATUS.md and HANDOVER.md before continuing.
- Requirements -> feasibility -> design -> plan -> RED -> GREEN -> review -> verify.
- Work on one milestone at a time; use public API tests and bounded fixtures.
- Preserve existing files and data; no destructive Git or automatic storage repair.
- Use CMake/CTest, strict warnings, serial local builds and no mandatory containers.
- Follow the user's C++ style: `using namespace std;`, four-space indentation and
  attached braces. In headers keep the directive within the project namespace.
- Do not claim disk durability, history or thread safety before verified milestones.
- Update status, evidence, learning notes and handover after coherent changes.
- Keep Markdown under 600 lines where practical; check local links.
- Publication for the initial repository/commit is authorized by the current user.
  Future publication must follow the authorization in its own session.
- Conventional Commits; inspect staged diff and secrets; never commit builds/data.
- The previous mission authorized sequential M9-M13 local work and normal pushes
  after verification. The user explicitly approved PUBLIC publication. Preserve
  formal acceptance as pending and do not begin M14/M15 automatically.
- The final mission authorizes the consolidated M1-M13 review and verified normal
  source pushes. Read docs/verification/OWNER_ACCEPTANCE_REVIEW.md and
  docs/plans/FINAL_PHASE_PLAN.md. M14/M15 implementation, formal acceptance and
  GitHub Release publication remain distinct owner decisions; none is inferred.
- The owner subsequently explicitly approved M14 implementation and conditional
  M15 experimental candidate engineering after the verified M14 checkpoint and
  entry-gate review. Normal verified source pushes are authorized. Do not publish
  a GitHub Release, tag, binary asset or select a license. Acceptance stays pending.
- Latest continuation is documentation-only closure review of verified ce0f95a /
  run 51151916771. Do not rebuild or repeat completed implementation. Read
  docs/release/OWNER_DECISION.md; N08 allocation-failure evidence remains unresolved.
