# Changelog

Mana is pre-1.0. Each release lists what changed since the previous one.
[docs/versioning.md](docs/versioning.md) explains what a release
promises.

## 0.1.0 - 2026-10-01

The first public release. It targets command-line tools, web services,
and data processors built from a release archive and the guide.

### Toolchain

- Mana builds native executables for Linux x86-64, macOS arm64, and
  Windows x86-64 with its own assemblers and ELF, Mach-O, and PE
  linkers. Building a program needs no C compiler, assembler, or linker.
- An unpacked release archive finds `std/` next to the `mana`
  executable and runs from any directory.
- A call whose result is a view of a list element no longer registers
  that element as a temporary, which released memory the call did not
  own and corrupted the heap on Windows.
- Executables carry DWARF line information on Linux and macOS, so
  debuggers stop on source lines. Panics print a backtrace with source
  locations.

### Language

- C ABI: `extern fn` types for callbacks, `export fn`, `@repr(C)`,
  `@packed`, `@align(n)`, `size_of`, `align_of`, and field offsets.
- Bit methods on unsigned integers (`count_ones`, `leading_zeros`,
  `trailing_zeros`, `swap_bytes`, `rotate_left`, `rotate_right`) and
  unaligned little- and big-endian reads.
- `@derive(Decode, Encode)` for typed JSON and TOML, and
  `@derive(Command)` for command-line parsing.
- `example` declarations document an item with a type-checked program.
- `??` accepts a fallback that never returns, such as `panic(...)`, and
  moves the value out of a temporary.
- Constants built from other string constants are folded at compile
  time, and a module's public constants are readable as
  `module.NAME`.
- Character literals hold any single Unicode scalar.
- Patterns: tuple patterns such as `.Some((name, count))` in `match`,
  `if let`, and `while let`; `match own pair { (a, b) => ... }`; qualified
  nested patterns such as `.Err(CompressError.Limit(x))`; and a name bound
  again in a later arm.
- A statement `match` arm may be one assignment: `.Text => label = "text",`.
- A struct constructor may omit an `Option` field; it takes `.None`.
- `guard` takes tuple patterns: `guard .Some((name, count)) = entry else
  { ... }` binds both names for the rest of the block.
- `??` next to a comparison, `&&`, `||`, or another `??` needs
  parentheses, so a reader never has to know which binds tighter.
- `map[key] = value` inserts or replaces through the new `IndexSet`
  trait, and `months()[i]` indexes a temporary list by copying the element.
- `replace(write place, own value)` moves a new value into a binding or
  field and returns the old one; `Option.take` uses it.
- `@derive(Decode, Encode)` and `@derive(Command)` need only the module
  import, not the trait.
- The view checker follows views through generic functions and generic
  trait bounds, ends the loans of `if let` bindings with the first
  branch, and rejects a move of a binding that a `defer` reads.

### Standard library

- HTTP: keep-alive, chunked request bodies, streamed responses, gzip,
  HTTPS serving with certificate reload, graceful shutdown, HEAD, and
  HTTP date helpers. `max_requests` counts requests.
- Networking: UDP sockets and Unix domain streams.
- `signal` waits for interrupt, terminate, and hangup on every OS. On
  Windows, closing the console counts as hangup.
- `term` detects terminals, reads their size, and colors output.
- `codec`, `json.decode`, `json.encode`, and `toml.decode` map
  documents to types and name the failing field.
- Text: Unicode case mapping, white space, letter and digit classes, and
  `str.join`. Floats print `30` rather than `3e+01`.
- `fs.copy_file`, `fs.remove_all`, `fs.temp_dir`, public
  `fs.Metadata` fields, `io.BytesReader`, `process.executable`, and
  `ProcessConfig.dir`.
- SQLite on Windows links the system `winsqlite3.dll`.
- `log` quotes values that contain spaces or control characters.
- `regex` returns the leftmost greedy match.
- `crypto.p384.P384PrivateKey` generates keys and derives shared
  secrets with a constant-time ladder, and TLS offers the `secp384r1`
  group, so TLS 1.2 servers with P-384 certificates and P-384-only key
  exchange connect. ECDSA verification picks the curve from the key.
- `Option.expect` and `Option.unwrap_or` take `own self`, as `Result`
  does, so they return views from an `Option[ref T]`.
- `compress.decode` reads zlib and gzip data and replaces
  `deflate_decode` and `gzip_decode`. `char.is_digit` is now
  `char.is_ascii_digit`. `crypto.sha256.sha256_file`,
  `crypto.x25519.x25519`, and `RsaPublicKey.size` are no longer public.

### Tools

- `mana add` adds a Git dependency and pins its commit in `mana.lock`.
- `mana init NAME --lib` creates a library package.
- `mana doc` writes the std reference and `api/std.md`, the list of
  public std items with their signatures. It prints the surface counts
  and lints for forwarders, types split across modules, and items that
  share one signature. With `--callers PATH` it also lists items that
  no program calls. `mana doc --check`
  requires an example for every public item and fails when
  `api/std.md` is stale or std has a forwarder or a split type.
- `mana test` runs cases from the project root, reports cases without an
  `.expect` file, and `--bless` creates them.
- `mana add URL` names the dependency after the package name in its
  `mana.toml`.
- `api/std.md` lists the prelude traits and the methods every trait
  declares.
- `mana inspect --json` writes its output in linear time. A program that
  imports `fs` took more than three minutes and now takes under a
  second.

### Documentation

- A guide in [docs/guide](docs/guide/README.md) teaches the language by
  building programs.
- Reference apps in `apps/`: a JSON web service, a static file server,
  a parallel log scanner, a notes server on SQLite, and a word-count
  command-line tool.
- [docs/whitepaper.md](docs/whitepaper.md) states the problem Mana
  addresses, its design rule, and what this release implements.

### Known limitations

- The TLS and cryptography code has not had an external audit. See
  [SECURITY.md](SECURITY.md).
- Linux executables link the system glibc; musl systems are not
  supported.
- Windows executables carry no PDB debug information yet.
- Debug information describes lines, not local variables.
- Windows has no bootstrap snapshot. A Windows compiler comes from the
  release archive or from `--target windows` on Linux or macOS.
- A `List[ref str]` stores copies of the strings, not views.
- Effect rows, incremental builds, and the agent commands described in
  [docs/agents.md](docs/agents.md) (`mana context`, `mana diff`,
  transactions) are design, not code, in this release.
