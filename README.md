# Mana

Mana is a systems programming language that checks memory safety and
thread safety at compile time, with no garbage collector and no
lifetime variables.

It compiles to native executables for Linux, macOS, and Windows. Types
are inferred inside functions, and the standard library includes HTTP,
TLS, JSON, SQLite, and threads.

The examples and installation instructions on this page use Mana 0.1.0.
The default branch contains unreleased changes; its build instructions
are under [Build from source](#build-from-source).

Save this as `tasks.mana`:

```mana
struct Task {
    title: str;
    done: bool = false;
}

fn finish(task: write Task) {
    task.done = true;
}

fn main() {
    var tasks: List[Task] = [];
    tasks.push(Task(title = "Write the parser"));
    tasks.push(Task(title = "Ship the release"));
    finish(write tasks[0]);
    for task in tasks {
        let mark = if task.done { "[x]" } else { "[ ]" };
        print(f"{mark} {task.title}");
    }
}
```

```sh
mana run tasks.mana
```

```text
[x] Write the parser
[ ] Ship the release
```

Parameters are read-only unless the function marks them `write`. When you
pass a value of your own to a `write` parameter, you write `write` at the
call too, so `finish(write tasks[0])` shows that `tasks` changes without
you opening `finish`. Leave it out and `mana check` stops:

```text
tasks.mana:14:5: E_AUTHORITY: argument 'task' needs 'write'
    finish(tasks[0]);
    ^^^^^^
```

Use `own` at a call that takes a named value. After
`tasks.push(own task)`, using `task` again is a compile error.

Errors have stable codes. `mana check --json` returns diagnostics and
available fixes, so editors can show them and apply supported edits.

Mana is experimental. 0.1.0 is the first release, and the language will
change before 1.0.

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
| Linux x86-64 | yes | yes |
| macOS arm64 | yes | yes |
| Windows x86-64 | yes | cross build, then rebuild on Windows |

To build programs you only need `mana` and `std/`. No C compiler,
assembler, or linker is involved. Projects with Git dependencies also
need `git`, and programs that use `sqlite` link the system SQLite
library.

## Build from source

The default branch uses development syntax, including `mut` in place of
0.1.0's `write`. Use the [development guide](docs/guide/README.md) with
a compiler built from this branch.

`./mana` at the repository root is a shell script. Its first step uses
`cc` to assemble the compiler snapshot in `bootstrap/`. That snapshot
exists for Linux x86-64 and macOS arm64, so those hosts need `cc` on
`PATH`. Windows has no snapshot and no assembler step.

### Linux and macOS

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

### Windows

A Windows compiler starts as a cross build. On Linux or macOS, after
the steps above:

```sh
./mana build mana.mana --target windows -o mana.exe
```

Copy `mana.exe` into a checkout of this repository and build the
compiler on Windows:

```powershell
$env:MANA_HOME = (Get-Location).Path
New-Item -ItemType Directory -Force -Path .mana\build | Out-Null
Copy-Item mana.exe .mana\build\mana.exe
.\.mana\build\mana.exe build mana.mana -o .mana\build\mana-next.exe
.\.mana\build\mana-next.exe --version
```

`tests\verify.ps1` expects the compiler at `.mana\build\mana.exe` and
runs the format check, fixpoint, examples, apps, guide programs, and
test cases. The style and snapshot checks stay on Linux and macOS.

## Next steps

- [The guide](https://github.com/manaforged/mana/blob/v0.1.0/docs/guide/README.md)
  teaches the language by building a
  command-line tool, a web service, and a threaded program.
- The [0.1.0 examples](https://github.com/manaforged/mana/tree/v0.1.0/examples) have more programs.
- `mana init NAME` starts a project with a `mana.toml`.

## Limits

- The TLS and cryptography code has not had an external audit. See
  [SECURITY.md](SECURITY.md).
- The 0.1.0 runtime uses reference counts for string and list storage.
- The 0.1.0 Linux archive requires glibc. Development builds produce static
  Linux executables. Intel Macs are not supported.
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
[docs/repo-map.md](docs/repo-map.md). See
[CONTRIBUTING.md](CONTRIBUTING.md) for the information to include in a report.

## Documentation

The guide, language reference, and API links below describe 0.1.0.
The roadmap and versioning policy describe ongoing development.

| Page | Read it for |
| --- | --- |
| [docs/guide/README.md](https://github.com/manaforged/mana/blob/v0.1.0/docs/guide/README.md) | Learning Mana by building programs |
| [docs/whitepaper.md](https://github.com/manaforged/mana/blob/v0.1.0/docs/whitepaper.md) | The design and what 0.1.0 implements |
| [docs/spec.md](https://github.com/manaforged/mana/blob/v0.1.0/docs/spec.md) | The language rules |
| [api/std.md](https://github.com/manaforged/mana/blob/v0.1.0/api/std.md) | Every public standard library item |
| [docs/roadmap.md](docs/roadmap.md) | The work after 0.1.0, in order |
| [docs/versioning.md](docs/versioning.md) | What a release promises |

The design pages and the page that owns each topic are listed in
[docs/repo-map.md](docs/repo-map.md), section Documentation.

## License

MIT. See [LICENSE](LICENSE).
