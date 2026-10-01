# Versioning and stability

Mana is pre-1.0. These rules hold until a 1.0 release.

## What a version is

A release is a Git tag of the form `vMAJOR.MINOR.PATCH` on a commit
that passes `./mana verify` on Linux x86-64 and macOS ARM64 and
`tests/verify.ps1` on Windows x86-64. The release workflow builds an
archive for each of the three targets from the tagged commit, and
[CHANGELOG.md](../CHANGELOG.md) lists what changed.

Before 1.0, a minor release may change syntax, diagnostics, and the
standard library; a patch release only fixes defects. Between releases,
every commit on `main` passes `./mana verify` before it is pushed.

The checked-in `bootstrap/mana-<os>-<arch>.s` files are the toolchain
pin: they build every commit they are checked into, so a checkout always
contains a working compiler for its own source.

## Breaking changes

Source, diagnostics, and library APIs may change between commits. The
two-step rule in [repo-map.md](repo-map.md), section New syntax lands in
two steps, keeps every commit buildable by its own bootstrap.

What does not change casually: the locked surface (`docs/surface.md`),
the region rules (`docs/regions.md`), and the pillars. Those pages
change only in a commit that states the change on the page itself.

## Compatibility promises

- The verify gate on all three targets is the only compatibility gate.
- `.mana/` is disposable; `.mana/ids` is not.
- Diagnostic codes are stable names: tools may match on `E_*`/`W_*`
  codes. Messages may be reworded; codes are not reused.
- `bootstrap/mana-*.s` assembles with `cc` on its target, always.

## Deprecations

Before 1.0 a rename or removal breaks callers in the next release, and
the changelog names each one. A deprecation attribute that keeps the old
name working with a warning is planned.

## Platform support

Supported: Linux x86-64 with glibc, macOS ARM64, and Windows x86-64.
Linux and macOS bootstrap from the checked-in snapshots. Windows has no
snapshot: `tests/verify.ps1` starts from a released or cross-built
`mana.exe` and runs the compiler fixpoint, the examples, the apps, the
guide programs, and the test cases natively. The style, format, and
snapshot checks run on Linux and macOS. Other targets are not supported.
