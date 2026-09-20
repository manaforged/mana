# Mana design pillars

Mana is one language for people and AI agents. It reads like Python,
compiles like Go, and is as safe as Rust. The same source scales from a
script to a kernel and always becomes native machine code.

This page is the authority for language design. When a decision here
disagrees with older notes, this page wins. When code disagrees with this
page, the code is a bug or this page gets a recorded decision.

## Invariants

Everything below the line is negotiable. These are not.

1. Authority is READ, WRITE, or OWN. It never upgrades implicitly.
2. Source is canonical. `.mana/` is a cache. Open transactions live in
   an overlay outside `.mana/` as ordinary source.
3. One canonical formatter. Save reformats. Formatted source is the
   only stored form.
4. Every semantic fact the compiler knows is queryable and diffable.
5. A signature is derived from types, never from a body. A fact about a
   declaration depends only on its body and the signatures it names.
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

## Pillar 1: Authority

The programmer states what a function may do with a value. The compiler
decides how the value is stored and passed.

```mana
fn inspect(user: User) { ... }         READ
fn rename(user: write User) { ... }    WRITE
fn enqueue(user: own User) { ... }     OWN
```

READ observes. WRITE observes and mutates. OWN observes, mutates,
retains, transfers, and destroys. OWN reduces to WRITE reduces to READ.
Nothing goes the other way.

Bindings own what they create. `mut` on a binding means it may grant
WRITE. A read-only binding still owns its value and may grant OWN.

Authority is field sensitive. `READ user.name` and `WRITE user.active`
coexist. `READ user.profile.name` and `WRITE user.profile` conflict. Two
paths conflict when one is a prefix of the other. A view ends at its
last use, not at the closing brace.

OWN is whole value. `own user.name` is rejected.

### Call-site spelling

A call that transfers OWN names it. WRITE and READ calls stay bare.

```mana
enqueue(own user);
rename(user);
inspect(user);
```

OWN changes what the caller may do on the next line, so the reader must
see it without a query. WRITE does not. The `mut` on the binding already
says the value can change.

### Interior mutability

`Atomic[T]`, `Mutex[T]`, `Channel[T]`, and handles such as a socket or
a pool change internal state through READ. This is not a fourth
authority. It is a library type built on `unsafe` with a contract: every
observable change is synchronized, and a READ holder never sees a torn
state.

## Pillar 2: Values move, copies are explicit

`user = other` moves. Using `other` afterward is `use of moved value`.
Passing a value to an OWN parameter moves. Returning a local moves.

A trivial type copies silently: integers, floats, `bool`, and structs
made only of trivial fields. Everything else copies only through
`copy(value)`. The copy is a recorded allocation fact.

Mana does not alias by default. Two bindings never observe one value
unless the type says so: `Shared[T]` for reference counting, `Weak[T]`
for a non-owning handle. Both are library types.

A `List` assignment transfers the value without an O(n) copy.

## Pillar 3: Views are invisible inside, visible at boundaries

`str` is one type. Inside a function the compiler may represent a `str`
as static, owned, inline, or a view of another value. The programmer
does not write which. The same holds for a view of any value.

A view becomes visible in the type the moment it can outlive the
expression that made it:

- A function that returns a view writes `-> ref T`.
- A struct field that holds a view writes `ref T`.
- A closure or task that captures a view is rejected unless the capture
  ends before the source changes.

A view stored into an owned slot, such as a `List[str]` element or an
owned field, is copied. The copy is a recorded allocation fact and
`@noalloc` rejects it. This keeps strings Python-easy without hiding
the cost.

Storing a view into a `ref` field of a value that outlives its source
is an error at the store, not at a later use.

### Regions come from types

The region of a `ref` is never inferred from a body. Default rule: a
returned `ref` may derive from any READ or `ref` parameter. All `ref`
fields of one struct share one region. This is conservative and means a
body edit never changes a signature. The escape hatch narrows a region
explicitly and is not ordinary syntax. If the corpus in `examples/`
shows this rule rejects common programs, the fix is a redesign here.

## Pillar 4: Abstraction

The standard library rests on this pillar. Nothing in it ships before
this pillar is implemented.

Traits declare behavior: `Reader`, `Writer`, `Iterator`, `Hash`, `Eq`,
`Ord`, `Display`. A type implements a trait in an `impl` block. There is
no inheritance.

Generics dispatch statically. Each instantiation is compiled once per
workspace and cached by content hash in the global store. This is how
Mana keeps generics without Rust's rebuild cost.

A trait object dispatches dynamically. It hides its callee, so it
declares its effect summary on the trait.

A closure is a struct with a capture list the compiler infers. Each
capture is READ, WRITE, or OWN by the same rules as a parameter.

Effect summaries are polymorphic over function-typed parameters. The
effects of `map(list, f)` are the effects of `map` plus the effects of
`f`.

`shareable` is a property derived per type from its fields and declared
on `unsafe` library types. A value crosses a task boundary only if it is
shareable.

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

Each fact is computed from the declaration body and the signatures of
its direct callees. A recursive cycle is one unit. Nothing is a
whole-program pass. A feature that breaks this rule needs a boundary
annotation where it breaks it: an effect summary on a trait, a summary
on an `extern` line, a declared error set on a `pub` function.

Targets, measured only after the native backend replaces the C++
emitter:

```text
diagnostics after a small edit    under 100 ms
incremental build                 under 500 ms
no-op build                       instant
agent transaction revalidation    proportional to the affected set
```

## Pillar 6: Native, deterministic, and low when needed

Ahead-of-time to native machine code. No VM, no tracing GC, no runtime
install, no directory beside the executable. Deploy is copy and run.

Every resource is destroyed at a point the programmer can name.

The C ABI, `@repr`, sized integers, raw pointers, and `unsafe` are in
the first specification wave because the standard library wraps proven
TLS, SQLite, regex, and compression through them. Atomics, SIMD, inline
assembly, and bare-metal targets follow. Start high. Scale down when
needed. Nobody starts down.

`Arena[T]`, `Shared[T]`, and `Weak[T]` are library types. A tracing
collector may exist later as an explicit memory domain, never as the
default.

## Pillar 7: The compiler is the semantic authority for agents

There is no agent syntax in programs. The compiler answers queries and
applies edits.

```text
queries   symbol, references, callers, callees, effects, allocations,
          authority, affected_tests, public_api_diff, unsafe_regions
edits     rename, move, replace_body, add_field, remove_field,
          change_type, add_method, delete
```

Raw text edits remain available. A human saving a file is a raw text
edit. Save reformats. The workspace derives which entities changed and
revalidates open transactions against them.

A semantic entity is identified by kind, name, and enclosing scope.
Line numbers, formatting, and order are never identity. Only an
explicit `rename` or `move` carries identity across a change. A raw
text rename is a delete plus a create. Open readers get `STALE_READ`.

`mana diff` reports every tracked fact per entity. `--json` is the
agent form. A change that alters no tracked fact and no test result is
reported as such. That report is the agent's proof that an edit was
behavior preserving as far as the compiler can see.

The syntax tree preserves comments, attributes, and declaration order.
Nothing else, because the formatter is canonical.

## Pillar 8: Many agents, one source tree

One workspace process per checkout owns file writes and transaction
state. Local and remote agents talk to it. A separate clone is a
separate workspace, reconciled by Git, not by Mana.

Files are storage boundaries. The shard is the declaration. A
transaction is a base revision, a read set, a write set, and semantic
operations. No relevant intersection commits both. A changed read set
revalidates. Only proven independence merges.

Two transactions that write the same declaration always conflict. The
loser gets `WRITE_CONFLICT` with the base, the winner's, and its own
intended body, as source and as semantic diff, and resubmits on the new
base. Statement-level merge waits for a corpus of real conflicts.

A workspace grants each agent a write scope and forbids classes of
change, enforced at commit:

```text
Agent A    WRITE auth.*
Agent B    WRITE database.*
Reviewer   READ *
forbid     unsafe, public API change, dependency change, network effect
limit      20 declarations per transaction
```

The same effect summaries gate `mana add`. A package's public effects
are visible before it is added, and a policy may refuse it.

## Pillar 9: Batteries included

Common problems have an official solution. Official means installed,
documented, and compatibility tested.

Tiers:

```text
core        no OS, versioned with the compiler, stable
alloc       str, List, Map, Set, Buffer, versioned with the compiler
sys         files, sockets, threads, process, clocks, versioned with
            the compiler
packages    http, tls, json, sql, sqlite, cli, log, regex, compress,
            crypto, websocket, one distribution, each with its own
            version and a removal policy
```

Standard library v1 is blocking IO plus threads. Async arrives later as
a second API surface, not a rewrite. Wrapping a proven TLS or crypto
implementation is allowed. Rewriting one is not a goal.

## Surface syntax

Locked. Braces. Mandatory semicolons. No significant whitespace.
Explicit `return`. `fn`, `struct`, `enum`, `trait`, `impl`, `mut`,
`write`, `own`, `ref`, `pub`, `unsafe`. No wildcard imports. No
`mod.rs`. Each file is a module. Imports do not share one namespace.

Struct construction uses named fields. Positional construction is
rejected for structs with more than one field.

Errors are values with declared sets: `fn load(path: str) -> Config !
IOError` and `?` to propagate. A `pub` function declares its error set.
`panic` is for broken invariants only. No exceptions.

Async is structured. A task belongs to a scope. Detached work is
explicit and takes OWN of what it keeps.

## Decisions on record

### Compiler host: Mana, bootstrapped from a snapshot

The compiler is written in Mana and rebuilds itself. The bootstrap is a
checked-in generated C++ snapshot of the compiler, regenerated when the
compiler changes. The Python frontend is deleted, because two frontends
are two models of the language.

The older handoff recommended Rust with Cranelift and no self-hosting.
The compiler is the largest realistic program in the authority corpus.
Every day it compiles itself is a day the model survived a real
program. The cost is that the query engine waits for generics and
containers. The order below follows from that.

The C++ emitter is a backend, not the semantic model. It is replaced by
a native backend before any speed target is quoted.

### Order of work

Each layer is a prerequisite for the next.

1. Bootstrap from the snapshot. Delete Python.
2. Value model: moves, explicit copy, sized integers, enums, match,
   error sets. Specification is `docs/value-model.md`.
3. Abstraction: traits, generics with instantiation cache, closures,
   iterators, shareable.
4. Views: the `ref` rule with type-derived regions.
5. Modules and visibility.
6. C ABI and `unsafe`.
7. Standard library v1, blocking: files, text, JSON, HTTP, SQLite.
8. Query-based frontend, syntax tree, native backend. Then measure.
9. Agent protocol, transactions, workspace process.

## Not yet

Earned with evidence, not scheduled: unrestricted macros, compiler
plugins, build scripts, tracing GC, partial OWN, an async runtime,
detached futures, statement-level merge, a distributed swarm server,
effect syntax in ordinary source, type-level programming, ABI
stability.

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
