# The Mana guide

This guide teaches Mana by building programs. Each chapter gives you a
working program, runs it, and then walks through the parts that are new.
Every `mana` code block in the guide is a complete program, and
`./mana verify` type-checks each one, so what you read is code that
compiles.

1. [Get started](01-start.md): install Mana, run a program, and create a
   project.
2. [Data](02-data.md): structs, enums, lists, `match`, and functions
   that change their arguments.
3. [Errors](03-errors.md): error enums, `!`, `?`, and `??`.
4. [A command-line tool](04-cli.md): arguments, files, maps, sorting, and
   terminal color.
5. [Typed data](05-typed-data.md): JSON and TOML into structs.
6. [Threads](06-threads.md): threads, channels, mutexes, and atomics.
7. [A web service](07-web-service.md): an HTTP JSON API on SQLite with
   graceful shutdown.
8. [Packages and tests](08-packages.md): projects, Git dependencies, and
   test cases.
9. [Debugging](09-debugging.md): diagnostics, backtraces, and debuggers.
10. [Graphs and stable ids](10-graphs.md): arenas, cycles, and removal.

For the standard library, [api/std.md](../../api/std.md) lists every
public item with its signature. In a checkout of the repository,
`mana doc` turns it into a reference with a compiled example for each
item.
