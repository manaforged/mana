# Repository rules

1. Read `README.md` for the reading order.
2. Read [docs/repo-map.md](docs/repo-map.md) for layout, owners, and commands.
3. Read [docs/style.md](docs/style.md) before you change source.

When pages disagree, the authority table in `README.md`, section
Documentation, names the page that wins.

The Mana compiler owns language behavior. New syntax lands in two
snapshotted steps: [docs/repo-map.md](docs/repo-map.md), section New syntax
lands in two steps. Build the new compiler to `.mana/build/mana`, then
regenerate `bootstrap/` with `./mana snapshot`. Never edit generated
assembly by hand. The generated snapshot is exempt from style limits.
`./mana verify` is the gate for every unit.

Add no source comments. Write no tests during implementation. After every
fix or feature lands, the lead agent runs a separate test pass before the work
counts as done: one conformance case for each changed load-bearing invariant,
and each case must fail on the commit before the fix. The implementing agent
does not write these cases. Preserve unrelated edits.

Commit only when authorized in the same turn, one commit per unit, subject
`area: what the commit does`, body with Problem, Fix, Impact, and Test lines.
Never push. Until the workspace process of `docs/agents.md` exists, agents
run Git under these rules; after it exists, agents never run Git.

Run Linux and macOS checks on the Linux and macOS test hosts, and Windows
checks on the Windows test host. Keep interactive work off the working
laptop. Do not use Docker, and do not build in temporary directories.
Serialize foreground work on shared hosts. Preserve the processes of other
agents.
