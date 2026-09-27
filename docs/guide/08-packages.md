# Packages and tests

## Modules

Each `.mana` file is a module named after its path under the source
directory: `src/store.mana` is `store`, and `src/api/routes.mana` is
`api.routes`. `import store;` makes its `pub` items available as
`store.name`. `import store.{Note, open};` also brings the listed names
into scope.

Items without `pub` stay private to their module.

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

Commit both files. A build clones each dependency into `.mana/deps/`,
checks out the locked commit, and adds the dependency's source directory
to the import path. Another machine that builds the project gets the
same commit, even after the dependency's repository moves on.

Options:

- `--rev v1.2.0` pins a tag, branch, or commit instead of the default
  branch.
- `--name greet` sets the dependency name. The default is the last part
  of the URL without `.git`.

To move to a newer commit, delete the dependency's entry from
`mana.lock` and build again. The build resolves the branch or tag and
writes the new commit back.

Dependencies of dependencies resolve the same way. If two packages need
different commits of one dependency, the build stops and names both.

## Test cases

`mana test` runs the cases under `tests/` in a project. A case is a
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

The runner builds each program, runs it, and compares the exit status,
standard output, and standard error with the `.expect` file. It runs the
cases in parallel.

- `mana test name` runs the cases whose names contain `name`.
- `mana test --bless` rewrites the `.expect` files from the current
  output. Read the diff before you commit it.
- `mana test --repeat` runs every case twice in different orders and
  fails any case whose output changes.

A case with `case: reject` expects the build to fail, with `status: 1`
and the expected diagnostics under `--- stderr`. Use it to test that a
mistake stays an error.

Next: [Debugging](09-debugging.md).
