# Repository map

This page is the maintainer's map of the Mana repository. It tells you
where code lives, which file owns each rule, which commands you'll run,
and how to read a diagnostic. Read it before you change source.

Source style is in [style.md](style.md), and process rules are in
`AGENTS.md`.

## Layout

| Path | Contents |
| --- | --- |
| `mana` | POSIX shell launcher for `bootstrap`, `snapshot`, `check-style`, `bench`, and `verify`. Every other command forwards to the built compiler. |
| `mana.mana` | Compiler entry point. Imports every `compiler/` module. |
| `compiler/*.mana` | The compiler. One operation per file, at most 400 lines each. |
| `std/*.mana` | Bundled library modules, one singular domain name each. `std/prelude.mana` defines the implicit scope. |
| `std/<module>/*.mana` | Submodules of `std/<module>.mana`: `json/parse`, `toml/parse`, `http/wire`, `regex/parse`, `regex/range`, `cli/help`, the `compress/` deflate modules, and the `tls/` modules. |
| `std/crypto/*.mana` | The public `crypto` namespace, one primitive per module. |
| `std/os/*.mana` | OS and FFI bindings, one binding per file. |
| `std/os/<variant>/` | Per-target files that mirror `std/`, such as `std/os/win/os/path.mana`. `win` is the Windows variant and `mac` the macOS variant. The rule is in [spec.md](spec.md), section 10. |
| `std/rt/*.mana` | The runtime in Mana. The OS primitives it calls are in `std/os/{sys,args,thread,platform}.mana` and their `win` and `mac` variants. |
| `apps/<name>/` | Application corpus, one `mana.toml` project each. `verify` checks every one. |
| `api/std.md` | Every public std item with its signature, one per line, written by `mana doc`. Review its diff with every std change. |
| `bench/*.mana` | The programs `mana bench` builds and runs. |
| `bootstrap/mana-<os>-<arch>.s` | Generated assembly snapshot per target. Never edited by hand. Exempt from style limits. |
| `examples/*.mana` | Runnable programs that `verify` executes. |
| `tests/<kind>/<name>.mana` and `.expect` | Test cases. `.expect` pins exit status, stdout, and stderr exactly. |
| `tests/verify.sh` | The full verification chain. |
| `tests/gate.sh` | The merge gate. |
| `.mana/` | Build output, caches, and local scripts. Keep `.mana/ids` for declaration identity and `.mana/tx/` for transaction history. |
| `docs/` | Design pages. The owner of each topic is in section Documentation. |

## Owners

| Responsibility | Owner under `compiler/` unless stated |
| --- | --- |
| Commands and build invocation | `driver.mana`, `driver_run.mana`, `command_line.mana`, `project.mana`, `build.mana`, `runtime.mana` (std file lookup), root `mana` |
| Target ISA, OS, and object format | `target.mana` |
| Files, tokens, source locations | `modules.mana`, `lexer.mana`, `source.mana`, `span_index.mana`, `identifiers.mana`, `symbols.mana` |
| Keywords (lexer, parser, names, formatter) | `keywords.mana` |
| Syntax tree and parsing | `model.mana`, `syntax.mana`, `parser.mana`, `parse_*.mana`, `synth.mana` (generated nodes) |
| Names, exports, declaration headers | `name_index.mana`, `names.mana`, `declarations.mana`, `exports.mana`, `builtin_types.mana` |
| Attributes (`@lang`, `@noalloc`, `@os`, and others), spelling and placement | `attributes.mana` |
| Types and type interning | `types.mana`, `type_model.mana`, `type_intern.mana`, `type_walk.mana`, `type_display.mana`, `resolve_types.mana`, `sequence_types.mana`, `scalars.mana`, `owners.mana`, `poison.mana` |
| Generics, substitution, inference | `generics.mana`, `substitution.mana`, `const_generics.mana`, `method_generics.mana`, `infer.mana`, `infer_error.mana`, `bound_slots.mana` |
| Functions and function values | `functions.mana`, `fn_values.mana`, `closures.mana`, `captures.mana` |
| Traits, impls, lang items | `traits.mana`, `impl_checks.mana`, `trait_calls.mana`, `builtin_traits.mana`, `compare_traits.mana`, `protocols.mana`, `lang_items.mana`, `lang_kind.mana` |
| Derives and generated impls | `derive_traits.mana`, `derive_variants.mana`, `display_attribute.mana`, `displays.mana`, `cli_derive.mana` |
| Expressions and control flow | `checker.mana`, `expressions.mana`, `expected.mana`, `statements.mana`, `conditions.mana`, `bindings.mana`, `value_blocks.mana`, `construct.mana`, `tuples.mana`, `index_access.mana`, `materialize.mana` |
| Patterns and `match` | `matching.mana`, `patterns.mana`, `nested_patterns.mana` |
| Methods and loops | `methods.mana`, `method_calls.mana`, `method_lookup.mana`, `receivers.mana`, `loops.mana`, `for_loop.mana`, `for_pairs.mana` |
| Calls and intrinsic signatures | `calls.mana`, `call_checks.mana`, `intrinsics.mana`, `intrinsic_kind.mana`, `pointer_intrinsics.mana` |
| Place paths and overlap | `places.mana` |
| Loans and stored view provenance | `loans.mana` (`carry_view`, `assign_holder`), `deferred_loans.mana` |
| Authority and moves | `authority.mana`, `field_moves.mana`, `move_state.mana`, `origin.mana` |
| Drops and scope release | `drops.mana`, `scope_drops.mana` |
| Regions, views, slices | `return_region.mana`, `return_values.mana`, `view_types.mana`, `view_stores.mana`, `slices.mana`, `slice_returns.mana` |
| Thread boundaries | `sendable.mana` |
| Unsafe operations | `unsafe_context.mana` |
| Declared effects and function rows | `effects.mana`, `closures.mana`, `type_intern.mana` |
| Allocation checks and report | `noalloc.mana`, `alloc_report.mana` |
| Record layout order | `layouts.mana` |
| Canonical formatting (`mana fmt`) | `format.mana`, `format_*.mana` |
| Errors and error sets | `errors.mana`, `error_from.mana` |
| Numbers, literals, operators | `numbers.mana`, `literals.mana`, `operators.mana`, `operator_kind.mana` |
| Checked representation | `ir.mana` |
| Code generation state and lowering | `tgen.mana`, `tgen_fn.mana`, `tgen_stmt.mana`, `tgen_expr.mana`, `tgen_flow.mana`, `tgen_call.mana`, `tgen_clos.mana`, `tgen_keep.mana`, `tgen_inline.mana`, `tgen_own.mana`, `tgen_drop.mana`, `tgen_list.mana`, `tgen_text.mana`, `tgen_show.mana`, `tgen_lit.mana`, `tgen_imm.mana`, `tgen_ops.mana`, `tgen_ops_x64.mana`, `tgen_isa.mana` |
| Intrinsic lowering and CPU features | `tgen_intr.mana`, `tgen_seq.mana`, `tgen_scan.mana`, `tgen_pointer.mana`, `tgen_aes.mana`, `tgen_routines.mana`, `tgen_probe.mana` |
| Stack frames and slots | `tgen_frame.mana`, `tgen_slots.mana`, `tgen_loc.mana`, `tgen_webs.mana` (value ownership webs) |
| Registers, condition codes, call convention, binary operators | `tgen_reg.mana`, `tgen_gpr.mana`, `tgen_cond.mana`, `tgen_conv.mana`, `tgen_binop.mana` |
| Typed instructions and operands for backend passes | `tgen_ins.mana` (`Ins.touches` includes explicit and implicit registers), `tgen_operand.mana`, `tgen_op.mana`, `tgen_mnemonic.mana`, `tgen_directive.mana` |
| Per-ISA load and store selection | `tgen_x64.mana`, `tgen_a64.mana` |
| Peephole, folding, register promotion | `tgen_peep.mana`, `tgen_fold.mana`, `tgen_promote.mana`, `tgen_lines.mana` (access analysis) |
| Assembly output, entry, data pool | `tgen_asm.mana`, `tgen_emit.mana`, `tgen_entry.mana`, `tgen_pool.mana`, `tgen_w64.mana` (Windows imports) |
| Runtime symbol table | `tgen_rt.mana` |
| Operand text parser | `tgen_parse.mana` |
| Assembler and byte encoding | `asm*.mana` (x86-64, shared driver), `a64_*.mana` (arm64) |
| Object files and linking | `elf.mana`, `obj.mana` (ELF object), `elf_so.mana` (shared library reader), `elf_dyn.mana`, `elf_plan.mana`, `elf_layout.mana`, `elf_image.mana` (ELF executable), `macho.mana`, `macho_layout.mana`, `macho_link.mana`, `macho_image.mana`, `macho_sign.mana` (Mach-O executable and ad-hoc signature), `pe.mana`, `pe_link.mana` (PE), `link.mana` |
| Diagnostics and warnings | `diagnostics.mana`, `warnings.mana` |
| Inspection output | `inspection.mana`, `inspect_*.mana` |
| Agent context, diff, and transactions | `context.mana`, `context_show.mana`, `diff_report.mana`, `transactions.mana`, `tx_journal.mana`, `tx_lock.mana` |
| Repeatable proof | `test_*.mana`, `type_intern_test.mana`, `tests/verify.sh` |
| Prelude and core types | `std/prelude.mana`, `std/option.mana`, `std/result.mana`, `std/cmp.mana`, `std/hash.mana`, `std/iter.mana`, `std/int.mana`, `std/uint.mana`, `std/char.mana` |
| Collections, slices, text | `std/list.mana`, `std/map.mana`, `std/slice.mana`, `std/str.mana`, `std/utf8.mana`, `std/encoding.mana` |
| Arena storage and generational ids | `std/arena.mana` |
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

`move_state.mana` defines the move and release states. Branch joins in
`authority.mana` record when a value or one of its fields might move.
`scope_drops.mana` emits conditional releases for those paths;
`tgen_drop.mana` reserves and updates the corresponding slot flags.

When you add behavior, extend its owner. Don't add a second parser,
checker, type table, or emitter for a tool. The CLI, the editor, and
agents all read the same semantic results.

`parse_types.named_list` parses identifier lists for regions and effect
rows. Declaration attributes and function types use that same parser.
`synth.method_item` accepts the generated method's attribute range.
Derived commands copy that range from the required trait method.

`packages.dependency_sources` returns search paths and the native dependency
lock. `project.Target` retains that lock while callers read dependency source.
`driver_run.run_program` releases compiler locks before starting user code.
`command_line.usage` owns the top-level usage text.
`link.executable_mode` sets permissions for new and cached programs.

## Commands

These tables list every command the repository has.

### Build and run

| Command | Effect |
| --- | --- |
| `./mana bootstrap` | Assemble and link `bootstrap/mana-<os>-<arch>.s` with `cc` into `.mana/build/mana`. |
| `./mana build mana.mana -o .mana/build/mana` | Rebuild the compiler with Mana into the path `snapshot` reads. |
| `./mana init NAME` | Create a project with `mana.toml`, `src/`, and `tests/accept/`. |
| `./mana build file.mana -o out` | Build a program. With no file, build the nearest `mana.toml` entry. `--target` selects the target. |
| `./mana add GIT_URL [--name NAME] [--rev REV]` | Add a Git dependency to `mana.toml` and pin its commit in `mana.lock`. |
| `./mana run file.mana [-- args]` | Build and run. With no file, run the project entry. |
| `./mana emit file.mana -o out` | Write the assembly without linking it. `--object` writes a relocatable ELF object `out.o` instead. |
| `./mana snapshot` | Regenerate `bootstrap/mana-<os>-<arch>.s` from `.mana/build/mana`. |
| `./mana bench` | Build and run every program in `bench/`. |

When a project has Git dependencies, a build clones each one into
`.mana/deps/NAME`, checks out the locked commit, and adds the
dependency's source directory to the module search path. If the lock has
no entry for a dependency, the build resolves it from the branch, tag,
or default branch and writes it back.

`snapshot` reads whatever binary is at `.mana/build/mana`, so build the
new compiler to that exact path first. Otherwise the snapshot is stale.

### Inspect and format

| Command | Effect |
| --- | --- |
| `./mana check file.mana [--json]` | Diagnostics only. Exit 1 on any error. |
| `./mana holes file.mana [--json]` | List `todo` holes. |
| `./mana allocs file.mana` | List the allocation sites in user files. |
| `./mana inspect file.mana --json` | Syntax, types, bindings, IR, spans. |
| `./mana fmt file.mana [--check]` | Format in place. `--check` only reports. |
| `./mana check-style` | Source layout and plain wording in messages, the README, and the guide. |
| `./mana doc [--check] [-o dir] [--callers path]...` | Document the public std surface. See below. |

`./mana doc` does four things:

- type-checks the `example` declarations in `examples/std/`.
- writes one Markdown page per public std module to `.mana/doc` or
  `dir`.
- writes `api/std.md`.
- prints the surface counts and the lints.

With `--check`, nothing is written to `api/`, and the command fails
when:

- a public item has no example.
- an example names no public item.
- `api/std.md` is stale.
- a `deny` lint reports.

| Lint | Level | Reports |
| --- | --- | --- |
| `forwarder` | deny | A public function that only calls another public item with its own parameters. |
| `split-owner` | deny | One type with methods in several modules. |
| `uncalled` | warn | A public function with no caller outside its module and its examples. |
| `same-signature` | note | Items of one owner with one signature. |

`uncalled` runs only when you pass `--callers`, which names the programs
and project directories that count as callers, such as
`--callers mana.mana --callers apps/bookmarks`.

### Test and gate

| Command | Effect |
| --- | --- |
| `./mana test [filter...]` | Run the test cases, or a project's `tests/`. `--bless` rewrites failing `.expect` files. |
| `./mana test --repeat` | Run twice in different orders. A case whose output changes fails as flaky. |
| `./mana test --self` | Run `tests/engine/`, known-bad cases the runner must catch for the stated reason. |
| `./mana test --spec` | Print the spec sections each case proves and the sections with no case. |
| `./mana test --compare a b` | Compare two `.mana/test/digests.txt` files, one per target. Any difference fails. |
| `./mana test --prove file:from-to` | Swap operators and literals on those lines. Each mutant that builds must fail a case. |
| `./mana test --prove file:from-to --merge-proof receipt.json ...` | Combine matching mutation receipts from every native target. Repeat `--merge-proof` for each file. |
| `./mana test --expect-fail --with base` | Every selected case must fail with the base compiler. |
| `sh tests/gate.sh <base> [jobs]` | Merge gate: verify, fail-first for `fix` commits, mutation of changed lines, bless audit. Optional `jobs` limits concurrent mutation builds. |
| `./mana verify` | The gate: style, bootstrap, three stages, snapshot comparison, examples, cases. |

### What verify runs

Linux verification requires GDB for the native debugger conformance case.

`verify` runs these steps in order:

1. Run `check-style`.
2. Run `bootstrap`.
3. Run `fmt --check` on every authored file outside `tests/` and
   `bootstrap/`.
4. Emit the compiler and compare it with
   `bootstrap/mana-<os>-<arch>.s`.
5. Build stage 2 with the bootstrap and stage 3 with stage 2, then
   compare the executables. On Linux, compare the owned assembler's
   `.text` with `as`.
6. Run the examples.
7. Check every std module on each target, then run the std checks
   below.
8. Check the apps.
9. Add a Git dependency and check that `mana.lock` pins it.
10. Run `stage2 test`.

Step 7 runs:

- `stage2 doc --check`.
- `tests/doc.sh` on a copy of std with a planted item for each lint.
- `tests/inspect.sh`. It fails when `inspect --json` on a program that
  imports `fs` takes more than 30 seconds.
- `tests/tls12.sh`. It completes TLS 1.2 handshakes with
  `openssl s_server` when OpenSSL is installed.
- `tests/memory.sh`. It runs memory-sensitive cases under Guard Malloc
  on macOS.

A pass prints `verification passed`.

## Environment

### Finding std

The compiler looks for `std/` in `MANA_HOME` when it's set. Otherwise
it looks next to its own executable and in the two directories above
it, so an unpacked release archive runs from any directory. The root
`mana` script sets `MANA_HOME` to the checkout.

### Allocation statistics

Set `MANA_STATS` to get allocation counts when a program exits.
`std/rt/stats.mana` owns these. With statistics enabled, the allocation
registry in `std/rt/sites.mana` assigns each allocation an identity,
preserves it across reallocation, and rejects release of an address
that is no longer tracked. Live counts come from this registry.

| Setting | Output to stderr at exit |
| --- | --- |
| `MANA_STATS=1` | `mana stats: allocs=N frees=N live=N` |
| `MANA_STATS=live` | `mana stats: live=N`, the same on every OS |
| `MANA_STATS=sites` | Live count followed by allocation source locations |

### Backend

`std/rt/list.mana` owns list buffer reclamation. A list owns its buffer;
copying it allocates another buffer and copies its elements. Owned
iteration transfers each element and releases only the remaining suffix
on an early exit. `scope_drops.mana` owns that cleanup in the checked program.

On Linux, `os.call` owns thread-local pages and releases each worker's page
at runtime thread completion. Freestanding workers use raw Linux threads;
programs linked to foreign libraries use the existing POSIX thread owner
so those libraries receive native thread-local storage. `program.mana`
selects that owner through `modules.mana`. The Linux heap uses size-class
slabs for small allocations and direct mappings for large allocations.
`os.spawn` prepares child arguments, environment, and executable paths
before forking.

`ir.assignment_type` reads the declared type of an assigned field,
keeps a stored read view, and unwraps a writable view to its target.
The checker and backend use it for assignment checks, provenance, and
cleanup.

`tgen_places.computed_address` resolves borrowed storage through fields
and indices. It carries write access through parent containers, and
`get_addr` emits indexed addresses. Read access keeps the original storage.

The backend (`compiler/tgen*.mana`) lowers checked IR to arm64 (macOS)
and x86-64 (Linux) assembly with typed layouts.

- Scalars live in frame slots.
- Records and enums are inline.
- Strings and lists own heap buffers. Explicit copies duplicate their
  contents. Closure environments retain reference counts.
- Read views do not retain or release those buffers. String slices use
  `rt.str.text_view` through `rt.text.text_slice`. `rt.str` copies a
  slice's bytes when it becomes an owned string and duplicates an existing
  owned buffer when it is copied.
- `tgen_keep.keep_value` keeps temporary view sources in `rt.pool`.
  A function that returns a view passes those sources to its caller's
  pool scope.
- `tgen_isa.mana`, `tgen_asm.mana`, and `tgen_entry.mana` hold the
  per-target instructions.

## New syntax lands in two steps

The checked-in bootstrap has to parse `compiler/*.mana` and
`std/**/*.mana`, so the compiler can't use a new form until a snapshot
understands it. Each new form takes two snapshots and two commits.

1. Implement the new form in old syntax.
2. Run `./mana verify`, run `./mana snapshot`, and commit.
3. Migrate the compiler, library, examples, and cases to the new form.
4. Run `./mana verify`, run `./mana snapshot`, and commit.

## Diagnostics

Every diagnostic has a stable code. In human form it reads
`file:line:column: CODE: message`. In JSON form you get an array of
`{code, severity, file, source, start, end, line, column, message, related,
fix}`, where `start` and `end` are byte offsets in the file. `W_` codes
are warnings and don't fail `check`.

| Code | Meaning | Owner |
| --- | --- | --- |
| `E_LEX` | Lexical error | `lexer.mana` |
| `E_PARSE` | Grammar error | `parser.mana` |
| `E_NAME` | Unknown or duplicate name, unknown binding | `names.mana` |
| `E_MODULE` | Import or privacy error | `modules.mana` |
| `E_TYPE` | Type mismatch, invalid assignment | `expressions.mana` |
| `E_CALL` | Arity, argument type, intrinsic misuse | `calls.mana` |
| `E_CALL_ONCE` | Second call of a `once fn` | `closures.mana` |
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

A case is a program plus a file that pins its result. Put the program
in `tests/<kind>/<name>.mana` and write `<name>.expect` next to it:

```text
case: run
spec: surface.md#section
status: 0
--- stdout
exact expected output
--- stderr
```

### Case kinds

- `run`: build and execute.
- `fail`: build, execute, nonzero exit.
- `reject`: `check` fails.
- `diag`: `check --json`.
- `holes`: `holes --json`.

### Comparison

- Every section is compared byte for byte after the checkout path is
  removed.
- A missing section must be empty.
- A section that ends without a newline is written `--- stdout -n`.
- Modules a case imports are named `*_support.mana`.
- Any other `.mana` file without an `.expect` fails the run.
- Write the expectation from the spec.
- `--bless` copies actual output into failing `.expect` files for
  review, never as proof.

### Header fields

| Field | Meaning |
| --- | --- |
| `spec:` | A `##` heading anchor in `spec.md`, `surface.md`, or `regions.md` that the case proves. `compiler/test_spec.mana` builds the anchors. `internal` is allowed only for `compiler/` and `tests/engine/` cases. |
| `limit:` | Run time limit in seconds. Default 10. |
| `engine:` | `tests/engine/` cases only. The failure reason the runner must report. |
| `env: NAME=value` | Sets one environment variable for the program run of a `run` or `fail` case. Repeat the line for more variables. |
| `target:` | `linux`, `macos`, or `windows`. Runs the case only when `mana test` was built for that target. Repeat the line to allow more targets. On any other host the case counts as skipped, never as passed. |

Renaming a heading that `spec:` cites breaks every case that cites it.

### Commit trailers

- A commit that changes an `.expect` file together with `compiler/` or
  `std/` carries a `Bless: <reason>` line.
- A mutant that no case can kill, because it behaves the same as the
  original, carries a `Survivor: <file>:<line>` line in the commit that
  lands it.
- `tests/gate.sh` rejects any other survivor.

### Native mutation receipts

`mana test --prove file:from-to` writes `.mana/test/mutations.json` after
the unmodified control passes and every mutation finishes. A new proof
invalidates the previous receipt before running cases. Source changes,
compiler changes, and setup failures prevent publication.
The source inventory includes fixtures and excludes generated `.mana` and
`.git` directories. Hashing and copying use the same inventory.

Run the same ranges and case filters on each supported native target.
Merge their receipts with `mana test --prove file:from-to --merge-proof
macos.json --merge-proof linux.json --merge-proof windows.json`. Repeat
`--prove` for additional ranges. The merger requires matching source,
selected cases, mutation identities, and complete results from all targets.
A mutation passes if a native target kills it or every target rejects
its build. A survivor on one target remains unresolved when the others
only reject its build.

`sh tests/gate.sh <base> [jobs] [native-receipt...]` derives the changed
ranges from Git and can merge these receipts instead of rerunning them.
Without receipt arguments it saves the native result in
`.mana/gate/mutations.json`.

## Documentation

Each topic has one owning page. If two pages disagree, the owner is
right and the other page is wrong.

| Topic | Owner |
| --- | --- |
| Learning Mana by building programs | [guide/README.md](guide/README.md) |
| The design and the state of this release | [whitepaper.md](whitepaper.md) |
| Work after this release, in order | [roadmap.md](roadmap.md) |
| Goals and design rule | [vision.md](vision.md) |
| Invariants and design rules | [pillars.md](pillars.md) |
| Spelling of everyday code | [surface.md](surface.md) |
| Language rules, one statement each | [spec.md](spec.md) |
| Views, regions, loans | [regions.md](regions.md) |
| Agent queries, identity, transactions (design) | [agents.md](agents.md) |
| Standard library API shape | [api-contract.md](api-contract.md) |
| Versions and compatibility | [versioning.md](versioning.md) |
| Compiler representation | [compiler-model.md](compiler-model.md) |
| Layout, owners, commands, cases | this page |
| Source style | [style.md](style.md) |

To learn the design, read the whitepaper, vision, pillars, surface,
spec, and regions, in that order. Before you change source, read this
page and the style guide.
