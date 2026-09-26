# Roadmap

Milestones, their gates, and the order of the open work. The current tree
is described in [status.md](status.md). Design authority is listed in the
README table. Owners and the two-step rule for new syntax are in
[repo-map.md](repo-map.md).

Position, 2026-09-25: M1 to M4 and M11a are delivered. The compiler is
self-hosted on the typed native backend (`compiler/tgen*.mana`) with the
runtime in Mana (`std/rt/`). The first pass of the application
campaign landed on `apps/stdlib`.

## Deliverables

Three deliverables have separate gates. None is a claim of completion today.

- **Usable language with batteries:** M1 to M9, plus the release checks in
  M14.
- **Independent native toolchain:** M10 to M11 and the native release checks
  in M14. Normal builds invoke no foreign compiler, assembler, or linker.
- **Agent programming platform:** M12 to M14: persistent queries, semantic
  edits, concurrent transactions, human saves, enforceable workspace policy.

The first application targets are command-line tools, automation, and
backend services. Desktop, databases, games, embedded, and OS work need
later platform work.

## Milestones

Each milestone is many commits. Decisions are recorded on the design pages
by a separate documentation unit, never inside an implementation unit.

| Milestone | Scope | State |
| --- | --- | --- |
| M1 | Contracts and declaration facts, call-site authority, diagnostic schema | Delivered |
| M2 | Control-flow ownership, views, `Drop`, `defer`, the regions page | Delivered; R5 `str` only |
| M3 | Traits, impls, bounds, derives, inference, `Iterator`, `Map`, `Set` | Delivered |
| M4 | Closures, function types with capture authority and effect rows, `own fn` | Delivered except effect rows |
| M5 | C ABI, unsafe, layout, resource primitives | Open |
| M6 | `core`, `alloc`, iteration | Arrays and slices delivered; rest open |
| M7 | `sys` and safe threads | Threads, channels, locks, `Shared` delivered |
| M8 | Official packages | First pass delivered |
| M9 | One toolchain | `init`, manifest, `fmt`, `test` delivered; rest open |
| M10 | Incremental queries and reproducible builds | Open |
| M11a | Native backend over `as` and `ld`; assembly bootstrap snapshot | Delivered |
| M11b | Typed lowering, own object writer and linker | Delivered for Linux (ELF) and Windows (PE, native self-host); macOS still links with the system `as` and `ld` |
| M12 | Persistent semantic queries and diffs | Open |
| M13 | Workspace process and transactions | Open |
| M14 | Release qualification | Open |

### Gates of the open milestones

**M5.** Raw pointers, pointer-sized integers, fixed layouts, `@repr`,
foreign calls, explicit unsafe operations, provenance, foreign ownership
transfer. Extern declarations carry effect and ownership contracts. Gate: a
C interoperability fixture verifies layouts and conventions on both
targets; safe source cannot forge a pointer or bypass authority; native
calls retain unsafe and effect provenance.

**M6.** Ranges, iteration authority, arenas, text builders, Unicode
operations, formatting. Gate: a Unicode word-count program uses iteration
and a map without manual type arguments; WRITE iteration forbids
structural mutation that invalidates its element view.

**M7.** Handles, buffered streams, sockets, DNS, clocks, deadlines,
signals, pipes, `Weak`, scoped threads. One IO surface per Pillar 9. Gate:
a threaded file-processing tool cannot share an unsynchronized mutable
value, outlive a view capture, leak a failed handle, or hang past a
deadline; partial IO, EOF, broken pipes, cancellation, and shutdown have
tested results on both targets.

**M8.** Public API in Mana; native dependencies behind the M5 boundary,
pinned with licenses and owners. Gate: the application corpus uses only
official modules; JSON errors carry locations; HTTP verifies TLS by
default; SQLite transactions roll back on failure.

**M9.** Formatter that preserves comments, lockfile, offline install,
documentation from `example` declarations, lint, debug symbols, `mana add`
with dependency and effect changes, `mana context`, `mana diff`. Gate: a
fresh install creates, formats, checks, tests, builds, and runs a
multi-module project; formatting is idempotent; dependencies cannot run
install scripts; every public library entry point has an `example`.

**M10.** Revision-aware queries at parse, resolve, check, facts, IR, and
codegen boundaries; a content-addressed store keyed by semantic inputs,
compiler version, target, and declared environment. `.mana/` is
disposable except `.mana/ids`. Gate: cold and warm builds agree; deleting
caches loses no work and no ids; a body-only edit invalidates only its
dependents; corrupt artifacts cannot count as a build.

**M11b.** Direct Mach-O and ELF object emission replaces `as`; an own
linker replaces `ld`. Cross-compilation (`--target`) is a gate item. The
Windows ABI is a variant of the x86-64 backend. Gate: a checkout builds
the compiler with no `cc`, `as`, or `ld` on `PATH`.

**M12.** `agents.md` sections Queries and edits, Identity, `mana context`,
replay, Fixes, Renames, and Examples. Gate: results agree with compilation
and go stale when dependencies change; reordering declarations does not
rename entities; diffs report API, effect, and authority changes
separately.

**M13.** `agents.md` Pillar 8: one workspace process per checkout,
overlays outside `.mana/`, transactions, `WRITE_CONFLICT` and
`STALE_READ`, scope leases, Git publication of revision batches. Gate: two
clients edit independent declarations in one file without lost work;
conflicting bodies return a deterministic conflict; a stale human save
cannot clobber a committed transaction; no model decides a merge.

**M14.** Versioned language, library, and protocol contracts; migration
rules; license inventories; fuzzing; randomized incremental-edit checks;
transaction failure injection. Gate: every acceptance row has a repeatable
receipt tied to a commit, target, command, and artifact.

## Order of the open work

Each step lists its gate. Conformance cases are separate test-writing
units.

1. **Cases for the landed work:** std methods, project tooling,
   `http`, `toml`, `io`, `time`, and the ergonomics, codegen,
   slice-write, `From`, CLI, and lang-item units. Gate: cases land per
   `repo-map.md`; `verify` passes.
2. **Lang items for the remaining name-keyed protocols:** the `index`
   method, `at` and `at_mut`, and iteration. Gate: no compiler lookup by
   method name remains for these protocols.
3. **Surface batch,** one two-step landing:
   - `extern fn` types for callbacks into Mana and `export fn` for C
     calling in.
   - Layout: `@repr(C)`, `@packed`, `@align(n)`; `size_of`, `align_of`,
     and an offset intrinsic.
   - Bit intrinsics (`popcount`, `clz`, `ctz`, `bswap`, `rotl`, `rotr`)
     and unaligned little- and big-endian reads over `Slice[u8]`.
4. **Server grade,** forced by a third corpus app (a file server or a
   proxy): signal handlers over the callbacks of step 3, graceful
   shutdown, keep-alive and chunked and streaming bodies, gzip
   content encoding, unix sockets and UDP, TLS server with mTLS and
   certificate reload, `term`, and structured `log`.
5. **Unicode** `lower`, `upper`, `trim`, `split_whitespace`, `chars`
   (case mapping and `White_Space` only).
6. **Zero foreign toolchain** (M11b): port the C leaf to Mana over
   `unsafe` and `Ptr[T]`; own `_start` and entry; Mach-O and ELF object
   writer plus own linker. Gate: no `cc`, `as`, or `ld` on `PATH`.
7. **Speed:** ownership from dataflow instead of reference counts,
   parallel emit per module, the M10 incremental subset (entity ids, read
   sets, emit only changed entities), direct object emission. Gate: D3,
   `check` at 500k lines per second per core, debug build at 100k.
8. **Packages:** `mana add`, lockfile, the impl orphan rule, then csv,
   zip read, websocket, SQL beyond SQLite, and HTTP/2 as packages or thin
   std modules. `std` keeps the types other modules must speak: `str`,
   collections, `IOError`, `Reader`, `Writer`, `Send`.
9. **The platform:** full M10, then M12, M13, M14.

Design work that runs in parallel:

| Item | Question |
| --- | --- |
| Allocator | Spelling for pluggable allocation and arenas, before graceful shutdown |
| `Weak[T]` | Reference cycles leak under `Shared`; signature and `Send` story |
| Async | Deferred until an epoll or io_uring substrate exists; revisit after the speed step |
| Derive serialization | `json.parse[T]`, `toml[T]`, `cli.parse[Args]` on pure-Mana `@derive` |

Not planned: inline assembly (intrinsics cover it), YAML in std, timezone
data in std (UTC and offset only), and Unicode tables beyond case mapping
and `White_Space`.

## Open decisions

1. **Effect bounds on callable types.** Conservative bounds on
   declarations and function types; body facts kept separate; undeclared
   means unknown, never pure.
2. **Resources.** Moved-from states, panic and abort behavior, failure
   during cleanup, address-stable values.
3. **Dependency independence.** Proven TLS, crypto, SQLite, regex, and
   compression are permitted; OS dependencies stay explicit.
4. **Distribution.** Support matrix, lockfile, licenses, update and
   removal policy, offline behavior. Windows needs its own gate.
5. **Async.** Stackful tasks conflict with bare-metal targets and cheap C
   calls. Pillar 9's IO sentence is not locked until a prototype exists.

## Batteries inventory

Tiers per Pillar 9: `core`, `alloc`, `sys`, `packages`. What exists is in
[status.md](status.md).

- **core**: Numbers, `bool`, `char`, `Option`, `Result`, comparison, ranges,
  arrays, slices, traits, iteration.
- **alloc**: `str`, Unicode, `List`, `Map`, `Set`, builders, arenas,
  `Shared`, `Weak`, formatting.
- **sys: fs, io**: Handles, streaming, directories, metadata, paths, atomic
  replacement.
- **sys: process**: Arguments, environment, cwd, pipes, exit status,
  deadlines, signals.
- **sys: net**: Addressing, DNS, TCP, UDP, partial reads and writes,
  timeouts, cancellation.
- **sys: time, random**: Monotonic and wall clocks, durations, timers,
  secure and test randomness.
- **sys: thread, sync**: Scoped threads, joins, atomics, mutexes, channels,
  shareability.
- **json**: Parse, encode, typed conversion, streaming, locations, limits.
- **cli**: Flags, positionals, help, environment integration, exit
  conventions.
- **log**: Structured fields, levels, sinks, filtering, sensitive fields.
- **regex**: Compile, match, search, replace, bounded behavior, Unicode
  contract.
- **compress**: Streaming compression and decompression, format selection,
  limits.
- **crypto**: Random bytes, hashes, MACs, keys, AEADs, curves, signatures.
- **tls**: Trust roots, host verification, handshakes, client and server
  config.
- **http**: Client and server, streaming bodies, redirects, deadlines, TLS.
- **sql, sqlite**: Parameters, rows, transactions, rollback, schema changes.
- **websocket**: Upgrade, framing, ping and close, cancellation, message
  limits.

For each row: API, error, effect, and ownership contracts per
[api-contract.md](api-contract.md), implementation, examples, conformance
cases, target results, and a named owner.

## Acceptance map for the fifteen invariants

- **1. No authority upgrade.** Calls, methods, captures, FFI, tasks cannot
  gain undeclared authority. Milestones: M1 to M7.
- **2. Source canonical; `.mana/` disposable except ids.** Delete cache with
  open edits; source, overlays, and ids survive. Milestones: M10, M13.
- **3. Canonical formatting.** Idempotent, per declaration, save and edit
  round trips preserve meaning. Milestones: M9, M13.
- **4. Facts queryable and diffable.** Each fact kind has a revisioned
  query, provenance, and diff. Milestones: M1, M12.
- **5. Signatures independent of bodies.** Body edits preserve contracts;
  invalidation follows consulted facts. Milestones: M1, M10.
- **6. Storage and cost visible.** Allocations, materializations, copies,
  escapes appear in facts. Milestones: M2 to M6, M12.
- **7. Moves and explicit copies.** Move rejection cases plus the R5
  materialization exception. Milestones: M2, M6.
- **8. Deterministic destruction.** Exactly-once cleanup on every exit.
  Milestones: M2, M5 to M7.
- **9. Pure declared builds.** Controlled inputs give reproducible
  artifacts; no build scripts. Milestones: M9 to M11.
- **10. Semantic transactional edits.** One writer owner, scoped operations,
  stale-read and conflict receipts. Milestones: M12, M13.
- **11. Proven independence.** Dependent edits never pass as independent; no
  model in validation. Milestones: M13.
- **12. Safe task boundaries.** Non-shareable values and escaping loans
  rejected; joins clean up. Milestones: M4, M7.
- **13. Official common paths.** Installed packages build the corpus without
  package hunting. Milestones: M6 to M9.
- **14. Fast feedback.** The corpus meets measured latency gates after
  native compilation. Milestones: M10 to M14.
- **15. Transaction, never a checkout.** No per-agent worktree or branch is
  needed for the corpus scenarios. Milestones: M13.

## Application and agent corpus

1. The compiler, formatter, and test runner build and exercise themselves.
2. A Unicode word-count CLI walks directories and aggregates in a map.
3. A process pipeline captures output, handles failure, and honors a deadline.
4. An HTTPS JSON client validates a certificate and handles malformed data.
5. A threaded HTTP and JSON service persists queries in SQLite and shuts down.
6. A file tool uses compression, regex, streams, and bounded buffers.
7. An editor preserves comments while an agent renames across modules.
8. Two agents edit separate functions in one file; a third changes a
   dependency; a fourth scaffolds with holes that two others fill.
9. Conflicting edits, stale buffers, forbidden effects, cache loss, and
   process crashes preserve work.

Agent success includes correct rejection and recovery, not only a
compiling patch.

## Performance protocol

Targets are in Pillar 5. Before speed claims, freeze hardware, targets,
corpus sizes, edit classes, optimization modes, and cold and warm
definitions. Report distributions including p95, memory, cache size,
invalidated declarations, and link time. Measure complete public commands.
Give "instant" a numeric threshold before claiming it.

## Later

Structured async inside the one IO surface, more database drivers and
targets, profiling, 128-bit integers, volatile access, SIMD, memory
mapping, bare-metal startup, desktop and game libraries, a Windows target
(Win64 as an x86-64 ABI variant, `sys` over `kernel32` and `ntdll` with no
CRT), a web playground, and a standard GUI library. The deferred-feature
list is in [pillars.md](pillars.md), section Not yet.
