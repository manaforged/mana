# Mana design pillars

What Mana is for, and the thesis every rule here serves, is
[vision.md](vision.md). This page holds the rules of the target design. It
does not claim that every pillar is implemented.

Implementation status is [status.md](status.md). The compiler's
representation is [compiler-model.md](compiler-model.md).

This page is the authority for language design. When a decision here
disagrees with older notes, this page wins. When code disagrees with this
page, the code is a bug or this page gets a recorded decision.

## Invariants

Everything below the line is negotiable. These are not.

1. Authority is READ, WRITE, or OWN. It never upgrades implicitly.
2. Source is canonical. `.mana/` is a cache. Open transactions live in
   an overlay outside `.mana/` as ordinary source. The entity id map is
   the one exception: it is state, not cache, and lives in `.mana/ids`.
3. One canonical formatter, per declaration. Save reformats. Formatted
   source is the only stored form. Owner: roadmap M9.
4. Every semantic fact the compiler knows is queryable and diffable.
5. A signature is derived from types, never from a body. A local fact
   about a declaration depends only on its body and the facts it
   consulted: named signatures, discharged obligations, enumerated
   variants. Index facts are derived from local facts by the workspace.
6. Storage is chosen by the compiler where semantics permit. Every
   allocation and copy is a recorded fact.
7. Assignment moves. Copying a non-trivial value is explicit.
8. Resources are destroyed deterministically. No finalizers.
9. Builds are pure functions of declared inputs.
10. Agents edit semantic entities. Edits are transactions. One
    workspace process per checkout owns the tree.
11. Independence is proven, never guessed. No model sits in the
    correctness path.
12. Detached work takes OWN of everything it retains. Only shareable
    values cross a task boundary.
13. Common software has an official path.
14. Feedback after an edit feels instant, measured only once the native
    backend exists.
15. An agent owns a transaction, never a checkout. No worktrees, branches,
    or clones per agent.

## Pillar 1: Authority

The programmer states what a function may do with a value (`user: User`
READ, `user: write User` WRITE, `user: own User` OWN). The compiler
decides how the value is stored and passed. READ observes. WRITE
observes and mutates. OWN observes, mutates, retains, transfers, and
destroys. OWN reduces to WRITE reduces to READ. Nothing goes the other
way.

Bindings own what they create. `var` on a binding means it may be
assigned and may grant WRITE. A `write` or `own` parameter is a `var`
binding. A read-only binding still owns its value and may grant OWN.

Authority is field sensitive. `READ user.name` and `WRITE user.active`
coexist. `READ user.profile.name` and `WRITE user.profile` conflict. Two
paths conflict when one is a prefix of the other. A view's extent is a
flow fact: it ends at its last use on every path, computed by liveness,
not by text order. Flow-based liveness is the first unit of M2; it must
land before the library corpus exists.

OWN is whole value at a call. A direct field may move out of a value the
scope owns; the value is then partially moved and cannot be used whole
again. Moving a field out of a READ or WRITE place, or out of a type with
its own `Drop`, is rejected; `copy` it or replace it.

### Call-site spelling

A call names every argument authority above READ on a named value:
`enqueue(own user)`, `rename(write user)`, `inspect(user)`. Each `own`
in source ends the life of a named binding at that call, so the rule
stays greppable. A temporary (a literal, a call result, a constructor,
`copy(...)`) can only move, so it passes bare: `queue.push(build_user())`.
Trivial arguments pass bare. A view passed to an OWN parameter passes
bare too: its binding stays alive, and the copy that materializes it is
a recorded allocation fact that `mana allocs` lists (Invariant 6).
Receivers stay bare for WRITE (`users.push(own user)`). One `own` before
`x.m()` moves the receiver when `m` takes `own self`, in any position:
`keep(own bag.take())`. Before a closure, `own` makes an `own fn`:
`thread.spawn(own fn() { ... })`. The compiler rejects an `own` that
moves no binding and shows the bare spelling. This is Swift's `&` model
with one more level; it is a readability decision, not an invariant.

### Interior mutability

`Atomic[T]`, `Mutex[T]`, `Channel[T]`, and handles change internal state
through READ. This is a library type built on `unsafe` with a contract:
every observable change is synchronized and a READ holder never sees a
torn state. `interior` is a per-type property in the authority fact of
every path of that type; the independence proof orders a READ on an
interior path as a write.

## Pillar 2: Values move, copies are explicit

`user = other` moves. Using `other` afterward is `use of moved value`.
Passing a value to an OWN parameter moves. Returning a local moves.

A trivial type copies silently: integers, floats, `bool`, `char`, views,
and structs made only of trivial fields. Every trivial type implements
`Copy` implicitly. Everything else copies only through `copy(value)`,
which requires a `Copy` impl; a resource handle has none. The copy is a
recorded allocation fact.

Mana does not alias by default. Two bindings never observe one value
unless the type says so: `Shared[T]` for reference counting, `Weak[T]`
for a non-owning handle. Both are library types.

A `List` assignment transfers the value without an O(n) copy.

A `var` binding of `str` is owned storage from the binding onward. A
literal bound there is materialized once, as a recorded allocation. This
is what makes `var out = ""; out.append(x);` legal.

Every type that owns a resource implements `Drop`. `defer` runs a block
at scope exit. On `return`, `?`, or `.Err` propagation, temporaries in
flight and locals are dropped in reverse order of creation; the drop set
at each divergence point is part of the checked IR.

## Pillar 3: Views are invisible inside, visible at boundaries

`str` is one type. Inside a function the compiler may represent a `str`
as static, owned, inline, or a view of another value. The programmer
does not write which. The same holds for a view of any value.

A view becomes visible in the type the moment it can outlive the
expression that made it: a function that returns a view writes
`-> ref T`; a struct field that holds a view writes `ref T`; a closure or
task that captures a view is rejected unless the capture ends before
the source changes.

A view stored into an owned slot, such as a `List[str]` element or an
owned field, is copied. The copy is a recorded allocation fact and
`@noalloc` rejects it. The obligation follows from types alone: a READ
`str` parameter is a view, normatively, so `alloc` never depends on a
storage choice.

Storing a view into a `ref` field of a value that outlives its source
is an error at the store, not at a later use.

### Regions come from types

`ref T` is a type constructor with a region operand. Regions are part of
the interned type for checking and facts and erased for codegen. A
`ref`-typed slot, including a generic argument such as `List[ref str]`,
is not owned storage. The region of a `ref` is never inferred from a
body: it comes from the signature by elision or by name, never from an
OWN parameter or a local. `write ref T` is a view with WRITE authority;
it is how `List.at_mut` and `Map.at_mut` are written. A temporary of view
type carries the access path of its source. The rules and their corpus
are [regions.md](regions.md); the corpus is the acceptance gate for the
library method tables.

## Pillar 4: Abstraction

The standard library rests on this pillar. Nothing in it ships before
this pillar is implemented.

Traits declare behavior: `Reader`, `Writer`, `Iterator`, `Hash`, `Eq`,
`Ord`, `Display`. A type implements a trait in an `impl` block. There is
no inheritance.

Generics dispatch statically. Each instantiation is compiled once per
workspace and cached by content hash in the global store.

A trait object dispatches dynamically. It hides its callee, so it
declares its effect summary on the trait. An `impl` body whose effects
exceed the trait summary is rejected at the `impl`.

A closure is a struct with a capture list the compiler infers. Each
capture is READ, WRITE, or OWN by the same rules as a parameter. The
function type records the highest capture authority and an effect row:
`fn(T) -> U`, `write fn(T) -> U`, `own fn(T) -> U`. An `own fn` is
callable once. The row is inferred for a closure literal in the calling
body, which is local to that declaration.

Effect summaries are polymorphic over function-typed parameters. The
effects of `map(list, f)` are the effects of `map` plus the row of `f`.

An instantiation's facts depend on the transitive closure of its type
arguments' declarations. The cache key includes that closure. `@noalloc`
is part of a signature, is a requirement on callees, and is answered
per instantiation for generic code.

`shareable` is a property derived per type from its fields and declared
on `unsafe` library types. A type with a `ref` field is not shareable.
A value crosses a task boundary only if it is shareable.

Compiler host and order of work: [compiler-model.md](compiler-model.md).

## Pillar 5: Every fact is local to a declaration

The compiler tracks, per function:

```text
types
authority and access paths
effects: alloc, fs, network, process, blocking, clock, random, unsafe
allocations, copies, and escapes
callees
tests that reach it
```

Local facts (types, authority, effects, allocations, direct static
callees) are computed from the declaration body and the facts it
consulted. A recursive cycle is one unit. Index facts (references,
callers, dynamic callees, tests that reach it) are reverse indexes the
workspace maintains from local facts, with a stated staleness and
over-approximation. A feature that breaks locality needs a boundary
annotation where it breaks it: an effect summary on a trait, a summary
on an `extern` line, a declared error set on every fallible function, a
`Never` return type on a function that does not return.

Targets, measured on the native backend with the protocol in
[roadmap.md](roadmap.md): diagnostics after a small edit under 100 ms, incremental build
under 500 ms, no-op build instant, transaction revalidation proportional
to the affected set.

## Pillar 6: Native, deterministic, and low when needed

Ahead-of-time to native machine code. No VM, no tracing GC, no runtime
install, no directory beside the executable. Deploy is copy and run.

Every resource is destroyed at a point the programmer can name.

The C ABI, `@repr`, sized integers, raw pointers, and `unsafe` are in
the first specification wave because the standard library wraps proven
TLS, SQLite, regex, and compression through them. Atomics, SIMD, inline
assembly, and bare-metal targets follow.

`Arena[T]`, `Shared[T]`, and `Weak[T]` are library types. A tracing
collector may exist later as an explicit memory domain, never default.

## Pillar 7: The compiler is the semantic authority for agents

Full text: [agents.md](agents.md). There is no agent syntax in programs.
Four language rules make the query, edit, and transaction surface sound
here and unsound elsewhere: no macros, plugins, build scripts, or
conditional compilation; no whole-function inference; declared error and
effect sets at every boundary; regions from types. From them: `mana context` returns exactly
the read set an edit needs; `mana diff` proves the interface
and replay of pure declarations gives behavior evidence without
agent-written tests; `todo` holes are tracked facts; every diagnostic
carries its fix as a semantic edit; renames leave an alias so stale
agents land; `example` declarations are the documentation and are run;
budgets such as `@noalloc` are signature facts.

## Pillar 8: Many agents, one tree, no worktrees

Full text: [agents.md](agents.md). An agent owns a transaction, never a
checkout. No per-agent worktrees, branches, or clones. One workspace
process per checkout owns writes, revisions, caches, and transaction
state; open edits are overlays Git never sees. A transaction is a base
revision, a read set (every fact consulted while checking), a write set
over declaration and uniqueness-key shards, semantic operations, and a
goal sentence.
Commit is a proof of independence; the workspace rebases signature-only
losers itself. Agents never run Git; a Git commit publishes a batch of
revisions. Scopes are leases with a visible queue. `mana swarm` shows
every open transaction, hole, blocked test, and conflict. One build graph
and one test selection serve the whole swarm.

## Pillar 9: Batteries included

Common problems have an official solution: installed, documented, and
compatibility tested.

Tiers: `core` (no OS, stable), `alloc`, and `sys`, versioned with the
compiler; `packages` as one distribution, each with its own version and
a removal policy. The inventory is on the roadmap.

There is one IO surface. `fs.read` has one signature. Inside a task
scope the runtime decides whether a call parks the task or blocks a
thread; outside one it blocks. There is no second module tree and no
colored functions. This is Go's model; the scheduler is a runtime
component, not an install. TLS, crypto, and compression follow Go:
one implementation in Mana on every target, proven against published
vectors and independent peers, with chain verification by the OS where
it offers a verifier.

## Pillar 10: Familiar by default

Mana is written mostly by agents that learned to program from Rust,
Python, TypeScript, Go, Swift, and Kotlin. Where those languages agree
on a form, Mana uses that form. A departure needs a written reason next
to it. The test is a cold read: an agent with no Mana training, given
[surface.md](surface.md) alone, writes a small program. Each guess the
consensus would have answered is a defect on that page; each guess
against the consensus is a departure to justify or remove.

Spelling departures on record, each with its reason:

- `own` and `write` at the call site: readability, the next line's
  authority is visible without a query.
- `;` after fields and variants, `[T]` for type arguments, `@derive`,
  leading-dot variants, `write` as a parameter keyword: grammar
  simplicity; each was read correctly in cold reads.
- `! E` in a signature as sugar for `Result[T, E]`: Zig precedent;
  cold reads used it correctly.

Semantic choices with no consensus to depart from, each worked through
on the surface page: move by default with explicit `copy`, enum error
sets, deterministic destruction, inference limited to signatures.

Consensus forms adopted: `let` as the binding introducer, `if` and
`match` as expressions, method
syntax, list literals, `f"..."` interpolation, `for` over `Iterator`,
inferred type arguments, compound assignment, closures with a bare
expression body, field defaults, 2-tuples, explicit `return` from a
function, no implicit widening.

## Surface syntax

Call-site shape, method syntax, inference, literals, indexing, loops, and
library names are locked in [surface.md](surface.md). That page is the
authority for how everyday code is spelled; this section keeps the grammar
invariants.

Locked at the invariant level; every spelling is on the surface page.
Braces, mandatory semicolons, no significant whitespace, explicit
`return` from a function, `if` and `match` as expressions. Keywords:
`fn`, `struct`, `enum`, `trait`, `impl`, `let`, `var`, `write`, `own`, `ref`,
`pub`, `unsafe`, `defer`. No wildcard imports. Each file is a module.
Imports do not share one namespace. Method form is canonical in stored
source.

Errors are values with declared sets on every fallible function, public
or private; `?` propagates; `panic` is for broken invariants only. No
exceptions, no `throw`, no `catch`.

Async is structured. A task belongs to a scope. Detached work, when it
is introduced, is explicit and takes OWN of what it keeps.

## Not yet

Earned with evidence, not scheduled: unrestricted macros, compiler
plugins, build scripts, tracing GC, detached futures,
statement-level merge, a distributed swarm server, effect syntax in
ordinary source, type-level programming, ABI stability.

## The test of a design question

1. Can the compiler prove it? Automate it.
2. Does automation change observable cost or semantics? Record the
   fact and, if large, make it explicit.
3. Does it add a foundational concept? Express it with the existing
   invariants first.
4. Does it make common code simpler and advanced code impossible? Add
   an escape hatch. Do not change the common syntax.
5. Does it break locality of facts or derive a signature from a body?
   That is a real cost. Pay it only with a boundary annotation.
6. Does it depart from what Rust, Python, TypeScript, Go, Swift, and
   Kotlin agree on? Name the invariant that requires it, or take the
   consensus form.

## Vocabulary

One word per concept across every page. **view**: a value of a type that
contains `ref`; never "borrow". **loan**: the authority a live view holds
on its source. **authority**: READ, WRITE, or OWN; never "mode" or
"grant". **declaration**: the source unit; **entity** only when a field,
variant, or method is included; **entity id** for the persisted identity.
**read set**: every fact consulted while checking. **trivial**: copies
implicitly; **`Copy`**: the trait `copy(value)` requires. **milestone**
for M0 to M14 on the roadmap. **conformance cases** live in `tests/`;
the **region corpus** is on the regions page. **roadmap** is
`roadmap.md`.
