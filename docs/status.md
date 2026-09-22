# Status

What the compiler does today, what it does not, and the evidence. This page
is a statement about the current tree, not about the design. When this page
and a design page disagree, the design page describes the target and this
page describes the gap. Baseline: commit `c3e0fbb`, 2026-09-21. Units 1 to
10 of `docs/implementation-plan.md` and the M11 AOT backend have landed.

## What exists

| Area | Implemented | Main limitation |
| --- | --- | --- |
| Compiler host | Compiler written in Mana; generated assembly bootstrap per target | Requires `cc` for `std/runtime.c` |
| Source model | Interned spellings, file IDs, byte spans | Comments are discarded by the lexer |
| Syntax | The full locked surface: `f` strings, closures, `for`, `guard`, `if let`, attributes | No formatter |
| Semantics | Checked IR; type, declaration, field, and binding IDs | IDs last one compilation |
| Types | `bool`, `str`, `int` as `i64`, i8 to i32, u8 to u64, f32, f64, `char`, `Never`, tuples, `()` | No arrays, slices, pointers |
| Aggregates | Structs, payload enums, tuples, field defaults, exhaustive `match`, `impl` blocks | — |
| Ownership | READ, WRITE, OWN spelled `write`/`own` at call sites; regions on view types; loans | Extent is lexical; R5 materialization partial |
| Control flow | `if`/`match` in value position, `while`, `for` over lists, ranges, and `Map`/`Set`, `break`, `continue`, `defer` | `for` over collections is read-only |
| Errors | `Result[T, E]`, `.Ok`/`.Err`, `?`, declared sets, `A | B` unions, `Never`, `Option[T]` | — |
| Methods | Inherent and trait methods, generic impls, `m[k]` indexing, compound assignment | `Map`/`Set` dispatch is name-based |
| Generics | Bounds `[T: Eq + Hash]`, inference, `trait`, `impl Trait for Type`, `@derive` | Inference from arguments and expected type only |
| Iteration | `Iterator` trait, `for` desugars to indexed loops, lazy adapters | — |
| Modules | One file per module, selected imports, aliases, privacy, implicit `std/map.mana` scope | No package manifest |
| Diagnostics | Codes and spans; `related`, `fix`, and severity (`W_` warns) in human and JSON output | Recovery incomplete |
| Inspection | Syntax, IR, types, bindings, signatures, copies; `mana holes` | No query protocol |
| Backend | AOT native assembly via `as` + `ld` (arm64, x86-64) | Runtime leaf is C (`std/runtime.c`) |
| Profiling | `MANA_STATS` alloc/COW counters, `--profile` per-function table, `profile_stats()` | stderr report only, no query integration |
| Verification | Bootstrap fixpoint, examples, 102 tracked cases | No fuzzing |

The bundled library is eleven modules with unprefixed functions: `text`,
`fs`, `process`, `io`, `option`, `path`, `time`, `sys`, `map`, and
`profile`, over the C leaf in `std/runtime.c`. `Map[K, V]` and `Set[T]` are
written in Mana in `std/map.mana` (bucket-chained lists, insertion order,
`Hash` and `Eq` traits) and are in scope without an import. Lists remain
compiler intrinsics behind method syntax (`len`, `push`, `at`, `[i]`).

## Boundaries that remain

- `Map()`/`Set()` construction, `m[k]` indexing, and `for` dispatch on the
  spelled type name; a user type named `Map` or `Set` is intercepted.
- `for` over `Map`/`Set` reads the `keys`/`values`/`items` fields by name
  and never calls `iter()`; `for (k, v) in m` binds read-only views.
- `Option[write ref T]` write-through is unsupported for scalar values;
  `at_mut` works for record values.
- No bitwise operators; `str.hash` emulates byte xor with `xor8` in
  `std/map.mana`.
- A WRITE parameter for a struct grants access to the whole struct. Disjoint
  fields can be passed separately.
- Non-trivial list elements are views and need `copy` to retain. The
  materialization rule in `regions.md` R5 is not fully implemented.
- Branches join move state. Loops reject moves of outer bindings. View
  extent is lexical.
- Parser recovery reaches declaration boundaries. Header, import, and
  lexical failures can still stop early.
- Copy facts contain `may_allocate` and do not enumerate every allocation.
- Every invocation rebuilds the frontend model. No cache persists.

## Diagnostics today

Human form is `file:line:column: CODE: message`. JSON form is one array of
objects with `code`, `severity`, `file`, `source`, `start`, `end`, `line`,
`column`, `message`, `related`, and `fix`. `W_` codes warn without failing
`check`.

Current codes: `E_LEX`, `E_PARSE`, `E_UNSUPPORTED`, `E_NAME`, `E_MODULE`,
`E_TYPE`, `E_CALL`, `E_CALL_ONCE`, `E_AUTHORITY`, `E_MATCH`, `E_NUMBER`,
`E_LITERAL`, `E_ERROR`, `E_ERROR_SET`, `E_RETURN`, `E_ENTRY`, `E_LAYOUT`,
`E_IO`, `E_MOVE`, `E_MOVE_FIELD`, `E_LOAN`, `E_LOAN_CONFLICT`, `E_REGION`,
`E_REGION_SOURCE`, `E_REGION_ESCAPE`, `E_VIEW`, `E_VIEW_STORE`, `E_NOALLOC`,
`E_BOUND`, `E_IMPL`, `E_IMPL_OVERLAP`, `E_INFER`, `E_DERIVE`, `E_UNSAFE`,
`W_VAR`.

## Evidence

`./mana verify` passed on macOS ARM64 and Linux x86-64 on 2026-09-21 at
`c3e0fbb`. It rebuilt the compiler stages, matched the emitted assembly
snapshot and the stage fixpoint, ran the examples, and passed 102 cases:

| Kind | Files | Location |
| --- | ---: | --- |
| Accepted programs with output | 42 | `tests/accept/` |
| Rejected programs | 41 | `tests/reject/` |
| Runtime failures | 10 | `tests/runtime/` |
| Exact structured diagnostics | 10 | `tests/diagnostics/` |
| Interner and index unit | 1 | `compiler/type_intern_test.mana` |

The cold-read program `tests/accept/cold_read.mana` is in the corpus. These
results are a baseline, not a soundness proof, API coverage, or a speed
result.
