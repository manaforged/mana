# Repository rules

Read `README.md` for the reading order, then [docs/repo-map.md](docs/repo-map.md)
for layout, owners, and commands, and [docs/style.md](docs/style.md) before
changing source. When pages disagree, the authority table in `README.md`,
section Documentation, names the page that wins.

The Mana compiler owns language behavior. New syntax lands in two snapshotted
steps (`docs/repo-map.md`, section New syntax lands in two steps). Regenerate
`bootstrap/` with `./mana snapshot` after the new compiler is built to
`.mana/build/mana`; never edit generated assembly by hand. The generated snapshot is
exempt from style limits. `./mana verify` is the gate for every unit.

Add no source comments. Write no tests during implementation. After every fix
or feature wave, the lead agent runs a separate test pass before the wave is
done: one conformance case per changed load-bearing invariant, failing on the
pre-fix commit. Preserve unrelated edits.

Commit only when authorized in the same turn, one commit per unit, subject
`area: what the commit does`, body with Problem, Fix, Impact, and Test lines.
Never push. Until the workspace process of `docs/agents.md` exists, agents
run Git under these rules; after it exists, agents never run Git.

Run macOS checks on the macOS test host and Linux checks on the Linux test host. Keep
interactive work off the working laptop. No Docker and no builds in temporary
directories. Serialize foreground work on shared hosts and preserve other
agents' processes.
