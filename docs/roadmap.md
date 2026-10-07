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

### 1. Platforms

- Linux without the C library. This needs system calls in `std/os`, a
  thread start in the runtime, and a DNS resolver written in Mana.
  Executables then become static, so musl distributions such as Alpine
  can run them.
- A documented starting point on Windows. Today a Windows compiler
  comes from the release archive or a cross build, because Windows has
  no assembler to build the bootstrap snapshot.

### 2. Speed

- A copy of a list or string still duplicates its buffer. The remaining
  work reuses a buffer that has one owner, using data flow.
- The build cache skips a rebuild when the compiler, the source tree,
  the check status, and the output digest match. The remaining work
  rebuilds one changed declaration from its id and the facts it read.

The speed targets are in [pillars.md](pillars.md), Pillar 5. Any speed
claim ships with its measurement in `bench/`.

### 3. Effects

Function types carry effect rows through callbacks and trait
signatures. Modules such as `fs`, `process`, and `http` declare
effects on their operations. The remaining work is an effect on every
boundary that 1.0 will freeze. The design stays on
[pillars.md](pillars.md).

### 4. Tools for agents

`context` and `diff` report the references and declaration changes a
check recorded, and the report states its coverage. Transactions commit
an edit through a native lock and an atomic journal. What remains is
the exact set of declarations an edit must read. That needs the
per-declaration ids from step 2. [agents.md](agents.md) describes the
design.

### 5. Library and packages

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
| `??` precedence | Mixing `??` with a comparison needs parentheses today. A fixed precedence would only relax that rule. |
| Allocation | Spelling for arenas and pluggable allocators. |
| `Weak[T]` | Reference cycles under `Shared[T]` leak; a weak handle needs a signature and a `Send` story. |
| Async | One IO surface with no colored functions needs a scheduler and stacks that fit "no runtime install". |

## Toward 1.0

1.0 promises that `core`, `alloc`, and `sys` keep their public
signatures, error variants, and effects within a major version
([api-contract.md](api-contract.md), section 12; release rules in
[versioning.md](versioning.md)). Before 1.0 ships:

- an effect on every standard-library boundary that 1.0 freezes;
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
