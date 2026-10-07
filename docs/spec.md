# Mana language reference

This is the Mana language reference. It states each rule of the
language once, so you can look a rule up and find one answer. Three
other pages own their topics, and when this page disagrees with one of
them, this page is wrong.

| Topic | Owner |
| --- | --- |
| Spelling | [surface.md](surface.md) |
| Views and regions | [regions.md](regions.md) |
| Invariants | [pillars.md](pillars.md) |

Test cases cite the headings of this page, surface.md, and regions.md as
`spec:` anchors, so the headings don't change.

## 1. Programs

A Mana program is a set of modules, and each file is one module.

- Execution starts at `fn main()`.
- `main` may declare an error set.
- A `.Err` return from `main` prints the error and exits with code 1.

```mana
import process;

fn main() ! TodoError {
    var tasks: List[Task] = [];
    ...
    return .Ok;
}
```

## 2. Lexical

### Statements and blocks

- Statements, struct fields, enum variants, and module declarations end
  with `;`.
- A statement that ends in a block (`if`, `for`, `while`, `match`,
  `guard`, `defer`) needs no `;`.
- Blocks use braces.
- A line comment starts with `//`.

### Source text

- Source is UTF-8.
- A `str` value is always valid UTF-8.
- Binary data is `List[u8]`.
- Names that start with `mana_` are reserved for the runtime.

### Escapes

| Escape | Status |
| --- | --- |
| `\n`, `\r`, `\t`, `\0`, `\"`, `\\` | Accepted in a string or f-string literal. |
| `\u{...}` | Reserved for Unicode scalar escapes. `E_LEX` until it lands. |
| Any other escape | `E_LEX` |

An f-string writes a literal brace as `{{` or `}}`.

### Trailing commas

A comma-separated list accepts one optional comma before its closing
delimiter: `f(a, b,)`, `match n { 1 => a, _ => b }`. The rule covers
arguments, parameters, fields, patterns, type arguments, tuples, lists,
imports, and match arms.

## 3. Bindings and assignment

### Bindings

| Form | Meaning |
| --- | --- |
| `let name = expr;` | Introduces a binding. |
| `var name` | Introduces an assignable binding. |
| `let name: Type` | Annotates the type. |

- Assignment to an existing name requires it to be declared with `var`.
- A later `let` of the same name in one block shadows the earlier
  binding for the rest of the block.

### Moves and copies

- Assignment moves.
- `copy(x)` duplicates a value whose type implements `Copy`.
- Numbers, `bool`, `char`, views, and aggregates of them are trivial.
  They copy on assignment.

## 4. Types

### Integers

| Type | Width | Signed |
| --- | --- | --- |
| `i8`, `i16`, `i32`, `i64` | 8 to 64 bits | yes |
| `u8`, `u16`, `u32`, `u64` | 8 to 64 bits | no |
| `int` | 64 bits | yes, same as `i64` |
| `usize` | 64 bits | no, same range as `u64` |

An integer literal takes the numeric type the context expects, `usize`
included, and is `int` otherwise. A literal out of range for its type is
a compile error.

- Division truncates toward zero.
- Division by zero and overflow fail at runtime in every build.
- `wrapping_add`, `wrapping_sub`, and `wrapping_mul` keep the low bits
  instead of failing.

| Conversion | Behavior |
| --- | --- |
| `i64(x)` | Widens. Widening is never implicit. |
| `u8(x)` | Checked. A value out of range fails at runtime. |
| `truncate[u8](x)` | Keeps the low bits of the two's complement value: `truncate[u8](300)` is `44`, `truncate[i8](200)` is `-56`. |
| Float to integer | Truncates toward zero. NaN or a value out of range fails at runtime. |

`<<` and `>>` take a count of any integer type. The result has the type
of the left operand.

- A count below zero, or at or above the bit width, fails at runtime
  with `shift count out of range`. The count is never masked.
- `<<` discards the bits shifted past the width.
- `>>` is arithmetic on signed types and logical on unsigned types.

### Floats

Mana has two float types, `f32` and `f64`. When you print a float, you
get the shortest decimal that reads back as the same value. The decimal
is in fixed form when the exponent is from -4 through 16 (8 for `f32`),
as `%.17g` and `%.9g` choose, and in exponent form otherwise: `30`,
`1234567`, `0.1`, `0.30000000000000004`, `1e+30`, `2.5e-07`, `inf`,
`nan`.

### Other scalar types

| Type | Values |
| --- | --- |
| `bool` | `true`, `false` |
| `char` | One Unicode scalar |
| `str` | UTF-8 text, indexed by byte |
| `Never` | None. The type of `panic`, `process.exit`, and `return` used as an expression; it unifies with every type. |

### Structs, enums, and tuples

- A `struct` has named fields. A field may have a default.
- An `enum` variant may carry a payload.
- A 2-tuple `(A, B)` has the fields `.0` and `.1`.

### Generic types

The built-in generic types are `List[T]`, `Array[T, N]`, `Slice[T]`,
`Map[K, V]`, `Set[T]`, `Option[T]`, and `Result[T, E]`.

Type arguments are inferred from the argument types and the expected
type, and from nothing else. An explicit `[T]` always wins.

A generic parameter list may declare an integer constant, as in
`struct Ring[T, const N: int]`, used as `Ring[int, 16]`.

- The argument for `N` is an integer literal or a `const` name, never an
  expression.
- Inside the declaration, `N` is a type argument of `Array[T, N]` and an
  `int` value in expressions.
- A type where `N` is expected, or an integer where a type is expected,
  is `E_TYPE`.
- Each distinct argument list is its own instance.
- `N` is inferred from a generic type that carries it, such as
  `Ring[T, N]`, and from the length of an argument to an `Array[T, N]`
  parameter, as in `total(values)`.

### Arrays

An `Array[T, N]` holds exactly `N` elements inline and never allocates.
`N` is an integer literal, a `const`, or a const parameter.

- An array is trivial when `T` is trivial.
- `[v; N]` repeats one value. A list literal of length `N` converts to
  an expected `Array[T, N]`.
- Indexing out of range fails at runtime.
- Indexing a temporary list, as in `months()[i]`, copies the element.

### Slices

A `Slice[T]` is a view of contiguous elements of a `List[T]` or an
`Array[T, N]`, stored as a start and a length. It never owns its
elements, and it follows the region rules of section 8, just like
`ref str`.

- A `List[T]` or `Array[T, N]` argument converts to `Slice[T]` without
  any spelling.
- `xs.slice(a, b)` returns a `Slice[T]`. `to_list()` copies a slice into
  a new `List[T]`.
- A slice of a temporary keeps the temporary alive until the function
  returns. A returned slice must come from a parameter.
- `mut Slice[T]` permits element writes, never a length change.
- A slice-typed place grants WRITE only as a WRITE parameter, so
  `var b = s.bytes(); b.swap(0, 1);` is `E_AUTHORITY`.

### Maps and sets

`Map[K, V]` and `Set[T]` iterate in insertion order, so you get keys
back in the order you added them.

- Inserting an existing key replaces its value and keeps its position.
- Removing a key closes the gap.
- `map[key]` reads a value that must exist.
- `map[key] = value` inserts or replaces through the `IndexSet` trait,
  and copies a named key.

### Views

`ref T` and `mut ref T` are view types. Section 8 gives their rules.


## 5. Functions and authority

```mana
fn rename(user: mut User, name: str) { ... }
fn enqueue(user: own User) { ... }
```

### Parameter authority

Every parameter has an authority that says what the function may do
with the argument. A parameter is READ unless you spell it `mut` or
`own`.

| Spelling | Authority |
| --- | --- |
| none | READ |
| `mut` | WRITE |
| `own` | OWN |

- OWN reduces to WRITE, and WRITE reduces to READ. Never the reverse.
- A `mut` or `own` parameter is a `var` binding inside the function.

### Spelling authority at the call

- The call spells `mut` on a WRITE argument whose root binding the
  caller owns: a `let` or `var` local, or an OWN parameter.
- An argument whose root binding already holds WRITE passes bare: a
  `mut` parameter, `mut self`, a `mut ref` binding, or a binding from
  `for … in mut` or a match over a WRITE place. A `mut` there is
  `E_AUTHORITY`, and its fix removes it.
- `write` in place of `mut` is `E_AUTHORITY`, and its fix respells it.
- An argument to an OWN parameter passes bare.
- A view passed to an OWN parameter of its underlying value type
  materializes a copy. The copy is a recorded allocation.
- An OWN parameter whose type is a view takes the view without copying
  its source. This includes a generic parameter instantiated as a view;
  its source remains in use while the returned view is in use.

### Moves at the call, and `once fn`

- A named value passed to an OWN parameter moves with no mark at the
  call. A later use is `E_MOVE`.
- A method with an `own self` receiver moves its receiver, also with no
  mark, in any position: `keep(bag.take())`.
- The receiver is the whole place path: `self.bag.drain()` moves the
  field `bag`.
- `own` written before an argument or a receiver is `E_AUTHORITY`, and
  its fix removes it.
- `once` before a closure makes a `once fn`. `own fn` in its place is
  `E_AUTHORITY`, and its fix respells it.

```mana
fn rename_all(users: mut List[User]) {
    rename(users[0], "new");      // users already holds WRITE
}

rename(mut user, "new");
queue.push(user);
queue.push(build_user());
keep(bag.take());
thread.spawn(once fn() { ... });
```

### Moving fields

You can move a direct field out of an OWN local or parameter. After
that, the value is partially moved.

- The field and the whole value cannot be used again.
- Only the remaining fields drop.
- Moving a field out of a READ or WRITE place is `E_MOVE_FIELD`.
- Moving a field out of a type with its own `Drop` is `E_MOVE_FIELD`.
- Use `copy(x.f)` or edit in place instead.
- A `let` of a field or element binds a read view of it. A `str`
  materializes.

### Methods

- Methods are functions in an `impl` block.
- The first parameter is `self` with a spelled authority.
- Method call form is canonical.

### Closures

Closures are anonymous `fn` values: `fn(n) n * 2` or `fn() { ... }`.

- Function types record capture authority and an effect row.
- `once fn() -> ()` is callable once.
- Call it through an owned local or an owned field. A view cannot
  consume it. Bind a returned function before calling it:
  `let task = make_task(); task();`.

### `replace`

`replace(mut place, own value) -> T` puts `value` into a binding or
field and hands back the value it held. Nothing is copied and nothing
drops.

- `Option.take(mut self)` is `replace(mut self, .None)`.
- A list element changes through `set` or `remove`.

## 6. Control flow

### Forms

The forms are `if`/`else if`/`else`, `while`, `for x in e`, `match`,
`guard`, and `defer`. `break` and `continue` exist.

- `if`, `for`, and `while` take no parentheses.

### Value branches

`if` and `match` are expressions where a value is expected.

- Every branch yields the one type or is `Never`.
- A value branch is one expression, a block that returns, or a block
  whose last item is an expression with no `;`. That expression is the
  block's value: `if ok { let n = parse(s); n + 1 } else { 0 }`.
- The block's locals drop and its `defer`s run after the value is
  computed.
- The value may not borrow a local of the block.

### `for`

```mana
for word in words { ... }          // READ views
for word in mut words { ... }      // mut ref views
for word in own words { ... }      // moves each element
for (i, word) in words.iter().enumerate() { ... }
for i in 0..words.len() { ... }    // half-open Range
```

- `for` iterates any `Iterator`.
- Adaptors are lazy.
- Read iteration borrows the collection. An iterator created for the
  loop drops when the loop finishes, breaks, or returns.

### `own` on a scrutinee

- `own` before a `match` or `for` scrutinee moves a named binding or its
  field, as at a call.
- `own` before a temporary is `E_AUTHORITY`.
- A temporary scrutinee is bare. `match` moves its parts into the
  bindings, and `for` yields views of it.

### `defer`

A `defer { ... }` block runs when its scope exits, on every exit path.
That covers fallthrough, `return`, `.Err`, `?`, `break`, and
`continue`.

- Locals and defers share one cleanup order, the reverse of their
  lexical order.
- A defer runs before every local declared ahead of it drops.
- A defer runs after every local declared behind it drops.
- A `defer` that reads a binding forbids moving that binding later in
  its scope (`E_MOVE`).

### `match`, `guard`, `if let`, `while let`

- `match` is exhaustive.
- Patterns over borrowed enum values use their source storage, including
  indexed fields. A read pattern does not retain or destroy the payload;
  a writable pattern changes that payload in place.
- `guard pattern = expr else { diverge }` binds for the rest of the
  block.
- `if let` matches one variant. The loans of its bindings end with its
  first branch, so the `else` branch may change the scrutinee's source.
- `while let pattern = expr { ... }` evaluates `expr` before each pass
  and stops when the pattern does not match.
- The bindings of `while let` follow the `if let` rules.

### Literal arms

A match on an integer, `char`, `u8`, `str`, or `bool` value takes
literal arms: `8 =>`, `-1 =>`, `'a' =>`, `"get" =>`, `true =>`.

- Arms are tested in order with `==`.
- `bool` is closed: `true` and `false` arms are exhaustive.
- The other domains are open, so their match ends with a `_` arm.
- An arm after full coverage is `E_MATCH`.
- A repeated literal is `E_MATCH`.
- Literal and variant arms do not mix.

### Alternatives

An arm lists alternatives with `|`: `34 | 92 =>`, `.Red | .Blue =>`.

- An alternative binds no names.
- Each alternative is a literal, or a variant whose fields are `_` or
  `..`.
- A binding, `_` as an alternative, or a repeated alternative is
  `E_MATCH`.
- Exhaustiveness counts every alternative.

### Variant patterns

- A variant with one field matches positionally: `.Ok(v)`, `.Err(e)`,
  `.Some(item)`.
- The named form `.Ok(value = v)` stays legal. `mana fmt` rewrites it to
  the positional form.
- A variant with several fields names each field.
- A bare name binds the field of that name: `.Rect(w, h)` is
  `.Rect(w = w, h = h)`.
- A bare name that is not a field is `E_MATCH`.
- `..` as the last element skips the fields the pattern does not name:
  `.Os(code = code, ..)`.
- A name bound in one arm may be bound again in a later arm.

### Nested patterns

A field of a variant may be a nested variant, plain or qualified, or a
2-tuple. This holds in `match`, `if let`, `while let`, and `guard`.

| Nested form | Example |
| --- | --- |
| Plain variant | `.Err(.Limit(x))` |
| Qualified variant | `.Err(CompressError.Limit(x))` |
| 2-tuple | `.Some((name, count))` |

- `match own pair { (a, b) => ... }` moves both parts out of a 2-tuple.
- A temporary tuple is matched bare. A named one needs `own`.

### Arm bodies in statement position

In statement position an arm body is one of:

- a block;
- one expression statement written `=> expr,`;
- one assignment: `.Text => label = "text",`, `.Number => count += 1,`;
- `return`, `break`, or `continue` standing alone.

The expression's value is discarded as in an expression statement, so a
`Result` must still be consumed. `mana fmt` writes a one-statement arm
on one line in this form when the line fits:

```mana
match load(path) {
    .Ok(config) => apply(config),
    .Err(error) => return .Err(error),
}
```

## 7. Errors

### Error signatures

| Signature | Returns |
| --- | --- |
| `fn f() -> T ! E` | `Result[T, E]` |
| `fn f() ! E` | `Result[(), E]` |

- `E` is an enum or a union `A | B`.
- A union is a generated enum with one variant per member.
- A union lists each member once.
- An enum in an error set must implement `Display`, usually with
  `@display` on each variant.

### Returning and propagating

| Form | Effect |
| --- | --- |
| `return .Err(e)` | Fails. |
| `return .Ok(v)` or `.Ok` | Succeeds. |
| `?` | Propagates, wrapping on subset. |
| `?` on `Option[T]` in an `Option` function | Returns `.None`. |
| `a ?? b` | `unwrap_or` |

- A `Result` must be consumed or stored.
- A function with `->` ends every path in `return`.
- A function `! E` with no value may end without `return .Ok;`.
- There is no `unwrap`, no `throw`, and no exceptions.

### `??` precedence

- `??` next to a comparison, `&&`, `||`, or another `??` needs
  parentheses: `(name ?? "") == "admin"`, `first ?? (second ?? "none")`.
- Without them it is `E_PARSE`.
- Arithmetic binds tighter: `count ?? 0 + 1` is `count ?? (0 + 1)`.

### Conversion with `From`

When `?` meets an error that isn't in the declared set, it converts the
error with the one `impl From[F] for E` whose argument is the callee's
error `F` and whose target is the declared set or a member of it.

- Two applicable impls are `E_IMPL_OVERLAP`.

## 8. Views and regions

A view is a value whose type contains `ref`, such as `ref str`,
`mut ref Task`, or `Option[ref str]`. Every other type is owned. A
view lives only in parameters, results, and locals: a `List`, `Map`,
`Set`, or `Ptr` never holds one (regions R5a). Each
view carries a region, which is the set of source paths it borrows
from. The signature fixes the region, never the body.

### Sources

- A view's source is one of:
  - a READ, WRITE, or view parameter of the enclosing function;
  - an OWN parameter of a view-holding type;
  - `static`.
- A view derived from a local cannot be returned.

### Result regions

- `-> ref T` with one candidate parameter derives from it.
- With several candidates, the signature names them:
  `-> ref(a, b) str`.
- A region named on an enum result, or only on OWN parameters, applies
  to the views the result holds. An instance that holds none returns an
  owned value.
- A result typed by a bare type parameter `T` derives from every
  candidate parameter whose type mentions `T`.
- A call to a generic function whose result holds views holds loans on
  the arguments that hold views or are non-trivial READ.
- A call through a `fn` value derives its result region from its
  arguments and its captures.

### Region list syntax

- A signature spells the region list once, on the outer result:
  `-> ref(a, b) Option[ref str]`.
- A region list inside a type argument (`Option[ref(a) str]`) is
  `E_PARSE`.
- `ref(` with no space opens a region list.
- `ref (A, B)` with a space is a view of the tuple `(A, B)`.
- The parser and `mana fmt` apply the same rule.

### Loans and liveness

- A live view holds a loan on its sources: READ for `ref`, WRITE for
  `mut ref`.
- Loans conflict exactly like argument authority: at most one WRITE on
  overlapping paths, and no READ overlapping a WRITE.
- A view is live to its last use on every path.

### Storing views

- A view may be bound to a local, passed as READ, returned within its
  region, or stored into a wider view-typed slot.
- Storing `ref str` into `str` materializes a copy implicitly.
- Storing any other `ref T` into `T` needs `copy(x)`.
- Any other store into an owned slot is `E_VIEW_STORE`.

### Threads

- A view is not shareable and cannot cross a task boundary.
- Closures capturing views are view-typed.

### Indexing

- `items[i]` yields a view for non-trivial elements.
- Out of range is a runtime failure.
- `items.at(i)` returns `Option[ref T]` when the index is data.

## 9. Equality, derives, destruction

### `@derive`

`@derive` generates trait impls for a type. You name each derivable
trait by its name.

- A trait the scope does not import resolves when its module is loaded.
- `import json;` is enough for `@derive(Decode, Encode)`.
- `import cli;` is enough for `@derive(Command)`.
- `@derive(Eq, Ord, Hash, Display, Copy)` generates impls from fields
  in order.
- A user derive is a pure Mana declaration that receives the field list
  as data and returns declarations. It runs inside the compiler with no
  IO.

### Comparison

| Operator | Needs |
| --- | --- |
| `==` | `Eq` |
| `<` | `Ord` |

### Derived `Display`

- A struct renders as `Name(field = value, ...)`.
- A variant renders as its name, followed by `(field = value, ...)` when
  it has fields.
- `str` fields are quoted. Other fields use their own display.

### `@display`

`@display("missing key {key}")` on a struct, or on variants of an enum,
generates the `Display` impl instead of the derived form.

- The text is written as is.
- Each hole `{name}` writes that field of the struct or variant with its
  own `Display`.
- `{{` and `}}` write braces.
- A variant without `@display` in such an enum displays in the derived
  form.
- A hole that names no field is `E_DERIVE`.
- `@display` together with `@derive(Display)` is `E_DERIVE`.

### `@derive(Variants)`

On an enum without fields, `@derive(Variants)` generates:

| Member | Result |
| --- | --- |
| `T.variants()` | A list of every variant in declaration order. |
| `v.ordinal()` | The index of `v` in that list. |
| `T.from_ordinal(i)` | `.Some` of the variant at index `i`, or `.None` out of range. |

### Drop order

- A type owning a resource implements `Drop`.
- Locals and temporaries drop in reverse creation order on every exit.
- A value inside a list, an enum payload, or a field drops when its
  owner drops.
- A list drops its elements in index order.
- Assignment evaluates the new value first, then drops the old value,
  then stores the new one. The new value may read the old.

### Closure captures

- A closure owns its captures and drops them with itself.
- By default a closure cannot move out a captured value whose type owns
  a `Drop` value.
- An `once fn` may list such captures in `moves(a, b)` after its
  parameters. Its body may then move them.
- The closure drops only what the body did not move.

### Arena storage

- `Arena[T]` owns values addressed by `Id[T]`, which contains a slot
  index and generation. An id does not retain a value.
- `insert` takes ownership and assigns a fresh generation. Removed
  slots can be reused without reviving an old id. Generation arithmetic
  uses the normal checked integer rules.
- `get` and `get_mut` return views tied to the arena. A removed or
  stale id returns `.None`. `remove` returns the owned value once.
- Ids must be used with the arena that created them; they do not carry
  an arena identity. Equality compares the index and generation; ids
  support `Hash` without requiring it on `T`.
- Iteration yields `(Id[T], ref T)` pairs in slot order and skips empty
  slots. `len` counts occupied slots.
- Dropping an arena drops all remaining values, including a graph whose
  edges form a cycle of ids.

### Threads and channels

- A `Thread` joins when it drops, so no thread outlives the scope that
  holds it.
- A `Channel` handle is not copied.
- `share()` returns another handle to the same queue.
- `close()` ends sending.
- `recv()` returns `.None` once a closed channel is empty.
- A send on a closed channel stops the program.
- When the last handle drops, the channel closes and drops the values
  still queued.

## 10. Modules and targets

### Imports and visibility

- `import fs;` binds a module name. Calls are qualified:
  `fs.read(path)?`.
- `import time.{Duration};` selects names, for types.
- Declarations are private unless `pub`.
- A `pub` signature cannot expose a private type.
- A private struct field may hold a private type. Public fields and
  enum payloads require public types.
- Declaration order is free.

### Per-target code

Code for a specific target lives in `std/os/<variant>/`, a tree that
mirrors `std/`. A file there replaces its common counterpart, so
`std/os/win/os/path.mana` replaces `std/os/path.mana` on Windows.

| Build target | Variant |
| --- | --- |
| Windows | `win` |
| macOS | `mac` |

- When the build target has a variant, an import resolves to the
  variant file when one exists, else to the common file.
- A foreign declaration marked `@os("linux", "macos")` is available
  only on the listed targets.
- A build for another target that calls it fails with `E_TARGET`.

### `@link`

`@link("name")` on a foreign declaration names the library that defines
it.

Linux programs link no system library by default. A foreign declaration
from the C library uses `@link("c", "linux")`.

- Extra positional labels restrict the library to those targets:
  `@link("ws2_32", "windows")`.
- The named argument `kind` selects the library kind.
- Any other named argument or kind is `E_TARGET`.

| `kind` | Linked as |
| --- | --- |
| `dylib` (default) | `-lname` |
| `framework` | `-framework name`, a macOS framework, as in `@link("Security", kind = framework)` |

### C types and function pointers

Code that talks to C uses C types only: `bool`, `char`, the integer
types, `f64`, `Ptr[T]`, and `extern fn(...) -> R`.

- `extern fn(A, B) -> R` is a thin C function pointer, 8 bytes wide.
- The name of an `@export("symbol")` function converts to it where that
  type is expected, with the same parameter and result types.
- Calling an `extern fn` value needs `unsafe`.
- The call uses the target's C calling convention.

### `@export`

`@export("symbol")` gives a function a C entry point under that symbol.

- Its parameters are read-only C types.
- It returns a C type or nothing.
- It has no type parameters and no `!` error.
- A symbol starting with `tgen_` is reserved.

### Layout attributes

| Attribute | Effect |
| --- | --- |
| `@repr(C)` | Fixes a struct's layout to declaration order with C alignment. |
| `@packed` | Removes padding and sets the alignment to 1. |
| `@align(n)` | Raises the alignment to `n`, a power of two up to 4096, and rounds the size. |

- A struct with any of the three holds only C types, fixed-layout
  structs, and arrays of those.
- Such a struct takes no type parameters.
- `size_of[T]()`, `align_of[T]()`, and `offset_of[T](field)` are `int`
  constants for a concrete type `T`.

### Holes and examples

`todo` holes and `example name for f { ... }` declarations follow
[agents.md](agents.md), sections Holes and Examples.

## 11. Attributes and small syntax

### Keywords and attributes

- A keyword changes what a caller may write: `unsafe`, `pub`, `own`,
  `mut`, `once`.
- An attribute states a checked property or a linkage that callers do
  not spell: `@noalloc`, `@effects`, `@export`, `@link`, `@os`, `@lang`,
  `@derive`, `@display`, `@send`, `@repr`, `@packed`, `@align`.
- A new marker follows the same rule.
- `pub(std)`, `@lang`, `@sync`, `@frozen`, and `@scoped_send` are for
  the standard library. Outside the std sysroot each is `E_MODULE`.

| Attribute | Meaning |
| --- | --- |
| `@derive` | Generates impls. See section 9. |
| `@noalloc` | A signature budget and a requirement on callees. |
| `@effects` | The effect row. Omission is the empty row. Members are `fs`, `network`, `process`, `blocking`, `clock`, `random`, and `unsafe`. Allocation stays `@noalloc`. |
| `@renamed` | A workspace-written alias. Calls are `W_RENAMED`. |
| `@send` | A function whose arguments move to another thread. |
| `@not_send` | A type that stays on its thread. |
| `@not_sync` | A record or enum whose read views cannot be used concurrently. |
| `@handle` | A record or enum that holds an aliasing mutable handle. |
| `@sync` | A std record or enum that protects access to its payload. |
| `@frozen` | A std record or enum whose storage preserves deep immutability. |
| `@scoped_send` | A std function marker reserved for scoped worker arguments. |

Function types carry effect rows: `@effects(fs) fn() -> str` and
`once @effects(fs) fn()` retain their declared effects through arguments,
returns, containers, and generic substitution. A function with an empty row
can fill an effectful function slot. The reverse is rejected.

A closure infers its row from calls in its body. Constructing the closure
does not perform those calls; invoking it requires its row in the caller.
Trait implementations cannot add effects beyond the required method's row.

### `unsafe`

- `unsafe { ... }` in statement position is a block.
- Where a value is expected, `unsafe { expr }` holds one expression, as
  a value branch does: `let value = unsafe { ptr_read(base) };`.
- Pointer arithmetic is safe: `ptr_add` and `ptr_cast` need no
  `unsafe`.
- A dereference such as `ptr_read` or `ptr_write` requires `unsafe`.

### Operators

| Kind | Operators |
| --- | --- |
| Arithmetic | `+ - * / %`, unary `-` |
| Comparison | `== != < <= > >=` |
| Logical (short circuit) | `&& \|\| !` |
| Compound assignment, on WRITE places | `+= -= *= /=` |

- A binary operator gives its right operand the numeric type of its
  left operand as the expected type.
- So `b == '0'` and `b - '0'` compare and subtract bytes when `b` is
  `u8`. Write the byte on the left.

### Literals and interpolation

- Interpolation is `f"{expr}"`. Each expression is `Display`.
- `{{` and `}}` are literal braces.
- `'a'` is `char`, or `u8` under that expected type.
- `str.byte(i)` returns `u8`.
- `const NAME: int = 10;` declares a constant at module scope.

## 12. Implicit scope

You can use these names without an import: `List`, `Array`, `Slice`,
`Map`, `Set`, `Option`, `Result`, `str`, `char`, `Never`, `print`,
`eprint`, `copy`, `panic`.

- A declaration in a module with one of these names shadows the
  implicit name in that module.

## 13. Traits and impls

### Traits and impls

- A `trait` declares method signatures.
- `impl Trait for Type` defines every method of the trait with exactly
  the declared signature.
- A type has at most one impl of a trait per list of trait arguments.
  `Index[str, V]` and `Index[int, V]` may both exist. The key's type
  picks one.
- A trait is identified by the module that declares it. Two traits with
  the same name in different modules are different traits.
- Implementing one does not satisfy a bound on the other.

### Bounds

- A bound `[T: Trait]` accepts only types that implement that trait.
- A bound may apply a generic trait: `[J: Iterator[U]]`. A call infers
  `U` from the impl of that trait for `J`.

### Method resolution

When several methods of a type share a name, a call takes the first
match in this order:

1. The inherent method.
2. The method from a trait in the enclosing function's bounds.
3. The method from a trait visible at the call.

- A remaining tie is `E_CALL`.
- `Trait.method(value, ...)` calls the method of a named trait.

### Function capability metadata

Function values retain the capabilities of their captures. A type join
keeps only capabilities shared by every possible function value. A
written function signature, or an inferred mutable function slot, keeps
the existing `Send` contract and makes no additional capability claim.
This includes function elements in an inferred mutable list, array,
tuple, or unconstrained value record. Records that contain views,
pointers, or shared mutable handles retain their parameter types.
A writable parameter requires matching capability sets in both
directions, so replacing a value cannot weaken its caller's type.

### `Send`

`Send` marks a type that can move to another thread. The compiler
derives it from stored values. Writing an impl is `E_IMPL`. A type
is `Send` unless one of these
holds:

- it is a view or a slice;
- it is declared `@not_send`;
- it contains a part that is not `Send`.

`Ptr[T]` is `Send`. If unsafe code shares one, that code is
responsible for it.

- A function value is `Send` when it captures no views.
- `[T: Send]` bounds a thread boundary.
- A call to an `@send` function requires every argument to be `Send`.
  For a closure written at the call, every capture must be `Send`.
  A failure is `E_SEND`.
- A closure held in a binding before the call is checked by its type
  only.

### Sharing capabilities

`Sync`, `Independent`, and `Frozen` are derived traits in the prelude.
They describe stored values, including struct fields and enum payloads.
A type argument that is not stored does not affect the result. Manual
impls are `E_IMPL`.

| Trait | Requirement |
| --- | --- |
| `Sync` | A READ view may be used by several threads at once. Parts must be `Sync`, unless a std type asserts protected access with `@sync`. |
| `Independent` | The value is `Send` and contains no views or mutable aliasing handles marked `@handle`. |
| `Frozen` | The value is `Send` and contains no views, mutable sharing, or callable-once or mutable function values. Its stored parts are also `Frozen`. |

- A READ view and a slice are `Sync` when their contents are `Sync`.
  A WRITE view is not `Sync`.
- `Ptr[T]` is neither `Sync` nor `Frozen`. Raw pointers remain
  `Independent`; their use is the responsibility of unsafe code.
- `@not_sync` excludes `Sync` and `Frozen`. Lock guards and SQLite
  handles carry it.
- `Mutex[T]`, `RwLock[T]`, `Channel[T]`, and `AtomicInt` are `Sync`.
  Their shareable mutable handles are not `Independent` or `Frozen`.
  A `Thread` is also a handle because its worker can retain such values.
- `RwLock.new` requires `T: Send + Sync`, since read guards can coexist
  across threads. `Mutex.new` requires `T: Send`.
- `Shared.new` requires `T: Frozen`. Its READ-only storage preserves
  that property, so `Shared[T]` is `Frozen` and `Independent` when `T`
  is `Frozen`, and its protected storage is `Sync`.
- A function value is `Sync` only in READ mode with `Sync` captures.
  It is `Independent` when all captures are `Independent` and it holds
  no views. It is `Frozen` only in READ mode with `Frozen` captures
  and no views.

## Version 1 limits

The refusals in [vision.md](vision.md) apply here too. Version 1 has
none of these:

- positional multi-field structs;
- map literals;
- tuples wider than two;
- scalar-indexed `str`;
- ternary;
- `throw`;
- `unwrap`.

The compiler rejects an OWN transfer of an outer binding inside a loop
body until flow-based liveness lands.
