# Status

What the compiler does today, what it does not, and the evidence. This page
is a statement about the current tree, not about the design. When this page
and a design page disagree, the design page describes the target and this
page describes the gap. Baseline: commit `b85ffcc` on branch
`apps/stdlib`, 2026-09-26. Milestones M1 to M4 and M11a of
[roadmap.md](roadmap.md) are delivered, and M11b is delivered in part. The
typed native backend replaced the boxed backend, and the first pass of
application work has landed.

## What exists

- **Compiler host.** Compiler written in Mana; generated assembly bootstrap
  for macOS ARM64 and Linux x86-64. Limit: `mana bootstrap` requires `cc`
  to assemble and link the snapshot; Windows has no snapshot.
- **Projects.** `mana init NAME`; `mana.toml` `[package]` with `name`,
  `version`, `entry`; `build`, `run`, `check`, `test` with no file argument
  use the nearest manifest; imports resolve from the importing file, then
  the entry directory, then `std/`. Limit: No dependencies, lockfile, or
  install.
- **Source model.** Interned spellings, file IDs, byte spans. Limit:
  Comments are discarded by the lexer.
- **Syntax.** The locked surface of [surface.md](surface.md), including
  `while let`, pattern alternatives, const generics, and `@display`;
  `mana fmt`.
- **Semantics.** Checked IR; type, declaration, field, and binding IDs.
  Limit: IDs last one compilation.
- **Types.** `bool`, `str`, `int` as `i64`, i8 to i32, u8 to u64, f32, f64,
  `char`, `Never`, tuples, `()`, `Array[T, N]` (inline, `[v; N]`),
  `Slice[T]` (view of a list or array range). Limit: No pointers in safe
  code; `[v; N]` needs a trivial element; `unsafe` has `ptr_new`,
  `ptr_take`, `ptr_ref` for boxed values.
- **Aggregates.** Structs, payload enums, tuples, field defaults, exhaustive
  `match`, `impl` blocks, associated functions (`Type.name()`).
- **Ownership.** READ, WRITE, OWN spelled `write`/`own` at call sites;
  regions on view types; loans; WRITE loans start after the other arguments;
  matching an owned temporary moves its payload. Limit: Extent is lexical;
  R5 materialization partial.
- **Control flow.** `if`/`match` in value position (an arm may be a block,
  `return`, `break`, or `continue`), one level of nested patterns, `while`,
  `for` over lists, ranges, `Map`/`Set`, and any `iter`/`next` type,
  `for x in write xs`, `for (a, b) in pairs`, `break`, `continue`, `defer`.
- **Errors.** `Result[T, E]` (`-> Result[T, E]` equals `-> T ! E`),
  `.Ok`/`.Err`, `?`, declared sets, `A | B` unions with shorthand variants
  and `Display`, `Never`, `Option[T]`.
- **Methods.** Inherent and trait methods, generic impls, method type
  parameters (`fn map[U]`), `x[k]` through an `index` method, compound
  assignment.
- **Generics.** Bounds `[T: Eq + Hash]`, inference through lists, tuples,
  results, and function types, `trait`, `impl Trait for Type`, `@derive`.
  Limit: Bodies are checked per instance.
- **Functions.** Closures, named functions as values
  (`map_err(store_error)`), `own fn() moves(x)` consuming captures. Limit:
  Unlisted `Drop` captures cannot be moved out.
- **Runtime stats.** `MANA_STATS`, as stated in
  [repo-map.md](repo-map.md), section Environment. Limit: No copy
  counters; no `--profile`.
- **Modules.** One file per module, selected imports, aliases, privacy,
  implicit scope from `std/prelude.mana`.
- **Diagnostics.** The shape and codes in [repo-map.md](repo-map.md),
  section Diagnostics; related spans print as `note:`; every lex and import
  error in a file; readable type names; `W_UNUSED` and `W_IMPORT` in user
  files; a failed `let` does not cascade. Limit: Checking stops when parsing
  fails.
- **Inspection.** Syntax, IR, types, bindings, signatures, copies;
  `mana holes`; `mana allocs` lists allocation sites. Limit: No query
  protocol.
- **Backend.** Typed native code with layout-sized frames for arm64 and
  x86-64. Limit: Heap values use atomic reference counts.
- **Toolchain per target.** Linux x86-64: the compiler writes the ELF
  object, then the system `ld` links it with libc. Windows x86-64
  (`--target windows`): the compiler writes and links the PE executable
  itself, with no CRT, and self-hosts. macOS ARM64: the system `as` and
  `ld` assemble and link. Limit: Linux still needs `ld` and libc; macOS
  needs `as` and `ld`.
- **Paths.** The `path` and `fs` modules accept `/` and `\` as separators on
  Windows, with drive (`C:\`) and UNC (`\\server\share`) roots
  (`std/os/win/os/path.mana`). `fs.mkdir` creates every missing parent
  directory.
- **Verification.** Bootstrap fixpoint, examples, 292 cases under
  `mana test`, a `check` of every project under `apps/`, mutation proof, and
  a merge gate (`tests/gate.sh`). Limit: No fuzzing.

The implicit scope comes from `std/prelude.mana`; the names are in
[spec.md](spec.md), section 12. Methods on `str`
(`std/str.mana`), `List` (`std/list.mana`), `Option`
(`std/option.mana`), and `Result` (`std/result.mana`) are Mana code;
the compiler keeps only `List.at` and `List.at_mut` as primitives
because they create region views. Methods that do not change a
sequence's length are defined once on `Slice[T]` (`std/slice.mana`);
`List` and `Array` reach them by converting to a slice. `List` owns
growth and capacity (`push`, `reserve`, `with_capacity`, `take`).

The bundled library modules are `str`, `char`, `int`, `list`, `slice`,
`map`, `iter`, `option`, `result`, `cmp`, `hash`, `utf8`, `fs`, `path`,
`process`, `io` (`Reader`, `Writer`), `time` (monotonic `now`,
`Duration`, `Instant`, wall-clock `SystemTime`), `cli` (one fallible
`parse`), `json`, `toml`, `log`, `regex`, `compress` (`deflate_encode`,
`gzip_encode` and their decoders), `url`, `encoding` (`hex_encode`,
`base64_encode` and their decoders), `http` (client `send(Request,
ClientConfig)` and worker-pool server, typed `Method` and `Status`),
`net`, `tls` (in Mana, see below),
`sqlite`, `thread` (threads, channels, `AtomicInt`), `sync` (`Mutex`,
`RwLock`, `Shared`), and the `crypto` namespace in Mana (SHA-2, HMAC,
HKDF, AES-GCM, ChaCha20-Poly1305, X25519, P-256 ECDSA, P-384 ECDSA
verification, RSA). OS bindings are under `std/os/`, with Windows
variants under `std/os/win/` and macOS variants under `std/os/mac/`; the
runtime is Mana under `std/rt/`. `fs` has `stat` and `walk`. `IOError`,
`NetError`, and `SqliteError` carry a typed `Operation`;
`process.platform` returns the target `Os`. Foreign libraries are named
per target with `@link`, for example `@link("ws2_32", "windows")`.

`tls` implements TLS 1.3 as client and server. The client also speaks
TLS 1.2 with ECDHE key exchange and the AES-GCM and ChaCha20-Poly1305
suites, with ECDSA or RSA authentication (`std/tls/tls12.mana`). The
server speaks TLS 1.3 only.

`mana bench` builds and runs `bench/`. Best of three on 2026-09-25:

| Benchmark | Apple M4 | Ryzen 9 9950X3D |
| --- | --- | --- |
| 100M loop iterations | 205 ms | 95 ms |
| 100M calls | 176 ms | 94 ms |
| 10M list push and index | 90 ms | 98 ms |
| 10M uncontended `Mutex` lock, add, unlock | 80 ms | 117 ms |
| 4 threads x 1M contended increments | 158 ms | 202 ms |
| SHA-256 over 64 MiB | 1882 MiB/s | 2560 MiB/s |

After 2026-09-25, single runs measured Apple M4 loop 196 ms, calls
93 ms, SHA-256 2782 MiB/s, and Ryzen loop 77 ms, calls 57 ms. The Linux
host is shared and loaded, so its figures vary by about 30%. The x86-64 lock path is bound by the atomic instructions (7.8 ns for
the pair in C). SHA-256 uses the CPU's SHA instructions through
`sha256_hw` and falls back to Mana rounds without them. AES-GCM uses
AES-NI and PCLMULQDQ on x86-64 (checked with `cpuid`) and the ARMv8 AES
and PMULL instructions on arm64 through `aes_hw` and `ghash_hw`; without
them it uses the constant-time bitsliced path, which
`AesGcm.portable` selects directly.

Codegen after emission: frame words that are never address-taken move
into callee-saved registers, short store-to-load webs use scratch
registers, compare and branch fuse, one-expression scalar functions
inline, and failures find their source location through a table
instead of a per-statement store. `wrapping_add`, `wrapping_sub`, and
`wrapping_mul` state modular intent; other arithmetic stays checked.

`apps/notes` (a CLI and a JSON HTTP service over SQLite) and
`apps/logscan` (a threaded regex log counter) are the application
corpus. They use only std modules.

## Boundaries that remain

- An array count is an integer literal or a `const` whose initializer is
  one; arrays hold at most 65536 elements.
- A slice of a temporary lives until its function returns, so slicing
  temporaries in a long loop holds each one until then.
- A function cannot return a slice obtained from another function call;
  it returns a slice of a parameter.
- A closure moves out a captured `Drop` value only when it is an `own fn`
  that lists the value in `moves(...)`.
- `Option[write ref T]` write-through is unsupported for scalar values;
  `at_mut` works for record values.
- A WRITE parameter for a struct grants access to the whole struct.
  Disjoint fields can be passed separately.
- Non-trivial list elements are views and need `copy` to retain. The
  materialization rule in `regions.md` R5 is implemented for `str` only.
- Branches join move state. Loops reject moves of outer bindings. A view
  loan ends at the holder's last use.
- `lower`, `upper`, `trim`, and `split_whitespace` handle ASCII only.
- The HTTP server closes each connection after one response and does
  not accept chunked request bodies. It serves plain HTTP only.
- Copy facts contain `may_allocate` and do not enumerate every allocation.
- Every invocation rebuilds the frontend model. No cache persists.
- `@derive(Command)` has no short flags, help text, or summary; the
  program name comes from `argv[0]`. The pure-Mana user derive of the
  reference, section 9, does not exist yet.
- Generic constructors need explicit type arguments (`Pair[int](...)`).
- Name-keyed protocols remain: the `index` method
  (`compiler/index_access.mana`), `at` and `at_mut`, and the iterator
  methods in `compiler/for_loop.mana`.
- `@derive(Copy)` is a marker only; tuples have no derived `==`.
- Generic traits take one parameter; a bound such as `T: From[X]` is not
  supported. `From` matches the callee error type exactly.
- A `var` copy of a WRITE slice parameter cannot write.
- arm64 has immediates for shifts, `+`, `-`, and compares only, and no
  operand folding.
- `Send` checks closure captures only when the closure is written at the
  `@send` call; a closure stored in a variable first is checked by its fn
  type.
- The assembly passes skip any function that uses the frame base in a
  form they do not parse. They depend on the frame scan and codegen
  agreeing on temporary slots.

## Evidence

The last recorded `./mana verify` pass ran on Linux x86-64 on 2026-09-24
at the tip of `apps/stdlib`: compiler fixpoint and snapshot match, native
stage fixpoint match, all engine self-checks caught, and both apps
checked. The `mode prove` engine self-check exceeds its time limit when
the host load average is far above its core count. A rerun at normal load
passes.

Case counts at `b85ffcc`, one `.expect` file per case:

| Kind | Cases | Location |
| --- | ---: | --- |
| Accepted programs with output | 172 | `tests/accept/` |
| Rejected programs | 77 | `tests/reject/` |
| Runtime failures | 23 | `tests/runtime/` |
| Exact structured diagnostics and holes | 10 | `tests/diagnostics/`, `tests/holes/` |
| Engine self-checks | 10 | `tests/engine/` |
| Application projects | 2 | `apps/` |
