# Mana surface lock

This page fixes how everyday Mana is spelled, from declarations and
calls to indexing, loops, and printing. Each rule comes with an example
and, where it matters, the alternative Mana turned down and why.

- [pillars.md](pillars.md) owns the invariants.
- [spec.md](spec.md) is the language reference, and it states each rule
  once.
- This page records each spelling with its example and the rejected
  alternative.
- When this page and the reference disagree on spelling, this page
  wins and the reference has a defect.
- Each "Rejected" note is the written reason Pillar 10 asks for when
  Mana departs from common practice. This page is judged by that
  pillar's cold-read test.
- **v1 limit** marks something left out on purpose.
- If you want to change the grammar or a library name, change the rule
  here first.
- Nothing here derives a signature from a body.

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

fn add(tasks: mut List[Task], title: str, priority: Priority) {
    tasks.push(Task(title = title, priority = priority));
}

fn complete(tasks: mut List[Task], index: int) ! TodoError {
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
    add(mut tasks, "Buy milk", .High);
    add(mut tasks, "Write code", .Medium);
    add(mut tasks, "Exercise", .Low);
    complete(mut tasks, 0)?;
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

This program touches most of the everyday surface. The reference,
sections 1 to 7, has the rules behind it.

- `@derive(...)` sits on the line before a `struct` or `enum`.
- Bindings use `let` and `var`.
- Parameters use `mut` and `own`. A call spells `mut` when it lends
  out a value the caller owns.
- `if`, `for`, and `while` take no parentheses.
- There is no ternary. `if` in value position is the conditional
  expression.

Rejected: `let mut`. `mut` marks a WRITE parameter or argument, and
`var` already says that a binding changes.

## 1. Authority is spelled at every call

### Which arguments carry a keyword

Only a change to a value the caller owns is spelled at the call. A
move isn't: the signature already says the parameter takes ownership,
and the compiler rejects any later use of a moved value. Passing on a
value the function already holds as WRITE isn't either: its own
signature already says the value can change.

| Argument | Spelling |
| --- | --- |
| A WRITE argument rooted at a `let` or `var` local or an OWN parameter | `mut x` |
| A WRITE argument rooted at a `mut` parameter, `mut self`, or a `mut ref` binding | bare |
| A value that moves into an OWN parameter | bare |
| A temporary: a literal, a call result, a constructor, `copy(...)` | bare |
| A trivial value, as in `push(42)` | bare |
| A view | bare |
| A WRITE or OWN receiver | bare |

- Passing a named binding to an OWN parameter ends the binding's life.
  A later use is `E_MOVE`, with a note at the call that moved it.
- `own` written before an argument or a receiver is `E_AUTHORITY`. The
  fix removes it.
- `mut` before an argument that already holds WRITE is `E_AUTHORITY`.
  The fix removes it.
- `write` in place of `mut` is `E_AUTHORITY`. The fix respells it.
- `names.push(user.name)` on a `List[str]` materializes the view with a
  recorded copy that `mana allocs` lists. `user` stays usable.
- A list never holds a view. An inferred list of `ref str` is a
  `List[str]`. A written `List[ref str]` and a list of any other view are
  `E_VIEW_STORE` (regions R5a).

```mana
words.push("batteries");
words.push(name);
queue.push(build_user());
rename(mut user);
let taken = words.take();

fn rename_all(users: mut List[User]) {
    rename(users[0]);
}
```

### Receivers

- OWN reduces to WRITE reduces to READ, never the other way (Pillar 1).
- A method with an `own self` receiver moves the receiver, with no mark:
  `keep(bag.take())` moves `bag`.
- The move takes the whole place path before the method name:

| Call | Moves |
| --- | --- |
| `words.take()` | `words` |
| `self.bag.drain()` | the field `bag` |
| `x.m[T]()` | `x` |

- The assignment operator never takes `own`. `a = b;` already moves.

### Moving a field

A direct field may move out of an OWN local or parameter.
`send(message.body)` leaves `message` partially moved.

- The moved field and the whole value cannot be used again.
- Only the remaining fields drop.
- Moving a field out of a READ or WRITE place is `E_MOVE_FIELD`.
- Moving a field out of a type with its own `Drop` is `E_MOVE_FIELD`.
- Instead, pass `copy(user.name)`, or edit in place with `replace`,
  `swap`, or `position` and `remove(index)`.

Rejected: `own` at the call. The signature already says the value
moves, and `E_MOVE` names the call that moved it, so the keyword added
noise to every hand-off without telling the reader anything new.

Rejected: bare WRITE arguments. You should be able to see what a call
does to your data, and a change is the thing you most need to see.

## 2. Methods are functions in an `impl` block

A method is an ordinary function whose first parameter is `self`, and
that parameter spells its authority like any other.

- Method form is canonical in stored source.
- `List.push(words, x)` is accepted and formatted to `words.push(x)`.

```mana
impl[T] List[T] {
    pub fn len(self) -> int { ... }
    pub fn push(mut self, value: own T) { ... }
    pub fn take(mut self) -> List[T] { ... }
}
```

| Receiver | Authority | Requires |
| --- | --- | --- |
| `self` | READ | no keyword |
| `mut self` | WRITE | a `var` binding, a `mut` or `own` parameter, or a field path under one |
| `own self` | OWN | an owned receiver place; no keyword at the call |

Rejected: type-prefixed free functions (`list_push`), and extension
methods outside an `impl` for the type or a trait.

## 3. Type arguments are inferred from signatures only

Mana fills in type arguments from the expected type, which comes from a
binding annotation, a parameter type, a field type, or the enclosing
function's return type. It never looks inside a body to do it.

- `empty[List[int]]()` stays explicit because nothing fixes `T`.
- An ambiguous call names the unfixed parameter.
- Trait bounds are `[T: Eq + Hash]`.
- A const parameter is `[T, const N: int]`. It is used as `Array[T, N]`
  and as the value `N`.
- A const argument is a literal or a `const`: `Ring[int, 16]`.
- The inference rule for `N` is in [spec.md](spec.md), section 4.

Rejected: whole-function inference. It would derive a signature fact
from a body.

Rejected: `<T>`. Square brackets parse without lookahead, and cold
readers never guessed wrong with them.

Rejected: expressions in const arguments (`Ring[int, N + 1]`). Whether
two types are the same would then depend on running code inside the
type checker.

## 4. Literals and construction

### Lists and empty containers

- A list literal is `[a, b, c]`.
- The element type comes from the elements or the expected type.
- Elements are moved.
- `[]` needs an expected type.
- Empty containers take the expected type:
  `var counts: Map[str, int] = Map();`, `Set()`, `[]`.

### Structs

- Construction is named: `User(name = "Mana", age = 1)`.
- A field with a default (`done: bool = false;`) may be omitted.
- An `Option` field may be omitted. It takes `.None`.
- A struct with one field may be built positionally. The named form is
  canonical.

### Enum variants

- A variant with one payload field is built positionally: `Some(42)`,
  `TodoError.OutOfRange(3)`.
- A variant with two or more payload fields stays named.
- A variant is written without its enum when the expected type fixes
  it: `.Some(42)`, `return .Err(.OutOfRange(3));`,
  `add(mut t, "x", .High)`.
- Patterns follow the same rule.

### Tuples

| Form | Spelling |
| --- | --- |
| Value | `(a, b)` |
| Type | `(A, B)` |
| Fields | `pair.0`, `pair.1` |
| Destructure | `let (key, value) = pair;` |

A tuple of `Eq`, `Ord`, or `Hash` types is `Eq`, `Ord`
(lexicographic), or `Hash`.

### Bytes and constants

- `text.byte(i)` is `u8`.
- With an expected type of `u8`, `'a'` is the ASCII byte. So
  `text.byte(i) == '0'` and `text.byte(i) - '0'` are legal.
- The byte goes on the left.
- A non-ASCII literal there is `E_LITERAL`.
- Constants are trivial types or `str`, built from literals and
  arithmetic on constants.
- `todo` is a tracked hole (`mana holes`).

**v1 limit**: positional multi-field structs, map literals, and tuples
wider than two are rejected.

## 5. Indexing

### Lists

- `items[i] = value` replaces an element and moves the value.
- `items[i].field = value` writes through a `mut ref` view and needs
  a WRITE-capable list.
- An indexed projection overlaps every element of the list for
  authority checking.

```mana
let name = words[0];
words[1] = "replaced";
tasks[0].done = true;
let retained = copy(words[0]);
```

Rejected: indexing that returns `Option`. An index out of range is a
bug.

- `items.at(i)` returns `Option[ref T]` when the index is data.

### Maps

- `counts[word] = 1` inserts into a `Map`.
- `counts[word] += 1` updates a key that exists.

### Arrays and slices

```mana
var state: Array[int, 8] = [0; 8];
let table: Array[str, 3] = ["a", "b", "c"];
fn total(values: Slice[int]) -> int { ... }
total(numbers.slice(1, 3));
```

- Slice methods (`len`, `[i]`, `for`, `sort`, `reverse`) serve lists
  and arrays alike.
- A slice never changes length.

Rejected: slices that share capacity with their list and can grow.
A slice keeps the length it was made with.

## 6. Loops and iteration

```mana
for word in words { ... }
for word in own words { ... }
for word in mut words { ... }
for (index, word) in words.iter().enumerate() { ... }
for i in 0..words.len() { ... }
while running { ... }
while let .Some(job) = jobs.pop() { ... }
```

### What a loop yields

| Spelling | Yields |
| --- | --- |
| `for x in c` | READ views |
| `for x in own c` | moves the container and each element |
| `for x in mut c` | `mut ref` views |
| `for x in make()` | views of the temporary |

- The loop binding is fresh each iteration. So `kept.push(word)` is
  legal inside `for word in own words`.
- `0..n` is a half-open `Range[int]`, itself an `Iterator`.
- Adaptors (`map`, `filter`, `enumerate`) are lazy.
- `to_list()` collects.

### Destructuring and in-place updates

- A destructuring match consumes a whole value:
  `match own pair { (a, b) => ... }` moves the parts out together.
- `own` on a scrutinee ends a named binding, as passing it to an OWN
  parameter does.
- A temporary scrutinee is bare: `match parse(text) { ... }`.
- `replace(mut place, own value) -> T` and
  `Option.take(mut self)` update a binding or field in place.
- `items.swap(i, j)` exchanges two elements.

## 7. Strings and characters

### Encoding

A `str` is always valid UTF-8. Every way
to build one from outside bytes checks it.

| Check | Functions |
| --- | --- |
| Strict | `utf8.decode`, `fs.read_str` |
| Replace invalid sequences with U+FFFD | `utf8.decode_lossy`, system text |

- Binary data is `List[u8]`.
- `text.bytes()` views a string's bytes as `Slice[u8]`.
- Indexing and lengths are in bytes.
- `slice` on a non-boundary offset is a runtime failure.

### Text operations

| Operation | Behavior |
| --- | --- |
| `chars()` | Lazy `Iterator[char]` |
| `split_whitespace`, `trim` | Use Unicode `White_Space` |
| `lower`, `upper` | Full simple case mapping, locale independent. Allocate. |
| `lines` | Splits on `\n` or `\r\n`, no empty tail |
| `trim` | Returns a view |
| `+` | Concatenates and allocates |

### Building strings

- A `var` binding of `str` is owned storage.
- `var out = ""; out.append(x);` is legal. The literal is materialized
  once.
- A plain `"..."` never interpolates.
- An `f` string allocates once.

### Characters and traits

- `int(c)` and `char(n)` convert explicitly.
- A `char` displays as its character.
- `int`, sized integers, floats, `bool`, `char`, and `str` implement
  `Display`.
- `str` implements `Eq`, `Ord`, and `Hash` as real impls, not by fiat.

Rejected: a scalar-indexed `str`. Byte offsets are O(1), and they're
what parsers need.

Rejected: unmarked interpolation. Text full of braces would need
escaping, and the allocation would hide inside the plain form.

## 8. Copies and views

### `copy`

- `copy` works on any type that holds no `Drop` value, at any depth.
- A resource handle, or a struct or list that contains one, cannot be
  duplicated.
- Storage is the compiler's choice where semantics permit.
- Every allocation and copy is a recorded fact.

### Owned storage

A value lives in owned storage when it sits in any of these:

- a list element
- a struct field
- a map value
- the payload of an OWN parameter
- a `var str` binding
- a `-> T` return

Rules:

- A READ `str` parameter is a view, normatively.
- Heap storage (`List`, `Map`, `Set`, `Ptr`) never holds a view.
- A `ref` to a trivial type is the value itself: `Option[ref int]`
  reads as `Option[int]`.
- Materialization is structural: `(ref str, int)` entering a
  `(str, int)` slot copies the string.

```mana
words.push(line.slice(0, 5));
user.name = name.trim();
return words[0];
```

### Views from `let`

When you `let` a field or an element, you get a read view of that
place. Nothing moves.

- `let first = users[0];` reads `first.name` without copying.
- `users` cannot change while `first` is still used.
- Storing or returning the view (`saved.push(first)`) materializes it
  with a recorded copy.
- A view of a type that holds a `Drop` value cannot be stored.
- `var` from a field or element still needs `copy(...)`.
- `let y = x;` of a whole local still moves.
- A `str` projection materializes, so a string read from a field does
  not hold its owner.

### `ref T`

A `ref T` gets its region from the signature, never from a body. The
[regions page](regions.md) covers the rules, elision, `mut ref`, and
the corpus.

## 9. Errors, `Option`, and `Never`

### Error signatures

```mana
fn load(path: str) -> Config ! IOError { ... }
fn parse(text: str) -> Config ! ParseError | IOError { ... }
fn save(config: Config) ! IOError { ... }
```

- `A | B` has one variant per member, `.IOError(e)` and
  `.ParseError(e)`.
- A `()` result matches `.Ok => { ... },`.
- An error set names enums only. `! str` is `E_ERROR_SET`.
- To fail `main` with a message, `eprint` it and `process.exit(1)`.

### Effect rows

```mana
@effects(fs)
fn load(path: str) -> Config ! IOError { ... }

fn double(value: int) -> int {
    return value + value;
}
```

- Members are `fs`, `network`, `process`, `blocking`, `clock`,
  `random`, and `unsafe`.
- No `@effects` means the function has none of them.
- Allocation is `@noalloc`, not a member of the row.

Function values retain the row in their type: `@effects(fs) fn() -> str`,
or `once @effects(fs) fn()` for a consuming closure. Closures infer their
effects from their bodies. Creating one is allowed in a function with an
empty row; invoking it requires its effects in the caller's row.

Rejected: a mark between the error set and the body. `@effects` uses
the attribute form `@noalloc` already uses, and a pure function writes
nothing.

### Handling a result

```mana
let count = match parse(text) {
    .Ok(config) => config.count,
    .Err(error) => 0,
};
guard .Some(port) = process.env("PORT") else { return .Err(.NoPort); }
let port = raw.to_int() ?? 8080;
if let .Some(word) = words.at(0) { ... }
```

### Patterns

| Pattern | Meaning |
| --- | --- |
| `.Pair(left = a, right = b)` | Binds any number of fields |
| `.Pair(left, right)` | A bare name binds the field of that name |
| `.Pair(left, ..)` | A final `..` skips the rest |
| `.Ok(.Some(item))` | Nests one level. Matches only an `Ok` holding `Some`. |
| `34 \| 92 =>`, `.Red \| .Blue =>` | Alternatives that bind no names |

- Arms of one outer variant are tried in order.
- A later plain `.Ok(other)` arm catches the rest.
- A pattern binding is read-only unless the match is spelled
  `match write value`.

```mana
for line in lines {
    let port = match parse(line) {
        .Ok(.Some(port)) => port,
        .Ok(_) => continue,
        .Err(_) => return .Err(.BadConfig),
    };
}
```

### Literal matches and value blocks

- A match on an integer, `char`, or `str` takes literal arms and ends
  with `_`.
- A `bool` match may list `true` and `false` instead.
- Example:
  `let text = match status { 200 => "ok", 404 => "missing", _ => "other" };`.
- A value branch block ends with its value and no `;`:
  `if ok { let n = f(); n + 1 } else { 0 }`.

Rejected: alternatives that bind names. Each name would need the same
type in every alternative, and the arm would hide which variant
matched.

Rejected: `throw`. Every widely used language reads it as unwinding.

Rejected: `unwrap`. A panic shouldn't hide behind a short, common
name, and it's the first method an agent reaches for. `expect` makes
you name the failure.

## 10. Equality, ordering, derives, and destruction

### Equality

A type has equality only when it derives it.

### Destruction

- `defer { ... }` runs at scope exit, in the same reverse lexical order
  as the locals around it.
- A local drops at the end of the block that declares it. So a lock
  guard in a loop body unlocks on each pass.
- `break` and `continue` drop the locals of the loop body first.

### Display and variants

| Spelling | Effect |
| --- | --- |
| `@derive(Display)` | Covers enums |
| `@display("...")` on a struct or variant | Writes the text, with holes that name fields |
| Hand-written `impl` | Any type can implement `Display` by hand |
| `@derive(Variants)` on a field-less enum | Gives `T.variants()`, `v.ordinal()`, and `T.from_ordinal(i) -> Option[T]` |

A variant without its own `@display` falls back to the derived form.

```mana
enum ConfigError {
    @display("missing key {key}")
    Missing(key: str);
}
```

Rejected: a hand-written `Display` match for every error type, and
holes that take any expression. A hole names a field, so the compiler
can check every name.

Rejected: `v as int`. A cast hides the unchecked way back, and the
index is a fact derived from the declaration order.

## 11. Closures

### Syntax

- The body is a bare expression or a block with `return`.
- Parameter types may be omitted when the expected function type fixes
  them.

```mana
let doubled = numbers.map(fn(n) n * 2).to_list();
words.sort_by_key(fn(word) word.len());
let task = once fn() { run(config); };
```

### Capture authority

A closure's function type records the highest authority it captures
with.

| Type | Capture |
| --- | --- |
| `fn(int) -> int` | READ |
| `mut fn(int) -> int` | WRITE |
| `once fn() -> ()` | OWN |

- A `once fn` moves every binding it captures into the closure, so the
  closure holds no loan.
- A second call of a `once fn` is `E_CALL_ONCE`.
- A closure takes its authority from the expected function type. A
  closure passed where `once fn()` is expected is a `once fn` without a
  spelling.
- Written before a closure, `once` makes it a `once fn`:
  `thread.spawn(once fn() { ... })`. `own fn` is `E_AUTHORITY`, and the
  fix respells it.
- A `once fn` may consume captured resources it names in `moves(...)`:
  `thread.spawn(once fn() moves(server) { server.close(); })`.

### Threads

- `thread.spawn` is `@send`.
- Lock guards are not `Send`. A guard unlocks on the thread that
  locked.

## 12. Modules and the implicit scope

- Library modules are imported by name (`import fs;`) and called
  qualified (`fs.read(path)?`).
- Selected imports (`import time.{Duration};`) are for types.
- Per-target code lives in `std/os/<variant>/`, which mirrors `std/`.
  The reference, section 10, states the rule.
- `print` and `eprint` take one or more `Display` values, space
  separated, and append a newline.
- The library's API rules are in [api-contract.md](api-contract.md).

## 13. Small syntax

### Control flow

- `else if` chains.

### Warnings

| Code | Trigger |
| --- | --- |
| `W_VAR` | A `var` binding that is never assigned or written |
| `W_UNUSED` | An unused `let` binding |
| `W_IMPORT` | An unused import |
| `W_SHADOW` | A local or parameter that shadows a type, a trait, or an import name |
| `W_RENAMED` | A call through `@renamed(from = "old")` |

- `W_UNUSED`, `W_IMPORT`, and `W_SHADOW` apply in user files only.
- A leading `_` silences `W_UNUSED` and `W_IMPORT`.
- `@renamed(from = "old")` is written only by a `rename` transaction.

### Allocations

`mana allocs` lists every allocation site in user files. It counts:

- copies
- string `+` and `f` strings
- list literals and growth
- boxes
- closure environments

### Numbers

- Implicit numeric widening is rejected. Use `i64(x)`.
- A literal takes any numeric expected type: `let n: usize = 7;`.
- `u8(x)` is checked.
- `truncate[u8](x)` keeps the low bits.
- Every integer type has `wrapping_add`, `wrapping_sub`, and
  `wrapping_mul`.
- A shift count is any integer type.
- A shift result is masked to the width of its type.
- A count below zero, or at or above that width, traps with
  `shift count out of range`.

Rejected: `x as u8`. A silent truncating cast reads like a safe
conversion, and the lossy form should be the one that looks lossy.
