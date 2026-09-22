# Roadmap

The attack sequence against [implementation-map.md](implementation-map.md).
The map keeps milestone definitions and gates; this page keeps the order and
the reason for it. Campaigns are strictly ordered: each unlocks the next.

Position: M1 to M4 and M11a are landed. The compiler is self-hosted on a
boxed backend with `std/runtime.c` (about 1,450 lines of C) and a foreign
`as`/`ld`/crt tail in every build. The gap to "fully self-compiled" is
Campaign 1. The gap to "modern and fast" is Campaigns 2 to 4. The product
itself — the agent platform — is Campaign 5, and it is forced to come last
because every piece of it sits on the work before it.

## Campaign 0: Unbreak

Not a milestone. The `authority` record-field corruption from the text/print
port blocks every unit. Fix it, `./mana verify` green on macOS ARM64 and
Linux x86-64, commit the unit.

## Campaign 1: Zero foreign toolchain

Completes M11a as a true self-compile. Gate: a checkout builds the compiler
with no `cc`, `as`, or `ld` on `PATH`.

| Unit | Work | Why here |
| --- | --- | --- |
| 1.1 | `Val` ABI in `std/core`: layout-stable record, sized ints, `V_REF` parent link | Every runtime port needs the layout contract first |
| 1.2 | Port `runtime.c` to Mana: `vcopy`/`vassign`/`vmove`/`frame_drop`/`cow_*`, list ops, `bin_*`, `pl_*`, `str_*`, display | The text-port pattern repeated; removes the C leaf |
| 1.3 | Bitwise operators `& | ^ << >>` | Object files, hashes, and `str.hash` all need them |
| 1.4 | Own `_start`/entry: drop crt1/crti/crtn on Linux; ad-hoc code sign and libSystem load commands on macOS | `aot_entry` is already a wrapper |
| 1.5 | Mach-O and ELF object writer plus own linker | The literal "100% self-compiled" moment; retires `aot_link` |

## Campaign 2: Speed

M11b plus the performance protocol. Gate: D3 — `check` at 500k lines per
second per core, debug build at 100k. Today about 3k lines per second.

| Unit | Work | Expected effect |
| --- | --- | --- |
| 2.1 | Typed lowering: scalars in registers, structs at `layouts.mana` size, `List[T]` at element size, flag-branch overflow | About 50x on the compiler itself; the single largest lever |
| 2.2 | Compiler on regions/arenas | Kills the per-check freelist churn (about 5.5M allocations) |
| 2.3 | Parallel emit, per module | Near-linear on cores |
| 2.4 | Incremental engine, the M10 subset: entity ids, read sets, emit only changed entities | Warm builds in milliseconds; this is what beats Go, not cold throughput |
| 2.5 | Direct object emission from 1.5 removes `as`/`ld` latency | Wins the small-build regime |

## Campaign 3: Batteries

M6 to M8. Gate: the application corpus uses only official modules.

1. M6 `core`/`alloc`: arrays and slices as real types, `Buffer`, arenas,
   writable `for`, trait-based `Map`/`Set` dispatch (removes the name
   interception).
2. M7 `sys`: scoped threads, `Shared`/`Weak`, atomics, mutexes, channels,
   sockets, DNS, time. The async prototype decision comes first.
3. M8 packages in dependency order: json, cli, log, regex, compress,
   crypto adapters, tls, http, sql/sqlite, websocket. Native dependencies
   stay behind the M5 boundary.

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

Each campaign consumes the previous one's output: agent platform needs
incremental compilation, incremental needs typed lowering, typed lowering
needs the `Val` ABI in Mana, the `Val` ABI needs `runtime.c` ported, and
none of it compiles until Campaign 0 lands. Risk concentrates in Campaign
2; the incremental engine is the hedge if D3 cold throughput stays out of
reach, since warm builds beat Go without it.
