# Handoff: current state

2026-09-25. Branch `apps/stdlib`, 58 commits ahead of `main` (`b504348`).
Not pushed. Earlier handoffs are in Git history.

## State of the tree

- Compiler: 118 files, about 25.7k lines of Mana. std: 44 modules, about
  8.2k lines. C runtime leaf: about 1.1k lines (`std/rt/tgen_*.c`).
- `./mana verify` passes on macOS arm64 and Linux x86-64: 190 cases, the
  bootstrap fixpoint, and the native stage fixpoint.
- `docs/status.md` has measured speed; `docs/roadmap.md` has A.1 to A.12.
- Apps: `apps/notes` (CLI and JSON HTTP service over SQLite, request
  counter in a `sync.Mutex`), `apps/logscan` (threaded regex counter).

## Landed in the last two sessions

1. Library and tooling: `sync` (`Mutex`, `RwLock`, `Shared`), streaming
   SHA-256 with CPU instructions (`sha256_hw`), `fs.stat` and `fs.walk`,
   `mana allocs`, `mana bench`, unused-import and unused-binding
   warnings, formatter fixes.
2. Codegen (A.10): source locations from a table, register promotion and
   store-to-load webs over emitted assembly (`tgen_lines`, `tgen_slots`,
   `tgen_webs`, `tgen_promote`, `tgen_peep`), scalar inlining
   (`tgen_inline`), wrapping arithmetic, literal shifts unchecked.
3. Language foundations, decided by Thomas on 2026-09-25:
   - `own` is written only on named values; temporaries pass bare.
   - `let` of a field or element binds a read view; storing it copies.
     A `str` projection still copies.
   - `Send` is compiler-known and structural; `@send` functions and
     `[T: Send]` bounds mark thread boundaries; `@not_send` opts out.
   - `str` is always valid UTF-8. Binary data is `List[u8]` with
     `Slice[u8]` views. `utf8.decode` is strict, `utf8.decode_lossy`
     substitutes U+FFFD, `text.bytes()` views a string's bytes.

## Landed on 2026-09-25, second session

1. **Slice writes.** A slice-typed place grants WRITE only as a WRITE
   parameter (`check_slice_write` in `compiler/slice_returns.mana`, called
   from `require_write`). `var b = s.bytes(); b.swap(...)` and
   `h.data.swap(...)` fail with `E_AUTHORITY`.
2. **`From` on `?`.** Traits take one type parameter; trait signatures use
   `Self`. `std/prelude.mana` declares `trait From[E] { fn from(value: own
   E) -> Self; }`. When `?` meets an error outside the declared set, it
   finds the one `From` impl whose argument is that error and whose target
   is the declared set or a member of it, and rewrites to a checked
   `match` (`compiler/error_from.mana`, internal syntax `Lowered` and
   `Direct`). Two applicable impls fail with `E_IMPL_OVERLAP`.
3. **Typed CLI arguments.** `@derive(Command)` on a struct implements
   `cli.Command` (`fn parse() -> Self`). The compiler emits only glue
   (`compiler/cli_derive.mana`): each field calls the `CliDeclare` and
   `CliRead` impls for its type, which live in `std/cli.mana` for `str`,
   `int`, `bool`, and `List[str]`. `apps/notes` uses it.
4. **A.11.** `binary` reads a scalar local operand from its own slot and
   emits literal right operands as immediates (`compiler/tgen_imm.mana`).
   On x86-64, `tidy` folds `mov r10, src` into the next ALU op when `r10`
   is dead (`fold_operands` in `compiler/tgen_peep.mana`).
5. **Lang items, no name matching.** std marks the declarations the
   compiler knows with `@lang(...)` (`send`, `drop`, `display`, `hash`,
   `eq`, `ord`, `copy`, `from`, `option`, `cli`, `cli_start`,
   `cli_ready`, `cli_declare`, `cli_read`); `compiler/lang_items.mana`
   parses them once into `LangItem`. Derives resolve their argument by
   name lookup and must reach a derivable lang item. `Self` is a parser
   keyword. `TraitCall` and `Direct` are internal syntax for static trait
   dispatch and calls by declaration.
6. **Derived Eq, Ord, Hash** (`2a889ea`). The traits carry `eq`, `cmp`,
   and `hash`; `compiler/derive_traits.mana` generates impls from fields
   and variants, generic types included; `==` and `<` on non-scalars
   call them (`compare_traits.mana`); `char` compares natively; scalar
   impls live in `std/keys.mana`. `compiler/synth.mana` builds all
   generated syntax.
7. **Typed intrinsics** (`b5d4468`). `compiler/intrinsic_kind.mana`
   holds the `Intrinsic` enum carried in the IR; `text_len`,
   `text_byte`, and `channel_send` are lang items.
8. `bench/sha.mana` passes `chunk.bytes()`; it did not build since the
   UTF-8 change.

Best of three after these units: Apple M4 loop 196 ms, calls 93 ms,
SHA-256 2782 MiB/s; Ryzen loop 77 ms, calls 57 ms. `docs/status.md`
still shows the earlier figures.

## Next work, in order

1. Lang items for the remaining name-keyed protocols (`index`, `at`,
   iteration), then `docs/reach-plan.md` Phase 1.2 to 1.5. Phase 0.1 is
   already fixed (promotion is on by default and `verify` passes).
   The spec's pure-Mana user derive is the large open design item.
2. **A.12 conformance cases** for everything in both sessions. This is a
   separate test-writing unit: agents do not add tests during feature
   work. Probes in `.mana/probe/slicew`, `.mana/probe/from`, and
   `.mana/probe/cli` show the expected behavior.

## Known limits

- `@derive(Command)` has no short flags, help text, or summary; the
  program name comes from `argv[0]`. The spec's pure-Mana user derive
  does not exist yet.
- Generic constructors need explicit type arguments (`Pair[int](...)`).
- Name-keyed protocols remain: the `index` method (`index_access.mana`),
  `at`/`at_mut` (`list_access.mana`), and the iterator methods in
  `for_loop.mana`. They should become lang items like `Eq`.
- `@derive(Copy)` is a marker only; tuples have no derived `==`.
- Generic traits take one parameter; a bound such as `T: From[X]` is not
  supported. `From` matches the callee error type exactly.
- A `var` copy of a WRITE slice parameter cannot write.
- arm64 has immediates for shifts, `+`, `-`, and compares only, and no
  operand folding.

- `Send` checks closure captures only when the closure is written at the
  `@send` call; a closure stored in a variable first is checked by its fn
  type (captures no views). Recording captures in fn types would fix it.
- The assembly passes skip any function that uses the frame base in a
  form they do not parse. They depend on the frame scan and codegen
  agreeing on temporary slots; one disagreement (string `+=`) was fixed.
- `mana test`'s mutation self-check (`mode prove`) has a 60 s limit and
  misses when the Mac is fully loaded; rerun before treating it as real.
- Two-step rule: a compiler feature used by the prelude, or by any std
  module the compiler imports (`fs`, `utf8`, `thread`, `text`, ...), must
  land with refreshed snapshots before std uses it.

## Hosts and scripts

- macOS test host: run Mana from a build volume. Run from the physical path
  (`cd "$(pwd -P)"`) so the snapshot fixpoint holds.
- Linux test host: run Linux checks in a scratch checkout. The host is shared and
  often at load 30+; take the best of three for timings. `perf` is not
  permitted there.
- The helper scripts are in the ignored `.mana/` directory:
  - `remote.sh '<cmd>'`: rsync the tree to the Linux test host (skips `.mana/`)
    and run the command. Copy probes separately.
  - `stage.sh '<cmd>'`: bootstrap, build stage 1 and stage 2, then run the
    command. It pipes stage 2 into `head -40`, so a flood of warnings can
    kill the build; check for `STAGE2-OK`.
  - `prove.sh`: full snapshot refresh plus `./mana verify` on Linux; syncs
    `bootstrap/` back and exits with verify's status.
  - `prove-mac.sh`: `./mana verify` on the macOS test host.
  - `bench-linux.sh`, `bench-mac.sh`: `mana bench` three times, best of
    three per line.
- Commit shape: `area: subject`, then Problem, Fix, Impact, Test lines
  wrapped at 72, and `Bless:` when an `.expect` changes. Commit the
  refreshed `bootstrap/` snapshots with any compiler change.
