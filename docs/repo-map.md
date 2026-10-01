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
- `api/std.md`: every public std item with its signature, one per line,
  written by `mana doc`. Review its diff with every std change.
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
| Commands and build invocation | `driver.mana`, `command_line.mana`, `project.mana`, `build.mana`, `runtime.mana` (std file lookup), root `mana` |
| Target ISA, OS, and object format | `target.mana` |
| Files, tokens, source locations | `modules.mana`, `lexer.mana`, `source.mana`, `span_index.mana`, `identifiers.mana`, `symbols.mana` |
| Keywords (lexer, parser, names, formatter) | `keywords.mana` |
| Syntax tree and parsing | `model.mana`, `syntax.mana`, `parser.mana`, `parse_*.mana`, `synth.mana` (generated nodes) |
| Names, exports, declaration headers | `name_index.mana`, `names.mana`, `declarations.mana`, `exports.mana`, `builtin_types.mana` |
| Attributes (`@lang`, `@noalloc`, `@os`, and others) | `attributes.mana` |
| Types and type interning | `types.mana`, `type_model.mana`, `type_intern.mana`, `type_walk.mana`, `type_display.mana`, `resolve_types.mana`, `sequence_types.mana`, `scalars.mana`, `owners.mana`, `poison.mana` |
| Generics, substitution, inference | `generics.mana`, `substitution.mana`, `const_generics.mana`, `method_generics.mana`, `infer.mana`, `infer_error.mana`, `bound_slots.mana` |
| Functions and function values | `functions.mana`, `fn_values.mana`, `closures.mana`, `captures.mana` |
| Traits, impls, lang items | `traits.mana`, `impl_checks.mana`, `trait_calls.mana`, `builtin_traits.mana`, `compare_traits.mana`, `protocols.mana`, `lang_items.mana` |
| Derives and generated impls | `derive_traits.mana`, `derive_variants.mana`, `display_attribute.mana`, `displays.mana`, `cli_derive.mana` |
| Expressions and control flow | `checker.mana`, `expressions.mana`, `expected.mana`, `statements.mana`, `conditions.mana`, `bindings.mana`, `value_blocks.mana`, `construct.mana`, `tuples.mana`, `index_access.mana`, `materialize.mana` |
| Patterns and `match` | `matching.mana`, `patterns.mana`, `nested_patterns.mana` |
| Methods and loops | `methods.mana`, `method_calls.mana`, `method_lookup.mana`, `receivers.mana`, `loops.mana`, `for_loop.mana`, `for_pairs.mana` |
| Calls and intrinsic signatures | `calls.mana`, `call_checks.mana`, `intrinsics.mana`, `intrinsic_kind.mana`, `pointer_intrinsics.mana` |
| Place paths and overlap | `places.mana` |
| Loans | `loans.mana`, `deferred_loans.mana` |
| Authority and moves | `authority.mana`, `field_moves.mana`, `origin.mana` |
| Drops and scope release | `drops.mana`, `scope_drops.mana` |
| Regions, views, slices | `return_region.mana`, `return_values.mana`, `view_types.mana`, `view_stores.mana`, `slices.mana`, `slice_returns.mana` |
| Thread boundaries | `sendable.mana` |
| Unsafe operations | `unsafe_context.mana` |
| Allocation checks and report | `noalloc.mana`, `alloc_report.mana` |
| Record layout order | `layouts.mana` |
| Canonical formatting (`mana fmt`) | `format.mana`, `format_*.mana` |
| Errors and error sets | `errors.mana`, `error_from.mana` |
| Numbers, literals, operators | `numbers.mana`, `literals.mana`, `operators.mana`, `operator_kind.mana` |
| Checked representation | `ir.mana` |
| Code generation state and lowering | `tgen.mana`, `tgen_fn.mana`, `tgen_stmt.mana`, `tgen_expr.mana`, `tgen_flow.mana`, `tgen_call.mana`, `tgen_clos.mana`, `tgen_keep.mana`, `tgen_inline.mana`, `tgen_own.mana`, `tgen_list.mana`, `tgen_text.mana`, `tgen_show.mana`, `tgen_lit.mana`, `tgen_imm.mana`, `tgen_ops.mana`, `tgen_ops_x64.mana`, `tgen_isa.mana` |
| Intrinsic lowering and CPU features | `tgen_intr.mana`, `tgen_seq.mana`, `tgen_scan.mana`, `tgen_pointer.mana`, `tgen_aes.mana`, `tgen_routines.mana`, `tgen_probe.mana` |
| Stack frames and slots | `tgen_frame.mana`, `tgen_slots.mana`, `tgen_loc.mana`, `tgen_webs.mana` (value ownership webs) |
| Registers, condition codes, call convention, binary operators | `tgen_reg.mana`, `tgen_gpr.mana`, `tgen_cond.mana`, `tgen_conv.mana`, `tgen_binop.mana` |
| Typed instructions and operands for backend passes | `tgen_ins.mana`, `tgen_operand.mana`, `tgen_op.mana`, `tgen_mnemonic.mana`, `tgen_directive.mana` |
| Per-ISA load and store selection | `tgen_x64.mana`, `tgen_a64.mana` |
| Peephole, folding, register promotion | `tgen_peep.mana`, `tgen_fold.mana`, `tgen_promote.mana`, `tgen_lines.mana` (access analysis) |
| Assembly output, entry, data pool | `tgen_asm.mana`, `tgen_emit.mana`, `tgen_entry.mana`, `tgen_pool.mana`, `tgen_w64.mana` (Windows imports) |
| Runtime symbol table | `tgen_rt.mana` |
| Operand text parser | `tgen_parse.mana` |
| Assembler and byte encoding | `asm*.mana` (x86-64, shared driver), `a64_*.mana` (arm64) |
| Object files and linking | `elf.mana`, `obj.mana` (ELF object), `elf_so.mana` (shared library reader), `elf_dyn.mana`, `elf_plan.mana`, `elf_layout.mana`, `elf_image.mana` (ELF executable), `macho.mana`, `macho_layout.mana`, `macho_link.mana`, `macho_image.mana`, `macho_sign.mana` (Mach-O executable and ad-hoc signature), `pe.mana`, `pe_link.mana` (PE), `link.mana` |
| Diagnostics and warnings | `diagnostics.mana`, `warnings.mana` |
| Inspection output | `inspection.mana`, `inspect_*.mana` |
| Repeatable proof | `test_*.mana`, `type_intern_test.mana`, `tests/verify.sh` |
| Prelude and core types | `std/prelude.mana`, `std/option.mana`, `std/result.mana`, `std/cmp.mana`, `std/hash.mana`, `std/iter.mana`, `std/int.mana`, `std/uint.mana`, `std/char.mana` |
| Collections, slices, text | `std/list.mana`, `std/map.mana`, `std/slice.mana`, `std/str.mana`, `std/utf8.mana`, `std/encoding.mana` |
| Files, paths, processes, time, logging | `std/fs.mana`, `std/path.mana`, `std/io.mana`, `std/process.mana`, `std/time.mana`, `std/log.mana` |
| Threads and synchronization | `std/thread.mana`, `std/sync.mana` |
| Command-line parsing | `std/cli.mana`, `std/cli/*` |
| Networking, HTTP, URLs | `std/net.mana`, `std/http.mana`, `std/http/*`, `std/url.mana` |
| Shared parser state for `json` and `toml` | `std/cursor.mana`, `std/document.mana` |
| JSON, TOML, regular expressions | `std/json.mana`, `std/json/*`, `std/toml.mana`, `std/toml/*`, `std/regex.mana`, `std/regex/*` |
| SQLite bindings | `std/sqlite.mana`, `std/os/sqlite.mana` |
| Deflate compression | `std/compress.mana`, `std/compress/*` |
| Cryptography | `std/crypto/*` |
| TLS and X.509 | `std/tls.mana`, `std/tls/*` |
| OS layer (C ABI, heap, sockets, threads, file open flags in `open_mode.mana`, trust store) | `std/os/*` except `std/os/sqlite.mana`; platform files in `std/os/mac/os/*` and `std/os/win/os/*` |
| Runtime (start, panic, cells, text, floats, pools, sort) | `std/rt/*` except `std/rt/stats.mana` |
| Runtime allocation statistics | `std/rt/stats.mana` |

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
- `./mana add GIT_URL [--name NAME] [--rev REV]`: add a Git dependency to
  `mana.toml` and pin its commit in `mana.lock`. A build clones each
  dependency into `.mana/deps/NAME`, checks out the locked commit, and adds
  the dependency's source directory to the module search path; a missing
  lock entry resolves the branch, tag, or default branch and is written back.
- `./mana run file.mana [-- args]`: build and run; with no file, run the
  project entry.
- `./mana check file.mana [--json]`: diagnostics only; exit 1 on any
  error.
- `./mana holes file.mana [--json]`: list `todo` holes.
- `./mana allocs file.mana`: list the allocation sites in user files.
- `./mana inspect file.mana --json`: syntax, types, bindings, IR, spans.
- `./mana emit file.mana -o out`: write the assembly without linking it.
  `--object` writes a relocatable ELF object `out.o` instead.
- `./mana fmt file.mana [--check]`: format in place; `--check` only
  reports.
- `./mana doc [--check] [-o dir] [--callers path]...`: type-check the
  `example` declarations in `examples/std/`, write one Markdown page per
  public std module to `.mana/doc` or `dir`, write `api/std.md`, and
  print the surface counts and the lints. `--check` writes nothing to
  `api/` and fails when a public item has no example, an example names no
  public item, `api/std.md` is stale, or a `deny` lint reports.
- The lints of `mana doc`: `forwarder` (deny: a public function that only
  calls another public item with its own parameters), `split-owner` (deny:
  one type with methods in several modules), `uncalled` (warn: a public
  function with no caller outside its module and its examples), and the
  note `same-signature` (items of one owner with one signature). `uncalled`
  runs only with `--callers`, which names the programs and project
  directories that count as callers, such as
  `--callers mana.mana --callers apps/bookmarks`.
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
3. Run `fmt --check` on every authored file outside `tests/` and
   `bootstrap/`.
4. Emit the compiler and compare it with `bootstrap/mana-<os>-<arch>.s`.
5. Build stage 2 with the bootstrap and stage 3 with stage 2, then compare
   the executables. On Linux, compare the owned assembler's `.text` with
   `as`.
6. Run the examples.
7. Check every std module on each target, run `stage2 doc --check`, and
   run `tests/doc.sh` on a copy of std with a planted item for each lint,
   and run `tests/inspect.sh`, which fails when `inspect --json` on a
   program that imports `fs` takes more than 30 seconds, and
   `tests/tls12.sh`, which completes TLS 1.2 handshakes with
   `openssl s_server` when OpenSSL is installed, and `tests/memory.sh`,
   which runs memory-sensitive cases under Guard Malloc on macOS.
8. Check the apps.
9. Add a Git dependency and check that `mana.lock` pins it.
10. Run `stage2 test`.

A pass prints `verification passed`.

## Environment

The compiler finds `std/` in `MANA_HOME` when it is set. Otherwise it
looks next to its own executable and in the two directories above it, so an
unpacked release archive runs from any directory. The root `mana`
script sets `MANA_HOME` to the checkout.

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
| `E_LEX` | Lexical error | `lexer.mana` |
| `E_PARSE` | Grammar error | `parser.mana` |
| `E_NAME` | Unknown or duplicate name, unknown binding | `names.mana` |
| `E_MODULE` | Import or privacy error | `modules.mana` |
| `E_TYPE` | Type mismatch, invalid assignment | `expressions.mana` |
| `E_CALL` | Arity, argument type, intrinsic misuse | `calls.mana` |
| `E_CALL_ONCE` | Second call of an `own fn` | `closures.mana` |
| `E_AUTHORITY` | Authority violation | `authority.mana` |
| `E_MATCH` | Non-exhaustive or malformed match | `matching.mana` |
| `E_NUMBER` | Literal range, conversion, constant overflow | `numbers.mana` |
| `E_FORMAT` | Format spec in an f-string hole | `parse_strings.mana` |
| `E_ERROR` | Error type rules | `errors.mana` |
| `E_ERROR_SET` | Error set rules | `errors.mana` |
| `E_RETURN` | Missing or invalid return path | `functions.mana` |
| `E_ENTRY` | Missing or invalid `main` | `declarations.mana` |
| `E_LAYOUT` | Recursive inline layout | `layouts.mana` |
| `E_IO` | File read failure | `driver.mana` |
| `E_UNSUPPORTED` | Parsed form the checker does not implement | `checker.mana` |
| `E_MOVE` | Use after move | `authority.mana` |
| `E_MOVE_FIELD` | Invalid field move | `field_moves.mana` |
| `E_DERIVE` | Invalid derive target | `derive_traits.mana` |
| `E_LITERAL` | Character literal that does not fit `u8` | `literals.mana` |
| `E_REGION_SOURCE` | Returned view has no valid source region | `return_region.mana` |
| `E_REGION_ESCAPE` | View escapes its source region | `return_region.mana` |
| `E_LOAN_CONFLICT` | Conflicting loans on one place | `deferred_loans.mana` |
| `E_VIEW_STORE` | View stored into a longer-lived place | `view_stores.mana` |
| `E_NOALLOC` | Allocation under `@noalloc` | `noalloc.mana` |
| `E_IMPL` | Impl signature or missing method | `impl_checks.mana` |
| `E_IMPL_OVERLAP` | Two applicable impls | `traits.mana` |
| `E_INFER` | Ambiguous inference | `infer.mana` |
| `E_TARGET` | `@link` or `@os` misuse; call excluded by `@os` | `functions.mana` |
| `E_UNSAFE` | Unsafe operation outside `unsafe` | `unsafe_context.mana` |
| `E_SEND` | Non-`Send` value at a thread boundary | `sendable.mana` |
| `E_LANG` | Lang item misuse | `lang_items.mana` |
| `E_BOUND` | Trait bound not met | `traits.mana` |
| `W_VAR` | `var` binding never assigned or written | `checker.mana` |
| `W_UNUSED` | Unused binding in a user file | `warnings.mana` |
| `W_SHADOW` | Local or parameter shadows a type, trait, or import | `warnings.mana` |
| `W_IMPORT` | Unused import in a user file | `warnings.mana` |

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
