# Data and functions

In this chapter you'll build a small task list. Along the way you'll
meet structs, enums, lists, and `match`, plus the rule that shapes the
rest of Mana: every function states what it does with each parameter.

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

fn add(tasks: mut List[Task], title: str, priority: Priority) {
    tasks.push(Task(title = title, priority = priority));
}

fn finish(tasks: mut List[Task], title: str) -> bool {
    for task in mut tasks {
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
    add(mut tasks, "Write the report", .High);
    add(mut tasks, "Water the plants", .Low);
    if !finish(mut tasks, "Water the plants") {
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
Arguments to a constructor always name the field, so you can read a
constructor call without looking up the struct.

An `enum` lists variants. A variant can carry fields, as in
`Circle(radius: f64);`. When the type is known, you can write a variant
with a leading dot: `.High` instead of `Priority.High`.

`match` must cover every variant, and each arm is an expression. `if`
is an expression too, which is how `mark` gets its value.

## Read, mut, own

A parameter without a word is read-only. The function can't change it,
and the caller keeps it. `label(task: Task)` only reads its task.

A `mut` parameter can be changed, and the change is visible to the
caller. `add` and `finish` change the list, so their parameter is
`tasks: mut List[Task]`. The caller writes the same word:
`add(mut tasks, ...)`. That means you can read `main` and see which
calls change `tasks` without opening another file.

Inside `add`, `tasks` is already `mut`, so passing it on to another
function's `mut` parameter needs no word. The word only appears where a
value you own is lent out.

An `own` parameter takes ownership. The caller gives the value away and
can't use it after the call. You don't mark the move at the call; the
signature already says it:

```mana
struct Report {
    title: str;
}

fn archive(report: own Report) -> str {
    return "archived " + report.title;
}

fn main() {
    let report = Report(title = "Q3");
    print(archive(report));
}
```

If you use `report` after `archive(report)`, `mana check` stops the
build:

```text
report.mana:12:11: E_MOVE: use of moved value: report; to keep using it, pass copy(report) where it moves
    print(report.title);
          ^^^^^^
report.mana:11:11: note: moved here
    print(archive(report));
          ^^^^^^^
```

Leave out `mut` at a call that needs it, and the check stops there
too:

```text
tasks.mana:38:5: E_AUTHORITY: argument 'tasks' needs 'mut'
```

## Loops over lists

`for task in tasks` reads each element. `for task in mut tasks` lets
the loop body change each element in place, as `finish` does.

`tasks.iter()` returns an iterator with `map`, `filter`, `count`, and
other adapters. A closure is written `fn(task) { ... }`.

A `once fn` can be called once. Keep it in a variable that owns it, or
in a field of such a variable. If a function returns one, write
`let task = make_task(); task();`. A view of the function cannot call it.

## Memory

Mana has no garbage collector, and you never call `free`. Each value has
one owner, and the value is freed when its owner goes out of scope.
String and list storage is reference counted, so it's freed when the
last value that uses it goes out of scope.

Next: [Errors](03-errors.md).
