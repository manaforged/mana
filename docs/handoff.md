# Handoff: current state

2026-09-25. Branch `apps/stdlib`, 58 commits ahead of `main` (`b504348`).
Not pushed. Earlier handoffs are in Git history.

## State of the tree

- Compiler: 118 files, about 25.7k lines of Mana. std: 44 modules, about
  8.2k lines. C runtime leaf: about 1.1k lines (`std/tgen_*.c`).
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

## Next work, in order

1. **Slice mutation hole (soundness).** A `Slice[T]` does not record
   whether it may be written. `var b = text.bytes(); b.swap(0, 1);`
   compiles and writes into a string (segfault on a literal), and
   `xs.slice(0, 2).swap(0, 1)` on a READ list writes into a buffer the
   caller may share. Give slices the read/write split views have (`ref`
   vs `write ref`): a slice from a READ source rejects write methods.
   Probe: `.mana/probe/sync/mutslice.mana`.
2. **`From` on `?`** (Thomas's suggestion). `impl From[E] for F`; `?`
   converts only when the callee error is not already in the declared
   set; two applicable impls are `E_IMPL_OVERLAP`. Traits have no type
   parameters today, so generic traits (one parameter) come first.
3. **Typed CLI arguments.** `struct Args { db: str = "notes.db", ... }`
   filled by a `cli` derive written in Mana; replaces
   `parsed.value("db")` in `apps/notes`.
4. **A.11 copy propagation.** Hot loops keep values in registers but
   move each operand through two registers; see the SHA-256 Mana
   fallback in `std/sha256.mana`.
5. **A.12 conformance cases** for everything above. This is a separate
   test-writing unit: agents do not add tests during feature work.

## Known limits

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
