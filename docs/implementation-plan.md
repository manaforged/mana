# Implementation plan: land the locked surface

2026-09-23: the typed backend (`compiler/tgen*.mana`, `std/rt/tgen_rt.c`) replaced
the boxed `Val` backend (`compiler/aot*.mana`, `std/runtime.c`). Mentions of the
boxed backend on this page are history. `docs/status.md` and
`docs/repo-map.md` describe the current tree.

This is the work order for implementing the design locked on 2026-09-17.
The implementer reads `README.md`, `docs/status.md`, `docs/repo-map.md`,
then `docs/surface.md`, `docs/regions.md`, `docs/pillars.md`,
`docs/agents.md`, `docs/style.md`. The roadmap (`docs/implementation-map.md`)
owns milestones; this plan is M1 through M4 made concrete.

| Units | Milestone |
| --- | --- |
| U1 to U4 | M1 contracts and declaration facts |
| U5 to U7 | M2 control-flow ownership, views, destruction |
| U8 | M3 traits, methods, inference |
| U9, U10 | M4 function values, closures, effects; diagnostics schema |

Every unit ends with `./mana verify` green on macOS ARM64 and Linux x86-64.

## Ground rules

1. **The compiler compiles itself.** Commands, what `verify` runs, and the
   snapshot path rule are in `docs/repo-map.md`; `snapshot` reads
   `.mana/build/mana`, so build there first.
2. **New syntax lands in two steps.** The checked-in bootstrap must parse
   `compiler/*.mana` and `std/*.mana`. Never write a new form into those
   files until a compiler that accepts it has been built and snapshotted.
   Step one: implement the feature using only existing syntax, run
   `./mana verify`, run `./mana snapshot`. Step two: migrate the compiler,
   library, examples, and cases to the new form, run `./mana verify`, run
   `./mana snapshot` again. Both snapshots are separate commits.
3. **One owner per rule.** Authority checks live in `compiler/authority.mana`.
   Call checking in `compiler/calls.mana`. Intrinsic signatures in
   `compiler/intrinsics.mana`. Type interning in `compiler/type_intern.mana`.
   Diagnostics in `compiler/diagnostics.mana`. Do not add a second checker,
   a second type table, or a second emitter. Extend the owner.
4. **Style.** `docs/style.md`; the generated snapshot is exempt.
5. **Cases are the proof.** Directories and companion files are in
   `docs/repo-map.md` section Adding a case. Every unit below names its
   cases. The programs in `docs/surface.md` section 0 and `docs/regions.md`
   are cases verbatim. Add cases in the case step of each unit, not while
   writing the checker.
6. **Preserve the 36 baseline cases** (counts by kind in `docs/status.md`).
   They are rewritten to the new surface in the migration step of the unit
   that changes their syntax; they are never deleted.
7. **No comments, no docs in source, no speculative abstraction.** When a
   diagnostic is added it gets a code (`E_...`), a span, and a message that
   names the construct. `mana check --json` must emit it.
8. **Commit per unit, not per file**, in the shape `AGENTS.md` gives. Do
   not push. Both-target runs happen on the hosts `AGENTS.md` names.

## How to run a unit

```sh
./mana bootstrap
./mana build mana.mana -o .mana/build/mana
sh tests/run.sh
./mana check-style
./mana snapshot
./mana verify
```

`./mana inspect --json` shows a node or fact before its case is written.

## Unit 0. Baseline

Rebuild from the checked-in snapshot on both targets. No source change.

## Unit 1. Grammar for the whole locked surface

Goal: the parser accepts every form on `docs/surface.md` and produces syntax
nodes; the checker rejects each unimplemented node with `E_UNSUPPORTED` and
the node name, so later units light up nodes without touching the parser.

Owners: `compiler/lexer.mana`, `compiler/parser.mana`,
`compiler/parse_blocks.mana`, `compiler/parse_declarations.mana`,
`compiler/syntax.mana`, `compiler/inspect_syntax.mana`.

Forms to add, each a node kind in `syntax.mana`:

- `f"..."` string with `{expr}` holes and `{{`, `}}` escapes.
- `write expr` and `own expr` as argument prefixes on any expression, and
  `own place.method(...)` as a receiver prefix.
- `ref T`, `write ref T`, `ref(a, b) T` in type syntax; `Never`; `()`;
  `(A, B)` tuple types; `[T: Bound + Bound]` in type parameter lists.
- `.Variant`, `.Variant(x)`, `.Variant(name = x)` without an enum name,
  in expressions and patterns.
- List literal `[a, b]`; tuple literal `(a, b)`; tuple destructuring
  `(a, b) = expr;`.
- `impl Type { ... }`, `impl Trait for Type { ... }`, `trait Name { ... }`,
  `self`, `write self`, `own self` as first parameter.
- Field default `name: T = expr;` in struct bodies.
- `const NAME: T = expr;` at module scope.
- `if` and `match` in expression position; value-position branch body is a
  braced single expression or `=> expr,`.
- `guard pattern = expr else { ... }`, `if let pattern = expr { ... }`.
- `for x in expr`, `for x in own expr`, `for x in write expr`,
  `for (a, b) in expr`, `a..b`, `break`, `continue`.
- `defer { ... }`.
- Closures: `fn(a, b) expr`, `fn(a: int) -> int { ... }`, `own fn(...)`,
  `write fn(...)`; function types `fn(int) -> int`, `write fn`, `own fn`.
- Operators `??`, `%`, unary `-`, `!=`, `!`, `+= -= *= /=`; `!` in
  signatures after the return type; `A | B` in error sets; `'a'` char
  literals; `pair.0` tuple fields.
- `@derive(...)`, `@noalloc`, `@repr(...)`, `@renamed(...)` attributes.
- `todo` expression; `example name for Entity { ... }` declaration.
- `return .Err(e)`, `return .Ok`, `return .Ok(v)`.
- `import name;` qualified module import.

Cases: `tests/diagnostics/surface_forms.mana` with a `.json` listing one
`E_UNSUPPORTED` per new node, proving each parses to its node. Rejected
parses get `tests/reject/grammar_*.mana`.

Gate: `./mana verify` green; the section 0 program of `docs/surface.md`
parses with only `E_UNSUPPORTED` diagnostics.

## Unit 2. Call-site authority and `mut` parameters

Spec: `docs/surface.md` section 1; `docs/pillars.md` Pillar 1.

Owners: `compiler/calls.mana`, `compiler/authority.mana`,
`compiler/intrinsics.mana`, `compiler/model.mana` (`Binding.mutable`).

- A WRITE parameter argument requires the `write` prefix; a missing prefix
  is `E_AUTHORITY` (`E_AUTH` renamed). An OWN argument requires `own` on
  every non-trivial argument, temporaries included. Trivial types pass
  bare; the spelling follows the parameter's instantiated type.
- A `write` or `own` parameter is a mutable binding in the body.
- `own` on a field path stays rejected (`E_MOVE_FIELD`).
- `write self` receiver needs a WRITE-capable place: `mut` binding, `write`
  or `own` parameter, or a field path under one.

Migration step: every call in `compiler/`, `std/`, `examples/`, `tests/`
gains `write` where it passes to a WRITE parameter (`change(write user.age,
user.name)` in `tests/accept/authority.mana`). Update `.err` expectations.

Cases: `tests/reject/write_missing.mana`, `tests/reject/own_temporary.mana`,
`tests/accept/authority.mana` rewritten.

Gate: `./mana verify` on both targets after the migration snapshot.

## Unit 3. Results, `Never`, and derived `Display`

Spec: `docs/surface.md` sections 0 and 9; `docs/compiler-model.md`.

Owners: `compiler/errors.mana`, `compiler/functions.mana`,
`compiler/statements.mana`, `compiler/matching.mana`, `compiler/types.mana`,
`compiler/type_model.mana`, `compiler/aot_stmt.mana`, `std/process.mana`.

- `-> T ! E` is `Result[T, E]`; `! E` alone is `Result[(), E]`. `Result` is a
  real interned type with `.Ok` and `.Err` variants; `match` on it uses
  `.Ok(v)`, `.Ok`, `.Err(e)`.
- `throw` is removed from the grammar; `return .Err(e)` is the only failure
  form. `?` unchanged. `main` may declare a set; the runtime prints the
  `.Err` with `Display` and exits 1.
- Every fallible function, public or private, declares its set
  (`E_ERROR_SET` otherwise).
- `A | B` is a generated enum named by its members, one variant per member;
  `?` wraps into the variant when the callee's set is a subset.
- `Never` is a type; `process.exit` and `panic` return it; it unifies with
  every type in branches and as a tail.
- `@derive(Display)` on an enum or struct generates a `to_str` used by
  `print`, `f` strings, and the `main` error path. Format:
  `OutOfRange(index = 3)`, `Task(title = "x", done = false)`. An enum in an
  error set without the derive is `E_DERIVE`. This generated `to_str` is a
  deviation from Pillar 4's "not by fiat" rule until unit 8 re-expresses it
  as a trait impl; the generated function and its name stay.

Migration: `throw` in `std/io.mana`, `std/fs.mana`, tests, and the compiler
becomes `return .Err(...)`.

Cases: `tests/accept/errors.mana` rewritten; `tests/accept/result_unit.mana`;
`tests/accept/error_union.mana`; `tests/reject/error_set_missing.mana`;
`tests/reject/derive_missing.mana`; `tests/runtime/main_err.mana` (exit 1,
message on stderr).

Gate: `./mana verify`.

## Unit 4. Literals, construction, and expression forms

Spec: `docs/surface.md` sections 0, 4, 9, 13.

Owners: `compiler/expressions.mana`, `compiler/statements.mana`,
`compiler/matching.mana`, `compiler/declarations.mana`, `compiler/numbers.mana`,
`compiler/operators.mana`, `compiler/aot_value.mana`,
`compiler/aot.mana`.

- List literals with element type from elements or expected type.
- `.Variant` shorthand under an expected type, in expressions and patterns;
  positional single-payload variants.
- Field defaults: omitted fields take the default expression, evaluated at
  construction in declaration order.
- `const` with literal and arithmetic evaluation.
- 2-tuples: type, literal, destructuring binding, `(a, b)` patterns.
- `if` and `match` in value position; type unification across branches;
  `Never` branches.
- `??`, `guard ... else { diverge }`, `if let`.
- Compound assignment on WRITE places; `%`, `!=`, `!`, unary `-`; `'a'`
  literals typed `char` or ASCII `u8` by expected type; `W_VAR`.
- Integer literals take the expected type, else `int`; out of range is
  `E_LITERAL`. Overflow and division by zero stay runtime failures.
- `todo` typed by the expected type, lowered to a runtime failure naming
  its span, recorded as a hole fact visible in `mana inspect --json`.

Cases: `tests/accept/literals.mana`, `expression_forms.mana`, `tuples.mana`;
`tests/reject/branch_type.mana`, `literal_range.mana`, `shadow_block.mana`.

Gate: `./mana verify`.

## Unit 5. Methods, indexing, `f` strings, and the `List`/`str` rewrite

Spec: `docs/surface.md` sections 2, 5, 7 (strings part), 12 (`print`).

Owners: `compiler/calls.mana`, `compiler/names.mana`,
`compiler/name_index.mana`, `compiler/resolve_types.mana`,
`compiler/intrinsics.mana`, `std/text.mana`, `std/runtime.c`.

- Inherent `impl` blocks for user types; method lookup on receiver type;
  `self` authority checked as a parameter; method form canonical, qualified
  form `Type.method(recv, ...)` accepted.
- Compiler-provided `impl List[T]` and `impl str` replace `list_*` and
  `text_*` intrinsics with the same C++ backing. Names per
  `docs/library-draft.md`: `len`, `is_empty`, `push`, `pop`, `insert`,
  `remove`, `at`, `position`, `clear`, `slice`, `find`, `starts_with`,
  `ends_with`, `contains`, `replace`, `trim`, `lower`, `upper`, `append`,
  `quote`, `to_int`, `to_float`, `to_str` on numbers.
- `items[i]` and `items[i] = v` lower to bounds-checked element intrinsics
  with the current view-element rule (regions arrive in unit 7).
- `f"..."` lowers to one allocation; each hole calls `to_str` (unit 3's
  derived or builtin).
- `print` and `eprint` variadic over `Display`-capable values, space joined.
- `char` type as a Unicode scalar with `to_str`, `is_digit`, `is_alpha`,
  `is_whitespace`. `chars()` returns `List[char]` until unit 8 makes it
  lazy; that is a recorded temporary deviation with a migration in unit 8.
- `slice` fails at runtime on a non-boundary offset; `split_whitespace`
  and `trim` use Unicode `White_Space`.

Migration: every `list_*` and `text_*` call in the compiler and library.
Script it, then read every diff hunk.

Cases: `tests/accept/methods.mana`, `strings.mana`, `format.mana`;
`tests/runtime/slice_boundary.mana`; `tests/reject/method_authority.mana`.

Gate: `./mana verify`; `examples/stdlib.mana` reads as the "after" program
on `docs/surface.md`.

## Unit 6. Library modules

Spec: `docs/surface.md` section 12; `docs/library-draft.md` module table.

Owners: `compiler/modules.mana`, `std/fs.mana`, `std/process.mana`,
`std/io.mana`, new `std/path.mana`, new `std/time.mana`, `std/runtime.c`.

- `import fs;` binds a module alias; `fs.read(path)` resolves through it.
- Rename `fs_*`, `process_*`, `io_*` to unprefixed functions inside their
  modules. `process.exit -> Never`. Add `process.env`, `process.cwd`,
  `path.*`, `time.now`, `time.sleep`, `Duration`, `Instant`, `io.stdin`,
  `io.stdout`, `io.stderr`, `Reader`, `Writer` as structs with methods.
- `IOError` derives `Display`.

Cases: `tests/accept/modules.mana`, `tests/accept/fs_roundtrip.mana` (writes
under `.mana/tests`), `tests/reject/private_import.mana` kept.

Gate: `./mana verify`.

## Unit 7. Regions, views, loops, and destruction (M2)

Spec: `docs/regions.md` in full; `docs/surface.md` sections 5, 6, 8, 10.

Owners: `compiler/authority.mana` (loans, extent), `compiler/type_intern.mana`
and `compiler/type_model.mana` (region on view types, erasure for the cache
key), `compiler/calls.mana` (loans held by results), `compiler/statements.mana`
(loops, `defer`, drop set), `compiler/ir.mana`, `compiler/aot_stmt.mana`.

- Region as part of the interned type; `ref T`, `write ref T`, `ref(a, b) T`
  resolved against parameter roots and `static`; elision per R2.
- Loans: a live view holds READ or WRITE on its source paths and takes part
  in overlap checking; a temporary result holds its loan for the whole
  enclosing expression. Extent is lexical last use in v1; a view live at a
  loop head is live for the loop.
- Store rule R5 with materialization only into the owned counterpart;
  `E_VIEW_STORE` otherwise. View-typed aggregates per R6.
- `at_mut`, `items[i].field = v`, `for x in write items`.
- `for x in own items` moves the container; loop bindings are fresh per
  iteration; `break`, `continue`; `0..n` over `int`.
- `Drop` as a compiler-known trait with a `drop(write self)` method; `defer`;
  drop set at every exit in the IR, emitted by the C++ backend as explicit
  calls rather than relying on RAII order.
- Error codes `E_REGION_SOURCE`, `E_REGION_ESCAPE`, `E_LOAN_CONFLICT`,
  `E_VIEW_STORE`, each carrying the spans R9 requires.
- `@noalloc` as a signature fact and a requirement on callees; a
  materialization or allocation under it is `E_NOALLOC`.

Cases: every program in `docs/regions.md`, accepted ones in `tests/accept/`
with output, rejected ones in `tests/reject/` with the code in `.err`.
`tests/accept/defer_order.mana`, `tests/runtime/drop_on_err.mana`.

Gate: `./mana verify`; then and only then the `List` and `str` signatures in
`docs/library-draft.md` are marked locked.

## Unit 8. Traits, bounds, inference, and iteration (M3)

Spec: `docs/surface.md` sections 3, 6, 10; `docs/pillars.md` Pillar 4;
`docs/library-draft.md`.

Owners: `compiler/generics.mana`, `compiler/declarations.mana`,
`compiler/resolve_types.mana`, `compiler/calls.mana`, `compiler/type_intern.mana`,
`compiler/names.mana`, new `compiler/traits.mana` if `generics.mana` would
pass 400 lines.

- `trait` declarations with required methods; `impl Trait for Type`; unique
  impl selection; overlap is `E_IMPL_OVERLAP`; coherence: an impl lives in
  the module of the trait or the type.
- Bounds `[T: Eq + Hash]` checked at the generic definition and at each
  instantiation. Unused generic bodies are checked against bounds.
- Type argument inference from argument types and the expected type only;
  ambiguity is `E_INFER` naming the parameter; explicit `[T]` wins.
- `@derive(Eq, Ord, Hash, Display, Copy)` as generated impls; unit 3's
  `Display` becomes one of them. `str` gets real impls.
- `Iterator` trait with `next(write self) -> Option[T]`; `for` over any
  `Iterator`; `List.iter`, `enumerate`, `Range`, lazy `map`, `filter`,
  `to_list`, `count`, `any`, `all`, `fold`; `chars`, `split`, `lines`
  become iterators.
- `Map[K, V]` and `Set[T]` in `alloc` backed by C++ until the native backend.
- `copy(value)` requires `Copy`; resource types do not implement it.

Cases: `tests/accept/generics.mana` and `type_identity.mana` rewritten
without explicit arguments where inference applies; `tests/accept/traits.mana`,
`tests/accept/iterators.mana`, `tests/accept/map_set.mana`,
`tests/reject/bound_missing.mana`, `tests/reject/impl_overlap.mana`,
`tests/reject/infer_ambiguous.mana`.

Gate: `./mana verify`; one compiler operation refactored to a trait and the
fixpoint preserved.

## Unit 9. Closures and function types (M4)

Spec: `docs/surface.md` section 11; `docs/pillars.md` Pillar 4;
`docs/regions.md` R8.

Owners: `compiler/expressions.mana`, `compiler/calls.mana`,
`compiler/authority.mana`, `compiler/aot.mana`,
`compiler/aot_flow.mana`.

- Each closure lowers to a capture struct; captures inferred as READ,
  WRITE, or OWN; the function type records the highest capture authority
  and an effect row; `own fn` callable once (`E_CALL_ONCE`).
- A closure capturing a view is view-typed and not shareable.
- `sort_by_key`, `position`, `map`, `filter` take function-typed parameters.

Cases: `tests/accept/closures.mana`; `tests/reject/closure_twice.mana`,
`closure_capture_write.mana`.

Gate: `./mana verify`.

## Unit 10. Diagnostics schema and cold-read check

Owners: `compiler/diagnostics.mana`, `compiler/driver.mana`, `README.md`.

- `mana check --json` emits `{code, severity, message, file, span:
  {start, end}, related: [{message, span}], fix}` per diagnostic, versioned
  with a top-level `schema` field. `related` carries the R9 spans. `fix` is
  a semantic edit (`{op, entity, ...}`) or `null` with a `no_fix` reason;
  every diagnostic added in units 2 to 9 gets one or the reason. `severity`
  is `error` or `warning`; `W_` codes do not fail `check`.
- `mana holes --json` lists every `todo` with entity and span.
- `example` declarations compile and run under `tests/run.sh` as accept
  cases; `mana inspect --json` lists them as tests reaching their entity.
- One diagnostics case per error category added in units 2 to 9.
- README rewritten: usage shows the section 0 program; the Limits paragraph
  lists what remains (`Map` internals, native backend, workspace).
- Run the cold-read test from `docs/pillars.md` Pillar 10: a model with no
  Mana context, given `docs/surface.md` alone, writes the inventory program
  from the review; compile it; record the diagnostics it hit in the commit.

Gate: `./mana verify`; the cold-read program compiles after at most the
diagnostics it names.

## Order and dependencies

Strictly U0 to U10 in order. U2 through U6 each end with a migration
snapshot. U7 depends on U5's method resolution; U8 on U7 for
`Iterator[ref T]`; U9 on U8 for function-typed bounds.

## What to leave alone

- The backend is the AOT emitter (`compiler/aot*.mana`); this note
  predates M11.
- No workspace process, no persistent ids, no `mana diff`. Those are M10
  onward.
- No async, tasks, or threads. One IO surface is a rule, not a runtime yet.
- No `Shared[T]`, `Weak[T]`, `Arena[T]`.
- No formatter. `./mana check-style` is the only layout gate.
- No changes to `docs/pillars.md` or `docs/surface.md`. If a rule cannot
  be implemented as written, stop, write the conflict under `docs/reviews/`,
  and hand back.

## Reporting

Each unit's commit body carries the `./mana verify` tail on both targets and
the case count. A unit with a failing case is not done; name the case and
why. Never skip a case to make the gate green.
