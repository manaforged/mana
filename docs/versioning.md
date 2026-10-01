# Versioning and stability

Mana is pre-1.0. This page explains what a release is and what you
can rely on between releases. These rules hold until 1.0.

## What a version is

A release is a Git tag of the form `vMAJOR.MINOR.PATCH` on a commit
that passes `./mana verify` on Linux x86-64 and macOS arm64 and
`tests/verify.ps1` on Windows x86-64. The release workflow builds an
archive for each of the three targets from the tagged commit, and
[CHANGELOG.md](../CHANGELOG.md) lists what changed.

Before 1.0, a minor release can change syntax, diagnostics, and the
standard library, and a patch release only fixes defects. Every pull
request runs the style check, and one that changes code also runs the
test cases, the format check, and the documentation checks. Every release tag passes `./mana verify` on all
three targets.

The checked-in `bootstrap/mana-<os>-<arch>.s` files pin the
toolchain. They build every commit they're checked into, so any
checkout contains a working compiler for its own source.

## Breaking changes

Source, diagnostics, and library APIs can change between commits. The
two-step rule in [repo-map.md](repo-map.md), section New syntax lands in
two steps, keeps every commit buildable by its own bootstrap.

Some pages change only with care: the locked surface
(`docs/surface.md`), the region rules (`docs/regions.md`), and the
pillars. They change only in a commit that states the change on the
page itself.

## Compatibility promises

- The release gate, `./mana verify` on all three targets, is the only
  compatibility gate.
- `.mana/` holds build output and is safe to delete.
- Diagnostic codes are stable names, so tools can match on `E_*` and
  `W_*` codes. Messages may be reworded, but codes are never reused.
- `bootstrap/mana-*.s` assembles with `cc` on its target, always.

## Deprecations

Before 1.0, a rename or removal breaks callers in the next release,
and the changelog names each one.

## Platform support

Mana supports Linux x86-64 with glibc, macOS arm64, and Windows
x86-64. Linux and macOS bootstrap from the checked-in snapshots. Windows
has no snapshot, so `tests/verify.ps1` starts from a released or cross-built
`mana.exe` and runs the compiler fixpoint, the examples, the apps, the
guide programs, and the test cases natively. The style, format, and
snapshot checks run on Linux and macOS. Other targets are not supported.
