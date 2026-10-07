# Debugging

When something goes wrong, Mana gives you a clear report at each stage:
diagnostics when you build, a backtrace when the program panics, and
source-level breakpoints in a debugger.

## Diagnostics

`mana check` reports each problem as `file:line:column: CODE: message`,
with the source line and a caret under the span:

```text
tasks.mana:38:5: E_AUTHORITY: argument 'tasks' needs 'mut'
    add(tasks, "Water the plants", .Low);
    ^^^
```

Codes that start with `E_` are errors. Codes that start with `W_` are
warnings, such as an unused import, and don't stop the build. Many
messages say how to fix the problem, as in `pass copy(report) where it
moves`.

If you're building an editor plugin or another tool, `mana check --json`
prints the same diagnostics as a JSON object with byte offsets.

## Panics and backtraces

Here's a program that divides by zero on its second call:

```mana
fn average(values: List[int]) -> int {
    var sum = 0;
    for value in values {
        sum += value;
    }
    return sum / values.len();
}

fn main() {
    print(average([4, 8]).to_str());
    print(average([]).to_str());
}
```

```text
$ mana build crash.mana -o crash
$ ./crash
6
division by zero at crash.mana:6:16
  at average (crash.mana:6:16)
  at main (crash.mana:11:11)
```

A panic prints the reason, the source location, and one line per
function call, then exits with status 1. The same format appears for
`panic("...")`, an index out of range, an integer overflow,
and a failed `todo`.

## Debuggers

Executables carry DWARF line information on Linux and macOS, so you can
set breakpoints on source lines in `lldb` and `gdb`:

```text
$ lldb ./crash
(lldb) breakpoint set --file crash.mana --line 6
Breakpoint 1: where = crash`crash.average + 296 at crash.mana:6:5
(lldb) run
* thread #1, stop reason = breakpoint 1.1
    frame #0: crash`crash.average at crash.mana:6:5
(lldb) bt
```

Function names in the debugger have the form `module.function`, such as
`crash.average`. Locals are described as well. `frame variable` in
lldb, or `info locals` in gdb, prints a number, a record, or a tuple.
A string or a list prints its type only. Its characters and elements
are not in the debug information yet.

Windows builds write a PDB file next to the executable. Keep both files
together. LLDB can use the PDB for source breakpoints, stepping, and the
same supported local values.

## Memory statistics

Set `MANA_STATS=1` to print allocation counts when the program exits
normally. For the task list from [Data and functions](02-data.md):

```text
$ MANA_STATS=1 ./tasks
[ ] Write the report (!)
[x] Water the plants
1 open
mana stats: allocs=18 frees=18 live=0
```

`live` is the number of allocations that the program never freed. If
it's above zero at exit, you have a leak.

## Inspecting the compiler's view

These commands show you what the compiler sees in your code:

- `mana inspect file.mana --json` prints the syntax tree, types,
  bindings, and checked code with source spans.
- `mana allocs file.mana` lists every place in your files that
  allocates.
- `mana holes file.mana` lists the `todo` holes that the program still
  has.

Next: [Graphs and stable ids](10-graphs.md).
