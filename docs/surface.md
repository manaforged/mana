# Mana surface lock

This page locks the shape of everyday Mana: declarations, statements, calls,
indexing, iteration, and printing. It sits under [pillars.md](pillars.md),
which owns the invariants, and above the [implementation map](implementation-map.md),
which owns milestones. Method inventories are provisional and live in
[library-draft.md](library-draft.md) until traits land. Every "Rejected"
note below is the written reason Pillar 10 requires for a departure; the
cold-read test on that pillar is how this page is judged.

Section 0 is one complete program plus every rule it follows. Later sections
state one rule each, its spelling, and the rejected alternative. **v1 limit**
marks a deliberate exclusion. Change a rule here before changing the grammar
or a library name. Nothing here derives a signature from a body.

## 0. One complete program

```mana
import process;

@derive(Display)
enum Priority {
    Low;
    Medium;
    High;
}

struct Task {
    title: str;
    priority: Priority;
    done: bool = false;
}

@derive(Display)
enum TodoError {
    OutOfRange(index: int);
}

fn add(tasks: write List[Task], title: str, priority: Priority) {
    tasks.push(own Task(title = title, priority = priority));
}

fn complete(tasks: write List[Task], index: int) ! TodoError {
    if index < 0 || index >= tasks.len() {
        return .Err(.OutOfRange(index));
    }
    tasks[index].done = true;
    return .Ok;
}

fn summary(tasks: List[Task]) -> str {
    var done = 0;
    for task in tasks {
        if task.done {
            done += 1;
        }
    }
    return f"{tasks.len()} tasks, {done} done";
}

fn main() ! TodoError {
    var tasks: List[Task] = [];
    add(write tasks, "Buy milk", .High);
    add(write tasks, "Write code", .Medium);
    add(write tasks, "Exercise", .Low);
    complete(write tasks, 0)?;
    for task in tasks {
        let mark = if task.done { "[x]" } else { "[ ]" };
        print(f"{mark} {task.title} ({task.priority})");
    }
    print(summary(tasks));
    if process.args().len() > 1 {
        eprint("usage: todo");
        process.exit(1);
    }
    return .Ok;
}
```

Rules every Mana program follows:

- Every statement, struct field, and enum variant ends with `;`, except a
  statement that ends in a block: `if`, `for`, `while`, `match`, `guard`,
  `defer`. Blocks use braces. A binding is `let name = expr;`,
  `var name = expr;`, or `let name: Type = expr;`. `var` marks the
  binding assignable. A second `let` of the same name in one block
  shadows the earlier binding for the rest of the block. Bindings use
  `let`/`var`; parameters and call sites use `write`/`own` — the two
  pairs do not mix. (`let mut` was rejected: no other reference language
  but Rust uses it, and 40% of bindings in the compiler are mutable.) `if`, `for`, and
  `while` take no parentheses.
- A parameter is READ unless spelled `write` or `own`. Every call spells
  `write` or `own` on such an argument, temporaries included, unless the
  type is trivial (numbers, `bool`, `char`, views, and aggregates of them),
  which copies and passes bare; `own` on a trivial argument is accepted and
  the formatter removes it. A `write` or `own` parameter is a `var` binding
  inside the function.
- `if` and `match` are expressions where a value is expected. A branch is a
  braced single expression with no semicolon, or an arm `=> expr,`. Every
  branch yields the one type or is `Never`. In statement position bodies are
  blocks. A loop body and an arm body are blocks. No ternary.
- A statement arm is `.Variant(fields) => { ... },` with the comma. Arms are
  exhaustive. A function with `->` ends every path in `return`. A function
  `! E` with no value may end without `return .Ok;`.
- `fn name() -> T ! E` returns `Result[T, E]`. `fn name() ! E` returns
  `Result[(), E]`. `return .Err(e)` fails; `return .Ok(v)` or `return .Ok`
  succeeds; `?` propagates. No `throw`, no `catch`. `main` declares its set;
  the runtime prints an `.Err` and exits with code 1.
- `@derive(...)` sits on the line before a `struct` or `enum`. An enum in an
  error set must derive `Display`.
- Declarations, fields, and methods are private to the module unless `pub`.
  A `pub` signature or field cannot expose a private type. Inside one file
  everything is visible. Declarations may appear in any order. Each file is
  a module.
- `int` is `i64`. A literal takes the expected type when there is one, else
  `int`; out of range is a compile error. Division truncates toward zero.
  Division by zero and overflow are runtime failures in every build.

## 1. Authority is spelled at every call

`write` appears on every argument passed to a WRITE parameter. `own`
appears on every non-trivial place passed to an OWN parameter, because it
ends that binding's life. A temporary (a literal, an `f` string, a call
result) can only move, so it passes bare; `own` on it is allowed. A
trivial value (`numbers.push(42)`, `names.push(user.name)` for a view)
passes bare.
The spelling follows the parameter's instantiated type: `push` on a
`List[str]` takes `own`, even for a view argument that materializes; `push`
on a `List[ref str]` is bare. A WRITE receiver is bare; an OWN receiver takes
`own` before the place.

```mana
words.push("batteries");
words.push(own name);
queue.push(build_user());
rename(write user);
let taken = words.take();
```

OWN reduces to WRITE reduces to READ, never the other way (Pillar 1).
`own` binds to the whole place path before a method name, so
`own words.take()` moves `words`. `own user.name` and `for x in own
self.items` are rejected: OWN is whole value, and moving a field out of its
owner is rejected. Pass `copy(user.name)`, or edit the field in place with
`position` and `remove(index)`. The assignment operator never takes `own`;
`a = b;` already moves. An `own` receiver inside the right-hand call is
unaffected.

Rejected: `own` on temporaries. It carried no information, because a
temporary has no later use to warn about, and it was the most frequent
complaint from cold readers. Rejected: bare WRITE arguments. The doctrine
that the next line's authority is visible applies to WRITE more often than
to OWN.

## 2. Methods are functions in an `impl` block

The first parameter is `self` with a spelled authority. Method form is
canonical in stored source; `List.push(words, own x)` is accepted and
formatted to `words.push(own x)`.

```mana
impl List[T] {
    pub fn len(self) -> int { ... }
    pub fn push(write self, value: own T) { ... }
    pub fn take(write self) -> List[T] { ... }
}
```

`self` is READ. `write self` needs a WRITE-capable receiver: a `var`
binding, a `write` or `own` parameter, or a field path under one.
`own self` needs `own` before the receiver place.

Rejected: type-prefixed free functions (`list_push`) and extension methods
outside an `impl` for the type or a trait.

## 3. Type arguments are inferred from signatures only

A call omits `[T]` when every type parameter is fixed by the argument types or
by the expected type of the call. The expected type comes from a binding
annotation, a parameter type, a field type, or the enclosing function's return
type. Explicit `[T]` remains valid and wins. `empty[List[int]]()` stays
explicit because nothing fixes `T`. An ambiguous call names the unfixed
parameter. Trait bounds are `[T: Eq + Hash]`.

Rejected: whole-function inference. It derives a fact from a body.
Rejected: `<T>`. Brackets parse without lookahead; cold reads never guessed
wrong here.

## 4. Literals and construction

- List literal `[a, b, c]`. Element type from the elements or the expected
  type. Elements are moved. `[]` needs an expected type.
- Struct construction is named: `User(name = "Mana", age = 1)`. A field with
  a default (`done: bool = false;`) may be omitted. A struct with one field
  may be built positionally; the named form is canonical.
- An enum variant with one payload field is built positionally: `Some(42)`,
  `TodoError.OutOfRange(3)`. Two or more payload fields stay named.
- A variant is written without its enum when the expected type fixes it:
  `.Some(42)`, `return .Err(.OutOfRange(3));`, `add(write t, "x", .High)`.
  Patterns follow the same rule.
- 2-tuples: `(a, b)`, type `(A, B)`, fields `pair.0` and `pair.1`,
  destructure `let (key, value) = pair;`. A tuple of `Eq`, `Ord`, or `Hash`
  types is `Eq`, `Ord` (lexicographic), or `Hash`.
- Empty containers take the expected type: `var counts: Map[str, int] =
  Map();`, `Set()`, `[]`.
- `'a'` is a `char` literal. With an expected type of `u8` it is the ASCII
  byte, so `text.byte(i) == '0'` and `text.byte(i) - '0'` are legal; a
  non-ASCII literal there is `E_LITERAL`.
- `const NAME: int = 10;` at module scope. Constants are trivial types or
  `str`; evaluation covers literals and arithmetic on constants.
- `todo` is an expression of any expected type. It compiles, fails at
  runtime if reached, and is a tracked hole (`mana holes`, roadmap M12).
- `example name for Type.method { ... }` at module scope is compiled, run,
  and tracked as a test reaching the named entity.

**v1 limit**: positional multi-field structs, map literals, and tuples wider
than two are rejected.

## 5. Indexing

`items[i]` reads element `i` and yields a view for a non-trivial element.
`items[i] = value` replaces it and moves the value. `items[i].field =
value` writes through a `write ref` view and needs a WRITE-capable list.
Out of range is a runtime failure with a Mana message. An indexed
projection overlaps every element of the list for authority checking.

```mana
let name = words[0];
words[1] = "replaced";
tasks[0].done = true;
let retained = copy(words[0]);
```

A view binding ends at its last use on every path: liveness is flow-based,
computed from control flow, not from the block's text. Mutating `words`
while `name` is live is rejected. `copy` retains an element past a
mutation.

Rejected: indexing that returns `Option`. Out of range is a bug.
`items.at(i)` returns `Option[ref T]` when the index is data.

```mana
var state: Array[int, 8] = [0; 8];
let table: Array[str, 3] = ["a", "b", "c"];
fn total(values: Slice[int]) -> int { ... }
total(numbers);
total(state);
total(numbers.slice(1, 3));
sort_slice(write numbers);
```

`Array[T, N]` is fixed size and inline. `Slice[T]` is a view of a
`List` or `Array` range, passed without spelling where a `Slice` is
expected. Slice methods (`len`, `[i]`, `for`, `sort`, `reverse`) serve
lists and arrays alike. Rejected: Go-style slices that share capacity
and grow; a slice never changes length.

## 6. Loops and iteration

```mana
for word in words { ... }
for word in own words { ... }
for word in write words { ... }
for (index, word) in words.enumerate() { ... }
for i in 0..words.len() { ... }
while running { ... }
```

`for x in e` iterates any `Iterator`. A container yields READ views; `own`
moves it and each element; `write` yields `write ref` views. The loop binding
is fresh each iteration, so `kept.push(own word)` is legal inside
`for word in own words`. `break` and `continue` exist. `0..n` is a
half-open `Range[int]`, itself an `Iterator`. Adaptors (`map`, `filter`,
`enumerate`) are lazy; `to_list()` collects.

A destructuring match consumes a whole value: `match own pair { (a, b) => ... }`
moves the parts out together, so OWN stays whole-value. `replace(write
place, own value) -> T`, `swap`, and `Option.take(write self)` cover field
updates without partial moves.

Move state joins across reachable branches; a returning branch does not
change state after the conditional. **v1 limit**: an OWN transfer of an
outer binding inside a loop body stays rejected until liveness lands.
`for x in own` consumes a container.

## 7. Strings and characters

`str` is always valid UTF-8: every way to build one from outside bytes
checks it, strictly (`utf8.decode`, `fs.read`) or by replacing invalid
sequences with U+FFFD (`utf8.decode_lossy`, system text). Binary data is
`List[u8]`, and `text.bytes()` views a string's bytes as `Slice[u8]`.
`char` is a Unicode scalar. Indexing and lengths are in
bytes. `slice` on a non-boundary offset is a runtime failure. `chars()` is
a lazy `Iterator[char]`. `split_whitespace` and `trim` use Unicode
`White_Space`; `lower` and `upper` are full simple case mapping,
locale independent. `lines` splits on `\n` or `\r\n` with no empty tail.

A `var` binding of `str` is owned storage; `var out = ""; out.append(x);` is
legal and the literal is materialized once. `+` concatenates and allocates.
`trim` returns a view; `lower` and `upper` allocate.

Interpolation needs the prefix: `f"{expr}"`. Each expression needs `Display`;
`{{` and `}}` are literal braces; a plain `"..."` never interpolates. An
`f` string allocates once.

A `char` literal such as `'A'` takes an integer type where one is
expected, so `byte == 'A'` compares codes. `int(c)` and `char(n)` convert
explicitly. A `char` displays as its character.

`int`, sized integers, floats, `bool`, `char`, and `str` implement
`Display`. `str` implements `Eq`, `Ord`, and `Hash` as real impls in
`alloc`, not by fiat.

Rejected: a scalar-indexed `str`. Byte offsets are O(1) and what parsers
need. Rejected: unmarked interpolation. Brace-heavy text would need escaping
and the allocation would hide in the plain form.

## 8. Copies and views

Assignment moves. `copy(value)` is explicit for every non-trivial value; a
trivial value copies without it. `copy` works on any type that holds no
`Drop` value, at any depth, and is rejected otherwise: a resource handle,
or a struct or list that contains one, cannot be duplicated. Storage is the compiler's choice where semantics
permit, and every allocation and copy is a recorded fact. The one exception is the
view-to-owned rule from the pillars, narrowed to strings: a `ref str`
entering `str` storage materializes without `copy`, as a recorded
allocation. Every other `ref T` into `T` needs `copy(x)` even when
`T: Copy`.

Owned storage is a list element, a struct field, a map value, the payload of
an OWN parameter, a `var str` binding, and a `-> T` return. A READ `str`
parameter is a view, normatively. A `ref`-typed slot is not owned storage.
A `ref` to a trivial type is the value itself: `Option[ref int]` reads as
`Option[int]`. Materialization is structural: `(ref str, int)` entering a
`(str, int)` slot copies the string.

```mana
words.push(own line.slice(0, 5));
user.name = name.trim();
return words[0];
```

A `let` of a field or element binds a read view of that place, not a
move: `let first = users[0];` reads `first.name` without copying, and
`users` cannot change while `first` is still used. Storing or returning
the view (`saved.push(own first)`) materializes it with a recorded copy;
a view of a type that holds a `Drop` value cannot be stored. `var` from a
field or element still needs `copy(...)`, and `let y = x;` of a whole
local still moves. A `str` projection materializes as before, so a string
read from a field does not hold its owner.

`ref T` carries a region from the signature, never from a body. The rules,
elision, `write ref`, and the corpus are on the regions page.

## 9. Errors, `Option`, and `Never`

```mana
fn load(path: str) -> Config ! IOError { ... }
fn parse(text: str) -> Config ! ParseError | IOError { ... }
fn save(config: Config) ! IOError { ... }
```

`A | B` is a generated enum with one variant per member, `.IOError(e)` and
`.ParseError(e)`; `?` wraps on propagation when the callee's set is a subset.
`match` on a fallible call uses `.Ok(value)` and `.Err(error)`; a `()`
result matches `.Ok => { ... },`. A `Result` must be consumed or stored.
`?` on `Option[T]` in a function returning `Option[U]` returns `.None`. A
`match` in value position unwraps in place.

```mana
let count = match parse(text) {
    .Ok(config) => config.count,
    .Err(error) => 0,
};
guard .Some(port) = process.env("PORT") else { return .Err(.NoPort); }
let port = raw.to_int() ?? 8080;
if let .Some(word) = words.at(0) { ... }
```

An arm value may be `return`, `break`, or `continue`; the arm diverges.
A pattern binds any number of fields, `.Pair(left = a, right = b)`, and
nests one level: `.Ok(value = .Some(value = item))` matches only an
`Ok` holding `Some`. Arms of one outer variant are tried in order, and a
later plain `.Ok(value = other)` arm catches the rest. A pattern binding
is read-only unless the match is spelled `match write value`.

```mana
for line in lines {
    let port = match parse(line) {
        .Ok(value = .Some(value = port)) => port,
        .Ok(value = _) => continue,
        .Err(error = _) => return .Err(.BadConfig),
    };
}
```

`Option` methods: `is_some`, `is_none`, `unwrap_or(own T)`, `expect(str)`,
`or_err(own E)`, `map`. There is no `unwrap`. `a ?? b` is `unwrap_or`.
`guard pattern = expr else { diverge }` binds for the rest of the block.
An error set names enums only; `! str` is `E_ERROR_SET`. To fail `main`
with a message, `eprint` it and `process.exit(1)`.

`Never` is the type of `process.exit`, `panic`, and a `return` used as an
expression; it unifies with every type.

Rejected: `throw`. Every reference language reads it as unwinding.
Rejected: `unwrap`. It is the most regretted item in the Rust API and the
first thing a Rust-trained agent reaches for.

## 10. Equality, ordering, derives, and destruction

`==` needs `Eq`, `<` needs `Ord`. `@derive(Eq, Ord, Hash, Display, Copy)`
generates the impl from the fields in order. No derive, no equality. A type
that owns a resource implements `Drop`; `defer { ... }` runs at scope exit.
Locals and in-flight temporaries drop in reverse creation order on every
exit, including `?`. A local drops at the end of the block that declares
it, so a lock guard in a loop body unlocks on each pass, and `break` and
`continue` drop the locals of the loop body first.

`@derive(Display)` covers enums. Any type can implement it by hand:

```mana
impl Display for Point {
    fn display(self) -> str {
        return f"({self.x}, {self.y})";
    }
}
```

A user trait's `@derive` is a declaration in Mana: it receives the type's
field list as data and returns declarations. The compiler runs it, pure,
with no IO. The entity set stays a function of source because a derive
cannot read files, call out, or keep state.

## 11. Closures

A closure is an anonymous `fn`. The body is a bare expression or a block with
`return`. Parameter types may be omitted when the expected function type fixes
them. Captures are inferred; the function type records the highest capture
authority and an effect row: `fn(int) -> int`, `write fn(int) -> int`,
`own fn() -> ()`. An `own fn` is callable once (`E_CALL_ONCE`) and moves every
binding it captures into the closure, so the closure holds no loan. The effects
of a call through a function-typed parameter are the callee's plus the
row of the argument (Pillar 4). A trait object declares its effect summary
on the trait.

A closure takes its authority from the expected function type, so a
closure passed where `own fn()` is expected is an `own fn` without the
second spelling: in `thread.spawn(own fn() { ... })` the `own` is the
argument's authority. An `own fn` may consume captured resources it names
in `moves(...)`: `thread.spawn(own fn() moves(server) { server.close(); })`.
Without the clause, moving a captured `Drop` value out is rejected.

```mana
let doubled = numbers.map(fn(n) n * 2).to_list();
words.sort_by_key(fn(word) word.len());
let task = own fn() { run(own config); };
```

Threads: only `Send` values cross. `thread.spawn` is `@send`, so each
value its closure captures must be `Send`; `thread.channel[T]`,
`sync.mutex`, `sync.rwlock`, and `sync.shared` require `T: Send`. Views
and lock guards are not `Send`: a guard unlocks on the thread that
locked. A type holding a single-thread resource declares `@not_send`.

## 12. Modules and the implicit scope

Library modules are imported by name (`import fs;`) and called qualified
(`fs.read(path)?`). Selected imports (`import time.{Duration};`) are for
types. Per-target code lives in suffixed files (`fs_darwin.mana`,
`fs_linux.mana`); every target build checks one required common signature
set, so all targets expose the same surface. In scope without an import:
`List[T]`, `Map[K, V]`, `Set[T]`,
`Array[T, N]`, `Slice[T]`, `Option[T]`, `Result[T, E]`, `str`, `char`, `Never`, `print`,
`eprint`, `copy`, `panic`. `print` and `eprint` take one or more `Display`
values, space separated, and append a newline. Signatures for `fs`, `path`,
`process`, `io`, and `time` are in `library-draft.md`.

## 13. Small syntax

Operators: `+ - * / %`, unary `-`, `== != < <= > >=`, `&& || !` with
short circuit. Compound assignment `+=`, `-=`, `*=`, `/=` on WRITE places.
``else if`. A `var` binding that is never assigned or written is `W_VAR`.
An unused `let` binding is `W_UNUSED` and an unused import is
`W_IMPORT`, both in user files only; a leading `_` silences either.
`mana allocs` lists every allocation site in user files: copies, string
`+` and `f` strings, list literals and growth, boxes, and closure
environments.
`@noalloc` on a function is part of its signature and a requirement on its
callees. `@renamed(from = "old")` is written only by a `rename` transaction
and a call through it is `W_RENAMED`.
Implicit numeric widening is rejected; use `i64(x)`.
A shift result is masked to the width of its type, and a shift count at or above
that width traps.

## Dependencies

Section 1 and section 8 need the regions page implemented. Sections 3, 7,
9, and 10 need traits. The plan owns the order in which they land; the
migration from today's spelling is on the status page.
