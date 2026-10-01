# Compiler model

This page describes how the compiler represents a program. It covers
the source model, the parsed tree, checked IR, type interning, identity,
diagnostic records, recovery, and the verification chain. The language
rules themselves live on other pages:

| Topic | Page |
| --- | --- |
| Authority and values | [pillars.md](pillars.md) |
| Spelling | [surface.md](surface.md) |
| Views | [regions.md](regions.md) |
| Identity across revisions | [agents.md](agents.md) |

## Representation

A program passes through three representations, from the text you wrote
to the checked IR the backend reads.

| Representation | Holds |
| --- | --- |
| Source model | Each file once. Tokens carry a symbol ID and a byte span. The symbol table interns spellings. Diagnostics derive line and column from the source table. |
| Parsed tree | Declarations, type syntax, expressions, statements, patterns, and argument order. Nodes refer to children by IDs. It does not depend on type checking succeeding. |
| Checked IR | Resolved function, binding, field, and type IDs, operations, parameter authority, source spans, and explicit ownership transfers. Target spelling belongs to the backend alone. |

### Types and IDs

The checker compares types by ID, so it never has to look at how a type
is spelled.

- Types are interned structural values.
- A generic parameter refers to its owning declaration and parameter
  position.
- A specialization is keyed by declaration ID and concrete type IDs.
  Regions, once they exist, are part of the type for checking and erased
  for the key (`regions.md` R7).
- Type checking never parses a display name.
- IDs address one compilation revision. They aren't persistent entity
  identities, which are described in `agents.md` section Identity.

### Checking state

The parsed program stays fixed while bodies are checked. Each function
carries its own flow state, and the shared tables hold everything that
outlives one function.

- The parsed program is immutable before bodies are checked.
- A function's flow state owns its active locals, loans, and move state.
- The checker tracks access paths as binding IDs and field projections.
- Bindings keep unique IDs after a block ends.
- Shared type and instance tables own specialization.
- Declaration and type metadata use flat tables and trivial records.
  Reading them doesn't copy whole field or parameter lists.
- Branches copy the active binding IDs and move flags to check and join
  their states. A returning branch doesn't change state after the
  conditional.
- An indexed list projection overlaps every element of that list.
- Passing WRITE for a struct includes every field.

## Diagnostics and recovery

A diagnostic has a code, a severity, a source span, and a message. The
record and its JSON shape, including the `fix` field and `related`
spans, are described in `repo-map.md` section Diagnostics. The compiler
keeps going after an error where it can, but it never treats broken
code as valid.

- Reporting adds the diagnostic to a list. Only the driver decides the
  exit status.
- The parser recovers at declaration boundaries.
- The checker can stop on an invalid function and continue with
  independent declarations.
- An error never produces an apparently valid IR node.
- Code generation is disabled while errors remain.
- Human output and JSON render the same records.
- Runtime bounds failures use Mana messages. Native container exception
  text isn't part of the language interface.

## Verification

While compiler source changes, the checked-in snapshot is the bootstrap.
The compiler parses once, checks the tree, and emits native assembly
from checked IR. The check and inspect commands never invoke the
backend.

- `./mana verify` is defined in `repo-map.md` section Commands.
- A compiler that builds hasn't yet passed a migration. The fixpoint and
  the cases decide that.
- Conformance cases cover ownership rejections, structured diagnostics,
  recovery, generic identity, evaluation order, and runtime failures.
- An adjacent unit case calls the production type interner and
  declaration index, hash collisions included.

## Decisions on record

### Compiler host: Mana, bootstrapped from a snapshot

The compiler is written in Mana and rebuilds itself. Its bootstrap is a
checked-in assembly snapshot for each target, regenerated when the
compiler changes. Mana keeps a single frontend, because two frontends
would be two models of the language.

The compiler is the largest realistic program in the authority corpus,
so every self-build tests the model on real code. The cost is that the
query engine has to wait for generics and containers.

- The compiler parses a syntax tree, checks it into IR, and emits typed
  native assembly from that IR (`compiler/tgen*.mana`).
- Generic instances share a parsed body and are cached by declaration
  and type IDs.
- Persistent queries aren't implemented.

### Implementation decisions

Each decision below names the file that owns it, so you can go straight
to the code.

- **Lang items, no name matching.** std marks each declaration the
  compiler knows with `@lang(...)`. `compiler/lang_items.mana` parses the
  marks once into `LangItem`. Derives resolve their argument by name
  lookup and must reach a derivable lang item. `Self` is a parser keyword.
  `TraitCall` and `Direct` are internal syntax for static trait dispatch
  and calls by declaration.
- **Derived `Eq`, `Ord`, `Hash`.** `compiler/derive_traits.mana` generates
  impls from fields and variants, generic types included. `==` and `<` on
  non-scalars call them (`compiler/compare_traits.mana`), and `char`
  compares natively. Scalar impls live in `std/cmp.mana` and
  `std/hash.mana`. `compiler/synth.mana` builds all generated syntax.
- **Typed intrinsics.** `compiler/intrinsic_kind.mana` holds the
  `Intrinsic` enum carried in the IR. `text_len` and `text_byte` are
  lang items. `thread_main` names the runtime thread entry, and the
  start stub stores its address in the thread-start cell.
- **`From` on `?`.** `std/prelude.mana` declares `trait From[E]`. The
  rewrite to a checked `match` lives in `compiler/error_from.mana`, with
  the internal syntax `Lowered` and `Direct`.
- **Typed CLI arguments.** `@derive(Command)` on a struct implements
  `cli.Command`. The compiler emits only glue
  (`compiler/cli_derive.mana`). Each field calls the `CliDeclare` and
  `CliRead` impls for its type, which live in `std/cli.mana`.
- **Slice writes.** `check_slice_write` in `compiler/slice_returns.mana`,
  called from `require_write`, owns the rule of the reference, section 4.
- **Immediate operands.** `binary` reads a scalar local operand from its
  own slot and emits literal right operands as immediates
  (`compiler/tgen_imm.mana`). `fold_operands` in
  `compiler/tgen_fold.mana` folds a scratch load into the next ALU
  operation when the scratch register is dead. On x86-64 the scratch is
  `r10`.

### Design records

The language design decisions are recorded on the pillars and surface
pages.
