# Mana surface lock

This page locks the spelling of everyday Mana: declarations, statements, calls, indexing,
iteration, and printing. [pillars.md](pillars.md) owns the invariants. [spec.md](spec.md) is the
language reference and states each rule once; this page records each spelling with its example
and the rejected alternative. On spelling this page wins, and a disagreement is a defect in the
reference. Every "Rejected" note is the written reason Pillar 10 requires for a departure; the
cold-read test on that pillar is how this page is judged.

**v1 limit** marks a deliberate exclusion. Change a rule here before changing the grammar or a
library name. Nothing here derives a signature from a body.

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
    tasks.push(Task(title = title, priority = priority));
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

The rules this program follows are in the reference, sections 1 to 7. `@derive(...)` sits on the
line before a `struct` or `enum`. Bindings use `let`/`var`; parameters and call sites use
`write`/`own`, and the two pairs do not mix. `if`, `for`, and `while` take no parentheses. No
ternary; `if` in value position is the conditional expression.

Rejected: `let mut`. No other reference language but Rust uses it, and 40% of bindings in the
compiler are mutable.

## 1. Authority is spelled at every call

`write` appears on every argument passed to a WRITE parameter. `own` appears on every named
binding that moves into an OWN parameter, because it ends that binding's life; an `own` that
moves no binding is `E_AUTHORITY`, and the message shows the bare spelling. A temporary (a
literal, a call result, a constructor, `copy(...)`) and a trivial value (`push(42)`) pass bare.

A view passes bare: `names.push(user.name)` on a `List[str]` materializes the view with a recorded
copy that `mana allocs` lists, and `user` stays usable. `push` on a `List[ref str]` stores the
view. A WRITE receiver is bare. One `own` before `x.m()` moves the receiver of an `own self`
method, in any position: `keep(own bag.take())`.

```mana
words.push("batteries");
words.push(own name);
queue.push(build_user());
rename(write user);
let taken = words.take();
```

OWN reduces to WRITE reduces to READ, never the other way (Pillar 1). `own` binds to the whole place
path before a method name, so `own words.take()` moves `words`, `own self.bag.drain()` moves the
field `bag`, and `own x.m[T]()` moves `x`. The assignment operator never takes `own`; `a = b;`
already moves.

A direct field may move out of an OWN local or parameter: `send(own message.body)` leaves `message`
partially moved. The moved field and the whole value cannot be used again, and only the remaining
fields drop. Moving a field out of a READ or WRITE place, or out of a type with its own `Drop`, is
`E_MOVE_FIELD`: pass `copy(user.name)`, or edit in place with `replace`, `swap`, or `position` and
`remove(index)`.

Rejected: `own` on temporaries. It carried no information, because a temporary has no later use to
warn about, and it was the most frequent complaint from cold readers. Rejected: bare WRITE
arguments. The doctrine that the next line's authority is visible applies to WRITE more often than
to OWN.

## 2. Methods are functions in an `impl` block

The first parameter is `self` with a spelled authority. Method form is canonical in stored source;
`List.push(words, own x)` is accepted and formatted to `words.push(own x)`.

```mana
impl[T] List[T] {
    pub fn len(self) -> int { ... }
    pub fn push(write self, value: own T) { ... }
    pub fn take(write self) -> List[T] { ... }
}
```

`self` is READ. `write self` needs a WRITE-capable receiver: a `var` binding, a `write` or `own`
parameter, or a field path under one. `own self` needs `own` before the receiver place.

Rejected: type-prefixed free functions (`list_push`) and extension methods outside an `impl` for the
type or a trait.

## 3. Type arguments are inferred from signatures only

The expected type comes from a binding annotation, a parameter type, a field type, or the enclosing
function's return type. `empty[List[int]]()` stays explicit because nothing fixes `T`. An ambiguous
call names the unfixed parameter. Trait bounds are `[T: Eq + Hash]`. A const parameter is
`[T, const N: int]`, used as `Array[T, N]` and as the value `N`; its argument is a literal or a
`const`: `Ring[int, 16]`. The inference rule for `N` is in [spec.md](spec.md), section 4.

Rejected: whole-function inference. It derives a fact from a body. Rejected: `<T>`. Brackets parse
without lookahead; cold reads never guessed wrong here. Rejected: expressions in const arguments
(`Ring[int, N + 1]`). Type identity would depend on evaluating code inside the type checker.

## 4. Literals and construction

- List literal `[a, b, c]`. Element type from the elements or the expected
  type. Elements are moved. `[]` needs an expected type.
- Struct construction is named: `User(name = "Mana", age = 1)`. A field with
  a default (`done: bool = false;`) may be omitted, and so may an `Option`
  field, which takes `.None`. A struct with one field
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
- `text.byte(i)` is `u8`. With an expected type of `u8`, `'a'` is the
  ASCII byte, so `text.byte(i) == '0'` and `text.byte(i) - '0'` are legal;
  the byte goes on the left. A non-ASCII literal there is `E_LITERAL`.
- Constants are trivial types or `str`, built from literals and
  arithmetic on constants. `todo` is a tracked hole (`mana holes`).

**v1 limit**: positional multi-field structs, map literals, and tuples wider
than two are rejected.

## 5. Indexing

`items[i] = value` replaces an element and moves the value. `items[i].field = value` writes through
a `write ref` view and needs a WRITE-capable list. An indexed projection overlaps every element of
the list for authority checking.

```mana
let name = words[0];
words[1] = "replaced";
tasks[0].done = true;
let retained = copy(words[0]);
```

Rejected: indexing that returns `Option`. Out of range is a bug. `items.at(i)` returns `Option[ref
T]` when the index is data. `counts[word] = 1` inserts into a `Map`, and `counts[word] += 1`
updates a key that exists.

```mana
var state: Array[int, 8] = [0; 8];
let table: Array[str, 3] = ["a", "b", "c"];
fn total(values: Slice[int]) -> int { ... }
total(numbers.slice(1, 3));
```

Slice methods (`len`, `[i]`, `for`, `sort`, `reverse`) serve lists and arrays alike. Rejected:
Go-style slices that share capacity and grow; a slice never changes length.

## 6. Loops and iteration

```mana
for word in words { ... }
for word in own words { ... }
for word in write words { ... }
for (index, word) in words.iter().enumerate() { ... }
for i in 0..words.len() { ... }
while running { ... }
while let .Some(job) = jobs.pop() { ... }
```

A container yields READ views; `own` moves it and each element; `write` yields `write ref` views.
The loop binding is fresh each iteration, so `kept.push(own word)` is legal inside `for word in own
words`. `0..n` is a half-open `Range[int]`, itself an `Iterator`. Adaptors (`map`, `filter`,
`enumerate`) are lazy; `to_list()` collects.

A destructuring match consumes a whole value: `match own pair { (a, b) => ... }` moves the parts out
together. `own` on a scrutinee ends a named binding, as at a call; a temporary scrutinee is bare,
`match parse(text) { ... }`, and `for x in make()` yields views of the temporary. `replace(write
place, own value) -> T` and `Option.take(write self)` update a binding or field in place;
`items.swap(i, j)` exchanges two elements.

## 7. Strings and characters

`str` is always valid UTF-8: every way to build one from outside bytes checks it, strictly
(`utf8.decode`, `fs.read_str`) or by replacing invalid sequences with U+FFFD
(`utf8.decode_lossy`, system text). Binary data is `List[u8]`; `text.bytes()` views a string's
bytes as `Slice[u8]`. Indexing and lengths are in bytes. `slice` on a non-boundary offset is a
runtime failure. `chars()` is a lazy `Iterator[char]`. `split_whitespace` and `trim` use Unicode
`White_Space`; `lower` and `upper` are full simple case mapping, locale independent. `lines`
splits on `\n` or `\r\n` with no empty tail.

A `var` binding of `str` is owned storage; `var out = ""; out.append(x);` is legal and the literal
is materialized once. `+` concatenates and allocates. `trim` returns a view; `lower` and `upper`
allocate. A plain `"..."` never interpolates. An `f` string allocates once.

`int(c)` and `char(n)` convert explicitly. A `char` displays as its character. `int`, sized
integers, floats, `bool`, `char`, and `str` implement `Display`. `str` implements `Eq`, `Ord`, and
`Hash` as real impls, not by fiat.

Rejected: a scalar-indexed `str`. Byte offsets are O(1) and what parsers need. Rejected: unmarked
interpolation. Brace-heavy text would need escaping and the allocation would hide in the plain form.

## 8. Copies and views

`copy` works on any type that holds no `Drop` value, at any depth: a
resource handle, or a struct or list that contains one, cannot be
duplicated. Storage is the compiler's choice where semantics permit, and
every allocation and copy is a recorded fact.

Owned storage is a list element, a struct field, a map value, the payload of an OWN parameter, a
`var str` binding, and a `-> T` return. A READ `str` parameter is a view, normatively. A `ref`-typed
slot is not owned storage. A `ref` to a trivial type is the value itself: `Option[ref int]` reads as
`Option[int]`. Materialization is structural: `(ref str, int)` entering a `(str, int)` slot copies
the string.

```mana
words.push(line.slice(0, 5));
user.name = name.trim();
return words[0];
```

A `let` of a field or element binds a read view of that place, not a move: `let first = users[0];`
reads `first.name` without copying, and `users` cannot change while `first` is still used. Storing
or returning the view (`saved.push(first)`) materializes it with a recorded copy; a view of a type
that holds a `Drop` value cannot be stored. `var` from a field or element still needs `copy(...)`,
and `let y = x;` of a whole local still moves. A `str` projection materializes, so a string read
from a field does not hold its owner.

`ref T` carries a region from the signature, never from a body. The rules,
elision, `write ref`, and the corpus are on the [regions page](regions.md).

## 9. Errors, `Option`, and `Never`

```mana
fn load(path: str) -> Config ! IOError { ... }
fn parse(text: str) -> Config ! ParseError | IOError { ... }
fn save(config: Config) ! IOError { ... }
```

`A | B` has one variant per member, `.IOError(e)` and `.ParseError(e)`.
A `()` result matches `.Ok => { ... },`.

```mana
let count = match parse(text) {
    .Ok(config) => config.count,
    .Err(error) => 0,
};
guard .Some(port) = process.env("PORT") else { return .Err(.NoPort); }
let port = raw.to_int() ?? 8080;
if let .Some(word) = words.at(0) { ... }
```

A pattern binds any number of fields, `.Pair(left = a, right = b)`; a bare name binds the field of
that name, `.Pair(left, right)`, and a final `..` skips the rest, `.Pair(left, ..)`. A pattern nests
one level: `.Ok(.Some(item))` matches only an `Ok` holding `Some`. Arms of one outer variant are
tried in order, and a later plain `.Ok(other)` arm catches the rest. A pattern binding is read-only
unless the match is spelled `match write value`.

```mana
for line in lines {
    let port = match parse(line) {
        .Ok(.Some(port)) => port,
        .Ok(_) => continue,
        .Err(_) => return .Err(.BadConfig),
    };
}
```

A match on an integer, `char`, or `str` takes literal arms and ends with `_`; a `bool` match may
list `true` and `false` instead: `let text = match
status { 200 => "ok", 404 => "missing", _ => "other" };`. A value branch block ends with its value
and no `;`: `if ok { let n = f(); n + 1 } else { 0 }`. An arm lists alternatives that bind no names:
`34 | 92 =>`, `.Red | .Blue =>`. Rejected: alternatives that bind names. Each name would need one
type in every alternative, and the arm would hide which variant was present.

An error set names enums only; `! str` is `E_ERROR_SET`. To fail `main`
with a message, `eprint` it and `process.exit(1)`.

Rejected: `throw`. Every reference language reads it as unwinding. Rejected: `unwrap`. It is the
most regretted item in the Rust API and the first thing a Rust-trained agent reaches for.

## 10. Equality, ordering, derives, and destruction

No derive, no equality. `defer { ... }` runs at scope exit, in the same
reverse lexical order as the locals around it. A local drops
at the end of the block that declares it, so a lock guard in a loop body
unlocks on each pass, and `break` and `continue` drop the locals of the
loop body first.

`@derive(Display)` covers enums. `@display("...")` on a struct or on a variant writes the text with
holes that name fields; a variant without it uses the derived form. Any type can also implement
`Display` by hand. `@derive(Variants)` on a field-less enum gives `T.variants()`, `v.ordinal()`, and
`T.from_ordinal(i) -> Option[T]`.

```mana
enum ConfigError {
    @display("missing key {key}")
    Missing(key: str);
}
```

Rejected: a hand-written `Display` match per error type, and a hole that takes any expression. A
hole names a field so the compiler checks every name. Rejected: `v as int`; a cast hides the
unchecked way back, and an index is a derived fact of the declaration order.

## 11. Closures

The body is a bare expression or a block with `return`. Parameter types may be omitted when the
expected function type fixes them. The function type records the highest capture authority: `fn(int)
-> int`, `write fn(int) -> int`, `own fn() -> ()`. An `own fn` moves every binding it captures into
the closure, so the closure holds no loan; a second call is `E_CALL_ONCE`.

A closure takes its authority from the expected function type, so a closure passed where `own fn()`
is expected is an `own fn` without a spelling. Written before a closure, `own` is the closure's
authority, not an argument's: `thread.spawn(own fn() { ... })`. An `own fn` may consume captured
resources it names in `moves(...)`: `thread.spawn(own fn() moves(server) { server.close(); })`.

```mana
let doubled = numbers.map(fn(n) n * 2).to_list();
words.sort_by_key(fn(word) word.len());
let task = own fn() { run(own config); };
```

Threads: `thread.spawn` is `@send`, and lock guards are not `Send`: a
guard unlocks on the thread that locked.

## 12. Modules and the implicit scope

Library modules are imported by name (`import fs;`) and called qualified
(`fs.read(path)?`). Selected imports (`import time.{Duration};`) are for
types. Per-target code lives in `std/os/<variant>/`, which mirrors `std/`;
the reference, section 10, states the rule. `print` and `eprint` take one
or more `Display` values, space separated, and append a newline. The
library's API rules are in [api-contract.md](api-contract.md).

## 13. Small syntax

`else if` chains. A `var` binding that is never assigned or written is `W_VAR`. An unused `let`
binding is `W_UNUSED` and an unused import is `W_IMPORT`, both in user files only; a leading `_`
silences either. A local or parameter that shadows a type, a trait, or an import name is `W_SHADOW`
in user files. `mana allocs` lists every allocation site in user files: copies, string `+` and `f`
strings, list literals and growth, boxes, and closure environments. `@renamed(from = "old")` is
written only by a `rename` transaction and a call through it is `W_RENAMED`. Implicit numeric
widening is rejected; use `i64(x)`. A literal takes any numeric expected type: `let n: usize = 7;`.
`u8(x)` is checked and `truncate[u8](x)` keeps the low bits; every integer type has `wrapping_add`,
`wrapping_sub`, and `wrapping_mul`. A shift count is any integer type; a shift result is masked to
the width of its type, and a count below zero or at or above that width traps with `shift count out
of range`. Rejected: `x as u8`. A silent truncating cast is the default spelling in C and Rust, and
the lossy form must be the one that reads as lossy.
