# Regions

This page is the reference for `ref`. It defines what a view is, where
its region comes from, what a call site can do while a view is live, and
where you can store a view.

- The checker applies every rule using only the signatures of called
  functions and the body of the current function.
- The corpus at the end is the acceptance test. Every accepted program
  must check, and every rejected program must fail with the named code.

Owners: pillars 1 and 3, surface sections 5, 6, and 8.

## Terms

| Term | Definition |
| --- | --- |
| **view** | A value of a type that contains `ref`. `ref str`, `write ref Task`, `List[ref str]`, and a struct with a `ref` field are all view types. |
| **owned** | Every type that is not a view type. |
| **region** | A set of source paths: parameter roots of the enclosing function, or `static`. A view type carries one region. |
| **loan** | The authority a live view holds on its source paths: READ for `ref`, WRITE for `write ref`. |
| **live** | A view is live from its creation to its last use on every path. |

- Loans take part in path overlap checking exactly the way arguments do.
- Liveness follows control flow, not the order of the source text.
- A view live at a loop head is live for the whole loop.
- The independence proof (Pillar 1) treats a READ loan on a path of
  `interior` type as a write.

## Rules

### R1. Sources

A view's region can name only READ, WRITE, or `ref` parameters of the
enclosing function, or `static`.

- An OWN parameter, a local, or a temporary is never a source.
- The one exception follows from R8. An OWN parameter of a view-holding
  type carries the regions of the views it holds, so it's a source for
  a result that stores it.
- A view derived from a local stays inside that function. You can't
  return it.

### R2. Elision

A candidate parameter is a non-trivial READ, WRITE, or view-typed
parameter, or an OWN parameter of a view-holding type. The number of
candidates decides the region of a `-> ref T` or `-> write ref T`
signature.

| Candidates | Region |
| --- | --- |
| Exactly one | Derives from it. |
| None | `static`. |
| More than one | The signature names the source: `-> ref(a) str`, `-> ref(a, b) str`. |

- The checker infers a local's region from its initializer and its
  uses. Only a signature spells a region out.
- A body that returns a view outside the declared region fails with
  `E_REGION_ESCAPE`.
- A region named on a generic enum result (`Option`, `Result`, a union),
  or only on OWN parameters, applies to the views the result holds. An
  instance that holds none returns an owned value.
- A region named on a non-generic enum result makes the result a view
  of that enum.
- A result typed by a bare type parameter `T` derives from every
  candidate parameter whose type mentions `T`, and you don't spell a
  list for it.

The region list has its own syntax rules:

- A signature spells the region list once, on the outer result:
  `-> ref(a, b) Option[ref str]`, `-> ref(users) List[ref str]`.
- A region list inside a type argument (`Option[ref(a) str]`) is
  `E_PARSE`. `mana fmt` moves it to the outer result.
- `ref(` with no space opens a region list. `ref (A, B)` with a space
  is a view of the tuple `(A, B)`.

### R3. `write ref`

- A `write ref` derives only from a WRITE parameter or a `write ref`
  parameter.
- It holds a WRITE loan.
- At most one may be live on overlapping paths.
- No READ loan or READ access may overlap it.

### R4. Call sites

When a call returns a view, the result holds a loan on every argument
path that the signature's region names. The loan lasts from the call
until the result's last use.

- A temporary result holds its loan for the whole enclosing expression.
- A loan that overlaps a WRITE or OWN argument or receiver of any call
  in that expression fails with `E_LOAN_CONFLICT`.
- A call through a `fn` value derives its result region from its
  arguments and from the views the `fn` value captures.
- A WRITE receiver that is a view-holding temporary writes the
  temporary, not its source. The source keeps a READ loan.

### R5. Storage

You can do four things with a view:

- bind it to a local,
- pass it as a READ argument,
- return it within its region,
- store it into another view-typed value whose region contains its own.

Storing a view into an owned slot depends on the view's type:

| Store | Result |
| --- | --- |
| `ref str` into `str` | Materializes a copy, recorded as an allocation. Rejected under `@noalloc`. |
| Any other `ref T` into `T` | Needs `copy(x)`, even when `T: Copy`. Implicit materialization applies to strings only. |
| Any other view into an owned slot | `E_VIEW_STORE`. |

A `ref` to a trivial type is just the value itself, and it holds no
loan.

### R6. View-typed aggregates

- A struct with `ref` fields is a view type.
- Its region is the union of the regions stored into it, checked at
  construction.
- `List[ref T]` and `Option[ref T]` are view types with the element's
  region.
- A `write self` method on a view-typed container may not widen its
  region.

### R7. Identity

- Region is part of the interned type.
- Two views of one base type with different regions are different types
  for checking and facts.
- Codegen and the specialization cache erase regions. A specialization
  is compiled once per erased type.

### R8. Boundaries

- A closure that captures a view is view-typed with the union region.
- A view-typed value is not shareable and cannot cross a task boundary.
- A view in a struct passed by OWN transfers its loans with it.

### R9. Diagnostics

Every region error names four things:

- the view's creation span,
- the source path,
- the conflicting operation,
- the use that extended the loan.

### Standard library

Every `ref` return in the standard library derives from `self` unless
its signature names a source.

## Corpus

All the programs below use these declarations:

```mana
struct User {
    name: str;
    score: int;
}

struct Task {
    title: str;
    done: bool = false;
}

struct Item {
    name: str;
}

struct Inventory {
    items: List[Item];
}
```

## Corpus: accepted

```mana
fn first_word(text: str) -> ref str {
    var words = text.split_whitespace();
    return words.next() ?? "";
}
```
There's one candidate parameter. The literal is `static`, which is
inside every region.

```mana
fn longer(a: str, b: str) -> ref(a, b) str {
    return if a.len() >= b.len() { a } else { b };
}
```
There are two candidates, so the signature names both.

```mana
fn render(tasks: List[Task]) -> str {
    var out = "";
    for task in tasks {
        out.append(task.title);
    }
    return out;
}
```
- `task` is a READ view with region `tasks`.
- `append` copies into owned storage under R5.
- `out` is a `var str` binding, so it's owned.

```mana
fn top(users: List[User]) -> ref(users) List[ref str] {
    var names: List[ref str] = [];
    for user in users {
        if user.score > 10 {
            names.push(user.name);
        }
    }
    return names;
}
```
- `push` on a `List[ref str]` takes a trivial element, so `user.name`
  passes bare (surface section 1).
- `names` is view-typed. Its region is inferred from the views stored
  into it (R5, R6).
- `names` is returned within the declared region `users`.

```mana
fn bump(users: write List[User], name: str) {
    for user in write users {
        if user.name == name {
            user.score += 1;
        }
    }
}
```
The loop takes `write ref` views from a WRITE parameter (R3).

```mana
fn complete_checked(tasks: write List[Task], index: int) ! TodoError {
    guard .Some(task) = tasks.at_mut(index) else {
        return .Err(.OutOfRange(index));
    }
    task.done = true;
    return .Ok;
}
```
This is a mutable accessor. `at_mut` returns a `write ref` from a
WRITE parameter.

```mana
fn keep_short(words: write List[str]) {
    var index = 0;
    while index < words.len() {
        if words[index].len() > 5 {
            words.remove(index);
        } else {
            index += 1;
        }
    }
}
```
- The view `words[index]` ends at the end of the condition.
- `remove` takes WRITE after that.
- No loans overlap.

```mana
fn retained(words: List[str]) -> str {
    let first = words[0];
    return first;
}
```
A view returned through `-> str` materializes (R5).

```mana
fn labels(tasks: List[Task]) -> List[str] {
    return tasks.iter().map(fn(task) task.title).to_list();
}
```
- The closure captures nothing.
- `map` yields `ref str`.
- `to_list` into `List[str]` materializes each element as a recorded
  allocation.

## Corpus: rejected

```mana
fn prefix(s: own str) -> ref str {
    return s.slice(0, 3);
}
```
`E_REGION_SOURCE`. An OWN parameter isn't a source, so `-> ref str`
with no candidate is `static`, and `s.slice` isn't static.

```mana
fn tag(n: int) -> ref str {
    let local = f"{n}";
    return local.slice(0, 1);
}
```
`E_REGION_ESCAPE`. A local isn't a source.

```mana
fn main() {
    var words: List[str] = ["alphabet", "beta"];
    words.push(own words[0].slice(0, 3));
}
```
`E_LOAN_CONFLICT`. The temporary `words[0].slice(0, 3)` holds a READ
loan on `words` for the whole expression, and `push` takes WRITE on
`words`. To fix it, bind `copy(words[0].slice(0, 3))` first.

```mana
fn fields(a: str, b: str) -> List[ref str] {
    return f"{a},{b}".split(",").to_list();
}
```
`E_REGION_ESCAPE`. The region of the temporary `f` string is a local.

```mana
fn main() {
    var words: List[str] = ["a", "bb"];
    var view = words[0];
    for i in 0..2 {
        print(view);
        words.push("c");
        view = words[1];
    }
}
```
`E_LOAN_CONFLICT`. `view` is live at the loop head, so its loan on
`words` covers the whole loop and overlaps `push`.

```mana
struct Slice {
    text: ref str;
}

fn keep(text: str) -> Slice {
    return Slice(text = text);
}
```
- This is accepted only as `-> Slice` with region `text`, which R2
  elides.
- Storing the result into a `List[Slice]` field of an owned struct that
  outlives `text` fails with `E_VIEW_STORE` at the store.

```mana
fn twice(users: write List[User]) {
    guard .Some(a) = users.at_mut(0) else { return; }
    guard .Some(b) = users.at_mut(1) else { return; }
    a.score = 1;
}
```
`E_LOAN_CONFLICT`. The two `write ref` results have overlapping regions
on `users[*]` while `a` is still live (R3). Field-sensitive indexing
would need proof that the indexes are distinct, and the checker doesn't
prove that.

```mana
fn spawn_view(text: str) {
    task.spawn(own fn() { print(text.slice(0, 1)); });
}
```
`E_VIEW_STORE`. The closure is view-typed, so it isn't shareable (R8).

```mana
fn remove_by_name(inventory: write Inventory, name: str) {
    for item in own inventory.items {
        ...
    }
}
```
`E_MOVE_FIELD`. The loop moves a field out of a WRITE place, which
surface section 1 forbids. The usual way to write this is `position`,
then `remove(index)`.

## Open questions, decided here

### Index distinctness

- `tasks[0]` and `tasks[1]` overlap.
- Two live `write ref` element views will need `split_at_mut`. v1
  rejects them.

### Region on `self` in `impl` for a view type

A method on `Slice` that returns `ref str` elides to `self`'s region.

### Generic functions over `T` that may be a view type

- `T` is treated as possibly view-typed.
- Storing a `T` into an owned slot is allowed only when the
  instantiation proves `T` owned.
- Facts are per instantiation.

### `static`

- `static` covers literals and constants.
- It is always inside every region.
- A function with no candidate parameter can return a literal.

## Acceptance gate

- All accepted programs check and run as cases in `tests/accept/`.
- All rejected programs fail with the named code as cases in
  `tests/reject/`, with diagnostics carrying every span R9 requires.
- The compiler's own source, written with methods and `ref` returns,
  passes `./mana verify`.
