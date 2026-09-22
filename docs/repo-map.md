# Repository map

Where code lives, which file owns which rule, the commands, and how to read
a diagnostic. This is the page a coding agent reads before touching source.
Style is in [style.md](style.md). Process rules are in `AGENTS.md`.

## Layout

| Path | Contents |
| --- | --- |
| `mana` | POSIX shell launcher: `bootstrap`, `snapshot`, `check-style`, `verify`; everything else forwards to the built compiler |
| `mana.mana` | Compiler entry point; imports every `compiler/` module |
| `compiler/*.mana` | The compiler, one operation per file, at most 400 lines each |
| `std/*.mana` | Bundled library modules |
| `bootstrap/mana-<os>-<arch>.s` | Generated assembly snapshot per target; never edited by hand; exempt from style limits |
| `examples/*.mana` | Runnable programs `verify` executes |
| `tests/accept/` | Programs with expected stdout in `.out` |
| `tests/reject/` | Programs that must fail `check`; `.err` holds substrings the diagnostic must contain |
| `tests/runtime/` | Programs that must fail at run time with exit 1; `.err` as above |
| `tests/diagnostics/` | Programs with the exact `check --json` output in `.json` |
| `tests/run.sh`, `tests/verify.sh` | Case runner and the full verification chain |
| `.mana/` | Build output and caches; disposable except `.mana/ids` once it exists |
| `docs/` | Design pages; reading order in `README.md` |

## Owners

| Responsibility | Owner under `compiler/` unless stated |
| --- | --- |
| Commands and build invocation | `driver.mana`, root `mana` launcher |
| Files, tokens, source locations | `modules.mana`, `lexer.mana`, `source.mana` |
| Syntax and parsing | `syntax.mana`, `parser.mana`, `parse_declarations.mana`, `parse_blocks.mana`, `parse_types.mana`, `parse_strings.mana`, `parse_patterns.mana` |
| Names and declaration headers | `symbols.mana`, `name_index.mana`, `names.mana`, `declarations.mana` |
| Types and generic instances | `type_model.mana`, `type_intern.mana`, `resolve_types.mana`, `types.mana` |
| Specialization | `generics.mana`, `functions.mana` |
| Expressions and control flow | `checker.mana`, `expressions.mana`, `conditions.mana`, `literals.mana`, `statements.mana`, `matching.mana`, `tuples.mana`, `methods.mana`, `method_calls.mana`, `loops.mana` |
| Calls and intrinsic signatures | `calls.mana`, `intrinsics.mana` |
| Authority, loans, moves | `authority.mana`; binding, place, and flow records in `model.mana` |
| Errors and error sets | `errors.mana` |
| Numbers and operators | `numbers.mana`, `operators.mana` |
| Checked representation | `ir.mana`; native output in `aot*.mana` |
| Diagnostics and inspection | `diagnostics.mana`, `inspection.mana`, `inspect_*.mana` |
| Runtime and OS bridge | `std/runtime.c`, `std/*.mana` |
| Repeatable proof | `tests/run.sh`, `tests/verify.sh` |

New behavior extends the owner. Do not add a second parser, checker, type
table, or emitter for a tool; the CLI, editor, and agents consume the same
semantic results.

## Commands

The table below is the one statement of the commands. `README.md` repeats
it verbatim.

| Command | Effect |
| --- | --- |
| `./mana bootstrap` | Assemble `bootstrap/mana-<os>-<arch>.s` with `cc` into `.mana/build/mana` |
| `./mana build mana.mana -o .mana/build/mana` | Rebuild the compiler with Mana into the path `snapshot` reads |
| `./mana build file.mana -o out` | Build a program; `--profile` instruments functions |
| `./mana run file.mana [-- args]` | Build and run |
| `./mana check file.mana [--json]` | Diagnostics only; exit 1 on any error |
| `./mana inspect file.mana --json` | Syntax, types, bindings, IR, spans |
| `./mana emit file.mana -o out` | Write the assembly without linking it |
| `./mana check-style` | Width, indentation, whitespace, and file length over authored files |
| `./mana snapshot` | Regenerate `bootstrap/mana-<os>-<arch>.s` from `.mana/build/mana` |
| `sh tests/run.sh` | Run the conformance cases against `.mana/build/mana` |
| `./mana verify` | The gate: style, bootstrap, three stages, snapshot comparison, examples, cases |

`snapshot` reads whatever binary is at `.mana/build/mana`. Build the new
compiler to that exact path before running it, or the snapshot is stale.

`verify` runs `check-style`, then `bootstrap`, then emits the compiler and
compares it with `bootstrap/mana-<os>-<arch>.s`, builds stage 2 with the
bootstrap and stage 3 with stage 2 and compares their emitted assembly,
runs both examples, and runs `tests/run.sh` with stage 2. A pass prints
`verification passed`.

## New syntax lands in two steps

The checked-in bootstrap must parse `compiler/*.mana` and `std/*.mana`. A
new form is implemented in old syntax first, verified, and snapshotted; then
the compiler, library, examples, and cases migrate to the new form,
verified, and snapshotted again. Two snapshots, two commits.

## Diagnostics

Human form: `file:line:column: CODE: message`. JSON form: an array of
`{code, severity, file, source, start, end, line, column, message}`. `start`
and `end` are byte offsets in the file. Plan unit 10 adds `schema`,
`related` spans, and a `fix` edit or a `no_fix` reason. `W_` codes are
warnings and do not fail `check`.

| Code | Meaning | Owner |
| --- | --- | --- |
| `E_LEX`, `E_PARSE` | Lexical or grammar error | `lexer.mana`, `parser.mana` |
| `E_NAME`, `E_MODULE` | Unknown name; import or privacy error | `names.mana`, `modules.mana` |
| `E_TYPE` | Type mismatch, unknown binding, invalid assignment | `types.mana`, `expressions.mana` |
| `E_CALL` | Arity, argument type, intrinsic misuse | `calls.mana` |
| `E_AUTHORITY` | Authority violation | `authority.mana`, `calls.mana` |
| `E_MATCH` | Non-exhaustive or malformed match | `matching.mana` |
| `E_NUMBER` | Literal range or conversion | `numbers.mana` |
| `E_ERROR`, `E_RETURN`, `E_ENTRY` | Error set, return path, missing `main` | `errors.mana`, `functions.mana` |
| `E_LAYOUT`, `E_IO` | Backend layout; file read failure | `aot_value.mana`, `driver.mana` |
| `E_UNSUPPORTED` | Parsed form the checker does not implement yet (U1) | `checker.mana` |
| `E_MOVE_FIELD` | Move out of a field (U2) | `authority.mana` |
| `E_ERROR_SET`, `E_DERIVE` | Missing error set; missing `Display` derive (U3) | `errors.mana` |
| `E_LITERAL` | Literal out of range for the expected type (U4) | `numbers.mana` |
| `E_REGION_SOURCE`, `E_REGION_ESCAPE`, `E_LOAN_CONFLICT`, `E_VIEW_STORE` | Region rules R1 to R5 (U7) | `authority.mana` |
| `E_NOALLOC` | Allocation under `@noalloc` (U7) | `authority.mana` |
| `E_IMPL_OVERLAP`, `E_INFER` | Overlapping impls; ambiguous inference (U8) | `generics.mana` |
| `E_CALL_ONCE` | Second call of an `own fn` (U9) | `calls.mana` |
| `W_RENAMED` | Call through a `@renamed` alias (M12) | `names.mana` |
| `W_VAR` | `var` binding never assigned or written (U4) | `authority.mana` |

## Adding a case

Put the program in the directory for its kind and add the companion file:
`.out` with exact stdout for `accept`, `.err` with one required substring
per line for `reject` and `runtime`, `.json` with the exact `check --json`
output for `diagnostics`. `tests/run.sh` discovers cases by the companion
file. The programs in `surface.md` section 0 and `regions.md` are cases
verbatim once their unit lands.
