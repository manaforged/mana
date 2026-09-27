# Versioning and stability

Status: policy, 2026-09-20.

Mana is pre-1.0. These rules hold until M14 names a 1.0.

## What a version is

A release is a Git tag of the form `vMAJOR.MINOR.PATCH` on a commit
that passes `./mana verify` on Linux x86-64 and macOS ARM64 and
`tests/verify.ps1` on Windows x86-64. The release workflow builds an
archive for each of the three targets from the tagged commit, and
[CHANGELOG.md](../CHANGELOG.md) lists what changed.

Before 1.0, a minor release may change syntax, diagnostics, and the
standard library; a patch release only fixes defects. Between releases,
every commit on `main` passes the same gate.

The checked-in `bootstrap/mana-<os>-<arch>.s` files are the toolchain
pin: they build every commit they are checked into, so a checkout always
contains a working compiler for its own source.

## Breaking changes

Source, diagnostics, and library APIs may change between commits. The
two-step rule in [repo-map.md](repo-map.md), section New syntax lands in
two steps, keeps every commit buildable by its own bootstrap.

What does not change casually: the locked surface (`docs/surface.md`),
the region rules (`docs/regions.md`), and the pillars. Those pages
change only through a named documentation unit, and the change is
recorded on the page itself.

## Compatibility promises

- The verify gate on all three targets is the only compatibility gate.
- `.mana/` is disposable; `.mana/ids` is not.
- Diagnostic codes are stable names: tools may match on `E_*`/`W_*`
  codes. Messages may be reworded; codes are not reused.
- `bootstrap/mana-*.s` assembles with `cc` on its target, always.

## Deprecations

`@renamed(from = "old")` is the deprecation mechanism: a call through a
renamed name compiles with `W_RENAMED` and a machine-applicable fix.
Aliases expire by workspace policy, not by silence.

## Platform support

Supported: Linux x86-64, macOS ARM64, and Windows x86-64. Linux and
macOS bootstrap from the checked-in snapshots. Windows has no snapshot:
`tests/verify.ps1` starts from a released or cross-built `mana.exe` and
runs the same checks natively. Other targets are not supported.
