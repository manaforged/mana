# Mana vision

Mana is a native systems language for code that people and coding agents
write together. This page explains what it's for and what it won't
become. The rules that follow from it live in [pillars.md](pillars.md).

## What Mana is

Mana gives you three things at once, and none of them is traded away for
the others.

| Goal | Meaning |
| --- | --- |
| Safe and fast | Memory safety and data-race safety with no garbage collector. Compiled ahead of time to machine code. |
| Easy | A small set of concepts, fast builds, and syntax a programmer or an agent reads correctly the first time. |
| Complete | A standard library that covers a whole application. A profiler, formatter, test runner, and package manager ship with the compiler. |

Signatures carry most of the weight. A function's signature tells a
caller its types, which arguments it changes or takes, and the errors it
can return, so you never need to read the body to use it.

## What a signature guarantees

The compiler learns everything about a function from its body and the
signatures it calls. It can check, cache, and recheck one function at a
time, and you never have to chase a type across the program.

Each rule below has a price, and the table says what you pay and what
you get back.

| Rule | Cost | Gain |
| --- | --- | --- |
| No macros, compiler plugins, build scripts, or conditional compilation. | A program cannot generate code at compile time; `@derive` covers the common cases. | The set of declarations is a function of the source text. |
| A signature comes from types, never from a body. | Signatures are written out. | A body edit cannot change another declaration's types. |
| Every function boundary declares its error set and its effects. | More text in a signature. | A caller reads a signature and knows what the call can do. |
| A view's region comes from the signature. | `ref(a, b)` where elision does not apply. | Lifetime checks need the body and the signatures it names, nothing else. |

Version 0.1.0 checks declared error sets and `@noalloc`. Declared effect
sets are still design.

A feature that would make a function depend on code outside its
signature needs an annotation at that boundary. If it can't have one,
Mana doesn't take the feature.

## What a developer gets

### Safety with no collector

- A function holds a value with one of three authorities: READ, WRITE,
  or OWN.
- Assignment moves the value. When you want a copy of a non-trivial
  value, you write `copy(x)`.
- Every resource is destroyed at a point you can name in the source.
- Only shareable values can cross a task boundary, so a data race is a
  compile error.

### Ownership in one line

- When a call lends a value it owns to a WRITE parameter, the call says
  so: `rename(mut user)`. Passing on a value the function already holds
  as WRITE needs no mark. A value passed to an OWN parameter moves with
  no mark, because the signature already says so. A method that changes
  its receiver needs no mark either.
- Views stay invisible inside a function. You only see them where they
  cross a boundary.
- You never write a lifetime variable.

### Fast builds

This is design. Version 0.1.0 rebuilds the whole program.

- A body edit rechecks that one declaration and the declarations proven
  to depend on it.
- Each generic instantiation compiles once per workspace and is cached
  by content.
- The time budget is Pillar 5 in [pillars.md](pillars.md).

### Familiar syntax

Where the widely used languages agree on a form, Mana uses that form,
and every departure has a written reason. The test is a cold read: an
agent with no Mana training writes a correct program from
[surface.md](surface.md) alone.

### Cost you can see

- The compiler records every allocation and every copy as a fact.
- `@noalloc` puts an allocation budget in the signature.
- A runtime allocation counter works on any binary
  ([repo-map.md](repo-map.md), section Environment).
- Two tools are planned: copy counters in `MANA_STATS` (invariant 6),
  and a `--profile` flag that prints time and allocation for each
  function.

### A complete standard library

- It covers collections, text, files, processes, networking, TLS, JSON,
  SQL, time, and compression.
- It comes in tiers: `core`, `alloc`, `sys`, and versioned packages.
- There's one IO surface and no colored functions. This is design and
  needs the task scheduler.
- TLS, crypto, and compression are written in Mana on every target, and
  they're proven against published test vectors and independent peers.
- Where the OS offers a certificate verifier, the OS verifies the chain.
- A GUI toolkit is planned.

## What an agent gets

These are compiler commands. Programs contain no agent syntax. Because a
function depends only on its body and the signatures it calls, each
command can give an exact answer. The full text is
in [agents.md](agents.md), and the order of the design work is in
[roadmap.md](roadmap.md).

| Feature | What it does | 0.1.0 |
| --- | --- | --- |
| `mana context` | Returns the read set of a declaration: the signatures, types, and examples an edit needs, and nothing else. | design |
| `mana diff` | Proves the interface unchanged when a change alters no tracked fact. Replays recorded pure calls to show which outputs changed before anyone writes a test. | design |
| Fixes as data | A diagnostic carries its fix as a semantic edit. | ships |
| Holes | `todo` compiles and is tracked. One agent lands signatures while others fill bodies. | ships |
| Transactions | An agent owns a transaction, never a checkout. One workspace process owns the tree. A commit proves the edit independent of every edit since its base. No model sits in that proof. | design |

## What Mana refuses

Some features would cost you one of the goals above, so Mana leaves them
out.

| Refused | Reason |
| --- | --- |
| Macros, compiler plugins, build scripts, conditional compilation | Let code elsewhere change a function. |
| A tracing collector by default, a virtual machine, inheritance, exceptions, whole-function inference, implicit copies | Hide a cost. |

## Open decisions that can change this page

- **Async.** One IO surface with no colored functions needs a scheduler
  and managed stacks. That design has to fit "no runtime install" and
  views that point into a stack.
- **Effects.** Declared effect sets at every boundary have to stay cheap
  to write. If they don't, the third rule in the table under What a signature guarantees
  changes.
- **Generic compile cost.** Mana specializes generics, so the content
  cache has to be measured against the build budget.
