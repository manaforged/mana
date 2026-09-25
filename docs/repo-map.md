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
| `std/*.mana` | Bundled library modules, one singular domain name each; `std/prelude.mana` defines the implicit scope |
| `std/<module>/*.mana` | Private submodules of `std/<module>.mana` (`json/parse`, `toml/parse`, `http/wire`, `regex/parse`, `regex/range`, `cli/help`) |
| `std/os/*.mana` | OS and FFI bindings (`sys`, `net`, `tls`, `sqlite`, `mem`, `bytes`) |
| `std/rt/*.mana`, `std/rt/tgen_*.c` | Runtime support (`io`, `list`, `str`, `text`, `float_parse`, `float_print`, `sort`, `bignum`) and the C runtime leaf |
| `apps/<name>/` | Application corpus, one `mana.toml` project each; `verify` checks every one |
| `bootstrap/mana-<os>-<arch>.s` | Generated assembly snapshot per target; never edited by hand; exempt from style limits |
| `examples/*.mana` | Runnable programs `verify` executes |
| `tests/<kind>/<name>.mana`, `.expect` | Test cases; `.expect` pins exit status, stdout, and stderr exactly |
| `tests/verify.sh` | The full verification chain |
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
| Checked representation | `ir.mana`; native output in `tgen*.mana`, linking in `link.mana` |
| Diagnostics and inspection | `diagnostics.mana`, `inspection.mana`, `inspect_*.mana` |
| Runtime and OS bridge | `std/rt/tgen_rt.c`, `std/rt/tgen_thread.c`, `std/os/*.mana`, `std/rt/*.mana` |
| Repeatable proof | `mana test` (`compiler/test_*.mana`), `tests/verify.sh` |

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
| `./mana init NAME` | Create a project: `mana.toml`, `src/`, `tests/accept/` |
| `./mana build file.mana -o out` | Build a program; with no file, build the nearest `mana.toml` entry |
| `./mana run file.mana [-- args]` | Build and run; with no file, run the project entry |
| `./mana check file.mana [--json]` | Diagnostics only; exit 1 on any error |
| `./mana inspect file.mana --json` | Syntax, types, bindings, IR, spans |
| `./mana emit file.mana -o out` | Write the assembly without linking it |
| `./mana check-style` | Width, indentation, whitespace, and file length over authored files |
| `./mana snapshot` | Regenerate `bootstrap/mana-<os>-<arch>.s` from `.mana/build/mana` |
| `./mana test [filter...]` | Run the test cases, or a project's `tests/`; `--bless` rewrites failing `.expect` files |
| `./mana test --repeat` | Run twice in different orders; a case whose output changes fails as flaky |
| `./mana test --self` | Run `tests/engine/`: known-bad cases the runner must catch for the stated reason |
| `./mana test --spec` | Print the spec sections each case proves and the sections with no case |
| `./mana test --compare a b` | Compare two `.mana/test/digests.txt` files, one per target; any difference fails |
| `./mana test --prove file:from-to` | Swap operators and literals on those lines; each mutant that builds must fail a case |
| `./mana test --expect-fail --with base` | Every selected case must fail with the base compiler |
| `sh tests/gate.sh <base>` | Land gate: verify, fail-first for `fix` commits, mutation of changed lines, bless audit |
| `./mana verify` | The gate: style, bootstrap, three stages, snapshot comparison, examples, cases |

`snapshot` reads whatever binary is at `.mana/build/mana`. Build the new
compiler to that exact path before running it, or the snapshot is stale.

`verify` runs `check-style`, then `bootstrap`, then emits the compiler and
compares it with `bootstrap/mana-<os>-<arch>.s`, builds stage 2 with the
bootstrap and stage 3 with stage 2 and compares their emitted assembly,
runs both examples, and runs `stage2 test`. A pass prints
`verification passed`.

The backend (`compiler/tgen*.mana`) lowers checked IR to arm64 (macOS) and
x86-64 (Linux) assembly with typed layouts: scalars in frame slots, records
and enums inline, strings, lists, and closure environments as refcounted
heap buffers. `tgen_isa.mana` and `tgen_asm.mana` hold the per-target
instructions.

## New syntax lands in two steps

The checked-in bootstrap must parse `compiler/*.mana` and `std/**/*.mana`. A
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
| `E_LAYOUT`, `E_IO` | Recursive inline layout; file read failure | `layouts.mana`, `driver.mana` |
| `E_UNSUPPORTED` | Parsed form the checker does not implement yet (U1) | `checker.mana` |
| `E_MOVE_FIELD` | Move out of a field (U2) | `authority.mana` |
| `E_ERROR_SET`, `E_DERIVE` | Missing error set; missing `Display` derive (U3) | `errors.mana` |
| `E_LITERAL` | Literal out of range for the expected type (U4) | `numbers.mana` |
| `E_REGION_SOURCE`, `E_REGION_ESCAPE`, `E_LOAN_CONFLICT`, `E_VIEW_STORE` | Region rules R1 to R5 (U7) | `authority.mana` |
| `E_NOALLOC` | Allocation under `@noalloc` (U7) | `authority.mana` |
| `E_IMPL_OVERLAP`, `E_INFER` | Overlapping impls; ambiguous inference (U8) | `generics.mana` |
| `E_CALL_ONCE` | Second call of an `own fn` (U9) | `calls.mana` |
| `E_TARGET` | `@link` or `@os` misuse; a call to a foreign fn that `@os` excludes from the build target | `functions.mana`, `tgen_w64.mana` |
| `W_RENAMED` | Call through a `@renamed` alias (M12) | `names.mana` |
| `W_VAR` | `var` binding never assigned or written (U4) | `authority.mana` |

## Adding a case

Put the program in `tests/<kind>/<name>.mana` and write `<name>.expect`:

```text
case: run
spec: surface.md#section
status: 0
--- stdout
exact expected output
--- stderr
```

`case` is `run` (build and execute), `fail` (build, execute, nonzero exit),
`reject` (`check` fails), `diag` (`check --json`), or `holes`. Every section
is compared byte for byte after the checkout path is removed; a missing
section must be empty. A section ending without a newline is written
`--- stdout -n`. Modules a case imports are named `*_support.mana`; any other
`.mana` file without an `.expect` fails the run. Write the expectation from
the spec. `--bless` copies actual output into failing `.expect` files for
review, never as proof. `spec:` names the heading anchor in `spec.md`,
`surface.md`, or `regions.md` the case proves; `internal` is allowed only
for `compiler/` and `tests/engine/` cases. `limit:` sets the run time limit
in seconds (default 10). `tests/engine/` cases also carry `engine:`, the
failure reason the runner must report. The programs in `surface.md` section 0 and `regions.md` are cases
verbatim once their unit lands.

A commit that changes an `.expect` file together with `compiler/` or `std/`
carries a `Bless: <reason>` line. A mutant that no case can kill because it
behaves the same as the original carries a `Survivor: <file>:<line>` line in
the commit that lands it; `tests/gate.sh` rejects any other survivor.
