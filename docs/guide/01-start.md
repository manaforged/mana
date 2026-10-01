# Get started

## Install

Mana runs on Linux x86-64, macOS arm64, and Windows x86-64.

To install a release:

1. Download the archive for your platform.
2. Unpack it. The archive holds the `mana` executable and the `std/`
   directory next to it.
3. Add the unpacked directory to `PATH`.

The compiler finds `std/` next to its executable, so the directory can
live anywhere. It needs no C compiler, linker, or other system tools to
build programs.

To build from source instead, follow the steps in the repository
`README.md`, section Build from source.

## Run a program

Save this as `hello.mana`:

```mana
fn greeting(name: str) -> str {
    return f"hello, {name}";
}

fn main() {
    let names = ["Ada", "Grace"];
    for name in names {
        print(greeting(name));
    }
}
```

Run it:

```sh
mana run hello.mana
```

```text
hello, Ada
hello, Grace
```

`mana run` builds the program and runs it. To keep the executable, build
it:

```sh
mana build hello.mana -o hello
./hello
```

The executable has no runtime dependencies. On Windows, name the output
`hello.exe`.

Some things to notice:

- `fn main()` is the entry point.
- `let` binds a name that you cannot change. `var` binds one that you can.
- `f"..."` strings put the value of each `{expression}` into the text.
- Statements end with `;`, and blocks use braces.

## Create a project

A project is a directory with a `mana.toml` manifest:

```sh
mana init hello
cd hello
mana run
```

```text
created hello: mana run, mana test
hello, hello
```

`mana init` creates this layout:

```text
hello/
  mana.toml
  src/main.mana
  src/greet.mana
  tests/accept/greeting.mana
  tests/accept/greeting.expect
```

`mana.toml` names the entry file:

```toml
[package]
name = "hello"
version = "0.1.0"
entry = "src/main.mana"
```

Inside a project, `mana run`, `mana build`, `mana check`, and `mana test`
need no file argument. Each file in `src/` is a module: `src/greet.mana`
is the module `greet`, which `main.mana` imports with `import greet;`.
Only items marked `pub` are visible to other modules.

## Format and check

- `mana fmt file.mana` formats a file in place.
- `mana check file.mana` reports errors without building.

Next: [Data and authority](02-data.md).
