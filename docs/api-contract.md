# Standard library API contract

This page is the contract that every public function, method, and type
in `core`, `alloc`, `sys`, and the official packages follows. Once you've
learned one module, you can guess how the next one works.

- The inventory is the set of `pub` signatures under `std/`.
- Spelling is in [surface.md](surface.md).
- This page owns API shape: names, failure behavior, authority, and what
  may change between versions.
- A module that breaks a rule here is a defect, even when it works.

## 1. One word, one meaning

A name means the same thing on every type. Before a new module invents
a word, it checks this table.

| Word | Meaning | Shape |
| --- | --- | --- |
| `len`, `is_empty` | Element or byte count | `(self) -> int`, `(self) -> bool` |
| `x[i]`, `x[key]` | The element must exist | Runtime failure with a location when it does not |
| `at`, `at_mut` | The element may not exist | `-> Option[ref T]`, `-> Option[mut ref T]` |
| `contains` | Membership | `-> bool` |
| `find`, `position` | Where something is | `-> Option[int]` |
| `push`, `pop` | Add to or take from the end | `pop -> Option[T]` |
| `insert`, `remove` | Add or take by index or key | `remove` returns what it removed |
| `clear` | Remove everything | `(mut self)` |
| `iter`, `keys`, `values`, `enumerate` | Lazy iteration | `-> Iterator[...]` |
| `to_x` | A new owned value of another type | Allocates or computes; the source stays usable |
| `as_x` | The same data seen as another type | Free, returns a view |
| `into_x` | Consume the value | `(own self)` |
| `take` | Move the contents out and leave the value empty | `(mut self)` |
| `Type.from(x)` | Build from another type | Never fails |
| `parse` | Build from text | A free function `module.parse(text) -> T ! ModuleError`; a parser error carries a location |
| `x_encode`, `x_decode` | Convert to and from the format `x` | A module for one format names them `encode` and `decode`; `x_decode` fails with the module error |
| `read`, `write` | Move data across the OS boundary | Fallible, names an error set |
| `open`, `close` | Acquire and release a resource | `Drop` closes; `close` returns the error |

### Naming

Names are plain English words, and each job has exactly one.

| Item | Form |
| --- | --- |
| Names | Whole English words in `snake_case` |
| Types | `PascalCase` nouns |
| Modules | Singular lowercase nouns |
| Functions | A verb, or a noun when it only returns a value (`process.args`, `time.now`) |

- An abbreviation is legal only when it is the common spelling for the
  same thing across widely used languages: `len`, `fs`, `io`, `env`,
  `args`, `cwd`, `mkdir`, `int`, `str`.
- Free functions don't carry a type prefix (`text_len`).
- One job never gets a second name.
- Functions aren't overloaded.

## 2. Three ways to fail, and no others

A call can fail in exactly three ways, and the shape of the signature
tells you which one applies.

| Situation | Shape | Example |
| --- | --- | --- |
| The caller broke a checkable rule | Runtime failure at `file:line:col` | `items[9]` of three |
| The thing may not be there | `Option[T]` | `map.at(key)`, `process.env(name)` |
| The world outside the program refused | `-> T ! ErrorSet` | `fs.read(path)?` |

- A function never returns a sentinel, such as `-1`, an empty string,
  or a `bool` that means "it worked".
- A function never throws an exception.
- A function never aborts on absent data. `at` exists for that case.
- The library has no `unwrap`. `expect("why")` states the broken
  invariant.

### Error sets

An error set is part of the signature, so you can see what can go wrong
before you call. Each module has one error enum named for its domain
(`IOError`, `JsonError`, `HttpError`).

- A variant carries the data the caller needs to act: the path, the
  index, the line.
- Adding a variant is a breaking change.
- The error type lives in its public module (`json.JsonError`,
  `url.UrlError`).
- An OS failure is an `Os(operation, code)` variant that renders the
  system text for `code`. The operation is a typed enum of the module
  (`io.Operation`, `net.Operation`, `sqlite.Operation`), so a caller can
  match it.
- An error from a lower module is a typed variant
  (`HttpError.Net(NetError)`), never a string. The outer set implements
  `From` for it so `?` converts.
- Errors from several modules combine through a union
  (`fn run() ! IOError | SqliteError`) and `?`.

### Display

Every error enum derives `Display`, and that's the only formatter.

- The output is one lower-case line a person can read, shaped as
  `operation path: reason`.
- When the variant wraps a cause, `: ` and the cause follow.
- A parser error leads with its location (`json 3:7: expected ':'`).

## 3. Authority tells you what a call does

A method's receiver says whether it reads, changes, or consumes the
value.

- A method that only looks takes `self`.
- A method that changes the value takes `mut self` and returns
  nothing, or returns what it removed.
- A mutator never also returns `self`. There are no fluent chains on
  mutable state.
- A method that uses the value up takes `own self`: `into_x`, `finish`,
  `close`, `join`.
- `take` moves the contents out through `mut self`.
- A value that the callee keeps is an `own` parameter:
  `push(value: own T)`, `insert(key: own K, value: own V)`.
- A returned view derives from `self` unless the signature names another
  source.

You can tell from the call site alone whether a line reads, changes, or
consumes a value.

## 4. The return type tells you the cost

You can read the cost of a call from its signature.

- `-> ref T` and `-> Iterator[...]` do not allocate.
- `-> str`, `-> List[T]`, `-> Map[K, V]` allocate a new value.
- An adaptor (`map`, `filter`, `enumerate`, `take`) is lazy. A collector
  (`to_list`, `count`, `fold`, `join`) does the work.
- A function that never allocates carries `@noalloc`.
- An operation that is not constant time on a type where a reader would
  expect it to be says so in its `example` text.

## 5. One obvious call, then one options struct

The default case is one import and one call: `fs.read(path)?`,
`json.parse(text)?`, `http.get(url)?`.

When a job needs options, the module adds a second function that takes
one struct whose fields have defaults.

```mana
let response = http.get(url)?;
let config = ClientConfig(timeout = Duration.seconds(5));
let response = http.send(Request(method = .Post, url = url, body = body), config)?;
let result = process.output(arguments, ProcessConfig(timeout = .Some(Duration.seconds(5))))?;
```

- Modules don't use builders.
- Parameters are never `bool`. A `bool` argument becomes an enum or a
  named field.
- A function takes at most three positional parameters.
- Every field of an options struct is public.
- An absent option is `.None` in an `Option` field, never an empty
  string or `0`.

A child process reports a typed `ExitStatus`, which is `Exited(code)`,
`Signaled(signal)`, or `TimedOut` on every OS. `success()`
asks whether it exited with 0. `code()` returns the exit code when there
is one.

Failure to launch a program returns `IOError`. It is separate from a
program that starts and returns a nonzero exit code, including 127.

## 6. Argument order and ranges

Arguments, ranges, and time values follow one order and one set of
types across the library.

- The subject comes first, then what to do with it, then details:
  `(path, text)`, `(before, after)`, `(needle, start)`.
- A range is half-open everywhere: `start` inclusive, `end` exclusive.
- `str` offsets and lengths are bytes everywhere.

No public signature carries a time quantity as `int`. Each kind of time
has its own type.

| Quantity | Type |
| --- | --- |
| Span | `Duration` |
| Monotonic point | `Instant` |
| Wall-clock point | `SystemTime` |
| No limit | `Option[Duration]` `.None` |

A parameter named `timeout` is relative to the call.

## 7. Bytes and text

Functions work on bytes unless their name says they work on text.

- Bytes are the default. A `_str` suffix marks the UTF-8 form
  (`fs.read`, `fs.read_str`).
- Binary data is `List[u8]`, read through `Slice[u8]` views.
- A `str` is always valid UTF-8. A `_str` reader rejects other bytes
  with `InvalidInput`.
- Text from the system (arguments, environment, directory names, SQLite
  text) is decoded lossily at the boundary.

## 8. Handles and traits

A resource is a handle you get from one free function and then use
through its methods.

- A free function acquires a handle (`net.connect`, `sqlite.open`).
  Every other operation is a method on the handle.
- A handle has private fields and a `Drop` impl that releases it.
- `close(own self)` reports the release error. After it the handle
  cannot be used.
- No public signature carries an OS or engine handle.
- A protocol trait (`Iterator`, `Reader`, `Writer`, `Digest`) has one
  required method. The trait provides the rest once.
- A function over any implementation takes a bound:
  `fn f[R: Reader](source: mut R)`.

## 9. Modules are called qualified

You call a module's functions through the module name, so every call
shows where it comes from.

- `import fs;` then `fs.read(path)`.
- A selected import is for types only: `import time.{Duration};`.
- The implicit scope is the list in `spec.md` section 12 and nothing
  else.
- A method on a built-in type never depends on what the file imports.

## 10. The example is the documentation

Each public item is documented by an example that compiles and runs.

- Every `pub` function, method, and type has an `example` declaration
  that compiles and runs.
- The example shows the default call and one failure.
- `mana context` returns it with the signature.
- Prose explains a concept once per module and never restates a
  signature.

## 11. The whole library fits in one listing

The planned `mana api [module] --json` prints every public signature, its
error set, its effects, its budgets, and its examples.

- The output for all of `core`, `alloc`, and `sys` stays under 30,000
  tokens.
- The listing is the reference an agent reads. It's generated from
  source, so it can't drift.
- A module that needs more words than its share is too large or too
  irregular.

## 12. What may change

These rules say how a signature can change and what counts as breaking.

- Before 1.0 a signature may change only through a `rename` or a
  signature edit that leaves `@renamed` or a fix in the diagnostic. Old
  code gets a one-step repair.
- `mana diff` reports every public change between two commits. A
  release lists them.
- From 1.0, `core`, `alloc`, and `sys` do not remove or change a public
  signature, an error variant, an effect, or a budget within a major
  version.
- Adding a function is allowed. Adding an error variant, widening an
  effect row, or dropping `@noalloc` is breaking.

## 13. How a module is accepted

A module joins the library once it passes these four checks.

1. It passes the mechanical checks: the name table, no sentinel returns,
   no `bool` parameters, an `example` on every `pub` item, an error enum
   with `Display`, the token budget. These are compiler lints, planned
   as `mana api --check`, not review opinions.
2. **Cold read.** An agent with only the module's `mana api` listing
   writes a working program that uses it.
3. **Guess test.** An agent that has seen two other modules, and not this
   one, writes calls against it from the task description alone. At least
   nine names in ten are right on the first try. A wrong guess is a
   defect in the module: either rename, or the guess becomes the name.
4. The example corpus runs on every supported target.

Together, `core`, `alloc`, and `sys` cover the modules programs use
most: `str`, `List`, `Map`, `Set`, `fs`, `path`, `process`, `time`,
`json`, `http`, `regex`, `random`, `hash`, `args`, `log`, `test`,
`sqlite`, `tls`.

## Where the library stands against this page

The 0.1.0 library doesn't yet meet every rule on this page. These are
the known gaps.

| Rule | Violation |
| --- | --- |
| 2 | `compress` inflater and `CliDeclare` keep an internal `-1` or `""` sentinel behind the public `Option` |
| 8 | `SignatureHash` exposes TLS dispatch methods (`expand_label`, `extract`, `hmac`) next to the `hkdf` and `hmac` owners; methods cannot be `pub(std)` |
| 11 | `mana api` does not exist. `mana doc` writes [api/std.md](../api/std.md), every public signature, but no error sets, effects, budgets, or token count |
| 13 | `mana doc --check` requires an example for every public item except trait method declarations and rejects forwarders and types split across modules; the other mechanical checks and the guess test do not exist |
| None | `Sha256.portable` and `AesGcm.portable` are public test hooks for the known-answer cases |

## Open

These questions aren't decided yet.

- Whether `Iterator` adaptors take `fn(ref T)` or `fn(T)` for trivial `T`.
- Operator traits (`Add`, `Index`) for user types.
