# Get started

## Install

Mana runs on Linux x86-64, macOS arm64, and Windows x86-64. A release
is one archive, and installing it takes three steps:

1. Download the archive for your platform.
2. Unpack it. The archive holds the `mana` executable and the `std/`
   directory next to it.
3. Add the unpacked directory to `PATH`.

The compiler finds `std/` next to its executable, so you can put the
directory anywhere you like. You don't need a C compiler or a linker to
build programs. Projects with Git dependencies also need `git`.

If you'd rather build from source, follow the steps in the repository
`README.md`, section Build from source.

## Run a program

Your first program greets two people. Save this as `hello.mana`:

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

Now run it:

```sh
mana run hello.mana
```

```text
hello, Ada
hello, Grace
```

`mana run` builds the program and runs it in one step. When you want to
keep the executable, build it instead:

```sh
mana build hello.mana -o hello
./hello
```

On Linux the executable is static and does not link a C library, so
you can copy it to another Linux machine, including a musl
distribution, and run it there. On macOS it links `libSystem`. On
Windows, name the output `hello.exe`.

Even this small program shows you a few things:

- `fn main()` is the entry point.
- `let` binds a name that you cannot change. `var` binds one that you can.
- `f"..."` strings put the value of each `{expression}` into the text.
- Statements end with `;`, and blocks use braces.

## Create a project

Once a program grows past one file, you'll want a project. A project is
a directory with a `mana.toml` manifest, and `mana init` makes one for
you:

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
  .gitignore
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

- Inside a project, `mana run`, `mana build`, `mana check`, and
  `mana test` don't need a file argument.
- Each file in `src/` is a module. `src/greet.mana` is the module
  `greet`, and `main.mana` imports it with `import greet;`.
- Only items marked `pub` are visible to other modules.

## Format and check

Two more commands keep your code tidy and correct as you go:

- `mana fmt file.mana` formats a file in place.
- `mana check file.mana` reports errors without building.

Next: [Data and functions](02-data.md).
