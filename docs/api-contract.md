# Standard library API contract

The rules every public function, method, and type in `core`, `alloc`,
`sys`, and the official packages follows. The goal is one sentence: **a
person or a model that learns one module can guess the next one.**

The inventories are in [library-draft.md](library-draft.md). Spelling is
in [surface.md](surface.md). This page owns the shape of an API: its
names, its failure behavior, its authority, and what may change between
versions. A module that breaks a rule here is a defect, even when it
works.

## 1. One word, one meaning

A name means the same thing on every type. A new module uses this table
before it invents a word.

| Word | Meaning | Shape |
| --- | --- | --- |
| `len`, `is_empty` | Element or byte count | `(self) -> int`, `(self) -> bool` |
| `x[i]`, `x[key]` | The element must exist | Runtime failure with a location when it does not |
| `at`, `at_mut` | The element may not exist | `-> Option[ref T]`, `-> Option[write ref T]` |
| `contains` | Membership | `-> bool` |
| `find`, `position` | Where something is | `-> Option[int]` |
| `push`, `pop` | Add to or take from the end | `pop -> Option[T]` |
| `insert`, `remove` | Add or take by index or key | `remove` returns what it removed |
| `clear` | Remove everything | `(write self)` |
| `iter`, `keys`, `values`, `enumerate` | Lazy iteration | `-> Iterator[...]` |
| `to_x` | A new owned value of another type | Allocates or computes; the source stays usable |
| `as_x` | The same data seen as another type | Free, returns a view |
| `into_x`, `take` | Consume the value | `(own self)` |
| `Type.from(x)` | Build from another type | Never fails; a fallible build is `Type.parse(x)` |
| `parse` | Build from text | `-> T ! ParseError` with a location |
| `read`, `write` | Move data across the OS boundary | Fallible, names an error set |
| `open`, `close` | Acquire and release a resource | `close` is `Drop`; an explicit `close` returns the error |

Names are whole English words in `snake_case`. An abbreviation is legal
only when at least three of the reference languages (Rust, Python,
TypeScript, Go, Swift, Kotlin) use it for the same thing: `len`, `fs`,
`io`, `env`, `args`, `cwd`, `mkdir`, `int`, `str`. Types are `PascalCase`
nouns. Modules are singular lowercase nouns. A function is a verb, or a
noun when it only returns a value (`process.args`, `time.now`).

No type-prefixed free functions (`text_len`). No second name for one job.
No overloads.

## 2. Three ways to fail, and no others

| Situation | Shape | Example |
| --- | --- | --- |
| The caller broke a rule the caller could have checked | Runtime failure with `file:line:col` | `items[9]` on three items, integer overflow |
| The thing may simply not be there | `Option[T]` | `map.at(key)`, `text.find(x)`, `process.env(name)` |
| The world outside the program refused | `-> T ! ErrorSet` | `fs.read(path)?` |

Never a sentinel: no `-1`, no empty string, no `bool` that means
"it worked". Never an exception. Never a function that aborts on absent
data; `at` exists for that. There is no `unwrap`; `expect("why")` states
the broken invariant.

An error set is part of the signature. Each module has one error enum
named for its domain (`IOError`, `ParseError`, `HttpError`). A variant
carries the data the caller needs to act: the path, the index, the line.
Every error enum derives `Display` and prints one line a person can read.
Adding a variant is a breaking change.

## 3. Authority tells you what a call does

- A method that only looks takes `self`.
- A method that changes the value takes `write self` and returns nothing,
  or returns what it removed. A mutator never also returns `self`; there
  are no fluent chains on mutable state.
- A method that uses the value up takes `own self` and is named `into_x`
  or `take`.
- A value that the callee keeps is an `own` parameter: `push(own value)`,
  `insert(own key, own value)`.
- A returned view derives from `self` unless the signature names another
  source.

So the call site alone says whether a line reads, changes, or consumes.

## 4. The return type tells you the cost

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

When a job needs options, the module has a second function that takes
one struct whose fields have defaults:

```mana
let response = http.get(url)?;
let response = http.send(Request(url = url, timeout = Duration.seconds(5)))?;
```

No builders. No boolean parameters: a `bool` argument becomes an enum or
a field with a name. No more than three positional parameters.

## 6. Argument order and ranges

The subject comes first, then what to do with it, then details:
`(path, text)`, `(before, after)`, `(needle, start)`. A range is
half-open, `start` inclusive and `end` exclusive, everywhere. `str`
offsets and lengths are bytes, everywhere. Durations are `Duration`,
never a bare number of seconds or milliseconds.

## 7. Modules are called qualified

`import fs;` then `fs.read(path)`. A selected import is for types only:
`import time.{Duration};`. The implicit scope is the list in `surface.md`
section 12 and nothing else. A method on a built-in type never depends on
what the file imports.

## 8. The example is the documentation

Every `pub` function, method, and type has an `example` declaration that
compiles and runs. The example shows the default call and one failure.
`mana context` returns it with the signature. Prose explains a concept
once per module; it never restates a signature.

## 9. The whole library fits in a model's context

`mana api [module] --json` prints every public signature, its error set,
its effects, its budgets, and its examples. The output for all of `core`,
`alloc`, and `sys` stays under 30,000 tokens. That listing is the
reference a model reads; it is generated from source, so it cannot drift.
A module that needs more words than its share is too large or too
irregular.

## 10. What may change

Before 1.0 a signature may change, only through a `rename` or a
signature edit that leaves `@renamed` or a fix in the diagnostic, so old
code gets a one-step repair. `mana diff` reports every public change
between two commits; a release lists them.

From 1.0: `core`, `alloc`, and `sys` do not remove or change a public
signature, an error variant, an effect, or a budget within a major
version. Adding a function is allowed. Adding an error variant, widening
an effect row, or dropping `@noalloc` is breaking.

## 11. How a module is accepted

1. It passes the mechanical checks: the name table, no sentinel returns,
   no `bool` parameters, an `example` on every `pub` item, an error enum
   with `Display`, the token budget. These are compiler lints
   (`mana api --check`), not review opinions.
2. **Cold read.** An agent with only the module's `mana api` listing
   writes a working program that uses it.
3. **Guess test.** An agent that has seen two other modules, and not this
   one, writes calls against it from the task description alone. At least
   nine names in ten are right on the first try. A wrong guess is a
   defect in the module, not in the agent: either rename, or the guess
   becomes the name.
4. The example corpus runs on every supported target.

## Where the library stands against this page

As of 2026-09-20:

| Rule | Violation |
| --- | --- |
| 1 | `std/text.mana` exports prefixed free functions (`text_len`, `text_slice`); `fs` and `process` keep prefixed `extern` twins beside the qualified forms |
| 2 | `Map.get` aborts on a missing key; `to_int` returns `int` and aborts on bad input where the draft says `Option[int]`; `fs.exists` is fallible where the draft says `bool` |
| 2 | Runtime failures print no location |
| 7 | `Map` and `Set` need an import; `s.len()` fails without `import text` |
| 8 | No `pub` function has an `example` |
| 9 | `mana api` does not exist |
| 11 | No lint, no guess test |
