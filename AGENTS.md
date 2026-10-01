# Working in this repository

1. Read [docs/repo-map.md](docs/repo-map.md) for layout, owners, and
   commands.
2. Read [docs/style.md](docs/style.md) before you change source.

When two pages disagree, [docs/repo-map.md](docs/repo-map.md), section
Documentation, names the page that wins.

The Mana compiler owns language behavior. New syntax lands in two
snapshotted steps: [docs/repo-map.md](docs/repo-map.md), section New
syntax lands in two steps. Build the new compiler to `.mana/build/mana`,
then regenerate `bootstrap/` with `./mana snapshot`. Never edit the
generated assembly by hand; it's exempt from style limits.

`./mana verify` is the gate for every change, on Linux, macOS, and
Windows.

Source has no comments. Each fix or feature comes with a conformance
case for every invariant it changes, and that case fails on the commit
before the fix.
