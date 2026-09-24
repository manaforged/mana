# Handoff: current state

2026-09-24. Branch `stable/B`, tip `28c0312`. Earlier handoffs are in Git
history.

## State of the tree

- The typed native backend (`compiler/tgen*.mana`) is the only emitter on
  macOS ARM64 and Linux x86-64. The boxed `Val` backend and
  `std/runtime.c` are deleted.
- `check mana.mana` takes about 0.15 s. The compiler builds itself in about
  1 s on macOS and 0.35 s on Linux.
- `./mana verify` runs 190 cases under `mana test`. `docs/status.md` has the
  current evidence and limits.
- All lane branches are merged into `stable/B`.

## Next work

1. Land `stable/B` on `main` by pull request.
2. Replace reference counts with borrow-checked ownership where the
   dataflow proves it.
3. Campaign 1 and Campaign 3 in `docs/roadmap.md`.

## Hosts

- macOS test host: run Mana from a build volume. Run from the
  physical path (`cd "$(pwd -P)"`) so the snapshot fixpoint holds.
- Linux test host: run Linux checks in a scratch checkout.
- `.mana/prove-local.sh <host>` syncs the working tree, rebuilds, and runs
  `./mana verify`.
