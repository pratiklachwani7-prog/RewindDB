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
- The M4-M8 mission explicitly excludes publication. Preserve formal owner
  acceptance as pending; do not advance to M9 without its own authorization.
