# Roadmap

This page lists the work planned after version 0.1.0, in the order the
pieces depend on each other. It doesn't give dates. When an item ships,
the [changelog](../CHANGELOG.md) records it and it comes off this page.
Every item follows the design rules in [pillars.md](pillars.md), and any
change to those rules is decided on that page first.

## Where 0.1.0 stands

With Mana 0.1.0 you can build command-line tools, web services, and
data processors on Linux x86-64, macOS arm64, and Windows x86-64. It
uses its own assemblers and linkers and has no garbage collector.
Section 9 of the [whitepaper](whitepaper.md) separates what the release
implements from what the design describes, and the changelog lists the
known limitations.

## Next

### 1. Debugging

- Local variables in DWARF on Linux and macOS, so a debugger shows
  values as well as lines. Frame slots are fixed per function, so each
  local has one frame offset, and its type comes from the layout table.
- PDB files on Windows, so WinDbg and Visual Studio stop on Mana lines
  and show locals. This work reuses the type model from the DWARF work.

### 2. Platforms

- Linux without the C library. This needs system calls in `std/os`, a
  thread start in the runtime, and a DNS resolver written in Mana.
  Executables then become static, so musl distributions such as Alpine
  can run them.
- A documented starting point on Windows. Today a Windows compiler
  comes from the release archive or a cross build, because Windows has
  no assembler to build the bootstrap snapshot.

### 3. Speed

- Ownership from data flow in place of reference counts on lists and
  strings.
- Code generation in parallel, one module per worker.
- Incremental builds, built from stable ids for declarations, the set
  of facts each declaration read, and a cache that rebuilds only what
  changed.

The speed targets are in [pillars.md](pillars.md), Pillar 5. Any speed
claim ships with its measurement in `bench/`.

### 4. Effects

Every function boundary will declare its effects (file system,
network, allocation, and others) the way it declares its errors today.
The design comes first, on [pillars.md](pillars.md), then the checker,
then the annotations in the standard library.

### 5. Tools for agents

These tools need the stable ids from step 3, and
[agents.md](agents.md) describes them.

- `mana context`: the exact declarations an edit needs to read.
- `mana diff`: the interface facts that changed between two revisions.
- Transactions: several agents edit one tree, and each commit is
  checked for independence from the others.

### 6. Library and packages

- More modules: CSV, zip reading, WebSocket, SQL beyond SQLite, and
  HTTP/2.
- A package registry next to Git dependencies.

### Security

The TLS and cryptography code in `std/tls` and `std/crypto` needs an
external audit before you rely on it to protect data that matters. See
[SECURITY.md](../SECURITY.md).

## Open design questions

| Question | Choices |
| --- | --- |
| Views in containers | A `List[ref str]` stores copies today. Either the spec says so, or the checker tracks container elements as views of their source. |
| `??` precedence | Mixing `??` with a comparison needs parentheses today. A fixed precedence would only relax that rule. |
| Allocation | Spelling for arenas and pluggable allocators. |
| `Weak[T]` | Reference cycles under `Shared[T]` leak; a weak handle needs a signature and a `Send` story. |
| Async | One IO surface with no colored functions needs a scheduler and stacks that fit "no runtime install". |

## Toward 1.0

1.0 promises that `core`, `alloc`, and `sys` keep their public
signatures, error variants, and effects within a major version
([api-contract.md](api-contract.md), section 12; release rules in
[versioning.md](versioning.md)). Before 1.0 ships:

- effects and the standard library annotations are in place;
- a deprecation attribute keeps a renamed item working with a warning;
- every target passes the verify gate from a release archive;
- the cryptography audit is published.

## Not planned

Mana won't add macros, compiler plugins, build scripts, conditional
compilation, a tracing garbage collector by default, exceptions, or
inheritance. The first four would make a fact about a declaration
depend on code outside it, and [vision.md](vision.md) explains that
rule. YAML and time zone data stay out of the standard library.

## Later

These come after the work above: a GUI library, SIMD, inline
assembly, memory mapping, 128-bit integers, bare-metal targets,
profiling, and a web playground.
