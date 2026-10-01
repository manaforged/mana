# Mana

Mana is an experimental systems programming language. Programs compile
ahead of time to native executables with no garbage collector, and
outside `unsafe` blocks the compiler checks memory safety and thread
safety. The language is small: types are inferred inside a function
body, `if` and `match` are expressions, strings are `f"..."`, and there
are no macros, compiler plugins, or build scripts. The standard library
covers HTTP, TLS, JSON, SQLite, and threads.

Mana is built for code that people and coding agents write together. A
function marks each parameter it changes `write` and each one it takes
`own`, and a call that changes or takes a named value repeats the word:
`finish(write task)`, `archive(own task)`. A reader sees what a call
does without opening the function. Every compiler error has a stable
code, and `mana check --json` reports it with, where one exists, a fix
a tool can apply.

Version 0.1.0 is the first release. Expect breaking changes before 1.0.

[docs/whitepaper.md](docs/whitepaper.md) explains the design and what
version 0.1.0 implements.

## Install

Download the archive for your platform from the
[releases page](https://github.com/manaforged/mana/releases), unpack it,
and put the `mana` executable on your `PATH`. Keep the `std/` directory
next to the executable. On Linux:

```sh
curl -LO https://github.com/manaforged/mana/releases/download/v0.1.0/mana-v0.1.0-linux-x86_64.tar.gz
tar -xzf mana-v0.1.0-linux-x86_64.tar.gz
export PATH="$PWD/mana-v0.1.0-linux-x86_64:$PATH"
mana --version
```

On macOS use `mana-v0.1.0-macos-arm64.tar.gz`. On Windows, unpack
`mana-v0.1.0-windows-x86_64.zip`. Each archive also holds the guide.

## Platforms

| Target | Bootstrap | Builds the compiler | System tools for builds |
| --- | --- | --- | --- |
| Linux x86-64 (glibc) | yes | yes | none |
| macOS arm64 | yes | yes | none |
| Windows x86-64 | no | yes | none |

Windows has no bootstrap snapshot. To get a Windows compiler, build it from
Linux or macOS with `--target windows`.

## Build from source

Requirements:

- Linux x86-64 or macOS arm64 to bootstrap. Windows needs a compiler built
  on one of those, or the release archive.
- `cc` on `PATH`. The bootstrap step uses it to assemble and link the
  snapshot.

Steps:

1. Build the first compiler from the snapshot in `bootstrap/`:

   ```sh
   ./mana bootstrap
   ```

2. Rebuild the compiler with itself:

   ```sh
   ./mana build mana.mana -o .mana/build/mana
   ```

Build output goes under `.mana/build/`.

## Usage

Save this as `tasks.mana`:

```mana
struct Task {
    title: str;
    done: bool = false;
}

fn add(tasks: write List[Task], title: str) {
    tasks.push(Task(title = title));
}

fn finish(task: write Task) {
    task.done = true;
}

fn archive(task: own Task) -> str {
    return task.title;
}

fn main() {
    var tasks: List[Task] = [];
    add(write tasks, "Write the parser");
    add(write tasks, "Ship the release");
    finish(write tasks[0]);
    for task in tasks {
        let mark = if task.done { "[x]" } else { "[ ]" };
        print(f"{mark} {task.title}");
    }
    let note = Task(title = "Old note");
    print(archive(own note));
}
```

Run it:

```sh
mana run tasks.mana
```

```text
[x] Write the parser
[ ] Ship the release
Old note
```

A function only reads a parameter unless you mark it `write` or `own`.
A call that passes a named value to that parameter repeats the word. A
method call does not mark its receiver, so `tasks.push(...)` needs no
`write`. If you remove `write` from `finish(write tasks[0])`,
`mana check` reports:

```text
tasks.mana:22:5: E_AUTHORITY: argument 'task' needs 'write'
    finish(tasks[0]);
    ^^^^^^
```

To learn the language by building programs, read
[the guide](docs/guide/README.md). More programs are in `examples/`. To
start a project with a `mana.toml`, run `mana init NAME`. The full command
list is in [docs/repo-map.md](docs/repo-map.md), section Commands.

## Limits

- The TLS and cryptography code has not had an external audit. See
  [SECURITY.md](SECURITY.md).
- Linux executables link glibc, so musl distributions such as Alpine
  cannot run them.
- The full list is in [CHANGELOG.md](CHANGELOG.md), section Known
  limitations. The order of the work that removes them is in
  [docs/roadmap.md](docs/roadmap.md).

## Toward 1.0

Version 1.0 is the release where code written for Mana keeps compiling:
the language and the standard library hold their public signatures
within a major version. Before then, functions declare their effects the
way they declare errors today, strings and lists move from reference
counts to ownership the compiler tracks, builds become incremental, the
compiler tells an agent which declarations an edit touches, and the
cryptography code gets an external audit.
[docs/roadmap.md](docs/roadmap.md) gives the order.

## Contributing

Mana does not accept external pull requests until its API is more stable.
To report a bug or request a feature, open an
[issue](https://github.com/manaforged/mana/issues). The steps below are the
maintainers' workflow.

- `./mana test` runs the conformance cases in `tests/`.
- `./mana verify` runs the full gate: the cases, the compiler fixpoint, and
  the snapshot check. Every change must pass it.
- `./mana fmt file.mana` formats a file, and `./mana check-style` checks
  the style limits in [docs/style.md](docs/style.md).
- New syntax that the compiler or `std` uses lands in two steps, each with a
  new snapshot: [docs/repo-map.md](docs/repo-map.md), section New syntax
  lands in two steps. Don't edit `bootstrap/` by hand.

## Documentation

Each topic has one authority page. If two pages disagree, the page in this
table wins for its topic, and the other page is a defect.

| Topic | Authority |
| --- | --- |
| Learning Mana by building programs | [docs/guide/README.md](docs/guide/README.md) |
| The design and the state of this release | [docs/whitepaper.md](docs/whitepaper.md) |
| Work after this release, in order | [docs/roadmap.md](docs/roadmap.md) |
| Goals and design rule | [docs/vision.md](docs/vision.md) |
| Invariants and design rules | [docs/pillars.md](docs/pillars.md) |
| Spelling of everyday code | [docs/surface.md](docs/surface.md) |
| Language rules, one statement each | [docs/spec.md](docs/spec.md) |
| Views, regions, loans | [docs/regions.md](docs/regions.md) |
| Agent queries, identity, transactions | [docs/agents.md](docs/agents.md) |
| Standard library API shape | [docs/api-contract.md](docs/api-contract.md) |
| Versions and compatibility | [docs/versioning.md](docs/versioning.md) |
| Compiler representation | [docs/compiler-model.md](docs/compiler-model.md) |
| Layout, owners, commands, cases | [docs/repo-map.md](docs/repo-map.md) |
| Source style | [docs/style.md](docs/style.md) |

Reading order: whitepaper, vision, pillars, surface, spec, regions.
Before you change source, read repo-map and style.

## License

MIT. See [LICENSE](LICENSE).
