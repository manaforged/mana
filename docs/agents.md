# Agent pillars

This page is the full text of pillars 7, 8, and 11, and it's the
authority for how agents read, edit, prove, and share a Mana tree.
[pillars.md](pillars.md) keeps the invariants and a summary of each.
Nothing here adds program syntax. Everything on this page belongs to
the compiler and one workspace process.

Most of this page is design. The table shows the parts that 0.1.0
ships.

### Status

| Feature | Status in 0.1.0 |
| --- | --- |
| Diagnostic codes with machine-applicable fixes | Implemented |
| `mana check --json`, `mana inspect --json` | Implemented |
| `todo` holes and `mana holes` | Implemented |
| Everything else on this page | Design. [roadmap.md](roadmap.md) gives the order. |

### Development commands

The development branch adds `context`, `diff`, and `transactions` to the CLI.
The later sections remain the design target; these commands have narrower
contracts.

- `mana context [source.mana] ENTITY` reports checked references and source
  text. `--depth n` follows known callees; `--for edit` adds known dependents.
  The result is not a complete semantic read set. JSON identifies this
  coverage as `checked-references`.
- `mana diff [source.mana]` compares stored declaration facts with the current
  checked program. It does not prove behavioral equivalence or replay a run.
- `.mana/ids` preserves declaration identities across body edits and cache
  removal. A raw rename or file move creates a new identity. Formatting an
  impl header or reordering anonymous declarations can also change identities.
  Structured rename and move operations are not implemented.
- `mana check`, `build`, and `run` validate cache inputs against the compiler,
  target, standard library, source files, manifest, and dependency lock.
  Executable reuse also checks the output contents. Builds with external
  linker libraries run the linker again. Warnings are reported on every check.
  Reused Unix executables regain the permissions set by a cold build.
- Dependency setup holds a native lock through source checking and building.
  `mana add` uses the same lock. Manifest and dependency lock updates publish
  atomically; running user code releases compiler locks first.

Transactions compare caller-declared entity sets:

```sh
mana transactions begin --base 0 --goal "update parser" --reads 12 --writes 18
mana transactions commit 1
mana transactions
```

An open transaction ID identifies the request. A successful commit creates
the next journal revision. `--base` names a journal revision, not a Git
commit or an open transaction ID. Repeated commits fail without appending
the same transaction again. An overlapping write reports `WRITE_CONFLICT`;
a changed declared read reports `STALE_READ`.

These results apply only to the supplied sets. The command does not infer
the complete effects of source edits, merge files, or provide source overlays.
Keep `.mana/tx/` to preserve open requests and committed history. A damaged
journal fails explicitly. Native file locks exclude concurrent writers and
release when their owning process exits. A held lock makes a transaction
command fail immediately; it does not remove the owner's lock.

Older development builds used a directory at `.mana/tx/commit.lock`. Stop
those transaction processes and move that directory aside before using the
new commands. The compiler never removes it automatically. Journal replacement
protects against a process crash; durability through a power failure is not
guaranteed.

## Pillar 7: The compiler is the semantic authority

The query surface, edit surface, transactions, and workspace process are
tooling that any language could host. What makes them sound in Mana is
four language rules, and every feature below follows from them:

- The language has no macros, plugins, build scripts, or conditional
  compilation, so the entity set is a function of source.
- Inference never spans a whole function, so a body edit can't move a
  signature.
- Every boundary declares its error and effect sets.
- Regions come from types.

### Queries and edits

You ask the compiler about a program through named queries, and you
change it through named edits.

| Kind | Names |
| --- | --- |
| Queries | `symbol`, `references`, `callers`, `callees`, `effects`, `allocations`, `authority`, `affected_tests`, `public_api_diff`, `unsafe_regions`, `context`, `holes`, `examples`, `budget` |
| Edits | `rename`, `move`, `replace_body`, `add_field`, `remove_field`, `change_type`, `add_method`, `delete`, `apply_fix` |

- `references`, `callers`, `affected_tests`, and dynamic `callees` are
  index facts with a stated staleness and over-approximation (Pillar 5).
- Raw text edits remain available. A human save is one of them.
- Saving reformats the file.
- The workspace works out which entities changed and revalidates open
  transactions against them.

### Identity

An entity is a declaration or one of its children, such as a field, a
variant, or a method. Each entity has an opaque id, minted when it's
created and persisted in `.mana/ids`. The id follows the entity through
renames and moves, so a tool can keep talking about the same thing
while the text around it changes.

- The key is module, kind, structured scope (impl target and trait
  included), name, and a sibling index. The checker enforces uniqueness.
- Line numbers, formatting, and order are never identity.
- An explicit `rename` or `move` keeps the id, for the entity and its
  children.
- A raw text rename is a delete plus a create, unless the workspace
  matches the body and reports it as a rename.
- Open readers of a lost id get `STALE_READ`.

### `mana context`

`mana context <entity>` returns the read set of that declaration and
nothing else (invariant 5). That read set is made of these parts:

- the signatures it names
- the types and variant lists it enumerates
- the impls that discharged its obligations
- its examples and its open holes

`--depth n` follows callees `n` levels. `--for edit` adds the entities
whose read sets include the target. The result is source text plus the
fact table, sized in bytes and declarations so a caller can budget for
it.

### `mana diff` and replay

`mana diff` reports every tracked fact for each entity. If a change
alters no tracked fact, that proves the typed and effectful interface
is unchanged. It proves nothing about a body, and replay is what gives
you evidence about behavior.

- A declaration with an empty effect row is pure: it performs none of
  `fs`, `network`, `process`, `blocking`, `clock`, `random`, or
  `unsafe`. Allocation is the separate `@noalloc` budget.
- During a test run the runtime records inputs and outputs of reached
  pure declarations, keyed by entity id, into `.mana/replay`.
- `mana diff --replay` reruns the recorded inputs against the new body
  and reports every changed output, per declaration.
- For effectful declarations the runtime records the effect boundary,
  which is every result of an effect in the Pillar 5 list.
- `mana replay <run>` reproduces a whole run deterministically.
- Recording is off by default outside test runs. Policy can forbid it
  for a module.

### Holes

`todo` is an expression of any expected type. It compiles, fails at
runtime with its span if it's reached, and counts as a fact. You can
land a signature now and fill in the body later.

- `mana holes` lists every hole with its entity and the tests that
  reach it.
- `affected_tests` marks those tests as blocked, not failing.
- A transaction policy may forbid a hole from reaching a named revision.
- Each hole is its own declaration body. One agent lands signatures and
  holes, and others fill them in parallel without conflict.

### Fixes

When a diagnostic has a fix the compiler can determine, it carries that
fix as a semantic edit in the `fix` field of `mana check --json`. Some
examples are adding `mut` before argument 2, adding `?` to a call,
adding `@derive(Display)` to an enum, removing `own` from an argument, and
changing a literal to `i64(x)`.

- `apply_fix` applies it through the workspace, so identity is kept.
- A diagnostic without a fix says why in one sentence.
- Every new diagnostic follows this rule.

### Renames

A `rename` transaction leaves `@renamed(from = "send")` on the entity
for a window that the workspace policy sets. Code that still uses the
old name keeps compiling and gets told how to update.

- A call to the old name compiles with `W_RENAMED` and its fix.
- An agent working from stale context applies the fix instead of
  conflicting.
- After the window, the workspace removes the alias as its own
  transaction.

### Examples

In Mana, documentation that the compiler tracks is an `example`
declaration. A comment is never a tracked fact and never counts as
documentation.

- It attaches to an entity, compiles, runs, and is tracked as a test
  that reaches the entity.
- `mana context` returns examples with the signatures.
- For the standard library, `mana doc --check` already fails on a
  public item without an example, except a trait method declaration.
  Planned: the same gate for every library.

### Budgets

`@noalloc` is the first signature budget, and the same mechanism carries
`@bounded(stack = 64k)` and `@deterministic`. A budget is part of the
signature, a requirement on callees, and a tracked fact. That means a
diff can prove a hot path stayed in budget, and a policy can refuse a
commit that breaks one.

## Pillar 8: Many agents, one tree, no worktrees

An agent owns a transaction, never a checkout. Agents don't get their
own worktrees, branches, or clones. They all share one tree.

- Every agent, local or remote, talks to the one workspace process for
  the checkout.
- That process owns file writes, revisions, caches, and transaction
  state.
- A separate clone is a separate workspace, reconciled by Git, not by
  Mana. It's the exception, for a human working offline.

### Transactions

A transaction is a base revision, a read set, a write set, semantic
operations, and a goal sentence.

- Open edits live as source overlays outside `.mana/`, never in the
  tree. A crash loses nothing, and Git never records an open
  transaction.
- The read set is every fact consulted while checking, which means
  named signatures, discharged obligations with their impl, and
  enumerated variant lists.
- Shards are the declaration plus one synthetic shard per global
  uniqueness domain. Those domains are `(trait, self type)` for impls,
  `(scope, name)` for declarations, and the module path table.
- A create takes a write on its key.

### Commit

A commit is a proof that the transaction has no relevant intersection
with any transaction committed since its base.

- A changed read set revalidates. Only proven independence merges.
- Two writes to one declaration always conflict.
- The loser gets `WRITE_CONFLICT` with the base, the winner's, and its
  own body, as source and as semantic diff.
- For signature-only operations the workspace rebases the loser. For
  body conflicts it hands the work back.
- Adding a variant to a widely matched enum is a broad invalidation by
  design.

### Revisions and Git

The workspace records revisions, and Git publishes them in batches.

- A workspace revision is a committed transaction.
- A Git commit publishes a batch of revisions, one per unit of work. A
  human or a policy makes it, never an agent's transaction.
- Agents never run Git.
- The workspace journals revisions, so a Git commit can be rebuilt from
  its transactions, with each goal sentence as the body.
- Pull is a workspace operation. It rebases open transactions onto the
  new base by the same proof.

### Scopes and leases

An agent asks for a write scope (`WRITE auth.*`) and gets a lease with a
deadline.

- Overlapping scopes queue, and the queue is visible.
- A lease bounds what the agent may write, not what it may read.
- Policy per scope forbids classes of change (`unsafe`, public API
  change, dependency change, a named effect) and caps declarations per
  transaction.
- Effect policy isn't OS isolation. A remote agent needs its own
  authentication and sandbox.

### Transaction list

`mana transactions` (planned) lists every open transaction with its
agent, goal, scope, base, read and write set sizes, holes, blocked
tests, and pending conflicts.

- A transaction can be handed to another agent by id. The goal and
  overlay travel with it.
- A human editor is one more agent whose transactions are raw text
  edits.

### Shared build and tests

Every transaction builds and tests against the same shared state.

- Each workspace has one build graph, and every transaction validates
  against the shared cache.
- `affected_tests` per transaction selects the tests to run. Results and
  replay evidence attach to the transaction as facts.
- A transaction that changes nothing tracked and passes replay and its
  affected tests is marked `preserving`. A reviewer or a policy reads
  that mark.

### Formatting

Formatting works one declaration at a time and never rewraps across a
declaration boundary. A rename in one scope writes no bytes in another,
so two agents' hunks never overlap because of reflow.

### Packages

The same effect summaries gate `mana add`. You can see a package's
public effects before you add it, and a policy may refuse it.

## Pillar 11: Independence is proven, never guessed

Every mark on a change comes from the compiler, and each one is a fact
it computes for one declaration. No model sits in the correctness path.

| Mark | Source |
| --- | --- |
| Merges | The compiler proved it independent |
| `preserving` | Replay and tests showed it |
| Done | No holes and no blocked tests |

An agent's claim about its own change is never an input to any mark.
