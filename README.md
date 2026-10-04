# Mana

Mana is a systems programming language for software that people and
coding agents write together.

Mana compiles to native executables and checks memory safety and thread
safety at compile time, without a garbage collector. It's meant to be
as easy to read and write as a scripting language: types are inferred
inside functions, there are no lifetime variables, and the standard
library comes with HTTP, TLS, JSON, SQLite, and threads.

Every function says which arguments it changes (`write`) and which it
takes ownership of (`own`). A call that changes your value says so too,
and a call that takes it needs no mark, because the compiler stops you
from using the value afterwards:

```mana
finish(write task);
archive(note);
```

You can see which calls change your data without opening the function,
and so can an agent. Compiler errors have stable codes, and
`mana check --json` returns them with fixes that tools can apply.

Mana is experimental. 0.1.0 is the first release, and the language will
change before 1.0. The [whitepaper](docs/whitepaper.md) covers the
design and what this release implements.

## Install

Grab the archive for your platform from the
[releases page](https://github.com/manaforged/mana/releases), unpack it,
and put the folder on your `PATH`. The `mana` executable looks for
`std/` next to itself, so keep the folder together. On Linux:

```sh
curl -LO https://github.com/manaforged/mana/releases/download/v0.1.0/mana-v0.1.0-linux-x86_64.tar.gz
tar -xzf mana-v0.1.0-linux-x86_64.tar.gz
export PATH="$PWD/mana-v0.1.0-linux-x86_64:$PATH"
mana --version
```

The `export` only lasts for the current shell, so add it to your shell
profile to keep it.

- macOS on Apple silicon: the same steps with
  `mana-v0.1.0-macos-arm64.tar.gz`. If you downloaded it in a browser
  and macOS refuses to open `mana`, run
  `xattr -dr com.apple.quarantine mana-v0.1.0-macos-arm64`. Intel Macs
  are not supported.
- Windows x86-64: unpack `mana-v0.1.0-windows-x86_64.zip`, add the
  unpacked folder to your `PATH`, and run `mana --version`.

Each archive also includes the guide.

## Platforms

| Target | Release archive | Build the compiler from source |
| --- | --- | --- |
| Linux x86-64 (glibc) | yes | yes |
| macOS arm64 | yes | yes |
| Windows x86-64 | yes | cross build from Linux or macOS with `--target windows` |

To build programs you only need `mana` and `std/`. No C compiler,
assembler, or linker is involved. Projects with Git dependencies also
need `git`, and programs that use `sqlite` link the system SQLite
library.

## Build from source

`./mana` at the repository root is a shell script. Its first step uses
`cc` to assemble the compiler snapshot in `bootstrap/`, so you need
Linux x86-64 or macOS arm64 with `cc` on your `PATH`. Windows has no
snapshot, so use the release archive or a cross build there.

1. Build the first compiler from the snapshot:

   ```sh
   ./mana bootstrap
   ```

2. Rebuild the compiler with itself, then swap it in:

   ```sh
   ./mana build mana.mana -o .mana/build/mana2
   mv .mana/build/mana2 .mana/build/mana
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
    print(archive(note));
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
A call that passes a named value to a `write` parameter repeats the
word. A value passed to an `own` parameter moves without a mark, and a
method that changes its receiver needs no mark either, so
`tasks.push(...)` has no `write`.

If you remove `write` from `finish(write tasks[0])`, `mana check`
reports:

```text
tasks.mana:22:5: E_AUTHORITY: argument 'task' needs 'write'
    finish(tasks[0]);
    ^^^^^^
```

`mana check --json` reports the same error as data, with the edit that
fixes it (abridged):

```json
{
  "code": "E_AUTHORITY",
  "message": "argument 'task' needs 'write'",
  "fix": {"op": "edit", "span": {"line": 22, "column": 12}, "text": "write "}
}
```

`own` moves the value. If you add `print(note.title);` after
`archive(note)`, `mana check` reports:

```text
tasks.mana:29:11: E_MOVE: use of moved value: note; to keep using it, pass copy(note) where it moves
    print(note.title);
          ^^^^
tasks.mana:28:11: note: moved here
    print(archive(note));
          ^^^^^^^
```

To learn the language by building programs, read
[the guide](docs/guide/README.md). More programs are in `examples/`. To
start a project with a `mana.toml`, run `mana init NAME`.

## Limits

- The TLS and cryptography code has not had an external audit. See
  [SECURITY.md](SECURITY.md).
- Strings and lists are reference counted. Compile-time ownership for
  them is planned before 1.0.
- Linux executables link glibc, so musl distributions such as Alpine
  cannot run them. Intel Macs are not supported.
- The full list is in [CHANGELOG.md](CHANGELOG.md), section Known
  limitations.

## Toward 1.0

With 1.0, the language and the standard library's public API stop
changing within a major version. Before then:

- functions declare their effects, as they declare errors today;
- the compiler tracks ownership of strings and lists in place of
  reference counts;
- builds become incremental;
- the compiler reports which declarations an edit reads, for people and
  agents;
- the TLS and cryptography code gets an external audit.

[docs/roadmap.md](docs/roadmap.md) gives the order.

## Contributing

Mana isn't taking external pull requests until its API settles. If you
find a bug or want a feature, please open an
[issue](https://github.com/manaforged/mana/issues). The maintainers'
commands and the rules for changing source are in
[docs/repo-map.md](docs/repo-map.md).

## Documentation

| Page | Read it for |
| --- | --- |
| [docs/guide/README.md](docs/guide/README.md) | Learning Mana by building programs |
| [docs/whitepaper.md](docs/whitepaper.md) | The design and what 0.1.0 implements |
| [docs/spec.md](docs/spec.md) | The language rules |
| [api/std.md](api/std.md) | Every public standard library item |
| [docs/roadmap.md](docs/roadmap.md) | The work after 0.1.0, in order |
| [docs/versioning.md](docs/versioning.md) | What a release promises |

The design pages and the page that owns each topic are listed in
[docs/repo-map.md](docs/repo-map.md), section Documentation.

## License

MIT. See [LICENSE](LICENSE).
