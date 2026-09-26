# Handoff

Decisions that no design page records yet, and the working setup for the
hosts. Current state is [status.md](status.md); the order of work is
[roadmap.md](roadmap.md). Earlier handoffs are in Git history.

## Implementation decisions

- **Lang items, no name matching.** std marks each declaration the
  compiler knows with `@lang(...)`. `compiler/lang_items.mana` parses the
  marks once into `LangItem`. Derives resolve their argument by name
  lookup and must reach a derivable lang item. `Self` is a parser keyword.
  `TraitCall` and `Direct` are internal syntax for static trait dispatch
  and calls by declaration.
- **Derived `Eq`, `Ord`, `Hash`.** `compiler/derive_traits.mana` generates
  impls from fields and variants, generic types included. `==` and `<` on
  non-scalars call them (`compiler/compare_traits.mana`); `char` compares
  natively. Scalar impls live in `std/cmp.mana` and `std/hash.mana`.
  `compiler/synth.mana` builds all generated syntax.
- **Typed intrinsics.** `compiler/intrinsic_kind.mana` holds the
  `Intrinsic` enum carried in the IR. `text_len` and `text_byte` are
  lang items. `thread_main` names the runtime thread entry; the start
  stub stores its address in the thread-start cell.
- **`From` on `?`.** `std/prelude.mana` declares `trait From[E]`. The
  rewrite to a checked `match` lives in `compiler/error_from.mana`, with
  the internal syntax `Lowered` and `Direct`.
- **Typed CLI arguments.** `@derive(Command)` on a struct implements
  `cli.Command`. The compiler emits only glue
  (`compiler/cli_derive.mana`): each field calls the `CliDeclare` and
  `CliRead` impls for its type, which live in `std/cli.mana`.
- **Slice writes.** `check_slice_write` in `compiler/slice_returns.mana`,
  called from `require_write`, owns the rule of the reference, section 4.
- **Immediate operands.** `binary` reads a scalar local operand from its
  own slot and emits literal right operands as immediates
  (`compiler/tgen_imm.mana`). On x86-64, `fold_operands` in
  `compiler/tgen_peep.mana` folds `mov r10, src` into the next ALU
  operation when `r10` is dead.

## Hosts and scripts

- macOS test host: run Mana from a build volume. Run from the physical path
  (`cd "$(pwd -P)"`) so the snapshot fixpoint holds.
- Linux test host: run Linux checks in a scratch checkout. The host is shared and
  often at load 30+; take the best of three for timings. `perf` is not
  permitted there.
- The helper scripts are in the ignored `.mana/` directory:
  - `.mana/remote.sh '<cmd>'`: rsync the tree to the Linux test host (skips
    `.mana/`) and run the command. Copy probes separately.
  - `.mana/stage.sh '<cmd>'`: bootstrap, build stage 1 and stage 2, then
    run the command. It pipes stage 2 into `head -40`, so a flood of
    warnings can kill the build; check for `STAGE2-OK`.
  - `.mana/prove.sh`: full snapshot refresh plus `./mana verify` on Linux;
    syncs `bootstrap/` back and exits with the status of `verify`.
  - `.mana/prove-mac.sh`: `./mana verify` on the macOS test host.
  - `.mana/bench-linux.sh`, `.mana/bench-mac.sh`: `mana bench` three
    times, best of three per line.
  - `.mana/doc-refs.sh`: every backticked path in `docs/`, `README.md`,
    and `AGENTS.md` must exist, and every backticked snake_case
    identifier must appear under `compiler/` or `std/`.
