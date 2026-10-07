# Mana whitepaper

Version 0.1.0, 2026-10-01.

## Summary

Mana is an experimental systems programming language for code that
people and coding agents write together.

It compiles ahead of time to native executables for Linux x86-64, macOS
arm64, and Windows x86-64, with no garbage collector. Outside `unsafe`
blocks, the compiler checks memory safety and thread safety for you. The
compiler, the runtime, the assemblers, the linkers, and the TLS stack
are all written in Mana. On each target the compiler rebuilds itself,
and the second build is identical to the first.

A function's signature states its parameter and return types, which
arguments it changes or takes, and the errors it can return. The
compiler checks each body using only that body and the signatures it
calls, and you can read code the same way. Section 9 lists what version 0.1.0 implements and
links the design pages that hold the full rules.

## 1. The problem

When you change a program, the first question is what else the change
affects. In most languages, answering it takes the whole program. A
macro can expand differently after an edit. A build script can generate
code. A conditional compilation flag can remove a declaration. Type
inference across function bodies means an edit inside one body can
change the type of a caller.

People get by on experience and a test suite. A coding agent starts
each task without that experience, so it guesses which files matter,
edits text, and runs everything to find out what broke.

Mana keeps that question small. Nothing about a function can depend on
code outside its body and the signatures it calls, so the compiler can
answer "what does this affect" exactly, and so can you.

## 2. What Mana rules out

Four rules keep each function independent of code elsewhere. Each one
has a cost, listed right next to it.

1. **No macros, compiler plugins, build scripts, or conditional
   compilation.** The set of declarations depends only on the source
   text. The target only decides which OS-specific files of the
   standard library are read. Cost: a program can't generate code at
   compile time. `@derive` covers the common cases (equality, ordering,
   hashing, display, JSON and TOML codecs, command-line parsing) as
   compiler-known traits.
2. **A signature comes from types, never from a body.** Editing a body
   can't change another declaration's types. Cost: you write out return
   types and parameter types.
3. **A fallible function declares its error set.** `fn load(path: str)
   -> Config ! IOError | ParseError` says what can fail, and `?`
   propagates an error when the caller's set covers it. Cost: signatures
   get longer. The design extends this rule to effects (file system,
   network, allocation, and others), but version 0.1.0 checks only
   error sets and the allocation budget.
4. **A view's region comes from the signature.** A function that
   returns a view of an argument says which argument it views. Cost:
   you write `ref(a, b)` where elision doesn't apply. Gain: lifetime
   checks need the body and the signatures it names, nothing else.

New features face the same test. A feature that would make a function
depend on code outside its signature needs an annotation at that
boundary, or Mana doesn't take it.

## 3. Ownership

Every parameter has an authority: READ, WRITE, or OWN. READ is the
default. When a call passes a named value to a WRITE parameter, it
repeats the word, so you can see at the call what it may change. A
value passed to an OWN parameter moves with no mark: the signature
already says so, and using the value afterwards is a compile error.
Methods follow the same rules, so `tasks.push(task)` changes `tasks`
and moves `task`.

```mana
struct Task {
    title: str;
    done: bool = false;
}

fn finish(task: mut Task) {
    task.done = true;
}

fn archive(task: own Task) -> str {
    return task.title;
}

fn main() {
    var task = Task(title = "Ship the release");
    finish(mut task);
    print(archive(task));
}
```

- Assignment moves a value, and using it after the move is a compile
  error. You copy a non-trivial value with `copy(x)`. Passing a view of
  a string or list where OWN is required also copies it.
- Integers, floats, `bool`, `char`, and structs made only of those copy
  silently.
- A resource is destroyed at a point you can name: the end of the scope
  of the binding that owns it. Passing it by OWN hands that
  responsibility to the callee. `defer` runs a block at scope exit, and
  there are no finalizers. List and string storage carries an atomic
  reference count and is freed when its last handle is dropped.
- Inside a function, the compiler decides whether a `str` or a list is
  stored inline, owned, or viewed. A view shows up in a type only where
  it can outlive the expression that made it: `-> ref str`, or a struct
  field of type `ref T`. There are no lifetime variables.
- Authority is field sensitive, so you can read `user.name` while
  `user.active` is being written.

## 4. Errors and cost

Errors are values, and there are no exceptions. `T ! E` is
`Result[T, E]`. `?` returns early with the error, and the drops for
every value that's live at that point are part of the checked program.
`panic` is for broken invariants.

The compiler records a site for every allocation and every copy, and
`mana allocs` lists the allocation sites in your program's own source.
`@noalloc` on a signature works as a budget: a function that carries it
can't allocate or call a function that can. Set `MANA_STATS=1` and any
Mana executable prints its allocation and free counts at exit.

## 5. Concurrency

A thread takes OWN of everything it keeps:

```mana
let numbers = [1, 2, 3];
let worker = thread.spawn(once fn() {
    print(f"{numbers.len()} numbers");
});
worker.join();
```

A value crosses a thread boundary only when its type is `Send`. A view
isn't `Send`, and a closure is `Send` only when it captures no views. If
a closure would share a view between threads, you get a compile error
at the call (`E_SEND`). Shared state goes through library types:
`Mutex[T]`, `RwLock[T]`, `Shared[T]`, channels, and `AtomicInt`.
`Shared.new` accepts deeply immutable data, checked by the derived
`Frozen` trait. Mutable data belongs directly in `Mutex` or `RwLock`.

## 6. The toolchain

To compile a Mana program you need the `mana` executable and the `std/`
directory next to it. You don't need a C compiler, assembler, or
linker. A project with Git dependencies also needs `git`, and a program
that uses `sqlite` links the system SQLite library.

| Part | Implementation |
| --- | --- |
| Compiler | Mana, 245 files under `compiler/` |
| Runtime | Mana, under `std/rt/` |
| Machine code | Own encoders for x86-64 and arm64 |
| Linux executables | Own ELF writer, linked against the system glibc |
| macOS executables | Own Mach-O writer with an ad hoc code signature, linked against `libSystem` |
| Windows executables | Own PE writer, no C runtime |
| Debug information | DWARF lines and locals on Linux and macOS, COFF symbols on Windows |

The repository carries the compiler as generated assembly for Linux and
macOS in `bootstrap/`. `./mana bootstrap` assembles that file with
`cc`, and that's the only step that uses it; building a program never
does. The bootstrap compiler then builds the compiler from source, that
compiler builds it again, and `./mana verify` checks that the two
executables are identical and that the regenerated snapshot matches the
checked-in one. Windows starts from a Linux or macOS cross build and
runs the same fixpoint check natively. The verify gate itself also uses
common Unix tools and `git`.

## 7. The standard library

The standard library ships with the compiler and is versioned with it.
[api/std.md](../api/std.md) lists every public item. These are its
modules:

- Text and data: `str` with Unicode case mapping and classes, `regex`,
  `json` and `toml` with typed decoding, `encoding`, `compress` (deflate,
  zlib, gzip), `time`, `log`.
- System: `fs`, `path`, `process`, `signal`, `term`, `thread`, `sync`.
- Network: `net` (TCP, UDP, Unix domain sockets), `http` (client and
  server with keep-alive, chunked and streamed bodies, gzip, HTTPS, and
  certificate reload), `url`, `tls`.
- Storage: `sqlite`, through the system SQLite library.
- Cryptography in Mana: SHA-2, HMAC, HKDF, AES-GCM, ChaCha20-Poly1305,
  X25519, P-256 and P-384 key exchange and ECDSA, and RSA.

`tls` implements TLS 1.3 as client and server, and TLS 1.2 as client.
The test suite checks the hashes, ciphers, X25519, and P-256 against
known-answer vectors from the specifications, and checks RSA signatures
and P-384 signatures and key exchange against vectors from OpenSSL. TLS
1.3 runs handshakes between Mana's own client and server, and TLS 1.2
runs handshakes against OpenSSL. On macOS and Windows the operating
system verifies certificate chains. On Linux, Mana checks them against
the system certificate files. No external audit has reviewed this code
yet; see [SECURITY.md](../SECURITY.md).

Every public std item other than a trait method declaration has an
`example` declaration that the compiler type-checks, and `mana doc`
turns the signatures and examples into the reference. It also writes
[api/std.md](../api/std.md), which puts every public item and its
signature on one line, so any change to the public API shows up as a
diff. `mana doc --check` fails when that file is stale, when a public
function only forwards to another public item, or when one type's
methods are spread across several modules.

## 8. Programs that agents write

Version 0.1.0 has two features built for tools that read and edit code.

- **Diagnostics as data.** Every diagnostic has a stable code such as
  `E_AUTHORITY`. `mana check --json` reports each one with its span
  and, where one exists, a fix that a tool can apply. `mana inspect
  --json` prints the syntax, types, bindings, and checked program.
- **Holes.** `todo` compiles, and `mana holes` lists every open hole.
  One change can land the signatures, and the bodies can come later.

[agents.md](agents.md) designs three more features on the same rule:
the exact set of declarations an edit needs to read, a check that an
edit leaves an interface unchanged, and transactions that let many
agents edit one tree, with each edit checked for independence from the
others. None of them is in version 0.1.0.

## 9. State at 0.1.0

| Area | In 0.1.0 | Not yet |
| --- | --- | --- |
| Targets | Linux x86-64, macOS arm64, Windows x86-64 | Other targets; Linux without the C library |
| Toolchain | Self-hosting compiler, own assemblers and linkers | Windows bootstrap snapshot; PDB debug files |
| Ownership | READ, WRITE, OWN; moves; views with regions; field-sensitive loans | View extent from data flow; extent is lexical today |
| Memory | Deterministic destruction; list and string storage carry an atomic reference count | Ownership from data flow in place of the count |
| Boundaries | Declared error sets; `@noalloc` | Declared effect sets |
| Builds | Full rebuild of the program | Incremental builds; a cache of generic instances |
| Packages | `mana.toml`, Git dependencies, `mana.lock` | A registry |
| Agent tools | Diagnostic codes and fixes, `inspect`, `holes`, `allocs` | `mana context`, `mana diff`, transactions |
| Concurrency | Threads, `Send`, locks, channels | A task scheduler with one IO surface |

The [changelog](../CHANGELOG.md) lists the known gaps in the language
surface for this release, and the [roadmap](roadmap.md) gives the order
of the work in the right column.

You'll find the rules behind each section on these pages:

| Topic | Page |
| --- | --- |
| Goals and the design rule | [vision.md](vision.md) |
| Invariants and pillars | [pillars.md](pillars.md) |
| Spelling of everyday code | [surface.md](surface.md) |
| Language rules | [spec.md](spec.md) |
| Views and regions | [regions.md](regions.md) |
| Agent queries and transactions | [agents.md](agents.md) |
| Standard library shape | [api-contract.md](api-contract.md) |

## 10. Check the claims

You can check every claim on this page against the repository at the
release tag with these commands:

```sh
./mana bootstrap
./mana verify          # fixpoint, snapshot, examples, apps, and every case
./mana doc --check     # the public API, its examples, and its lints
./mana test            # the conformance cases in tests/
```

On Windows, put a cross-built `mana.exe` at `.mana\build\mana.exe` and
run `tests\verify.ps1`.
