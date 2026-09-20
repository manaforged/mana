# Repository rules

Read [docs/style.md](docs/style.md) before changing source. Apply it to every
touched file and run `./mana check-style` after the unit is complete.

The Mana compiler owns language behavior. Regenerate `bootstrap/` with
`./mana snapshot` after compiler changes; do not edit generated C++ by hand.
The generated snapshot is exempt from source formatting and line limits.
Run `./mana verify` to check the compiler fixpoint and conformance cases.

Preserve unrelated edits. Add tests only when requested. Commit and push only
when authorized.
