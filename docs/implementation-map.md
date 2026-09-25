# Mana roadmap

2026-09-23: the typed backend (`compiler/tgen*.mana`, `std/rt/tgen_rt.c`) replaced
the boxed `Val` backend (`compiler/aot*.mana`, `std/runtime.c`). Mentions of the
boxed backend on this page are history. `docs/status.md` and
`docs/repo-map.md` describe the current tree.

Milestones M1 to M14, their gates, the batteries inventory, the acceptance
map for the invariants, the application corpus, and the performance
protocol. Design authority is [pillars.md](pillars.md), spelling is
[surface.md](surface.md), views are [regions.md](regions.md), agent work is
[agents.md](agents.md). M1 to M4 are delivered by the units in
[implementation-plan.md](implementation-plan.md). Current state is
[status.md](status.md). The campaign order that attacks this map is
[roadmap.md](roadmap.md).

## Deliverables

Three deliverables have separate gates. None is a claim of completion today.

- **Usable language with batteries:** M1 to M9, plus the release checks in
  M14. The C++ backend may still produce these executables.
- **Independent native toolchain:** M10 to M11 and the native release checks
  in M14. Normal builds and compiler rebuilds no longer invoke a C++ compiler.
- **Agent programming platform:** M12 to M14: persistent queries, semantic
  edits, concurrent transactions, human saves, enforceable workspace policy.

The first application targets are command-line tools, automation, and
backend services. Desktop, databases, games, embedded, and OS work remain
in the ambition and need later platform work.

## Sequence

```mermaid
flowchart TD
    A["M0: Compiler foundation, complete"] --> B["M1: Contracts and facts"]
    B --> C["M2-M6: Language, memory, collections"]
    C --> D["M7-M9: System library, packages, tools"]
    D --> E["M10: Incremental queries and builds"]
    E --> F["M11: Native compiler"]
    E --> G["M12: Semantic queries and diffs"]
    G --> H["M13: Workspace transactions"]
    F --> I["M14: Full release qualification"]
    H --> I
```

Each milestone is many commits; do not leave a phase unreviewed. Decisions
are recorded on the design pages by a separate documentation unit, never
inside an implementation unit.

### M1. Contracts and declaration facts

Delivered by plan U1 to U4. Grammar for the whole surface; call-site
authority; `Result`, `Never`, derived `Display`; literals and expression
forms. Declaration-owned facts for direct calls, effects, copies, and
allocations with provenance and explicit unknown states; `@noalloc` defined
against them. Diagnostic schema an editor can consume.

**Gate:** a body edit leaves its declared signature unchanged; an effect
beyond its bound is rejected; unknown external effects cannot pass a
restrictive policy; unrelated invalid functions produce separate
diagnostics.

### M2. Control-flow ownership, views, and destruction

Delivered by plan U5 to U7. Methods and the `List`/`str` rewrite, library
modules, then `regions.md` in full: regions on interned types, elision,
`write ref`, loans held by temporaries, the store rule, liveness, `for`
with fresh bindings, `Drop`, `defer`, the drop set at every exit.
Flow-based view liveness is the first unit of M2, before the library
corpus exists; lexical extent must not reach it.

**Gate:** every program in `regions.md` passes as a case; views remain
usable while their sources live; escaped views, mutation under a live
incompatible view, and use after move are rejected; cleanup occurs exactly
once on every exit; a callee body edit never changes a returned region.
Then `library-draft.md` signatures for `List` and `str` lock.

### M3. Traits, methods, and inference

Delivered by plan U8. `trait` and `impl` identities, bounds, unique impl
selection, coherence, derives, inference from signatures, `Iterator` with
lazy adaptors, `Map` and `Set`, `Copy`. Depends on M2 for `Iterator[ref T]`.

**Gate:** user types satisfy bounds; missing or overlapping impls fail with
locations; inferred and explicit calls resolve to one instance; one compiler
operation is refactored to a trait and the fixpoint holds.

### M4. Function values, closures, and effects

Delivered by plan U9 and U10. Closures as capture structs; function types
with capture authority and effect rows; `own fn` callable once; trait
objects with declared effect summaries; effect polymorphism through
function-typed parameters; `shareable` derived for ordinary types.

**Gate:** a callback's effect reaches its caller's facts; an escaping view
capture fails; owned captures drop once; dynamic dispatch cannot erase an
`unsafe` or `blocking` effect.

### M5. C ABI, unsafe, layout, and resource primitives

Raw pointers, pointer-sized integers, fixed layouts, `@repr`, foreign calls,
explicit unsafe operations, provenance, foreign ownership transfer. Extern
declarations carry effect and ownership contracts. Replaces the sysroot-only
extern escape hatch.

**Gate:** a C interoperability fixture verifies layouts and conventions on
both targets; safe source cannot forge a pointer or bypass authority; native
calls retain unsafe and effect provenance.

### M6. `core`, `alloc`, and iteration

Arrays and slices, ranges, iteration authority, `Buffer[T]`, arenas, text
builders, Unicode operations, formatting. Indexing, invalidation, equality,
hashing, order, capacity, and allocation policy specified.

**Gate:** a Unicode word-count program uses iteration and a map without
manual type arguments; WRITE iteration forbids structural mutation that
invalidates its element view; compiler code replaces representative loops.

### M7. `sys` and safe threads

Handles, readers and writers, buffered streams, directories, sockets, DNS,
environment, clocks, deadlines, randomness, signals, pipes. `Shared`,
`Weak`, atomics, mutexes, channels, scoped threads. `interior` and
`shareable` applied. One IO surface per Pillar 9: inside a task scope the
runtime decides parking or blocking.

**Gate:** a threaded file-processing tool cannot share an unsynchronized
mutable value, outlive a view capture, leak a failed handle, or hang past a
deadline; partial IO, EOF, broken pipes, cancellation, and shutdown have
tested results on both targets.

### M8. Official packages

In dependency order: json, cli, log; regex, compress, crypto adapters; tls,
http; sql, sqlite; websocket. Public API in Mana; native dependencies behind
the M5 boundary, pinned with licenses and owners.

**Gate:** the application corpus uses only official modules; JSON errors
carry locations; HTTP verifies TLS by default; SQLite transactions roll
back on failure; packages compose under one ownership and effect contract.

### M9. One toolchain

Canonical formatter (comments, attributes, and order preserved; per
declaration, never rewrapping across a boundary), project init, manifest and
lockfile, offline install, test discovery, documentation from `example`
declarations, lint, debug symbols. `mana add` shows dependency and effect
changes and enforces policy. `mana context` and `mana diff` land here too:
they need only facts the checker already has, not the M12 workspace
machinery.

**Gate:** a fresh install creates, formats, checks, tests, builds, and runs
a multi-module project; formatting is idempotent; dependencies cannot run
install scripts; every public library entry point has an `example`.

### M10. Incremental queries and reproducible builds

Revision-aware queries at parse, resolve, check, facts, IR, and codegen
boundaries; dependencies by declaration and consulted facts; explicit
recursive groups; canonical serialized types and IR; a global
content-addressed store keyed by semantic inputs, compiler version, target,
and declared environment. `.mana/` is disposable except `.mana/ids`.

**Gate:** cold and warm builds agree; deleting caches loses no work and no
ids; a body-only edit invalidates only its dependents; corrupt artifacts
cannot count as a build.

### M11. Native backend and compiler independence

Two gates, decided 2026-09-20 (concern C1).

**M11a, boxed backend.** Lower checked IR to text assembly for macOS ARM64
and Linux x86-64 on the boxed `Val*` ABI, assemble with `as`, link with
`ld` against `std/runtime.c`. Normal builds invoke no C++ compiler. The
bootstrap is a checked-in assembly snapshot per target; the `--cxx` path
and the C++ snapshot are retired.

**Gate:** the native compiler rebuilds itself through successive stages
with matching artifacts; a machine without a C++ toolchain builds and runs
Mana; the reproducible bootstrap chain is preserved before retiring the
snapshot.

**M11b, typed lowering.** Scalars in registers, structs laid out by
`layouts.mana`, `List[T]` elements stored at `T` size, the overflow check
as a flag branch, runtime helpers only for allocation, IO, and failure.
Direct Mach-O/ELF object emission replaces `as`; a linker of our own only
if link time exceeds the budget. Budgets beyond `@noalloc` land here.
Cross-compilation (`mana build --target`) is a gate item. The call
convention and stack policy are parameters of the x64 backend so the
Windows ABI (Win64 args, shadow space, callee-saved set) is a variant of
that backend, not a third one.

**Gate:** `std/runtime.c` shrinks with every unit after M11b starts; if it
grows, stop. Speed targets are measured only after this gate, against the
baseline in `docs/reviews/2026-09-20-compile-baseline.md`.

### M12. Persistent semantic queries and diffs

Implements `agents.md` sections Queries and edits, Identity, `mana context`,
replay, Fixes, Renames, and Examples: a versioned query protocol, persisted
entity ids, `context` over the read set with byte and declaration budgets,
replay recording for pure declarations and `mana diff --replay`, `@renamed`
aliases and `W_RENAMED`, `mana holes`. Index facts carry staleness.

**Gate:** results agree with compilation and go stale when dependencies
change; reordering declarations does not rename entities; diffs report API,
effect, and authority changes separately; an unchanged-fact report states
its observation limits and never claims behavioral equivalence.

### M13. Workspace process and transactions

Implements `agents.md` Pillar 8: one workspace process per checkout,
overlays outside `.mana/`, transactions with goal sentence and consulted
read sets, declaration and uniqueness-key shards, `WRITE_CONFLICT` and
`STALE_READ`, workspace rebase of signature-only losers, scope leases with a
visible queue, `mana swarm`, handoff, Git publication of revision batches,
the `preserving` mark. Local transport first; remote access needs its own
authentication and sandbox.

**Gate:** two clients edit independent declarations in one file without
lost work; dependent edits revalidate; conflicting bodies return a
deterministic conflict; a stale human save cannot clobber a committed
transaction; crash and cache deletion preserve pending work and ids; policy
violations fail before publication; no model decides a merge.

### M14. Release qualification

Versioned language, library, and protocol contracts; migration rules;
verifiable artifacts and license inventories; fuzzing; instrumentation;
randomized incremental-edit checks; transaction failure injection;
independent review of ownership, unsafe boundaries, and transactions.

**Gate:** every acceptance row has a repeatable receipt tied to a commit,
target, command, and artifact; clean-machine install and offline rebuild
work as documented; humans and agents complete the corpus with public tools.

## Open decisions

1. **Effect bounds on callable types, M1.** Conservative bounds on
   declarations and function types; body facts kept separate; undeclared
   means unknown, never pure; recursive groups pinned.
2. **Resources, M2 and M5.** Moved-from states, partial initialization
   cleanup, panic and abort behavior, failure during cleanup, address-stable
   values. Partial OWN stays rejected.
3. **Dependency independence, before M5, M8, M11.** Proven TLS, crypto,
   SQLite, regex, and compression are permitted; C++ leaves normal builds;
   OS dependencies stay explicit. Zero third-party code is a different
   decision.
4. **Distribution, M8 and M9.** Support matrix, manifest, lockfile,
   licenses, update and removal policy, offline behavior. Windows needs its
   own gate.
5. **`Shared[T]` atomicity, M7.** One type with an atomic count, or two.
6. **Async, before M7.** Stackful tasks conflict with bare-metal targets
   and cheap C calls. Prototype before M7; Pillar 9's IO sentence is not
   locked until then.

## Batteries inventory

Tiers per Pillar 9: `core`, `alloc`, `sys`, `packages`. Rows below are
scopes within a tier. Only the baseline library in `status.md` exists.

| Scope | Required first useful scope |
| --- | --- |
| core | Numbers, `bool`, `char`, `Option`, `Result`, comparison, ranges, arrays, slices, traits, iteration |
| alloc | `str`, Unicode, `List`, `Map`, `Set`, `Buffer`, builders, arenas, `Shared`, `Weak`, formatting |
| sys: fs, io | Handles, streaming, directories, metadata, paths, atomic replacement |
| sys: process | Arguments, environment, cwd, pipes, exit status, deadlines, signals |
| sys: net | Addressing, DNS, TCP, UDP, partial reads and writes, timeouts, cancellation |
| sys: time, random | Monotonic and wall clocks, durations, timers, secure and test randomness |
| sys: thread, sync | Scoped threads, joins, atomics, mutexes, channels, shareability |
| json | Parse, encode, typed conversion, streaming, locations, limits |
| cli | Flags, positionals, help, environment integration, exit conventions |
| log | Structured fields, levels, sinks, filtering, sensitive fields |
| regex | Compile, match, search, replace, bounded behavior, Unicode contract |
| compress | Streaming compression and decompression, format selection, limits |
| crypto | Random bytes, hashes, MACs, keys, wrappers over proven primitives |
| tls | Trust roots, host verification, handshakes, client and server config |
| http | Client and server, streaming bodies, redirects, deadlines, TLS |
| sql, sqlite | Parameters, rows, transactions, rollback, schema changes |
| websocket | Upgrade, framing, ping and close, cancellation, message limits |

Test discovery, assertions, and documentation generation are toolchain
work in M9, not a package. For each row: API, error, effect, and ownership
contracts, implementation, examples, conformance cases, target results, and
a named owner. Pin native dependencies. Test package combinations.

## Acceptance map for the fifteen invariants

| Invariant | Completion evidence | Milestones |
| --- | --- | --- |
| 1. No authority upgrade | Calls, methods, captures, FFI, tasks cannot gain undeclared authority | M1 to M7 |
| 2. Source canonical; `.mana/` disposable except ids | Delete cache with open edits; source, overlays, and ids survive | M10, M13 |
| 3. Canonical formatting | Idempotent, per declaration, save and edit round trips preserve meaning | M9, M13 |
| 4. Facts queryable and diffable | Each fact kind has a revisioned query, provenance, and diff | M1, M12 |
| 5. Signatures independent of bodies | Body edits preserve contracts; invalidation follows consulted facts | M1, M10 |
| 6. Storage and cost visible | Allocations, materializations, copies, escapes appear in facts | M2 to M6, M12 |
| 7. Moves and explicit copies | Move rejection cases plus the R5 materialization exception | M2, M6 |
| 8. Deterministic destruction | Exactly-once cleanup on every exit | M2, M5 to M7 |
| 9. Pure declared builds | Controlled inputs give reproducible artifacts; no build scripts | M9 to M11 |
| 10. Semantic transactional edits | One writer owner, scoped operations, stale-read and conflict receipts | M12, M13 |
| 11. Proven independence | Dependent edits never pass as independent; no model in validation | M13 |
| 12. Safe task boundaries | Non-shareable values and escaping loans rejected; joins clean up | M4, M7 |
| 13. Official common paths | Installed packages build the corpus without package hunting | M6 to M9 |
| 14. Fast feedback | The corpus meets measured latency gates after native compilation | M10 to M14 |
| 15. Transaction, never a checkout | No per-agent worktree or branch is needed for the corpus scenarios | M13 |

Task evidence covers threads in v1. Detached tasks, when introduced, must
pass the same rows.

### Application and agent corpus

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

Include failure paths, public API changes, generic errors, recursion,
imports, and ownership failures. Agent success includes correct rejection
and recovery, not only a compiling patch.

### Performance protocol

Targets are in Pillar 5. Before M11 measurements, freeze hardware, targets,
corpus sizes, edit classes, optimization modes, and cold and warm
definitions. Report distributions including p95, memory, cache size,
invalidated declarations, and link time. Measure complete public commands.
Separate startup from resident queries. Give "instant" a numeric threshold
before claiming it. Use unrelated-file growth to check revalidation
locality. Record any whole-program inlining that expands dependencies.

## Later

After the blocking platform and agent workflow are proven: structured async
inside the one IO surface, more database drivers and targets, profiling,
128-bit integers, volatile access, SIMD, memory mapping, inline assembly,
packed layouts, bare-metal startup, desktop and game libraries. A Windows
target (hosts exist; Win64 is an x64 ABI variant after M11b, the `sys`
layer externs to `kernel32`/`ntdll` with no CRT, and the toolchain is
`llvm-mc` plus `lld-link` or direct COFF emission; the Windows test host is
the test host), a web
playground, and a standard GUI library drawing on the design system work
are also here. The
deferred-feature list is Pillars, section Not yet; nothing there is a
prerequisite for M1 to M14.
