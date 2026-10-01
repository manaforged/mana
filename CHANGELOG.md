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
- `??` binds more loosely than comparison and associates to the left.
  Write parentheses when you combine it with another operator.
- An `Option` field has no implicit `.None` default in a constructor.
- Patterns: a tuple pattern does not parse in `match` or `if let`, and a
  qualified nested pattern such as `.Err(CompressError.Limit(x))` does
  not parse.
- `Map` has no index assignment; use `insert`. A call result cannot be
  indexed directly, as in `months()[i]`.
- `Option.expect` fails to check on `Option[ref T]`.
- The error type of a `Result` must be an enum.
- A `match` arm cannot be an assignment such as `.None => x = 1`; write
  a block, `.None => { x = 1; }`.
- A binding in a nested pattern can collide with the same name in a
  later arm and report `E_MATCH: pattern binding already exists`;
  rename one of them.
- The loan from `Map.at_mut` in `if let` lasts through the `else`
  branch, so `if let .Some(n) = m.at_mut(k) { ... } else { m.insert(...) }`
  is rejected. Read with `m.at(k) ?? 0`, then `insert`.
- `replace(write place, value)`, a two-place `swap`, and
  `Option.take`, which [docs/surface.md](docs/surface.md) describes,
  are not implemented.
- The view checker misses a view that passes through a generic
  function or a generic trait bound, and a `defer` that reads a value
  moved later in the scope. These programs stay memory safe because list
  and string storage is reference counted. A `List[ref str]` stores
  copies, not views.
- `api/std.md` does not list the methods that traits provide, such as
  `Iterator.map` and `filter`.
- The TLS 1.2 client requires the extended master secret extension, and
  it cannot connect to a TLS 1.2 server that presents a P-384
  certificate. TLS 1.3 servers are not affected.
- `@derive(Decode, Encode)` needs `import codec.{Decode, Encode}`.
- `mana add URL` names the dependency after the URL, not the package
  name in its manifest; pass `--name` to choose it.
- Effect rows, incremental builds, and the agent commands described in
  [docs/agents.md](docs/agents.md) (`mana context`, `mana diff`,
  transactions) are design, not code, in this release.
