# Packages and tests

As a program grows, you'll split it into modules, pull in other
packages, and pin its behavior with tests. This chapter shows you all
three.

## Modules

Each `.mana` file is a module named after its path under the source
directory: `src/store.mana` is `store`, and `src/api/routes.mana` is
`api.routes`. `import store;` makes its `pub` items available as
`store.name`. `import store.{Note, open};` also brings the listed names
into scope.

Items without `pub` stay private to their module. A `pub const` is used
the same way as a function: `settings.LIMIT`.

## Libraries

A package without an entry file is a library. You create one with:

```sh
mana init shapes --lib
```

Its `mana.toml` has no `entry` line. Its code lives in
`src/shapes.mana` and other modules under `src/`.

| Command | In a library |
| --- | --- |
| `mana check` | Checks every module under `src/` |
| `mana test` | Runs the cases |
| `mana build`, `mana run` | Stop with an error, since there is no entry |

A program that depends on the library imports its modules by name:
`import shapes;`.

`mana check file.mana` also checks a single module that has no `main`.

## Git dependencies

A package is a Git repository with a `mana.toml`. To use one, run
`mana add` inside your project:

```sh
mana add https://example.com/you/greet.git
```

```text
added greet at 9e9aa17b2fa8
```

`mana add` does two things:

1. It adds the dependency to `mana.toml`:

   ```toml
   [dependencies]
   greet = { git = "https://example.com/you/greet.git" }
   ```

2. It pins the exact commit in `mana.lock`:

   ```toml
   [packages.greet]
   git = "https://example.com/you/greet.git"
   commit = "9e9aa17b2fa810d4959528226a5ea88c8806711f"
   ```

Commit both files. For each dependency, a build:

1. clones it into `.mana/deps/`,
2. checks out the locked commit,
3. adds its source directory to the import path.

So another machine gets the same commit, even after the dependency's
repository moves on.

| Option | Effect |
| --- | --- |
| `--rev v1.2.0` | Pins a tag, branch, or commit instead of the default branch |
| `--name greet` | Sets the dependency name. The default is the package name in the dependency's `mana.toml`, or the last part of the URL without `.git` |

To move to a newer commit, delete the dependency's entry from
`mana.lock` and build again. The build resolves the branch or tag and
writes the new commit back.

Dependencies of dependencies resolve the same way. If two packages pull
one dependency from different Git URLs, the build stops and names both.
If they ask for different commits of the same URL, the first one
resolved wins.

## Test cases

`mana test` runs the cases under `tests/accept`, `tests/reject`,
`tests/runtime`, `tests/diagnostics`, and `tests/holes` in a project. A case is a
program and an `.expect` file with the same name:

```mana
fn greeting(name: str) -> str {
    return f"hello, {name}";
}

fn main() {
    print(greeting("test"));
}
```

```text
case: run
status: 0
--- stdout
hello, test
--- stderr
```

The runner builds and runs each program, then compares its exit status,
standard output, and standard error with the `.expect` file.

- Cases run in parallel.
- Each case runs with the project root as its working directory. A case
  can open `tests/data/input.txt` wherever you run `mana test`.
- A case imports the project's modules from `src/` by name.

Put code that several cases share in a file ending in `_support.mana`
next to the cases, such as `tests/accept/server_support.mana`. The
runner does not treat it as a case. Cases import it with
`import server_support;`.

To test code that reads input, pass it a `Reader`. `io.BytesReader`
reads from bytes or a string in memory:

```mana
import io.{BytesReader, IOError, Reader};

fn count_bytes[R: Reader](input: write R) -> int ! IOError {
    return input.read_all()?.len();
}

fn main() ! IOError {
    var input = BytesReader.from_str("three words here");
    print(count_bytes(write input)?);
    return .Ok;
}
```

| Command | Effect |
| --- | --- |
| `mana test name` | Runs the cases whose names contain `name` |
| `mana test --bless` | Writes the `.expect` files from the current output, and creates one for each new case |
| `mana test --repeat` | Runs every case twice in different orders and fails any case whose output changes |

Read the diff from `--bless` before you commit it. Without `--bless`, a
case with no `.expect` file fails.

A case with `case: reject` expects the build to fail, with `status: 1`
and the expected diagnostics under `--- stderr`. Use it to test that a
mistake stays an error.

Next: [Debugging](09-debugging.md).
