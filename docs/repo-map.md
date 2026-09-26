# Repository map

Where code lives, which file owns which rule, the commands, and how to read
a diagnostic. This is the page a coding agent reads before touching source.
Style is in [style.md](style.md). Process rules are in `AGENTS.md`.

## Layout

- `mana`: POSIX shell launcher for `bootstrap`, `snapshot`, `check-style`,
  `bench`, and `verify`; every other command forwards to the built
  compiler.
- `mana.mana`: compiler entry point; imports every `compiler/` module.
- `compiler/*.mana`: the compiler, one operation per file, at most 400
  lines each.
- `std/*.mana`: bundled library modules, one singular domain name each.
  `std/prelude.mana` defines the implicit scope.
- `std/<module>/*.mana`: submodules of `std/<module>.mana`: `json/parse`,
  `toml/parse`, `http/wire`, `regex/parse`, `regex/range`, `cli/help`,
  the `compress/` deflate modules, and the `tls/` modules.
- `std/crypto/*.mana`: the public `crypto` namespace, one primitive per
  module.
- `std/os/*.mana`: OS and FFI bindings, one binding per file.
- `std/os/<variant>/`: per-target files that mirror `std/`, such as
  `std/os/win/os/path.mana`. `win` is the Windows variant and `mac` the
  macOS variant. The rule is in [spec.md](spec.md), section 10.
- `std/rt/*.mana`: the runtime in Mana; OS primitives it calls are in
  `std/os/{sys,args,thread,platform}.mana` and their `win` and `mac`
  variants.
- `apps/<name>/`: application corpus, one `mana.toml` project each;
  `verify` checks every one.
- `bench/*.mana`: the programs `mana bench` builds and runs.
- `bootstrap/mana-<os>-<arch>.s`: generated assembly snapshot per target.
  Never edited by hand; exempt from style limits.
- `examples/*.mana`: runnable programs that `verify` executes.
- `tests/<kind>/<name>.mana` and `.expect`: test cases; `.expect` pins
  exit status, stdout, and stderr exactly.
- `tests/verify.sh`: the full verification chain. `tests/gate.sh`: the
  merge gate.
- `.mana/`: build output, caches, and local scripts; disposable except
  `.mana/ids` once it exists.
- `docs/`: design pages; the authority table is in `README.md`.

## Owners

| Responsibility | Owner under `compiler/` unless stated |
| --- | --- |
| Commands and build invocation | `driver.mana`, `command_line.mana`, `project.mana`, `build.mana`, root `mana` |
| Files, tokens, source locations | `modules.mana`, `lexer.mana`, `source.mana`, `span_index.mana` |
| Keywords (lexer, parser, names, formatter) | `keywords.mana` |
| Syntax and parsing | `syntax.mana`, `parser.mana`, `parse_*.mana` |
| Names and declaration headers | `name_index.mana`, `names.mana`, `declarations.mana` |
| Attributes (`@lang`, `@noalloc`, `@os`, and others) | `attributes.mana` |
| Types and generic instances | `types.mana`, `type_model.mana`, `type_walk.mana`, `generics.mana`, `functions.mana`, `infer.mana` |
| Traits, impls, derives, lang items | `traits.mana`, `derive_traits.mana`, `lang_items.mana` |
| Expressions and control flow | `checker.mana`, `expressions.mana`, `statements.mana`, `conditions.mana` |
| Methods and loops | `methods.mana`, `method_calls.mana`, `loops.mana`, `for_loop.mana` |
| Calls and intrinsic signatures | `calls.mana`, `call_checks.mana`, `intrinsics.mana`, `intrinsic_kind.mana` |
| Place paths and overlap | `places.mana` |
| Loans | `loans.mana`, `deferred_loans.mana` |
| Authority and moves | `authority.mana`, `field_moves.mana`, `origin.mana` |
| Regions and views | `return_region.mana`, `view_types.mana`, `view_stores.mana` |
| Thread boundaries | `sendable.mana` |
| Canonical formatting (`mana fmt`) | `format.mana`, `format_*.mana` |
| Errors and error sets | `errors.mana`, `error_from.mana` |
| Numbers, literals, operators | `numbers.mana`, `literals.mana`, `operators.mana`, `operator_kind.mana` |
| Checked representation | `ir.mana` |
| Native code generation | `tgen*.mana` |
| Registers, condition codes, call convention, binary operators | `tgen_reg.mana`, `tgen_gpr.mana`, `tgen_cond.mana`, `tgen_conv.mana`, `tgen_binop.mana` |
| Typed instructions and operands for backend passes | `tgen_ins.mana`, `tgen_operand.mana`, `tgen_op.mana` |
| Operand text parser | `tgen_parse.mana` |
| Assembler and byte encoding | `asm*.mana`, `asm_bytes.mana` |
| Object files and linking | `obj.mana` (ELF), `pe.mana`, `pe_link.mana` (PE), `link.mana` |
| Diagnostics and inspection | `diagnostics.mana`, `inspection.mana`, `inspect_*.mana` |
| Runtime cells and text | `std/rt/cells.mana`, `std/rt/text.mana`, `std/rt/` |
| OS bridge | `std/os/`: `ffi.mana` (C strings), `errno.mana` (error kinds), `bytes.mana` (byte buffers), `heap.mana` (C allocator), `socket_abi.mana` (socket constants) |
| Shared parser state for `json` and `toml` | `std/cursor.mana`, `std/document.mana` |
| Repeatable proof | `test_*.mana`, `tests/verify.sh` |

New behavior extends the owner. Do not add a second parser, checker, type
table, or emitter for a tool; the CLI, editor, and agents consume the same
semantic results.

## Commands

This is the full command list.

- `./mana bootstrap`: assemble and link `bootstrap/mana-<os>-<arch>.s`
  with `cc` into `.mana/build/mana`.
- `./mana build mana.mana -o .mana/build/mana`: rebuild the compiler with
  Mana into the path `snapshot` reads.
- `./mana init NAME`: create a project with `mana.toml`, `src/`, and
  `tests/accept/`.
- `./mana build file.mana -o out`: build a program; with no file, build the
  nearest `mana.toml` entry. `--target` selects the target.
- `./mana run file.mana [-- args]`: build and run; with no file, run the
  project entry.
- `./mana check file.mana [--json]`: diagnostics only; exit 1 on any
  error.
- `./mana holes file.mana [--json]`: list `todo` holes.
- `./mana allocs file.mana`: list the allocation sites in user files.
- `./mana inspect file.mana --json`: syntax, types, bindings, IR, spans.
- `./mana emit file.mana -o out`: write the assembly without linking it.
- `./mana fmt file.mana [--check]`: format in place; `--check` only
  reports.
- `./mana bench`: build and run every program in `bench/`.
- `./mana check-style`: width, indentation, whitespace, and file length
  over authored files.
- `./mana snapshot`: regenerate `bootstrap/mana-<os>-<arch>.s` from
  `.mana/build/mana`.
- `./mana test [filter...]`: run the test cases, or a project's `tests/`.
  `--bless` rewrites failing `.expect` files.
- `./mana test --repeat`: run twice in different orders; a case whose
  output changes fails as flaky.
- `./mana test --self`: run `tests/engine/`, known-bad cases the runner
  must catch for the stated reason.
- `./mana test --spec`: print the spec sections each case proves and the
  sections with no case.
- `./mana test --compare a b`: compare two `.mana/test/digests.txt` files,
  one per target; any difference fails.
- `./mana test --prove file:from-to`: swap operators and literals on those
  lines; each mutant that builds must fail a case.
- `./mana test --expect-fail --with base`: every selected case must fail
  with the base compiler.
- `sh tests/gate.sh <base>`: merge gate: verify, fail-first for `fix`
  commits, mutation of changed lines, bless audit.
- `./mana verify`: the gate: style, bootstrap, three stages, snapshot
  comparison, examples, cases.

`snapshot` reads whatever binary is at `.mana/build/mana`. Build the new
compiler to that exact path before running it, or the snapshot is stale.

`verify` runs these steps in order:

1. Run `check-style`.
2. Run `bootstrap`.
3. Emit the compiler and compare it with `bootstrap/mana-<os>-<arch>.s`.
4. Build stage 2 with the bootstrap and stage 3 with stage 2, then compare
   their object files.
5. Run the examples.
6. Check the apps.
7. Run `stage2 test`.

A pass prints `verification passed`.

## Environment

`MANA_STATS=1` makes a Mana program print `mana stats: allocs=N frees=N
live=N` to stderr at exit. `MANA_STATS=live` prints only
`mana stats: live=N`, which is the same on every OS
(`std/rt/stats.mana`).

The backend (`compiler/tgen*.mana`) lowers checked IR to arm64 (macOS) and
x86-64 (Linux) assembly with typed layouts: scalars in frame slots, records
and enums inline, strings, lists, and closure environments as refcounted
heap buffers. `tgen_isa.mana`, `tgen_asm.mana`, and `tgen_entry.mana` hold the
per-target instructions.

## New syntax lands in two steps

The checked-in bootstrap must parse `compiler/*.mana` and `std/**/*.mana`.
Each new form takes two snapshots and two commits:

1. Implement the new form in old syntax.
2. Run `./mana verify`, run `./mana snapshot`, and commit.
3. Migrate the compiler, library, examples, and cases to the new form.
4. Run `./mana verify`, run `./mana snapshot`, and commit.

## Diagnostics

Human form: `file:line:column: CODE: message`. JSON form: an array of
`{code, severity, file, source, start, end, line, column, message, related,
fix}`. `start` and `end` are byte offsets in the file. `W_` codes are
warnings and do not fail `check`.

| Code | Meaning | Owner |
| --- | --- | --- |
| `E_LEX`, `E_PARSE` | Lexical or grammar error | `lexer.mana`, `parser.mana` |
| `E_NAME`, `E_MODULE` | Unknown name; import or privacy error | `names.mana`, `modules.mana` |
| `E_TYPE` | Type mismatch, unknown binding, invalid assignment | `expressions.mana` |
| `E_CALL` | Arity, argument type, intrinsic misuse | `calls.mana` |
| `E_AUTHORITY` | Authority violation | `authority.mana`, `calls.mana` |
| `E_MATCH` | Non-exhaustive or malformed match | `matching.mana` |
| `E_NUMBER` | Literal range, conversion, constant overflow | `numbers.mana` |
| `E_LITERAL` | Character literal that does not fit `u8` | `literals.mana` |
| `E_FORMAT` | Format spec in an f-string hole | `parse_strings.mana` |
| `E_ERROR`, `E_ERROR_SET` | Error set rules | `errors.mana` |
| `E_RETURN`, `E_ENTRY` | Return path; missing `main` | `functions.mana` |
| `E_LAYOUT`, `E_IO` | Recursive inline layout; file read failure | `layouts.mana`, `driver.mana` |
| `E_UNSUPPORTED` | Parsed form the checker does not implement | `checker.mana` |
| `E_MOVE`, `E_MOVE_FIELD` | Use after move; field move | `diagnostics.mana`, `field_moves.mana` |
| `E_LOAN`, `E_LOAN_CONFLICT` | Loan rules | `diagnostics.mana`, `deferred_loans.mana` |
| `E_REGION*`, `E_VIEW*` | Region rules R1 to R9 | `return_region.mana`, `construct.mana` |
| `E_NOALLOC` | Allocation under `@noalloc` | `noalloc.mana` |
| `E_BOUND`, `E_IMPL` | Bound not met; impl signature | `traits.mana` |
| `E_IMPL_OVERLAP` | Two applicable impls | `traits.mana` |
| `E_INFER` | Ambiguous inference | `infer.mana` |
| `E_DERIVE`, `E_LANG` | Derive target; lang item misuse | `lang_items.mana` |
| `E_CALL_ONCE` | Second call of an `own fn` | `closures.mana` |
| `E_UNSAFE` | Unsafe operation outside `unsafe` | `unsafe_context.mana` |
| `E_SEND` | Non-`Send` value at a thread boundary | `sendable.mana` |
| `E_TARGET` | `@link` or `@os` misuse; call excluded by `@os` | `functions.mana` |
| `W_VAR` | `var` binding never assigned or written | `checker.mana` |
| `W_UNUSED`, `W_IMPORT` | Unused binding or import in a user file | `warnings.mana` |
| `W_SHADOW` | Local or parameter shadows a type, trait, or import | `warnings.mana` |
| `W_RENAMED` | Call through a `@renamed` alias; planned for M12 | none yet |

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
review, never as proof.

`spec:` names a `##` heading anchor in `spec.md`, `surface.md`, or
`regions.md` that the case proves (`compiler/test_spec.mana` builds the
anchors); `internal` is allowed only for `compiler/` and `tests/engine/`
cases. Renaming one of those headings breaks every case that cites it.
`limit:` sets the run time limit in seconds (default 10). `tests/engine/`
cases also carry `engine:`, the failure reason the runner must report.
`env: NAME=value` sets one environment variable for the program run of a
`run` or `fail` case; repeat the line for more variables.
`target: linux`, `macos`, or `windows` runs the case only when `mana test`
was built for that target; repeat the line to allow more targets. On any
other host the case counts as skipped, never as passed.

A commit that changes an `.expect` file together with `compiler/` or `std/`
carries a `Bless: <reason>` line. A mutant that no case can kill because it
behaves the same as the original carries a `Survivor: <file>:<line>` line in
the commit that lands it; `tests/gate.sh` rejects any other survivor.
