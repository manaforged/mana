# Mana language reference

This page states each language rule once. [surface.md](surface.md) wins
on spelling, [regions.md](regions.md) on views and regions, and
[pillars.md](pillars.md) on invariants; a disagreement is a defect here.
Test cases cite the headings of this page, surface.md, and regions.md as
`spec:` anchors.

## 1. Programs

A program is a set of modules; each file is one module. Execution starts
at `fn main()`, which may declare an error set. A `.Err` return from
`main` prints the error and exits with code 1.

```mana
import process;

fn main() ! TodoError {
    var tasks: List[Task] = [];
    ...
    return .Ok;
}
```

## 2. Lexical

Statements, struct fields, enum variants, and module declarations end
with `;`. A statement that ends in a block (`if`, `for`, `while`,
`match`, `guard`, `defer`) needs no `;`. Blocks use braces. A line
comment starts with `//`. Source is UTF-8, and a `str` value is always
valid UTF-8; binary data is `List[u8]`. Names that start with `mana_` are
reserved for the runtime.

A string or f-string literal accepts the escapes `\n`, `\r`, `\t`, `\0`,
`\"`, and `\\`; any other escape is `E_LEX`.

A comma-separated list (arguments, parameters, fields, patterns, type
arguments, tuples, lists, imports, and match arms) accepts one optional
comma before its closing delimiter: `f(a, b,)`, `match n { 1 => a, _ => b }`.

`\u{...}` is reserved for Unicode scalar escapes and is `E_LEX` until it
lands. An f-string writes a literal brace as `{{` or `}}`.

## 3. Bindings and assignment

`let name = expr;` introduces a binding. `var name` is assignable;
`let name: Type` annotates the type. Assignment to an existing name
requires it to be declared with `var`. A later `let` of the same name
in one block shadows the earlier binding for the rest of the block.

Assignment moves. `copy(x)` duplicates a value whose type implements
`Copy`. Numbers, `bool`, `char`, views, and aggregates of them are
trivial and copy on assignment.

## 4. Types

- Integers: `int` is `i64`; `i8` to `i64` and `u8` to `u64`; `usize` is
  unsigned and 64 bits wide, with the range of `u64`; floats `f32`, `f64`.
  Literals take any numeric expected type, `usize` too, else `int`; out of
  range is a compile error. Division truncates toward zero; division by
  zero and overflow fail at runtime in every build. Widening is explicit:
  `i64(x)`. A conversion `u8(x)` is checked: a value out of range fails at
  runtime. `truncate[u8](x)` converts one integer type to another and
  keeps the low bits of the two's complement value, so `truncate[u8](300)`
  is `44` and `truncate[i8](200)` is `-56`. Every integer type has
  `wrapping_add`, `wrapping_sub`, and `wrapping_mul`, which keep the low
  bits instead of failing. Converting a float to an integer truncates
  toward zero and fails at runtime when the value is NaN or out of range.
- `<<` and `>>` take a count of any integer type; the result has the
  type of the left operand. A count below zero or at or above the bit
  width of that type fails at runtime with `shift count out of range`,
  whatever the count's type; the count is never masked. `<<`
  discards the bits shifted past the width. `>>` is arithmetic on signed
  types and logical on unsigned types.
- Printing or displaying a float writes the shortest decimal that reads
  back as the same value of its own type. The decimal is in fixed form
  when its exponent is from -4 through 16 (`f32`: 8), as `%.17g` and
  `%.9g` choose, and in exponent form otherwise: `30`, `1234567`, `0.1`,
  `0.30000000000000004`, `1e+30`, `2.5e-07`, `inf`, `nan`.
- `bool`, `char` (a Unicode scalar), `str` (UTF-8, byte-indexed),
  `Never` (the type of `process.exit`, `panic`, and expression `return`;
  unifies with every type).
- `struct` with named fields and optional defaults; `enum` with payload
  variants; 2-tuples `(A, B)` with fields `.0` and `.1`.
- Generics: `List[T]`, `Array[T, N]`, `Slice[T]`, `Map[K, V]`, `Set[T]`,
  `Option[T]`, `Result[T, E]`. Type arguments are inferred from argument
  types and the expected type only; explicit `[T]` always wins.
- A generic parameter list may declare an integer constant:
  `struct Ring[T, const N: int]`. The argument for `N` is an integer
  literal or a `const` name, never an expression: `Ring[int, 16]`. Inside
  the declaration `N` is a type argument of `Array[T, N]` and an `int`
  value in expressions. A type where `N` is expected, or an integer where
  a type is expected, is `E_TYPE`. Each distinct argument list is its own
  instance, a monomorphization fact like any other. `N` is inferred from
  a generic type that carries it, such as `Ring[T, N]`, and from the length
  of an argument to a parameter of type `Array[T, N]`: `total(values)`.
- `Map[K, V]` and `Set[T]` iterate in insertion order. Inserting an
  existing key replaces its value and keeps its position; removing a key
  closes the gap. `map[key]` reads a value that must exist; `map[key] =
  value` inserts or replaces through the `IndexSet` trait, and copies a
  named key. Indexing a temporary list, as in `months()[i]`, copies the
  element.
- `ref T` and `write ref T` are view types; see section 8.
- `Array[T, N]` holds exactly `N` elements inline; `N` is an integer
  literal, a `const`, or a const parameter. It allocates nothing, and it is trivial when `T`
  is trivial. `[v; N]` repeats one value; a list literal of length `N`
  converts under an expected `Array[T, N]`. Indexing out of range is a
  runtime failure.
- `Slice[T]` is a view type over contiguous elements of a `List[T]` or
  an `Array[T, N]`: a start and a length, never owning. It follows the
  region rules of section 8 like `ref str`. A `List[T]` or `Array[T, N]`
  argument converts to `Slice[T]` without spelling; `xs.slice(a, b)`
  returns a `Slice[T]`, and `to_list()` copies a slice into a `List[T]`.
  A slice of a temporary keeps the temporary alive until the function
  returns; a returned slice must derive from a parameter. A WRITE
  slice (`write Slice[T]`) permits element writes, never a length change.
  A slice-typed place grants WRITE only as a WRITE parameter:
  `var b = s.bytes(); b.swap(0, 1);` is `E_AUTHORITY`.

## 5. Functions and authority

```mana
fn rename(user: write User, name: str) { ... }
fn enqueue(user: own User) { ... }
```

A parameter is READ unless spelled `write` or `own`. The call spells `write`
on every WRITE argument and `own` on every named binding that moves into an
OWN parameter. A temporary can only move, so it passes bare. A view passes
bare too; the copy that materializes it is a recorded allocation. One `own`
before `x.m()` moves the receiver of an `own self` method in any position;
the receiver is the whole place path (`own self.bag.drain()` moves the field
`bag`), and explicit type arguments keep the rule (`own x.m[T]()`). `own`
before a closure makes an `own fn`:

```mana
rename(write user, "new");
queue.push(own user);
queue.push(build_user());
keep(own bag.take());
thread.spawn(own fn() { ... });
```

Trivial arguments pass bare. Each `own` in source moves a named binding;
an `own` that moves none is `E_AUTHORITY`, and the message shows the
bare spelling. A `write` or `own` parameter is a `var`
binding inside the function. OWN reduces to WRITE reduces to READ, never
the reverse. A direct field may move out of an OWN local or parameter:
the value is then partially moved, the field and the whole value cannot
be used again, and only the remaining fields drop. Moving a field out of
a READ or WRITE place, or out of a type with its own `Drop`, is
`E_MOVE_FIELD`; use `copy(x.f)` or edit in place. A `let` of a field or
element instead binds a read view of it (`str` materializes).

Methods are functions in an `impl` block; the first parameter is `self`
with a spelled authority. Method call form is canonical.

Closures are anonymous `fn` values: `fn(n) n * 2` or `fn() { ... }`.
Function types record capture authority and an effect row;
`own fn() -> ()` is callable once.

`replace(write place, own value) -> T` puts `value` into a binding or
field and returns the value it held, with no copy and no drop.
`Option.take(write self)` is `replace(write self, .None)`. A list element
changes through `set` or `remove`.

## 6. Control flow

`if`/`else if`/`else`, `while`, `for x in e`, `match`, `guard`, `defer`.
No parentheses on `if`, `for`, `while`. `if` and `match` are expressions
where a value is expected; every branch yields the one type or is
`Never`. A value branch is one expression, a block that returns, or a
block whose last item is an expression with no `;`, which is its value:
`if ok { let n = parse(s); n + 1 } else { 0 }`. The block's locals drop
and its `defer`s run after the value is computed; the value may not
borrow a local of the block. `break` and `continue` exist.

```mana
for word in words { ... }          // READ views
for word in write words { ... }    // write ref views
for word in own words { ... }      // moves each element
for (i, word) in words.iter().enumerate() { ... }
for i in 0..words.len() { ... }    // half-open Range
```

`for` iterates any `Iterator`; adaptors are lazy. `own` before a `match` or
`for` scrutinee moves a named binding or its field, as at a call; before a
temporary it is `E_AUTHORITY`. A temporary scrutinee is bare: `match` moves
its parts into the bindings, and `for` yields views of it. `defer { ... }`
runs at scope exit on every exit path: fallthrough, `return`, `.Err`, `?`,
`break`, and `continue`. Locals and defers share one cleanup order, the
reverse of their lexical order: a defer runs before every local declared ahead
of it drops, and after every local declared behind it drops.

`match` is exhaustive. `guard pattern = expr else { diverge }` binds for
the rest of the block. `if let` matches one variant; the loans of its
bindings end with its first branch, so the `else` branch may change the
scrutinee's source. `while let pattern = expr { ... }` evaluates `expr`
before each pass and stops when the pattern does not match; its bindings
follow the `if let` rules. A `defer` that reads a binding forbids moving
that binding later in its scope (`E_MOVE`).

A match on an integer, `char`, `u8`, `str`, or `bool` value takes literal
arms: `8 =>`, `-1 =>`, `'a' =>`, `"get" =>`, `true =>`. Arms are tested in
order with `==`. `bool` is closed: `true` and `false` arms are exhaustive.
The other domains are open, so their match ends with a `_` arm. An arm after
full coverage or a repeated literal is `E_MATCH`. Literal and variant arms do
not mix.
An arm lists alternatives with `|`: `34 | 92 =>`, `.Red | .Blue =>`. An
alternative binds no names: each is a literal, or a variant whose fields are
`_` or `..`; a binding, `_` as an alternative, or a repeated alternative is
`E_MATCH`. Exhaustiveness counts every alternative.

A variant with one field matches positionally: `.Ok(v)`, `.Err(e)`,
`.Some(item)`. The named form `.Ok(value = v)` stays legal, and `mana fmt`
rewrites it to the positional form. A variant with several fields names each
field. A bare name binds the field of that name: `.Rect(w, h)` is
`.Rect(w = w, h = h)`, and a bare name that is not a field is `E_MATCH`.
`..` as the last element skips the fields the pattern does not name:
`.Os(code = code, ..)`. A field of a variant may be a nested variant,
plain or qualified: `.Err(.Limit(x))`, `.Err(CompressError.Limit(x))`, or a
2-tuple: `.Some((name, count))`, in `match`, `if let`, `while let`, and
`guard`. A name bound in one arm may be bound again
in a later arm. `match own pair { (a, b) => ... }` moves both parts out of
a 2-tuple; a temporary tuple is matched bare, and a named one needs `own`.

In statement position an arm body is a block, one expression
statement written `=> expr,`, or one assignment: `.Text => label = "text",`,
`.Number => count += 1,`. The expression's value is discarded as in
an expression statement, so a `Result` must still be consumed. `return`,
`break`, and `continue` also stand alone as an arm. `mana fmt` writes a
one-statement arm on one line in this form when the line fits:

```mana
match load(path) {
    .Ok(config) => apply(config),
    .Err(error) => return .Err(error),
}
```

## 7. Errors

`fn f() -> T ! E` returns `Result[T, E]`; `fn f() ! E` returns
`Result[(), E]`. `E` is an enum or a union `A | B`, a generated enum with one
variant per member; a union lists each member once. `return .Err(e)` fails;
`return .Ok(v)` or `.Ok` succeeds; `?` propagates, wrapping on subset. `?` on
`Option[T]` in an `Option` function returns `.None`. `a ?? b` is `unwrap_or`.
`??` next to a comparison, `&&`, `||`, or another `??` needs parentheses:
`(name ?? "") == "admin"`, `first ?? (second ?? "none")`; without them it
is `E_PARSE`. Arithmetic binds tighter: `count ?? 0 + 1` is
`count ?? (0 + 1)`.
There is no `unwrap`, no `throw`, no exceptions. An enum in an error set must
implement `Display`, usually with `@display` on each variant. A `Result` must
be consumed or stored. A function with `->` ends every path in `return`; a
function `! E` with no value may end without `return .Ok;`.

When `?` meets an error outside the declared set, it uses the one
`impl From[F] for E` whose argument is the callee's error `F` and whose
target is the declared set or a member of it. Two applicable impls are
`E_IMPL_OVERLAP`.

## 8. Views and regions

A view is a value whose type contains `ref`: `ref str`, `write ref Task`,
`List[ref str]`. Every other type is owned. A view carries a region: a
set of source paths fixed by the signature, never by the body.

- A view's source is a READ, WRITE, or view parameter of the enclosing
  function, an OWN parameter of a view-holding type, or `static`. A view
  derived from a local cannot be returned.
- `-> ref T` with one candidate parameter derives from it; with several,
  the signature names them: `-> ref(a, b) str`. A region named on an
  enum result, or only on OWN parameters, applies to the views the
  result holds; an instance that holds none returns an owned value.
- A result typed by a bare type parameter `T` derives from every
  candidate parameter whose type mentions `T`. A call to a generic
  function whose result holds views holds loans on the arguments that
  hold views or are non-trivial READ.
- A signature spells the region list once, on the outer result:
  `-> ref(a, b) Option[ref str]`. A region list inside a type argument
  (`Option[ref(a) str]`) is `E_PARSE`. `ref(` with no space opens a
  region list; `ref (A, B)` with a space is a view of the tuple
  `(A, B)`. The parser and `mana fmt` apply the same rule.
- A call through a `fn` value derives its result region from its
  arguments and its captures.
- A live view holds a loan on its sources: READ for `ref`, WRITE for
  `write ref`. Loans conflict exactly like argument authority: at most
  one WRITE on overlapping paths, no READ overlapping a WRITE.
- A view is live to its last use on every path.
- A view may be bound to a local, passed as READ, returned within its
  region, or stored into a wider view-typed slot. Storing `ref str`
  into `str` materializes a copy implicitly; every other `ref T` into
  `T` needs `copy(x)`. Any other store into an owned slot is
  `E_VIEW_STORE`.
- A view is not shareable and cannot cross a task boundary. Closures
  capturing views are view-typed.

Indexing `items[i]` yields a view for non-trivial elements; out of range
is a runtime failure. `items.at(i)` returns `Option[ref T]` when the
index is data.

## 9. Equality, derives, destruction

`@derive` names a derivable trait by its name. A trait the scope does not
import resolves when its module is loaded: `import json;` is enough for
`@derive(Decode, Encode)`, and `import cli;` for `@derive(Command)`.
`==` needs `Eq`; `<` needs `Ord`. `@derive(Eq, Ord, Hash, Display, Copy)`
generates impls from fields in order. A derived `Display` renders a struct as
`Name(field = value, ...)` and a variant as its name, followed by
`(field = value, ...)` when it has fields; `str` fields are quoted and other
fields use their own display. `@display("missing key {key}")` on a struct, or
on variants of an enum, generates the `Display` impl instead: the text is
written as is, each hole `{name}` writes that field of the struct or variant
with its own `Display`, and `{{` and `}}` write braces. A variant without
`@display` in such an enum displays in the derived form. A hole that names no
field, and `@display` together with `@derive(Display)`, are `E_DERIVE`.
`@derive(Variants)` on an enum without fields generates `T.variants()`, a list
of every variant in declaration order; `v.ordinal()`, the index of `v` in that
list; and `T.from_ordinal(i)`, `.Some` of the variant at index `i` or `.None`
out of range. A user derive is a pure Mana declaration that receives the field
list as data and returns declarations; it runs inside the compiler with no IO.
A type owning a resource implements `Drop`; locals and temporaries drop in
reverse creation order on every exit. A value inside a list, an enum payload,
or a field drops when its owner drops, and a list drops its elements in index
order. Assignment evaluates the new value first, then drops the old value,
then stores the new one, so the new value may read the old. A closure owns its
captures and drops them with itself. By default it cannot move out a captured
value whose type owns a `Drop` value. An `own fn` may list such captures in
`moves(a, b)` after its parameters; its body may then move them, and the
closure drops only what the body did not move.

A `Thread` joins when it drops, so no thread outlives the scope that
holds it. A `Channel` handle is not copied; `share()` returns another
handle to the same queue. `close()` ends sending: `recv()` returns
`.None` once a closed channel is empty, and a send on a closed channel
stops the program. When the last handle drops, the channel closes and
drops the values still queued.

## 10. Modules and targets

`import fs;` binds a module name; calls are qualified (`fs.read(path)?`).
`import time.{Duration};` selects names, for types. Declarations are private
unless `pub`; a `pub` signature cannot expose a private type. Order is free.

Per-target code lives in `std/os/<variant>/`, a tree that mirrors `std/`:
`std/os/win/os/path.mana` replaces `std/os/path.mana`. When the build
target has a variant (`win` for Windows, `mac` for macOS), an import
resolves to the variant file when one exists, else to the common file. A foreign declaration marked `@os("linux", "macos")` is
available only on the listed targets; a build for another target that
calls it fails with `E_TARGET`.

`@link("name")` on a foreign declaration names the library that defines it.
Extra positional labels restrict the library to those targets:
`@link("ws2_32", "windows")`. The named argument `kind` selects the library
kind: `dylib` (the default, linked as `-lname`) or `framework` (a macOS
framework, linked as `-framework name`), as in
`@link("Security", kind = framework)`. Any other named argument or kind is
`E_TARGET`.

C interoperation uses C types only: `bool`, `char`, the integer types,
`f64`, `Ptr[T]`, and `extern fn(...) -> R`. `extern fn(A, B) -> R` is a
thin C function pointer, 8 bytes wide. The name of an `@export("symbol")`
function converts to it where that type is expected, with the same
parameter and result types. Calling an `extern fn` value needs `unsafe`
and uses the target's C calling convention. `@export("symbol")` gives a
function a C entry point under that symbol: its parameters are read-only
C types, it returns a C type or nothing, it has no type parameters and no
`!` error, and a symbol starting with `tgen_` is reserved.

`@repr(C)` fixes a struct's layout to declaration order with C alignment.
`@packed` removes padding and sets the alignment to 1. `@align(n)` raises
the alignment to `n`, a power of two up to 4096, and rounds the size.
A struct with any of the three holds only C types, fixed-layout structs,
and arrays of those, and takes no type parameters. `size_of[T]()`,
`align_of[T]()`, and `offset_of[T](field)` are `int` constants for a
concrete type `T`.

`todo` holes and `example name for f { ... }` declarations follow
[agents.md](agents.md), sections Holes and Examples.

## 11. Attributes and small syntax

A keyword changes what a caller may write: `unsafe`, `pub`, `own`,
`write`. An attribute states a checked property or a linkage that
callers do not spell: `@noalloc`, `@export`, `@link`, `@os`, `@lang`,
`@derive`, `@display`, `@send`, `@repr`, `@packed`, `@align`. A new marker
follows the same rule. `pub(std)` and `@lang` are for the standard library;
outside the std sysroot each is `E_MODULE`.

`unsafe { ... }` in statement position is a block. Where a value is
expected, `unsafe { expr }` holds one expression, as a value branch does:
`let value = unsafe { ptr_read(base) };`. Pointer arithmetic is safe:
`ptr_add` and `ptr_cast` need no `unsafe`. A dereference such as
`ptr_read` or `ptr_write` requires `unsafe`.

`@derive`, `@noalloc` (a signature budget and a requirement on callees),
`@renamed` (workspace-written alias; calls are `W_RENAMED`), `@send` (a
function whose arguments move to another thread), `@not_send` (a type
that stays on its thread). Operators:
`+ - * / %`, unary `-`, `== != < <= > >=`, `&& || !` (short circuit),
`+= -= *= /=` on WRITE places. Interpolation is `f"{expr}"`, each
expression `Display`, `{{`/`}}` literal. `'a'` is `char`, or `u8` under
that expected type. A binary operator gives its right operand the numeric
type of its left operand as the expected type, so `b == '0'` and `b - '0'`
compare and subtract bytes when `b` is `u8`; write the byte on the left.
`str.byte(i)` returns `u8`. `const NAME: int = 10;` at module scope.

## 12. Implicit scope

Without an import: `List`, `Array`, `Slice`, `Map`, `Set`, `Option`, `Result`,
`str`, `char`, `Never`, `print`, `eprint`, `copy`, `panic`. A
declaration in a module with one of these names shadows the implicit
name in that module.

## 13. Traits and impls

A `trait` declares method signatures. `impl Trait for Type` defines every
method of the trait with exactly the declared signature, and a type has at
most one impl of a trait per list of trait arguments, so `Index[str, V]` and
`Index[int, V]` may both exist; the key's type picks one. A trait is
identified by the module that declares it: two traits with the same name in
different modules are different traits, and implementing one does not
satisfy a bound on the other. A bound `[T: Trait]` accepts only types that
implement that trait. A bound may apply a generic trait, `[J: Iterator[U]]`;
a call infers `U` from the impl of that trait for `J`. When several methods
of a type share a name, a call takes the inherent method, else the one from
a trait in the enclosing function's bounds, else the one from a trait
visible at the call; a remaining tie is `E_CALL`. `Trait.method(value, ...)`
calls the method of a named trait.

`Send` is compiler-known and has no impls. A type is `Send` unless it is
a view or a slice, is declared `@not_send`, or contains a part that is
not `Send`; `Ptr[T]` is `Send`, and unsafe code that shares one is
responsible for it. A function value is `Send` when it captures no
views. `[T: Send]` bounds a thread boundary. A call to an `@send`
function requires every argument to be `Send` and, for a closure
written at the call, every capture (`E_SEND`). A closure held in a
binding before the call is checked by its type only.

## Version 1 limits

The refusals of [vision.md](vision.md) apply. No positional multi-field
structs, map literals, or tuples wider than two. No scalar-indexed `str`, no
ternary, no `throw`, no `unwrap`. An OWN transfer of an outer binding
inside a loop body is rejected until flow-based liveness lands.
