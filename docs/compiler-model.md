# Compiler model

How the compiler represents a program: source model, parsed tree, checked
IR, type interning, identity, diagnostic records, recovery, and the
verification chain. Language rules are not restated here: authority and
values are [pillars.md](pillars.md), spelling is [surface.md](surface.md),
views are [regions.md](regions.md), identity across revisions is
[agents.md](agents.md). What is implemented today is [status.md](status.md).

## Representation

The compiler uses three representations with different owners.

1. The source model stores each file once. Tokens contain a symbol ID and a
   byte span in that file. The symbol table interns spellings. Diagnostics
   derive line and column from the source table.
2. The parsed tree stores declarations, type syntax, expressions, statements,
   patterns, and argument order. Nodes refer to children by IDs. The tree
   does not depend on type checking succeeding.
3. The checked IR stores resolved function, binding, field, and type IDs,
   operations, parameter authority, source spans, and explicit ownership
   transfers. The checker tracks access paths as binding IDs and field
   projections. Target spelling belongs to the backend alone.

Types are interned structural values. A generic parameter refers to its owning
declaration and parameter position. A specialization is keyed by declaration
ID and concrete type IDs; regions, once they exist, are part of the type for
checking and erased for the specialization key (`regions.md` R7). Type
checking never parses a display name.

IDs address a single compilation revision. They are not persistent entity
identities; the persistent id and its key are defined in `agents.md`
section Identity.

The parsed program becomes immutable before checking bodies. A function's flow
state owns its active locals, loans, and move state. Bindings retain unique IDs
after a block ends. Shared type and instance tables own specialization.
Declaration and type metadata use flat tables and trivial records; reading
them does not copy whole field or parameter lists. Branches copy the active
binding IDs and move flags to check and join their states; a returning branch
does not change state after the conditional. An indexed list projection
overlaps every element of that list. Passing WRITE for a struct includes
every field.

## Diagnostics and recovery

A diagnostic has a code, severity, source span, and message. The record and
the JSON shape, with the `fix` field and `related` spans, are in
`repo-map.md` section Diagnostics. Reporting adds the diagnostic to a
list. Only the driver decides the process exit status.

The parser recovers at declaration boundaries. The checker can stop checking an
invalid function and continue with independent declarations. An error must not
produce an apparently valid IR node. Code generation is disabled when errors
remain. Human output and JSON render the same diagnostic records.

Runtime bounds failures use Mana messages. Native container exception text is
not part of the language interface.

## Verification

The snapshot remains the bootstrap while compiler source changes. The compiler
parses once, checks the tree, and emits native assembly from checked IR. Check
and inspect commands do not invoke the backend.

`./mana verify` is defined in `repo-map.md` section Commands. A successful
compiler build alone does not satisfy a migration; the fixpoint and the cases
do. Conformance cases cover ownership rejections, structured diagnostics,
recovery, generic identity, evaluation order, and runtime failures. An
adjacent unit case calls the production type interner and declaration index,
including hash collisions. This evidence is a baseline, not a soundness proof.

## Decisions on record

### Compiler host: Mana, bootstrapped from a snapshot

The compiler is written in Mana and rebuilds itself. The bootstrap is a
checked-in generated assembly snapshot of the compiler per target,
regenerated when the compiler changes. The Python frontend is deleted, because two frontends
are two models of the language.

An earlier proposal recommended Rust with Cranelift and no self-hosting. The
compiler is the largest realistic program in the authority corpus. Every day
it compiles itself is a day the model survived a real program. The cost is
that the query engine waits for generics and containers.

The compiler parses a syntax tree, checks it into IR, and emits typed
native assembly from that IR (`compiler/tgen*.mana`). Generic instances
share a parsed body and are cached by declaration and type IDs. Persistent
queries remain unimplemented.

### Implementation decisions

- **Lang items, no name matching.** std marks each declaration the
  compiler knows with `@lang(...)`. `compiler/lang_items.mana` parses the
  marks once into `LangItem`. Derives resolve their argument by name
  lookup and must reach a derivable lang item. `Self` is a parser keyword.
  `TraitCall` and `Direct` are internal syntax for static trait dispatch
  and calls by declaration.
- **Derived `Eq`, `Ord`, `Hash`.** `compiler/derive_traits.mana` generates
  impls from fields and variants, generic types included. `==` and `<` on
  non-scalars call them (`compiler/compare_traits.mana`); `char` compares
  natively. Scalar impls live in `std/cmp.mana` and `std/hash.mana`.
  `compiler/synth.mana` builds all generated syntax.
- **Typed intrinsics.** `compiler/intrinsic_kind.mana` holds the
  `Intrinsic` enum carried in the IR. `text_len` and `text_byte` are
  lang items. `thread_main` names the runtime thread entry; the start
  stub stores its address in the thread-start cell.
- **`From` on `?`.** `std/prelude.mana` declares `trait From[E]`. The
  rewrite to a checked `match` lives in `compiler/error_from.mana`, with
  the internal syntax `Lowered` and `Direct`.
- **Typed CLI arguments.** `@derive(Command)` on a struct implements
  `cli.Command`. The compiler emits only glue
  (`compiler/cli_derive.mana`): each field calls the `CliDeclare` and
  `CliRead` impls for its type, which live in `std/cli.mana`.
- **Slice writes.** `check_slice_write` in `compiler/slice_returns.mana`,
  called from `require_write`, owns the rule of the reference, section 4.
- **Immediate operands.** `binary` reads a scalar local operand from its
  own slot and emits literal right operands as immediates
  (`compiler/tgen_imm.mana`). `fold_operands` in
  `compiler/tgen_fold.mana` folds a scratch load into the next ALU
  operation when the scratch register is dead; on x86-64 the scratch is
  `r10`.

### Order of work

The [roadmap](roadmap.md) owns milestones, gates, and the order of work.
Design decisions are recorded on the pillars and surface pages by a
separate documentation unit.
