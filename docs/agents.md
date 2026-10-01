# Agent pillars

The full text of pillars 7, 8, and 11. [pillars.md](pillars.md) keeps the
invariants and a summary of each; this page is the authority for how agents
read, edit, prove, and share a Mana tree. Nothing here is agent syntax in
programs. Everything here is the compiler and one workspace process.

Version 0.1.0 implements diagnostic codes with machine-applicable fixes,
`mana check --json`, `mana inspect --json`, and `todo` holes with
`mana holes`. The rest of this page is design; [roadmap.md](roadmap.md)
gives its order.

## Pillar 7: The compiler is the semantic authority

The query and edit surface, the transaction protocol, and the workspace
process are tooling any language could host. Four language rules make them
sound here and unsound on Rust or TypeScript: no macros, plugins, build
scripts, or conditional compilation, so the entity set is a function of
source; no whole-function inference, so a body edit cannot move a signature;
declared error and effect sets at every boundary; and regions from types.
Every feature below is derived from them.

### Queries and edits

Queries: `symbol`, `references`, `callers`, `callees`, `effects`,
`allocations`, `authority`, `affected_tests`, `public_api_diff`,
`unsafe_regions`, `context`, `holes`, `examples`, `budget`. `references`,
`callers`, `affected_tests`, and dynamic `callees` are index facts with a
stated staleness and over-approximation (Pillar 5). Edits: `rename`,
`move`, `replace_body`, `add_field`, `remove_field`, `change_type`,
`add_method`, `delete`, `apply_fix`. Raw text edits remain available; a
human save is one. Save reformats. The workspace derives which entities
changed and revalidates open transactions against them.

### Identity

An entity is a declaration or one of its children: a field, a variant, a
method. It has an opaque id minted on create and persisted in
`.mana/ids`. Its key is module, kind, structured scope (impl target and
trait included), name, and a sibling index; the checker enforces
uniqueness. Line numbers, formatting, and order are never identity. An
explicit `rename` or `move` keeps the id, for the entity and its children.
A raw text rename is a delete plus a create unless the workspace matches the
body and reports it as a rename. Open readers of a lost id get `STALE_READ`.

### `mana context`: the compiler says what to read

An agent's first loss is guessing which files matter. Invariant 5 makes the
answer exact. `mana context <entity>` returns the read set of that
declaration and nothing else: the signatures it names, the types and variant
lists it enumerates, the impls that discharged its obligations, its
examples, and its open holes. `--depth n` follows callees `n` levels.
`--for edit` adds the entities whose read sets include the target, so the
agent reads who it may break. The result is source text plus the fact table,
sized in bytes and declarations, so a caller can budget. No other language
can bound that set, because inference or macros make it whole-program.

### `mana diff` and replay: interface proof and behavior evidence

`mana diff` reports every tracked fact per entity. A change that alters no
tracked fact proves the typed and effectful interface is unchanged. It
proves nothing about a body. Behavior evidence comes from replay.

A declaration whose effect row is empty is pure. During any test run the
runtime records the inputs and outputs of pure declarations reached, keyed
by entity id, into `.mana/replay`. After an edit, `mana diff --replay`
reruns the recorded inputs against the new body and reports every output
that changed, per declaration, before any test is written. For effectful
declarations the runtime records the effect boundary (every result of an
effect in the Pillar 5 list) and can replay a whole run
deterministically; `mana replay <run>` reproduces a failure exactly. Only a
language with complete effect facts knows which declarations are safe to
replay and where the boundary is. Recording is off by default outside test
runs and policy can forbid it for a module.

### Holes

`todo` is an expression of any expected type. It compiles, fails at runtime
with its span if reached, and is a fact. `mana holes` lists every hole with
its entity and the tests that reach it; `affected_tests` marks those tests
as blocked rather than failing. A transaction policy may forbid a hole from
reaching a named revision. A hole is how agents scaffold: one agent lands
the signatures and holes, others fill them in parallel without conflict,
because each hole is its own declaration body.

### Fixes

Every diagnostic that has a determinable fix carries it as a semantic edit
in the `fix` field of `mana check --json`: add `write` before argument 2,
add `?` to this call, add `@derive(Display)` to this enum, add `own` to this
argument, change this literal to `i64(x)`. `apply_fix` applies it through
the workspace so identity is kept. A diagnostic without a fix says why in
one sentence. This is a rule for every new diagnostic.

### Renames that do not break stale agents

Agents work from stale context by nature. A `rename` transaction leaves
`@renamed(from = "send")` on the entity for a window the workspace policy
sets. A call to the old name compiles with `W_RENAMED` and its fix. An
agent that read the old name lands, applies the fix, and moves on instead
of conflicting. After the window the alias is removed by the workspace as
its own transaction.

### Examples are the documentation

A comment is a note for a reader. It is never a tracked fact and never
documentation, because prose drifts. An `example` declaration is attached
to an entity, compiled, run, and tracked as a test that reaches it.
`mana context` returns the examples with the signatures. An agent learns an
API from code that provably runs. A `pub` declaration in the library without
an example fails the toolchain gate (planned).

### Budgets

`@noalloc` is the first signature budget. The same mechanism carries
`@bounded(stack = 64k)` and `@deterministic`. A budget is part of the
signature, a requirement on callees, and a tracked fact, so a diff proves a
hot path stayed within budget and a policy can refuse a commit that breaks
one.

## Pillar 8: Many agents, one tree, no worktrees

An agent owns a transaction, never a checkout. There are no per-agent
worktrees, branches, or clones. Every agent, local or remote, talks to the
one workspace process for the checkout, and that process owns file writes,
revisions, caches, and transaction state. A separate clone is a separate
workspace, reconciled by Git, not by Mana, and is the exception for a
human working offline.

### Transactions

A transaction is a base revision, a read set, a write set, semantic
operations, and a goal sentence. Open edits live as source overlays outside
`.mana/`, never in the tree, so a crash loses nothing and Git never records an
open transaction. The read set is every fact consulted while checking:
named signatures, discharged obligations with their impl, enumerated
variant lists. The shard is the declaration plus one synthetic shard per
global uniqueness domain: `(trait, self type)` for impls, `(scope, name)`
for declarations, and the module path table. A create takes a write on its
key.

Commit is a proof: no relevant intersection with any committed transaction
since the base. A changed read set revalidates; only proven independence
merges. Two writes to one declaration always conflict. The loser gets
`WRITE_CONFLICT` with the base, the winner's, and its own body, as source
and semantic diff. For signature-only operations the workspace rebases the
loser itself; for body conflicts it hands back. Adding a variant to a
widely matched enum is a broad invalidation by design.

### Revisions and Git

A workspace revision is a committed transaction. A Git commit is the
publication of a batch of revisions, one per unit of work, made by a human
or a policy, never by an agent's transaction. Agents never run Git. The
workspace journals revisions so a Git commit can be reconstructed from the
transactions it contains, with each transaction's goal sentence as the
body. Pull is a workspace operation that rebases open transactions onto the
new base by the same proof.

### Scopes and leases

An agent asks for a write scope (`WRITE auth.*`) and gets a lease with a
deadline. Overlapping scopes queue; the queue is visible. A lease bounds
what the agent may write, not what it may read. Policy per scope forbids
classes of change (`unsafe`, public API change, dependency change, a named
effect) and caps declarations per transaction. Effect policy is not OS
isolation; a remote agent needs its own authentication and sandbox.

### Transaction list

`mana transactions` (planned) lists every open transaction with its agent, goal, scope,
base, read and write set sizes, holes, blocked tests, and pending
conflicts. A transaction can be handed to another agent by id; the goal and
overlay travel with it. A human editor is one more agent whose transactions
are raw text edits.

### Shared build and tests

One build graph per workspace. Every agent's transaction validates against
the shared cache; no agent builds alone. `affected_tests` per transaction
selects the tests the agents run, and results attach to the transaction as
facts. Replay evidence attaches the same way. A transaction that changes
nothing tracked and passes replay and its affected tests is marked
`preserving`; that mark is what a reviewer agent or policy reads.

### Formatting

Formatting is per declaration and never rewraps across a declaration
boundary, so a rename in one scope does not write bytes in another and two
agents' hunks never overlap by reflow.

### Packages

The same effect summaries gate `mana add`. A package's public effects are
visible before it is added, and a policy may refuse it.

## Pillar 11: Independence is proven, never guessed

No model sits in the correctness path. What merges is what the compiler
proved independent; what is marked preserving is what replay and tests
showed; what is marked done is what has no holes and no blocked tests. An
agent's claim about its own change is never an input to any of those
marks. Every mark is a compiler fact, and a compiler fact is local to a
declaration.
