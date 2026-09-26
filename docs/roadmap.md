# Roadmap

The attack sequence against [implementation-map.md](implementation-map.md).
The map keeps milestone definitions and gates; this page keeps the order and
the reason for it. Campaigns are strictly ordered: each unlocks the next.

Position, 2026-09-24: M1 to M4 and M11a are landed. The compiler is
self-hosted on the typed native backend (`compiler/tgen*.mana`) with a C
runtime leaf (`std/tgen_rt.c`, `std/tgen_thread.c`) and a foreign
`as`/`ld`/crt tail in every build. Campaign 0 is done. Campaign 2 unit 2.1
is done: `check mana.mana` fell from 67 s to about 0.15 s.

## Campaign 1: Zero foreign toolchain

Completes M11a as a true self-compile. Gate: a checkout builds the compiler
with no `cc`, `as`, or `ld` on `PATH`.

| Unit | Work | Why here |
| --- | --- | --- |
| 1.1 | Port `std/tgen_rt.c` and `std/tgen_thread.c` to Mana over `unsafe` and `Ptr[T]` | Removes the C leaf |
| 1.2 | Own `_start`/entry: drop crt1/crti/crtn on Linux; ad-hoc code sign and libSystem load commands on macOS | The entry wrapper already exists |
| 1.3 | Mach-O and ELF object writer plus own linker | The literal "100% self-compiled" moment; retires `compiler/link.mana` |

Bitwise operators (former unit 1.3) landed on `stable/B`.

## Campaign 2: Speed

M11b plus the performance protocol. Gate: D3 — `check` at 500k lines per
second per core, debug build at 100k.

| Unit | Work | Expected effect |
| --- | --- | --- |
| 2.1 | Typed lowering | Done 2026-09-23 |
| 2.2 | Ownership from dataflow instead of reference counts; compiler on regions/arenas | Removes refcount traffic and per-check allocation churn |
| 2.3 | Parallel emit, per module | Near-linear on cores |
| 2.4 | Incremental engine, the M10 subset: entity ids, read sets, emit only changed entities | Warm builds in milliseconds; this is what beats Go, not cold throughput |
| 2.5 | Direct object emission from 1.3 removes `as`/`ld` latency | Wins the small-build regime |

## Campaign 3: Batteries

M6 to M8. Gate: the application corpus uses only official modules.

1. M6 `core`/`alloc`: arrays and slices as real types, `Buffer`, arenas,
   writable `for`, trait-based `Map`/`Set` dispatch (removes the name
   interception).
2. M7 `sys`: scoped threads, `Shared`/`Weak`, atomics, mutexes, channels,
   sockets, DNS, time. The async prototype decision comes first.
3. M8 packages in dependency order: json, cli, log, regex, compress,
   crypto adapters, tls, http, sql/sqlite, websocket. Native dependencies
   stay behind the M5 boundary. First versions of json, cli, log, regex,
   compress, tls, sqlite, net, and thread are in `std/`.

## Campaign 4: One toolchain

M9. Canonical formatter (per declaration, comments preserved), `mana init`
with manifest and lockfile, test discovery, `example` documentation, lint,
`mana context` and `mana diff` using checker facts only. Gate: a fresh
install creates, formats, checks, tests, builds, and runs a multi-module
project.

## Campaign 5: The platform

Full M10, then M12, M13, M14. Persisted entity ids, revisioned queries,
replay, transactions, the workspace process, release qualification. Last by
necessity: it needs the incremental engine (Campaign 2) and the fact and
effect tracking the checker already has. This campaign is the product; the
rest is the price of admission.

## Ordering proof

Each campaign consumes the previous one's output: the agent platform needs
incremental compilation, and incremental compilation needs stable entity
ids from the typed compiler. Campaign 1 removes the foreign toolchain so
Campaign 2.5 can emit objects directly. Risk concentrates in Campaign 2;
the incremental engine is the hedge if D3 cold throughput stays out of
reach, since warm builds beat Go without it.
