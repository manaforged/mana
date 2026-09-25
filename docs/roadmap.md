# Roadmap

The attack sequence against [implementation-map.md](implementation-map.md).
The map keeps milestone definitions and gates; this page keeps the order and
the reason for it.

Position, 2026-09-24: M1 to M4 and M11a are landed. The compiler is
self-hosted on the typed native backend with a C runtime leaf. The first
pass of the application campaign landed on `apps/stdlib`; the current tree
is described in [status.md](status.md).

## Why applications come first

Campaigns 1 and 2 below do not block anyone from writing a program: `cc`
is acceptable for applications, and `check` is already fast enough for
interactive work. What blocked applications was the library, the project
tooling, and checker gaps that only a real program finds. The corpus in
`apps/` finds those gaps, and `verify` keeps the corpus compiling.

## Campaign A: Applications (first pass landed)

Gate: the application corpus uses only official modules and `verify`
checks it.

| Unit | Work | State |
| --- | --- | --- |
| A.1 | Corpus: `apps/notes` (CLI and JSON HTTP service over SQLite), `apps/logscan` (threaded log counter) | Landed |
| A.2 | `str`, `List`, `Option`, `Result` methods as Mana code in `std/`; one prelude; method type parameters; associated functions | Landed |
| A.3 | Checker gaps found by the corpus: error unions, value-match blocks, tuple `for`, two-phase WRITE loans, owned temporaries in `match`, writable `for`, runtime locations | Landed |
| A.4 | `mana init`, `mana.toml`, project `build`/`run`/`check`/`test` | Landed |
| A.5 | `http`, `url`, `crypto`, `encoding`, `builder`, `toml`, `io` readers and writers, monotonic `time` | Landed |
| A.6 | Conformance cases for A.2 to A.5 | Next; a separate test-writing unit |
| A.7 | Keep-alive and TLS in the HTTP server; chunked request bodies | Open |
| A.8 | Unicode `lower`, `upper`, `trim`, `split_whitespace`, `chars` | Open |
| A.9 | Ergonomics pass from four cold-read reviews: `fmt` fixes, readable diagnostics, unused warnings, block-scoped `Drop`, nested patterns, `impl Display`, char and int methods, `sync`, streaming SHA-256, `fs.stat`/`walk`, `mana allocs` | Landed |
| A.10 | Location table, `mana bench`, register promotion and webs, compare fusion, scalar inlining, wrapping arithmetic, CPU SHA-256 | Landed |
| A.11 | Copy propagation and immediate operands in the emitted code; the round loop is register-bound but shuffles each operand through two moves | Open |
| A.12 | Conformance cases for A.9 and A.10 (a separate test-writing unit) | Open |

## Decided and landed (2026-09-24)

1. `Array[T, N]` and `Slice[T]` (spec section 4, surface section 5).
2. No `Buffer[T]`: capacity lives on `List`.
3. `own fn() moves(a, b)` opts in to consuming captured `Drop` values.

## Campaign 1: Zero foreign toolchain

Completes M11a as a true self-compile. Gate: a checkout builds the compiler
with no `cc`, `as`, or `ld` on `PATH`.

| Unit | Work | Why here |
| --- | --- | --- |
| 1.1 | Port `std/tgen_rt.c` and `std/tgen_thread.c` to Mana over `unsafe` and `Ptr[T]` | Removes the C leaf |
| 1.2 | Own `_start`/entry: drop crt1/crti/crtn on Linux; ad-hoc code sign and libSystem load commands on macOS | The entry wrapper already exists |
| 1.3 | Mach-O and ELF object writer plus own linker | Retires `compiler/link.mana` |

## Campaign 2: Speed

M11b plus the performance protocol. Gate: D3, `check` at 500k lines per
second per core, debug build at 100k.

| Unit | Work | Expected effect |
| --- | --- | --- |
| 2.1 | Typed lowering | Done 2026-09-23 |
| 2.2 | Ownership from dataflow instead of reference counts; compiler on regions/arenas | Removes refcount traffic and per-check allocation churn |
| 2.3 | Parallel emit, per module | Near-linear on cores |
| 2.4 | Incremental engine, the M10 subset: entity ids, read sets, emit only changed entities | Warm builds in milliseconds |
| 2.5 | Direct object emission from 1.3 removes `as`/`ld` latency | Wins the small-build regime |

## Campaign 3: Batteries, remainder

M6 to M8 after Campaign A: the M6 items blocked on the decisions above,
M7 scoped threads, `Weak`, and the async decision (`Shared` and mutexes
landed in A.9), and
M8 websocket and sql beyond SQLite.

## Campaign 4: One toolchain, remainder

M9 after A.4: formatter that preserves comments, dependencies with a
lockfile, `example` documentation, lint, `mana context`, `mana diff`.

## Campaign 5: The platform

Full M10, then M12, M13, M14. Persisted entity ids, revisioned queries,
replay, transactions, the workspace process, release qualification. It
needs the incremental engine from Campaign 2.
