# Versioning and stability

Mana is pre-1.0. This page explains what a release is and what you
can rely on between releases. These rules hold until 1.0.

## What a version is

A release is a Git tag of the form `vMAJOR.MINOR.PATCH` on a commit
that passes `./mana verify` on Linux x86-64 and macOS arm64 and
`tests/verify.ps1` on Windows x86-64. The release workflow builds an
archive for each of the three targets from the tagged commit, and
[CHANGELOG.md](../CHANGELOG.md) lists what changed.

Mana uses 0.1.x for development milestones. Releases may include fixes,
additions, and documented source changes. Pin the exact compiler version.
Each release lists incompatible changes, migration steps, supported targets,
and known limitations.

Every pull request runs the style check. A request that changes code also
runs the native verification gate on all three targets. Every release tag
passes the same gate.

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
- `.mana/cache/` holds disposable build facts. `.mana/ids` stores declaration
  identities used by `context` and `diff`; keep it to preserve those identities.
  Deleting all of `.mana/` also deletes open transactions and their journal.
- Diagnostic codes are stable names, so tools can match on `E_*` and
  `W_*` codes. Messages may be reworded, but codes are never reused.
- `bootstrap/mana-*.s` assembles with `cc` on its target, always.

## Deprecations

A rename leaves `@renamed(from = "old")` on the item. Code that still
uses the old name compiles and reports `W_RENAMED` with a fix that
writes the new name. A removal still breaks callers, and the changelog
names each one.

## Platform support

Mana supports Linux x86-64 without a C library, macOS arm64, and Windows
x86-64. A static Linux executable runs on musl distributions. Linux and
macOS bootstrap from the checked-in snapshots. Windows has no snapshot.
The starting compiler is a cross build from Linux or macOS, as the
README describes, and `tests/verify.ps1` then runs the compiler
fixpoint, formatting, examples, apps, guide programs, and test cases
natively. The style and snapshot checks run on Linux and macOS.
Other targets are not supported.
