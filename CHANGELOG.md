# Changelog

Mana is pre-1.0. Each release lists what changed since the previous one.
[docs/versioning.md](docs/versioning.md) explains what a release
promises.

## Unreleased

### Toolchain

- `check`, `build`, and `run` validate cached results against the compiler,
  target, source tree, standard library, manifest, and dependency lock.
  Modified or missing output is rebuilt. Warnings remain visible on repeated
  checks, and concurrent commands serialize cache writes.
- Dependency setup and builds share native locks, and manifest and lockfile
  updates publish atomically. Warm builds restore executable permissions.
- Mutation proofs record source, compiler, scope, and complete results.
  `test --merge-proof` combines matching receipts from all native targets
  so platform-specific behavior can be proved on its owning platform.
- `context` and `diff` report checked references and declaration changes.
  Their output states its coverage; it is not an exact semantic read set.
- Transaction commands use native file locks and atomic journal replacement.
  Open IDs and committed revisions are separate. Duplicate commits and
  damaged journals fail explicitly.
- Executables describe local variables in DWARF on Linux and macOS,
  and a sibling PDB on Windows. Debuggers stopped on a Mana line can
  print numbers, records, and tuples. Strings and lists show their types
  only. Windows archives include the compiler's PDB.
- Code generation emits functions across the available cores.

### Language

- Function types retain effect rows through callbacks and trait signatures.
  Closure creation infers its row; invoking the closure checks that row.
- `arena.Arena[T]` owns graph and cache values behind generational ids.
  Removed ids stay invalid when a slot is reused; cycles of ids do not
  retain their values. The guide includes a cyclic graph example.
- Public structs can hold private types in private fields.
- `Sync`, `Independent`, and `Frozen` describe safe shared access,
  transfer without mutable aliases, and deeply immutable data.
  `Shared.new` requires `Frozen`; mutable data uses `Mutex` directly.
  `RwLock.new` also requires `Sync` for concurrent read guards.
- The compiler recognizes capability markers for records and enums.
  Assertions about safe shared access remain restricted to std. `Send`
  is derived from stored values; a manual impl cannot override it.

- A value passed to an OWN parameter moves with no mark at the call:
  `archive(note)`, `worker.join()`, `queue.push(user)`. A later use is
  `E_MOVE`, with a note at the call that moved it. Writing `own` before
  an argument or a receiver is now `E_AUTHORITY`, and its fix removes
  it. `own` stays in signatures and on a `match` or `for` scrutinee.
- `mut` replaces `write`: `fn finish(task: mut Task)`, `mut self`,
  `mut ref T`, `mut fn()`, and `finish(mut task)`. `write` is now
  `E_AUTHORITY`, and its fix respells it.
- A call spells `mut` only when it lends a value the caller owns. An
  argument rooted at a `mut` parameter, `mut self`, or a `mut ref`
  binding passes bare, and a `mut` there is `E_AUTHORITY` with a fix
  that removes it. This removes about 5,100 marks from the compiler.
- A callable-once closure is `once fn`: `thread.spawn(once fn() { ... })`
  and `task: own once fn()`. `own fn` is now `E_AUTHORITY`, and its fix
  respells it.
- Heap storage never holds a view. A list of `ref str` or of a view of
  a trivial value holds owned copies, so `text.split(",").to_list()` is
  a `List[str]`. A written `List[ref str]`, and a `List`, `Map`, `Set`,
  or `Ptr` of any other view, is `E_VIEW_STORE`. Before, a `List[mut ref T]` silently held copies, so
  writes through its elements were lost.

### Fixes

- POSIX process calls report launch errors separately from a program's exit
  status. Mutation proofs reject setup failures instead of counting them as kills.
- Windows directory cleanup proceeds directly to directory removal instead
  of retrying file deletion for every directory.
- Windows `fs.remove_all` clears a read-only file attribute before
  deleting the file. A Git object directory can be removed.
- Windows `fs.set_permissions` changes the read-only file attribute and
  reports missing paths. The owner write bit controls this attribute;
  Unix group, other, and execute bits do not change Windows access rules.
- Changing a dependency's Git URL updates its cached origin and default
  branch before resolving a new lock entry.
- Linux small allocations share size-class slabs instead of consuming one
  memory mapping each. Foreign-library programs use native POSIX threads,
  and freestanding worker stacks keep the native call alignment.
- Process spawning prepares arguments and environment before fork. Linux
  preserves inherited environments with more than 256 entries.
- Windows child environments apply repeated overrides in order and sort
  names using the native case-insensitive comparison.
- Register allocation preserves live values across implicit instruction
  clobbers, including Linux system calls.
- Inlined parameters no longer appear as caller variables in debuggers.
- Mutation checks use one copied source tree for cases, imports, and
  diagnostic paths.
- Linux panic reports walk native stack frames. Signal notification no
  longer gives the kernel an undersized result buffer.
- Windows worker stacks reserve their capacity and commit pages on demand.
  Thread creation failures include the native error code.
- Patterns over indexed enum fields borrow their original storage, so
  writes persist and payloads are not dropped early. Read patterns no
  longer retain heap fields that their bindings do not own.
- Read iteration borrows its collection, and iterators created by `for`
  drop on normal completion, `break`, and return. Values returned by
  `next()` stay owned by the loop body until it exits.
- Reading string elements in a loop no longer creates undropped copies.
- Owning list and array iteration transfers each element once. Early exits
  destroy the current value and remaining elements without repeating a drop.
- Tuple destructuring transfers each owned field once, without dropping
  it again through the source tuple.
- Writable slices of nested arrays use the original elements.
- Option predicates accept writable views without reporting a conflict
  against their own pattern borrow.
- Rebuilding a macOS executable replaces its file instead of overwriting
  signed code in place, avoiding stale kernel signature checks.
- Strings and lists own their buffers. An explicit copy duplicates storage;
  cleanup releases each owned buffer once.
- Allocation statistics track live allocation identities and reject a
  repeated release before calling the allocator.
- A generic OWN parameter instantiated as a view preserves the view.
  Passing it no longer leaks a string copy or rejects an otherwise
  allocation-free call.

### Standard library

- `fs.lock(path, blocking)` owns an exclusive native file lock until close or
  drop. `File.sync` flushes file data. `fs.write_atomic(path, stage, data)`
  writes and synchronizes an exclusively owned stage before replacing its
  destination; callers must provide a different stage in the same directory.
- `fs.walk` now takes excluded directory paths. Replace `fs.walk(path)` with
  `fs.walk(path, [])` to keep the previous traversal behavior.

- Calling a `once fn` requires an owned local or field. Calling through
  a view, including `Shared.value()`, now reports `E_CALL_ONCE` instead
  of allowing the same captured resource to be consumed twice.
- A conditional move releases the value on the path that keeps it,
  including deferred work, error returns, and replacement assignments.
  Partial moves release the remaining fields, and calling a `once fn`
  field leaves sibling resources available for cleanup.
- Views stored in records, variants, tuples, and writable parameters
  keep their source protected until their last use. Replacing that
  source too early now reports the conflicting use.
- Views in records, variants, and returned values no longer destroy
  their source. Temporary sources stay alive until the function ends,
  and copying a string view still produces an owned value.
- Diagnostics describe changes and moves in plain words and give a
  repair. An invalid argument prefix no longer suggests writing `own`
  at a call.
- Assigning a variant or an empty list through a `mut ref`
  (`slot.value = .Some(7)`, `slot.names = []`) no longer fails with
  `E_TYPE`, and assigning to a field of a call's `mut ref` result
  (`counts.at_or_insert(k, v).n = 5`) no longer conflicts with the loan
  that call holds.
- A compound assignment evaluates its index once:
  `values[pick()] += 1` called `pick` twice.
- `mana add` rejects a dependency name that is not one path segment, a
  name already listed in `mana.toml`, and a flag with no value. A CRLF
  manifest keeps its line endings. A checkout keeps the bytes committed
  in the repository. A rejected add leaves the project files and the
  first checkout in place.
- The build cache keys each source by the digest of its path, and `diff`
  compares a function body by the digest of its text. Distinct sources
  that share a shorter hash keep separate cache entries, and an edit to
  one of them is reported as a body change.
- A closure that does not return on every path is `E_RETURN`. `?` inside
  a closure requires that closure's own error set.
- A type argument is checked against the bounds on its parameter,
  including `Send` and trait arguments.
- A repeat expression whose element type differs from the array element
  type is `E_TYPE`. `break` and `continue` outside a loop are `E_TYPE`.
- An HTTP body past the configured limit is rejected for chunked
  encoding as well as `Content-Length`. A failed stream write drains
  the producer and joins it, so a client reset lets the server finish.
- Accepting a TLS connection keeps a read timeout that was set on the
  server.
- A process deadline kills the child from the parent. A child that
  ignores `SIGALRM` still stops at that deadline.
- Linux keeps a separate errno page for each thread, so a failed call
  past 128 threads keeps its own error.
- `Db.close` fails while a statement on that database is open and leaves
  the connection open. Drop still closes it.
- Windows file, directory, process, argument, and environment calls use
  the wide-character system APIs. Non-ASCII paths and values keep their
  UTF-8 text.
- A development Linux executable that links no foreign library is static.
  Its system calls, thread start, and name lookup do not use the C library.

### Known limitations

- Debugger values are limited to numbers, records, and tuples. Strings and
  lists expose their types. Native macOS local-value inspection remains
  unverified.
- TLS and cryptography still require external review. See
  [SECURITY.md](SECURITY.md).

## 0.1.0 - 2026-10-01

This is the first public release. It's built for command-line tools,
web services, and data processors. Each release archive holds the compiler, `std/`,
and the guide.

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
  `@derive(Command)` for command-line parsing. Both need only the module
  import.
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
  parentheses, so you never have to remember which binds tighter.
- `map[key] = value` inserts or replaces through the `IndexSet` trait,
  and `months()[i]` indexes a temporary list by copying the element.
- `replace(mut place, own value)` moves a new value into a binding or
  field and returns the old one; `Option.take` uses it.
- The view checker follows views through generic functions and generic
  trait bounds, ends the loans of `if let` bindings with the first
  branch, and rejects a move of a binding that a `defer` reads.

### Standard library

- HTTP: keep-alive, chunked request bodies, streamed responses, gzip,
  HTTPS serving with certificate reload, graceful shutdown, HEAD, and
  HTTP date helpers. `ServerConfig.max_requests` stops the server after
  that many requests.
- Networking: UDP sockets and Unix domain streams.
- `signal` waits for interrupt, terminate, and hangup on every OS. On
  Windows, closing the console counts as hangup.
- `term` detects terminals, reads their size, and colors output.
- `codec`, `json.decode`, `json.encode`, and `toml.decode` map
  documents to types and name the failing field.
- Text: Unicode case mapping, white space, letter and digit classes, and
  `str.join`.
- `fs.copy_file`, `fs.remove_all`, `fs.temp_dir`, public
  `fs.Metadata` fields, `io.BytesReader`, `process.executable`, and
  `ProcessConfig.dir`.
- SQLite on Windows links the system `winsqlite3.dll`.
- `log` quotes field values that contain spaces, `=`, quotes, or control
  characters.
- `regex` returns the leftmost greedy match.
- `crypto.p384.P384PrivateKey` generates keys and derives shared
  secrets with a constant-time ladder, and TLS offers the `secp384r1`
  group, so TLS 1.2 servers with P-384 certificates and P-384-only key
  exchange connect. ECDSA verification picks the curve from the key.
- `Option.expect` and `Option.unwrap_or` take `own self`, as `Result`
  does, so they return views from an `Option[ref T]`.
- `compress.decode` reads zlib and gzip data.

### Tools

- `mana add URL` adds a Git dependency, names it after the package name
  in its `mana.toml`, and pins its commit in `mana.lock`.
- `mana init NAME --lib` creates a library package.
- `mana doc` writes the std reference and `api/std.md`, the list of
  public std items with their signatures. It prints the surface counts
  and lints for forwarders, types split across modules, and items that
  share one signature. With `--callers PATH` it also lists items that
  no program calls. `mana doc --check` requires an example for every
  public item except trait method declarations, and fails when
  `api/std.md` is stale or std has a forwarder or a split type.
- `mana test` runs cases from the project root, reports cases without an
  `.expect` file, and `--bless` creates them.
- `api/std.md` lists the prelude traits and the methods every trait
  declares.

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
- Effect rows, incremental builds, and the agent commands described in
  [docs/agents.md](docs/agents.md) (`mana context`, `mana diff`,
  transactions) are design, not code, in this release.
