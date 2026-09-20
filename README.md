# Mana

Mana is a native programming language for people and AI agents.

We want the ease of a high-level language, ownership safety, and a standard
library that covers the things people build every day. Files, HTTP, JSON,
databases, command-line tools. Common tasks should have an official solution.

For agents, the goal is access to the compiler's understanding of a program:
find references, inspect ownership, make structured edits, and check what a
change affects.

It's early. Mana can compile its own compiler and run small programs. Most of
the language and standard library are still ahead of us. The design is in
[docs/pillars.md](docs/pillars.md).
Code conventions are in [docs/style.md](docs/style.md).

## Requirements

- `clang++` with C++20 support and a C++ standard library.
- macOS or Linux. Builds have been checked on macOS ARM64 and Linux x86-64.

The compiler currently generates C++ and uses `clang++` to produce native
executables.

## Install

From the repository root, build the first compiler:

```sh
./mana bootstrap
```

Rebuild it with Mana:

```sh
./mana build
```

The first compiler comes from the generated C++ snapshot in `bootstrap/`.
After that, Mana builds Mana. Build output goes under `.mana/build/`.

## Usage

Run the [standard library example](examples/stdlib.mana):

```sh
./mana run examples/stdlib.mana
```

```mana
import text;
import process;

fn main() {
    mut words = List[str]();
    list_push(words, own "batteries");
    list_push(words, own "included");
    print(list_get(words, 0) + " " + list_get(words, 1));
    print(text_replace("Mana builds Mana", "builds", "compiles"));
    print(list_len(process_args()));
}
```

Check the compiler's source:

```sh
./mana check
```

Inspect signatures, parameter authority, and explicit copy sites as JSON:

```sh
./mana inspect --json
```

Function parameters describe what the function can do with a value:

- READ is the default. The function can read the value.
- `write` lets the function change a value passed from a mutable binding.
- `own` transfers a non-trivial value to the function. Spell it at the call
  site too: `enqueue(own user)`. The original binding is then unavailable.

Assignment and return move strings, lists, and structs with non-trivial fields.
Use `copy(value)` when you need to retain the original. Integers, booleans, and
structs made only of those types copy implicitly.

`list_get` reads an element. Use `copy(list_get(items, index))` to retain a
non-trivial element. List insertion and replacement take `own` arguments.

Check source style with `./mana check-style`. After changing the compiler,
regenerate its bootstrap with `./mana snapshot`; this requires clang-format
19.1.7. Normal builds do not require the formatter.

## Limits

The language currently has functions, structs, `int`, `bool`, `str`, and
`List[T]`. Integers are checked signed 64-bit values. Imports share one namespace.

Borrowed returns (`-> ref T`) are rejected. A non-trivial `list_get` result
requires a named list. Full lifetime analysis, allocation effects, and agent
editing tools still need to be built. Compiler checks run from scratch.

The bundled library currently covers text, typed lists, files, paths, and
processes. HTTP, JSON, SQL, and async support are not implemented yet.
Expect the language and library APIs to change.
