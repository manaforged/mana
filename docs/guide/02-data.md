# Data and authority

This chapter builds a small task list. It shows structs, enums, lists,
`match`, and the rule that makes Mana different: every function states
what it does with each parameter.

```mana
enum Priority {
    Low;
    High;
}

struct Task {
    title: str;
    priority: Priority = .Low;
    done: bool = false;
}

fn add(tasks: write List[Task], title: str, priority: Priority) {
    tasks.push(Task(title = title, priority = priority));
}

fn finish(tasks: write List[Task], title: str) -> bool {
    for task in write tasks {
        if task.title == title {
            task.done = true;
            return true;
        }
    }
    return false;
}

fn label(task: Task) -> str {
    let mark = if task.done { "x" } else { " " };
    let flag = match task.priority {
        .Low => "",
        .High => " (!)",
    };
    return f"[{mark}] {task.title}{flag}";
}

fn main() {
    var tasks: List[Task] = [];
    add(write tasks, "Write the report", .High);
    add(write tasks, "Water the plants", .Low);
    if !finish(write tasks, "Water the plants") {
        print("no such task");
    }
    for task in tasks {
        print(label(task));
    }
    let open = tasks.iter().filter(fn(task) { return !task.done; }).count();
    print(f"{open} open");
}
```

```text
[ ] Write the report (!)
[x] Water the plants
1 open
```

## Structs and enums

A `struct` groups named fields. A field can have a default, so
`Task(title = title)` sets `priority` to `.Low` and `done` to `false`.
Arguments to a constructor always name the field.

An `enum` lists variants. A variant can carry fields, as in
`Circle(radius: f64);`. When the type is known, you can write a variant
with a leading dot: `.High` instead of `Priority.High`.

`match` must cover every variant, and each arm is an expression. `if`
is an expression too, which is how `mark` gets its value.

## Read, write, own

A parameter without a word is read-only. The function cannot change it,
and the caller keeps it. `label(task: Task)` only reads its task.

A `write` parameter can be changed, and the change is visible to the
caller. `add` and `finish` change the list, so their parameter is
`tasks: write List[Task]`. The caller writes the same word:
`add(write tasks, ...)`. A reader of `main` sees which calls change
`tasks` without opening another file.

An `own` parameter takes ownership. The caller gives the value away and
cannot use it after the call:

```mana
struct Report {
    title: str;
}

fn archive(report: own Report) -> str {
    return "archived " + report.title;
}

fn main() {
    let report = Report(title = "Q3");
    print(archive(own report));
}
```

If you use `report` after `archive(own report)`, `mana check` stops the
build:

```text
report.mana:12:11: E_MOVE: use of moved value: report; to keep using it,
pass copy(report) where it moves
```

If you leave out `write` at a call that needs it, the check also stops:

```text
tasks.mana:38:5: E_AUTHORITY: argument 'tasks' needs 'write'
```

## Loops over lists

`for task in tasks` reads each element. `for task in write tasks` lets
the loop body change each element in place, as `finish` does.

`tasks.iter()` returns an iterator with `map`, `filter`, `count`, and
other adapters. A closure is written `fn(task) { ... }`.

## Memory

Mana has no garbage collector. Each value has one owner, and the value
is freed when its owner goes out of scope. Strings, lists, and maps free
their memory the same way. You never call `free`.

Next: [Errors](03-errors.md).
