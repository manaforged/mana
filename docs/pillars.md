# Mana design pillars

This page holds the rules of Mana's target design, and it's the
authority for language design. Not every pillar is implemented yet.
Section 9 of [whitepaper.md](whitepaper.md) lists what version 0.1.0
implements.

The table below shows the design on this page that version 0.1.0 does
not implement, and what 0.1.0 does instead.

| Design | In 0.1.0 |
| --- | --- |
| Effect sets and effect rows on every boundary | Error sets and `@noalloc` only |
| View extent from liveness | Lexical extent |
| `shareable` | The `Send` trait |
| Generic instances cached by content hash | Full rebuild |
| Entity ids, `mana context`, `mana diff`, transactions | Not started |

- The goals and the design rule are in [vision.md](vision.md).
- The compiler's representation is in
  [compiler-model.md](compiler-model.md).
- When a decision here disagrees with older notes, this page wins.
- When code disagrees with this page, either the code is a bug or this
  page gets a recorded decision.

## Invariants

Everything after this section can change. These fifteen rules can't.

1. Authority is READ, WRITE, or OWN. It never upgrades implicitly.
2. Source is canonical. `.mana/` is a cache. Open transactions live in
   an overlay outside `.mana/` as ordinary source. The entity id map is
   the one exception: it is state, not cache, and lives in `.mana/ids`.
3. One canonical formatter, per declaration. Save reformats. Formatted
   source is the only stored form.
4. Every semantic fact the compiler knows is queryable and diffable.
5. A signature is derived from types, never from a body. A
   per-function fact depends only on that function's body and what it
   consulted: named signatures, discharged obligations, enumerated
   variants. The workspace derives index facts from per-function facts.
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
15. An agent owns a transaction, never a checkout. No worktrees,
    branches, or clones per agent.

## Pillar 1: Authority

You state what a function may do with a value, and the compiler decides
how that value is stored and passed.

| Spelling | Authority | Allows |
| --- | --- | --- |
| `user: User` | READ | observe |
| `user: mut User` | WRITE | observe, mutate |
| `user: own User` | OWN | observe, mutate, retain, transfer, destroy |

OWN reduces to WRITE, and WRITE reduces to READ. Authority never goes
the other way.

### Bindings

- Bindings own what they create.
- `var` on a binding means it may be assigned and may grant WRITE.
- A `mut` or `own` parameter is a `var` binding.
- A read-only binding still owns its value and may grant OWN.

### Paths

- Authority is field sensitive. `READ user.name` and `WRITE user.active`
  coexist.
- Two paths conflict when one is a prefix of the other:
  `READ user.profile.name` and `WRITE user.profile` conflict.
- A view's extent ends at its last use on every path, computed by
  liveness, not by text order. In 0.1.0 the extent is lexical.

### Partial moves

- OWN is whole value at a call.
- A direct field may move out of a value the scope owns. The value is
  then partially moved and cannot be used whole again.
- Moving a field out of a READ or WRITE place, or out of a type with its
  own `Drop`, is rejected. `copy` it or replace it.

### Call-site spelling

A call names WRITE when it lends a value it owns to a WRITE parameter,
as in `rename(mut user)`. Passing on a value the function already holds
as WRITE needs no mark: its own signature says the value can change. A
move needs no mark either: the signature says the parameter is OWN, and
`E_MOVE` names the call if the value is used again. This is a
readability decision, not an invariant, and it lets you see which of
your values a call changes without opening the function.

- Passing a named binding to an OWN parameter ends its life at that
  call.
- A temporary (a literal, a call result, a constructor, `copy(...)`) can
  only move, so it passes bare: `queue.push(build_user())`.
- Trivial arguments pass bare.
- A view passed to an OWN parameter passes bare. Its binding stays
  alive. The copy that materializes it is a recorded allocation fact
  that `mana allocs` lists (Invariant 6).
- Receivers stay bare: `users.push(user)` changes `users` and moves
  `user`.
- A method that takes `own self` moves its receiver with no mark:
  `keep(bag.take())`.
- Before a closure, `once` makes a `once fn`:
  `thread.spawn(once fn() { ... })`.
- The compiler rejects `own` before an argument or a receiver, and
  `mut` before an argument that already holds WRITE. Each fix removes
  the word.

### Interior mutability

`Atomic[T]`, `Mutex[T]`, `Channel[T]`, and handles can change their
internal state through READ.

- They are library types built on `unsafe` with a contract: every
  observable change is synchronized, and a READ holder never sees a torn
  state.
- `interior` is a per-type property in the authority fact of every path
  of that type.
- The independence proof orders a READ on an interior path as a write.

## Pillar 2: Values move, copies are explicit

### Moves

- `user = other` moves. Using `other` afterward is
  `use of moved value`.
- Passing a value to an OWN parameter moves.
- Returning a local moves.
- A `List` assignment transfers the value without an O(n) copy.

### Copies

- A trivial type copies silently: integers, floats, `bool`, `char`,
  views, and structs made only of trivial fields.
- Every trivial type implements `Copy` implicitly.
- Everything else copies only through `copy(value)`, which requires a
  `Copy` impl. A resource handle has none.
- The copy is a recorded allocation fact.

### No aliasing by default

Two bindings never observe one value unless the type says so.
`Shared[T]` provides counted sharing of a deeply immutable payload.
The compiler derives `Frozen` from its stored values. Mutable data
belongs directly in a synchronization type such as `Mutex[T]`.

### Owned strings

A `var` binding of `str` is owned storage from the binding onward. A
literal bound there is materialized once, and that counts as a recorded
allocation. That's what makes `var out = ""; out.append(x);` legal.

### Destruction

- Every type that owns a resource implements `Drop`.
- `defer` runs a block at scope exit.
- On `return`, `?`, or `.Err` propagation, temporaries in flight and
  locals are dropped in reverse order of creation.
- The drop set at each divergence point is part of the checked IR.

## Pillar 3: Views are invisible inside, visible at boundaries

`str` is one type. Inside a function, the compiler may represent a
`str`, or a view of any value, as static, owned, inline, or a view of
another value. You don't write which one.

### When a view shows in the type

A view shows up in the type once it can outlive the expression that
made it.

| Case | Rule |
| --- | --- |
| A function returns a view | Writes `-> ref T`. |
| A struct field holds a view | Writes `ref T`. |
| A closure or task captures a view | Rejected unless the capture ends before the source changes. |

### Storing views

- A view stored into an owned slot, such as a `List[str]` element or an
  owned field, is copied.
- The copy is a recorded allocation fact, and `@noalloc` rejects it.
- The obligation follows from types alone. A READ `str` parameter is a
  view, normatively, so `alloc` never depends on a storage choice.
- Storing a view into a `ref` field of a value that outlives its source
  is an error at the store, not at a later use.

### Regions come from types

`ref T` is a type constructor with a region operand. The rules and their
corpus are in [regions.md](regions.md), and that corpus is the
acceptance gate for the library method tables.

- Regions are part of the interned type for checking and facts, and
  erased for codegen.
- A view lives only in parameters, results, and locals. Heap storage
  (`List`, `Map`, `Set`, `Ptr`) never holds one.
- The region of a `ref` comes from the signature by elision or by name.
  It never comes from a body, an OWN parameter, or a local.
- `mut ref T` is a view with WRITE authority. `List.at_mut` and
  `Map.at_mut` use it.
- A temporary of view type carries the access path of its source.

## Pillar 4: Abstraction

The standard library rests on this pillar, so nothing in the library
ships before this pillar is implemented. The compiler host and the order
of work are in [compiler-model.md](compiler-model.md).

### Traits and generics

- Traits declare behavior: `Reader`, `Writer`, `Iterator`, `Hash`, `Eq`,
  `Ord`, `Display`.
- A type implements a trait in an `impl` block. There is no inheritance.
- Generics dispatch statically. Each instantiation compiles once per
  workspace and is cached by content hash in the global store.
- An instantiation's facts depend on the transitive closure of its type
  arguments' declarations. The cache key includes that closure.
- `@noalloc` is part of a signature and a requirement on callees. It is
  answered per instantiation for generic code.

### Trait objects

A trait object dispatches dynamically and hides its callee, so the
trait declares its effect summary. If an `impl` body's effects exceed
that summary, the compiler rejects it at the `impl`.

### Closures

A closure is a struct with a capture list that the compiler infers.
Each capture is READ, WRITE, or OWN, by the same rules as a parameter.

| Function type | Highest capture |
| --- | --- |
| `fn(T) -> U` | READ |
| `mut fn(T) -> U` | WRITE |
| `once fn(T) -> U` | OWN, callable once |

- The function type also records an effect row.
- The row is inferred for a closure literal in the calling body, so it
  never leaves that body.
- Effect summaries are polymorphic over function-typed parameters. The
  effects of `map(list, f)` are the effects of `map` plus the row of
  `f`.

### Shareable

- `shareable` is derived per type from its fields, and declared on
  `unsafe` library types.
- A type with a `ref` field is not shareable.
- A value crosses a task boundary only if it is shareable.

## Pillar 5: A function depends on its body and the signatures it calls

For each function, the compiler tracks these facts:

```text
types
authority and access paths
effects: alloc, fs, network, process, blocking, clock, random, unsafe
allocations, copies, and escapes
callees
tests that reach it
```

### Per-function and index facts

- Per-function facts (types, authority, effects, allocations, direct static
  callees) are computed from the declaration body and the facts it
  consulted.
- A recursive cycle is one unit.
- Index facts (references, callers, dynamic callees, tests that reach
  it) are reverse indexes the workspace maintains from per-function facts, with
  a stated staleness and over-approximation.

### Boundary annotations

A feature that makes a function depend on code outside its signature
needs a boundary annotation at that place. These are the annotations Mana has:

- an effect summary on a trait
- a summary on an `extern` line
- a declared error set on every fallible function
- a `Never` return type on a function that does not return

### Targets

These targets are measured on the native backend.

| Operation | Target |
| --- | --- |
| Diagnostics after a small edit | under 100 ms |
| Incremental build | under 500 ms |
| No-op build | instant |
| Transaction revalidation | proportional to the affected set |

## Pillar 6: Native, deterministic, and low when needed

- Mana compiles ahead of time to native machine code.
- There's no VM, no tracing GC, no runtime install, and no directory
  beside the executable. To deploy, you copy the file and run it.
- Every resource is destroyed at a point you can name in the source.
- The C ABI, `@repr`, sized integers, raw pointers, and `unsafe` are in
  the first specification pass. The standard library wraps SQLite and
  the OS through them.
- Atomics, SIMD, inline assembly, and bare-metal targets come after.
- Shared values and arena storage belong in the library.
- A tracing collector may exist later as an explicit memory domain,
  never the default.

## Pillar 7: The compiler is the semantic authority for agents

The full text is in [agents.md](agents.md). Programs contain no agent
syntax.

Four language rules make the query, edit, and transaction surface
sound:

- no macros, plugins, build scripts, or conditional compilation
- no whole-function inference
- declared error and effect sets at every boundary
- regions from types

Because of those rules, agents get the following:

- `mana context` returns exactly the read set an edit needs.
- `mana diff` proves the interface. Replay of pure declarations gives
  behavior evidence without agent-written tests.
- `todo` holes are tracked facts.
- Every diagnostic carries its fix as a semantic edit.
- Renames leave an alias so stale agents land.
- `example` declarations are the documentation and are run.
- Budgets such as `@noalloc` are signature facts.

## Pillar 8: Many agents, one tree, no worktrees

The full text is in [agents.md](agents.md). An agent owns a
transaction, never a checkout, so there are no per-agent worktrees,
branches, or clones.

- One workspace process per checkout owns writes, revisions, caches, and
  transaction state.
- Open edits are overlays Git never sees.
- A transaction is a base revision, a read set (every fact consulted
  while checking), a write set over declaration and uniqueness-key
  shards, semantic operations, and a goal sentence.
- Commit is a proof of independence. The workspace rebases
  signature-only losers itself.
- Agents never run Git. A Git commit publishes a batch of revisions.
- Scopes are leases with a visible queue.
- `mana transactions` (planned) shows every open transaction, hole,
  blocked test, and conflict.
- One build graph and one test selection serve all agents.

## Pillar 9: A complete standard library

Common problems have an official solution, and it comes installed,
documented, and compatibility tested.

| Tier | Versioning |
| --- | --- |
| `core` | No OS, stable. Versioned with the compiler. |
| `alloc`, `sys` | Versioned with the compiler. |
| `packages` | One distribution. Each package has its own version and a removal policy. |

### One IO surface

- `fs.read` has one signature.
- Inside a task scope the runtime decides whether a call parks the task
  or blocks a thread. Outside one it blocks.
- There is no second module tree and no colored functions.
- The scheduler is a runtime component, not an install.

### TLS, crypto, and compression

There's one implementation, written in Mana, on every target. It's
proven against published vectors and independent peers. Where the OS
offers a certificate verifier, the OS verifies the chain.

## Pillar 10: Familiar by default

People and agents come to Mana already knowing the widely used
languages. Where those languages agree on a form, Mana uses that form,
and any departure needs a written reason next to it.

The test is a cold read. An agent with no Mana training gets
[surface.md](surface.md) alone and writes a small program.

- Each guess the consensus would have answered is a defect on that page.
- Each guess against the consensus is a departure to justify or remove.

### Spelling departures

| Departure | Reason |
| --- | --- |
| `mut` at the call site | Readability. The next line's changes to your own values are visible without a query. |
| `;` after fields and variants, `[T]` for type arguments, `@derive`, leading-dot variants, `mut` as a parameter keyword | Grammar simplicity. Each was read correctly in cold reads. |
| `! E` in a signature as sugar for `Result[T, E]` | Cold reads used it correctly. |

### Semantic choices

Some choices have no consensus to depart from. The surface page works
through each of them: move by default with explicit `copy`, enum error
sets, deterministic destruction, and inference limited to signatures.

### Consensus forms adopted

Mana adopts these consensus forms: `let` as the binding introducer, `if` and `match` as expressions, method
syntax, list literals, `f"..."` interpolation, `for` over `Iterator`,
inferred type arguments, compound assignment, closures with a bare
expression body, field defaults, 2-tuples, explicit `return` from a
function, no implicit widening.

## Surface syntax

[surface.md](surface.md) locks call-site shape, method syntax,
inference, literals, indexing, loops, and library names, and it's the
authority for how everyday code is spelled. This section keeps the
grammar invariants.

### Grammar

- Braces, mandatory semicolons, no significant whitespace.
- Explicit `return` from a function. `if` and `match` are expressions.
- Keywords: `fn`, `struct`, `enum`, `trait`, `impl`, `let`, `var`,
  `mut`, `own`, `once`, `ref`, `pub`, `unsafe`, `defer`.
- No wildcard imports. Each file is a module. Imports do not share one
  namespace.
- Method form is canonical in stored source.

### Errors

- Errors are values, with declared sets on every fallible function,
  public or private.
- `?` propagates.
- `panic` is for broken invariants only.
- No exceptions, no `throw`, no `catch`.

### Effects

An effect row is a set. Its members are `fs`, `network`, `process`,
`blocking`, `clock`, `random`, and `unsafe`. Allocation stays the
`@noalloc` budget: ordinary functions allocate, and `@noalloc` is the
boundary that forbids it.

- A function, method, or `extern` line writes the row as
  `@effects(fs, network)`.
- Omitting `@effects` declares the empty row. A function with no such
  effects writes nothing, the same way an infallible function omits
  `!`.
- The body may perform an effect only when the row contains it. A call
  contributes the callee's row.
- A closure's row is inferred from its body and does not leave that
  body.
- A trait method's row is the summary. An impl method's row must be a
  subset of that summary.
- `alloc` is not a member of this row. `@noalloc` forbids allocation.
- A name outside that list is an error.

### Async

Async is structured, and every task belongs to a scope. When detached
work is introduced, it will be explicit and take OWN of what it keeps.

## Not yet

These aren't scheduled. Each one has to be earned with evidence:
unrestricted macros, compiler plugins, build scripts, tracing GC, detached futures, statement-level
merge, a distributed workspace server, type-level programming, ABI stability.

## The test of a design question

1. Can the compiler prove it? Automate it.
2. Does automation change observable cost or semantics? Record the
   fact and, if large, make it explicit.
3. Does it add a foundational concept? Express it with the existing
   invariants first.
4. Does it make common code simpler and advanced code impossible? Add
   an escape hatch. Do not change the common syntax.
5. Does it make a function depend on code outside its signature, or
   derive a signature from a body?
   That is a real cost. Pay it only with a boundary annotation.
6. Does it depart from the consensus of Pillar 10? Name the invariant
   that requires it, or take the consensus form.

## Vocabulary

Every page uses one word per concept.

| Term | Meaning |
| --- | --- |
| view | A value of a type that contains `ref`. Never "borrow". |
| loan | The authority a live view holds on its source. |
| authority | READ, WRITE, or OWN. Never "mode" or "grant". |
| declaration | The source unit. |
| entity | A declaration, or a field, variant, or method within one. |
| entity id | The persisted identity. |
| read set | Every fact consulted while checking. |
| trivial | Copies implicitly. |
| `Copy` | The trait `copy(value)` requires. |
| conformance cases | Live in `tests/`. |
| region corpus | On the regions page. |
