# Mana vision

Date: 2026-09-20. This page says what Mana is for and what it refuses to
be. The rules that follow from it are in [pillars.md](pillars.md). What
exists today is in [status.md](status.md).

## What Mana is

Mana is a native programming language for the period in which agents write
most code and people direct and review it.

It has three goals:

1. **The safety and speed of Rust.** Memory safety and data-race safety
   with no garbage collector, compiled ahead of time to machine code.
2. **The ease of Go and Python.** A small set of concepts, fast builds,
   and syntax that a programmer or an agent reads correctly the first
   time.
3. **Everything in the box.** A standard library that covers a complete
   application, and a profiler, formatter, test runner, and package
   manager that ship with the compiler.

One design decision serves all three: **every fact about a declaration is
local to that declaration.**

## The thesis: local facts

An agent that works on Rust, TypeScript, or Python guesses which files
matter, edits text, and runs everything to learn what it broke. It cannot
do better, because those languages cannot bound the answer. Macros, build
scripts, conditional compilation, and inference across function bodies
make "what does this function depend on" a whole-program question.

Mana keeps that question small. Four rules do it:

| Rule | Cost | What it buys |
| --- | --- | --- |
| No macros, compiler plugins, build scripts, or conditional compilation | No compile-time code generation | The set of declarations is a function of the source text |
| A signature comes from types, never from a body | Signatures are written out | A body edit cannot change another declaration's types |
| Every function boundary declares its error set and its effects | More text in a signature | A caller reads a signature and knows what the call can do |
| A view's region comes from the signature | `ref(a, b)` where elision does not apply | Lifetime checks need the body and the signatures it names, nothing else |

With these rules a fact about a declaration depends on its own body and
the signatures it names. The compiler can compute the fact, store it,
invalidate it, and prove it unchanged, one declaration at a time.

A feature that breaks locality needs a boundary annotation at the point
where it breaks it, or Mana does not take the feature. Everything else in
the design is negotiable.

## What a developer gets

- **Safety with no collector.** Authority is READ, WRITE, or OWN.
  Assignment moves. A copy of a non-trivial value is written `copy(x)`.
  Resources are destroyed at a point the programmer can name. Only
  shareable values cross a task boundary, so data races are compile
  errors.
- **Ownership that reads in one line.** A call spells every authority
  above READ: `rename(write user)`, `enqueue(own user)`. Views are
  invisible inside a function and visible only where they cross a
  boundary. There are no lifetime variables.
- **Fast builds.** A body edit rechecks one declaration and the
  declarations proven to depend on it. Each generic instantiation
  compiles once per workspace and is cached by content. The budget is in
  [implementation-map.md](implementation-map.md); Go is the reference.
- **Familiar syntax.** Where Rust, Python, TypeScript, Go, Swift, and
  Kotlin agree on a form, Mana uses it. A departure has a written reason.
  The test is a cold read: an agent with no Mana training writes a
  correct program from [surface.md](surface.md) alone.
- **Cost you can see.** Every allocation and copy is a fact the compiler
  records. `@noalloc` is a signature budget. Profiling is part of the
  toolchain: `MANA_STATS=1` prints allocation and copy counters for any
  binary, and `--profile` prints time and allocation for each function.
- **A complete standard library.** Collections, text, files, processes,
  networking, TLS, JSON, SQL, time, compression, and a GUI toolkit, in
  tiers: `core`, `alloc`, `sys`, and versioned packages. There is one IO
  surface and no colored functions. Mana wraps a proven TLS or crypto
  implementation and does not rewrite it.

## What an agent gets

Local facts make each of these exact. None of them is agent syntax in
programs; they are compiler commands. Full text: [agents.md](agents.md).

- **`mana context`.** The compiler returns the read set of a declaration:
  the signatures, types, and examples an edit needs, and nothing else.
- **`mana diff`.** A change that alters no tracked fact proves the
  interface is unchanged. Replay of recorded pure calls shows which
  outputs changed before anyone writes a test.
- **Fixes as data.** A diagnostic carries its fix as a semantic edit.
- **Holes.** `todo` compiles, is tracked, and lets one agent land
  signatures while others fill bodies in parallel.
- **Transactions.** An agent owns a transaction, never a checkout. One
  workspace process owns the tree. A commit is a proof that the edit is
  independent of every edit since its base. No model sits in that proof.

## What Mana refuses

Macros, compiler plugins, build scripts, conditional compilation, a
tracing collector by default, a virtual machine, inheritance, exceptions,
whole-function inference, and implicit copies. The first four break local
facts. The rest hide a cost or are the choice Rust, Go, and Swift already
made.

## Where it stands

| Area | State on 2026-09-20 |
| --- | --- |
| Compiler written in Mana, builds itself to native code on arm64 and x86-64 | Built |
| Authority, moves, field-sensitive paths, regions corpus | Built |
| Enums, error sets, generics, traits, closures, `todo` holes, `@noalloc` | Built |
| Diagnostics and inspection as JSON | Built |
| Allocation counters and the per-function profiler | Built |
| Typed code generation; the backend boxes every value today | Not built |
| The compiler source written in the locked surface; `let` | Not built |
| Effects beyond `@noalloc` | Not built |
| `mana context`, `mana diff`, replay, fixes in diagnostics | Not built |
| Workspace process and transactions | Not built |
| Standard library beyond six small modules | Not built |
| Formatter, language server, test runner, package manager | Not built |
| A runtime with no C | Not built |

## Open decisions that can change this page

- **Async.** One IO surface with no colored functions needs a scheduler
  and managed stacks. That must fit "no runtime install" and views that
  point into a stack.
- **Effects.** Declared effect sets at every boundary must stay cheap to
  write. If they do not, the third rule changes.
- **Generic compile cost.** Mana specializes generics, which is where
  Rust spends much of its build time. The content cache must be measured
  against the build budget.

## Order of proof

1. Typed code generation, so the backend follows the ownership the
   checker proves and speed can be measured.
2. The compiler source in the locked surface, so the largest Mana program
   tests the language as designed.
3. `mana context` and `mana diff` on the compiler itself. They need only
   facts the checker already has, and they are the first proof of the
   thesis.
4. `core` and `alloc`, then the rest of the library.
5. The workspace process and transactions.
