# Versioning and stability

Status: policy, 2026-09-20.

Mana is pre-1.0. These rules hold until M14 names a 1.0.

## What a version is

There is no numbered release line yet. A version is a Git commit that
passes `./mana verify` on macOS ARM64 and Linux x86-64. The checked-in
`bootstrap/mana-<os>-<arch>.s` files are the toolchain pin: they build
every commit they are checked into, so a checkout always contains a
working compiler for its own source.

## Breaking changes

Source, diagnostics, and library APIs may change between commits. The
two-step rule in [repo-map.md](repo-map.md), section New syntax lands in
two steps, keeps every commit buildable by its own bootstrap.

What does not change casually: the locked surface (`docs/surface.md`),
the region rules (`docs/regions.md`), and the pillars. Those pages
change only through a named documentation unit, and the change is
recorded on the page itself.

## Compatibility promises

- `verify` green on both targets is the only compatibility gate.
- `.mana/` is disposable; `.mana/ids` is not.
- Diagnostic codes are stable names: tools may match on `E_*`/`W_*`
  codes. Messages may be reworded; codes are not reused.
- `bootstrap/mana-*.s` assembles with `cc` on its target, always.

## Deprecations

`@renamed(from = "old")` is the deprecation mechanism: a call through a
renamed name compiles with `W_RENAMED` and a machine-applicable fix.
Aliases expire by workspace policy, not by silence.

## Platform support

Supported: macOS ARM64, Linux x86-64. Partial: Windows x86-64 builds and
self-hosts the compiler, but it has no bootstrap snapshot and is not part
of the `verify` gate for a version. The current state is in
[status.md](status.md). Everything else is post-M14.
