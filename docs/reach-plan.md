# Reach plan: a general language

2026-09-24. What stands between the current tree and a language that can do
low-level work and stand up real servers. This page sits under
[roadmap.md](roadmap.md): Campaigns 1 and 2 are the substrate and keep
their order; this plan sequences everything above them. Owners are named in
[repo-map.md](repo-map.md). New syntax follows the two-step rule there.

## Order and the reason for it

A.6 pins the library before it grows. Phase 1 batches every grammar change
into one two-step landing. Phase 2's server work depends on Phase 1's
callback surface (signals) and pays it back immediately. Phase 3 is design
work that runs parallel; Phase 4 is the breadth unlock; Campaigns 1 and 2
make the whole thing honest underneath.

## Phase 0: Clear the runway

| Unit | Work | Gate |
| --- | --- | --- |
| 0.1 | Finish A.10: `classify`/`spoil_object` must kill every candidate word reachable through a taken address (containing extent plus transitively adjacent extents); unify `spoil_object` and `touch` on `pool` extents. Known miscompile: `MANA_OPT=promote` SIGBUSes `accept/cli_help` and `accept/cli_unknown_flag` — a `CliOption` temp's fields are promoted while `option_line` reads them through a pointer | `MANA_OPT=all` 190/190 on both targets; commit |
| 0.2 | A.6: conformance cases for A.2 to A.5 (std methods, project tooling, `http`, `toml`, `io`, `time`) | Cases land per `repo-map.md`; verify |
| 0.3 | Sweep `.mana/` scratch into `tests/` or delete | — |

## Phase 1: Surface batch

One implement-then-migrate cycle, one pair of snapshots per item minimum,
one language gate at the end. Owners: `parser`/`parse_declarations`,
`calls.mana` (`?`), `intrinsics.mana`, `layouts.mana`, `link.mana`.

| Unit | Work | Cases |
| --- | --- | --- |
| 1.1 | `From[E]` on `?`: callee error not in the declared set resolves the unique `impl From[F] for E`; union member wins; two candidates is `E_IMPL_OVERLAP`; the call is a recorded fact in `inspect` and `allocs`. No coercion anywhere else | accept: conversion fires; reject: missing impl names both types; reject: ambiguous impls |
| 1.2 | `extern fn` types: a Mana `fn` passed to C (the `code`+`env` shape already calls back through `tgen_thread`); `export fn name` for C calling in — the `.a`/`.so` direction | accept: `sqlite3_exec` callback; accept: exported symbol in emitted asm |
| 1.3 | Layout: `@repr(C)` fixed field order, `@packed`, `@align(n)`; `size_of`, `align_of`, `offset_of` in `intrinsics` | accept/reject per `spec.md` layout section |
| 1.4 | Bit intrinsics: `popcount`, `clz`, `ctz`, `bswap`, `rotl`, `rotr`; unaligned `Slice[u8]` get/put `u16le`/`u32be`/… in a `std` module | accept: known vectors |
| 1.5 | `Bytes` decision: binary travels as `Bytes`/`Slice[u8]`, not `str`. Migrate `sha256`, `crypto.random_bytes`, `compress`, `encoding` before the habit ossifies | migration cases |

## Phase 2: Server-grade

A third corpus app (`apps/fsd` or a proxy) forces every item to be real.
Each row is a `std` unit with cases; the app is exercised by `verify`.

| Unit | Work | Depends on |
| --- | --- | --- |
| 2.1 | `sys.signal` handler registration via 1.2 callbacks | 1.2 |
| 2.2 | Graceful shutdown: listener close, drain, deadline | 2.1 |
| 2.3 | A.7: keep-alive, chunked request bodies, streaming bodies (kills the in-memory `str` body) | — |
| 2.4 | `Content-Encoding: gzip` negotiation wired to `compress` | — |
| 2.5 | `net`: unix sockets, UDP | — |
| 2.6 | TLS server: cert chain + key (externs declared), mTLS verify mode, cert reload | — |
| 2.7 | `term`: size, ANSI; `log`: levels, structured fields, timestamps | — |

## Phase 3: Decisions (design pages, run parallel)

| Item | Question |
| --- | --- |
| Allocator | Spelling for pluggable allocation/arenas before 2.2 lands; the systems-language ask |
| `Weak[T]` | RC cycles leak under `Shared` (M7); signature and `Send` story |
| Async | Deferred until an epoll/io_uring substrate exists; threads + deadlines + channels cover most servers. Revisit after Campaign 2 |
| Derive serialization | `json.parse[T]`, `toml[T]`, `cli.parse[Args]` on the pure-Mana `@derive` machinery; highest-leverage ergonomics item |

## Phase 4: Breadth is packages

`mana add`, lockfile, and the impl orphan rule (`E_IMPL_OVERLAP` is half of
it). Then csv, zip read, crypto breadth (SHA-512, ChaCha20-Poly1305,
ed25519, HKDF, Argon2 — all externs on the already-linked OpenSSL),
websocket (M8), sql beyond SQLite (M8), http/2 land per-module as package
or thin std. `std` keeps the spine: `str`, collections, `IOError`,
`Reader`/`Writer`, `Send` — types other modules must speak.

## Not doing

- Inline asm: never; intrinsics cover what it would do.
- YAML in std: tar pit; package.
- tzdb in std: UTC + offset only; timezone data is a package.
- Whole-`std` Unicode tables (graphemes, NFC/NFD): A.8 scope only (case +
  `White_Space`); the rest is package work.

## Evidence

Phase 0.1 root cause confirmed by crash report: `EXC_BAD_ACCESS
KERN_PROTECTION_FAILURE` inside `tgen_str_concat` ← `_tgen_f241`
(`option_line`) ← `_tgen_f242` (`help_text`); field words `[x20,#328..368]`
of the 104-byte temp at `#304` promoted to x19–x28 while `add x0, x20,
#304` hands the address to `share`/`option_line`/`drop`.
