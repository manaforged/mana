# Library draft

Provisional method inventories for the `alloc` and `sys` tiers. Shapes are
locked by [surface.md](surface.md): `push` takes OWN, `slice` returns a
view, indexing is a runtime failure out of range. Names and exact signatures
lock only after traits land (unit 8). The unit 7 region corpus is now
conformance cases. Until unit 8 a row here is a proposal, and a migration
entry if it changes.

Every fallible signature names its set. Every `ref` return derives from
`self` unless the signature says otherwise. `Display` is implemented for
every error enum listed here.

## `List[T]`

| Method | Signature |
| --- | --- |
| `len`, `is_empty` | `(self) -> int`, `(self) -> bool` |
| `push` | `(write self, value: own T)` |
| `pop` | `(write self) -> Option[T]` |
| `insert` | `(write self, index: int, value: own T)` |
| `remove` | `(write self, index: int) -> T` |
| `at` | `(self, index: int) -> Option[ref T]` |
| `at_mut` | `(write self, index: int) -> Option[write ref T]` |
| `position` | `(self, test: fn(T) -> bool) -> Option[int]` |
| `contains` | `[T: Eq] (self, value: T) -> bool` |
| `sort` | `[T: Ord] (write self)` |
| `sort_by_key` | `[K: Ord] (write self, key: fn(T) -> K)` |
| `iter`, `enumerate` | `(self) -> Iterator[ref T]`, `(self) -> Iterator[(int, ref T)]` |
| `clear` | `(write self)` |
| `take` | `(write self) -> List[T]`, leaves the list empty |
| `with_capacity`, `reserve`, `capacity` | `(count: int) -> List[T]`, `(write self, count: int)`, `(self) -> int` |

`map`, `filter`, `to_list`, `count`, `any`, `all`, `fold` live on
`Iterator` and are lazy except the collectors. `Iterator` is
`next(write self) -> Option[T]`. `Drop` is `drop(write self)`, compiler
known. Both need unit 8. A READ parameter of generic type `T` is spelled
bare, since a READ parameter is a view normatively.

## `str` and `char`

| Method | Signature |
| --- | --- |
| `len`, `is_empty` | `(self) -> int`, `(self) -> bool` |
| `byte` | `(self, index: int) -> u8` |
| `slice` | `(self, start: int, end: int) -> ref str` |
| `find` | `(self, needle: str) -> Option[int]` |
| `starts_with`, `ends_with`, `contains` | `(self, other: str) -> bool` |
| `replace` | `(self, before: str, after: str) -> str` |
| `trim` | `(self) -> ref str` |
| `lower`, `upper` | `(self) -> str` |
| `split` | `(self, separator: str) -> Iterator[ref str]` |
| `split_whitespace` | `(self) -> Iterator[ref str]` |
| `lines` | `(self) -> Iterator[ref str]` |
| `chars` | `(self) -> Iterator[char]` |
| `to_int`, `to_float` | `(self) -> Option[int]`, `(self) -> Option[f64]` |
| `append` | `(write self, suffix: str)` |
| `quote` | `(self) -> str` |

Lengths and offsets are bytes; `slice` on a non-boundary offset is a
runtime failure; `split_whitespace` and `trim` use Unicode `White_Space`;
`lower` and `upper` are full simple case mapping and allocate; `lines`
splits on `\n` or `\r\n` with no empty tail; `f` strings and `+` allocate
once. `char`: `is_digit`, `is_alpha`, `is_whitespace`, `to_str`,
`code -> u32`.
`int` and friends: `to_str`, `abs`, `min`, `max`, `checked_add`.

## `Option[T]` and `Result[T, E]`

`Option`: `is_some`, `is_none`, `unwrap_or(own T)`, `expect(str)`,
`or_err(own E) -> Result[T, E]`, `map`, `take(write self) -> Option[T]`
(leaves `.None`). `Result`: `is_ok`, `is_err`,
`unwrap_or(own T)`, `expect(str)`, `map`, `map_err`, `ok -> Option[T]`.

Field updates without partial moves, in `core`:
`replace(write place, own value) -> T` returns the old value, and
`swap(write a, write b)` exchanges two places of one type.

## `Map[K, V]` and `Set[T]`

`Map[K: Hash + Eq, V]`: `len`, `is_empty`, `insert(write self, key: own K,
value: own V) -> Option[V]`, `at(self, key: K) -> Option[ref V]`,
`at_mut(write self, key: K) -> Option[write ref V]`,
`remove(write self, key: K) -> Option[V]`, `contains(self, key: K)
-> bool`, `at_or_insert(write self, key: own K, default: own V) -> write
ref V`, `keys`, `values`, `iter -> Iterator[(ref K, ref V)]`, `Map()`
empty under an expected type, `Map.from(pairs: own List[(K, V)])`. `Set[T: Hash + Eq]`: `len`, `insert`,
`remove`, `contains`, `iter`, `Set.from`.

## `Array` and `Slice`

`Array[T, N]`: `len`, `[i]`, `slice`, `iter`, and every `Slice` method
through conversion. `Slice[T]`: `len`, `is_empty`, `[i]`, `first`,
`last`, `iter`, `contains`, `index_of`, `sort`, `reverse`, `swap`
(write), `slice`, `to_list`. `List[T]` converts to `Slice[T]`, so these
are the one definition for all three.

There is no `Buffer[T]`. Capacity lives on `List`.

## `fs`, `path`, `process`, `io`, `time`

One IO surface (Pillar 9): each signature below is the only one. `Reader`,
`Writer`, `Duration`, and `Instant` need traits and land after unit 8.

| Function | Signature |
| --- | --- |
| `fs.read` | `(path: str) -> str ! IOError` |
| `fs.read_bytes` | `(path: str) -> List[u8] ! IOError` |
| `fs.write` | `(path: str, text: str) ! IOError` |
| `fs.exists`, `fs.is_file`, `fs.is_dir` | `(path: str) -> bool` |
| `fs.mkdir`, `fs.remove` | `(path: str) ! IOError` |
| `fs.list` | `(path: str) -> List[str] ! IOError` |
| `path.join` | `(base: str, name: str) -> str` |
| `path.parent`, `path.basename`, `path.extension` | `(value: str) -> ref str` |
| `process.args` | `() -> List[str]`, element 0 is the program |
| `process.run` | `(command: List[str]) -> int ! IOError` |
| `process.exit` | `(code: int) -> Never` |
| `process.env` | `(name: str) -> Option[str]` |
| `process.cwd`, `process.platform`, `process.sysroot` | `() -> str` |
| `io.stdin`, `io.stdout`, `io.stderr` | `() -> Reader`, `() -> Writer` |
| `time.now` | `() -> Instant` |
| `time.sleep` | `(duration: Duration)` |

`IOError`: `NotFound(path)`, `PermissionDenied(path)`,
`InvalidInput(message)`, `Failure(operation, path, code, message)`.

`Duration`: `Duration.seconds(n)`, `Duration.millis(n)`, `as_millis`,
`+`, `-`. `Instant`: `elapsed(self) -> Duration`, `-` between instants.

`Reader`: `read_line(write self) -> Option[str] ! IOError`,
`read_all(write self) -> str ! IOError`. `Writer`: `write(write self,
text: str) ! IOError`, `flush(write self) ! IOError`.

## Acceptance bar

The bar for "Python-grade" (concern map, decided 2026-09-20). A module in
`core`, `alloc`, `sys`, or a package meets it when:

1. One import and one obvious call covers the default case:
   `fs.read(path)?`, `json.parse(text)?`, `http.get(url)?`. No builder
   required for the default.
2. Every public function has an `example` that runs.
3. Cold-read test per module: an agent with only the module's signatures
   writes a working program.
4. Inventory matches Python's most used modules: `str`, `List`, `Map`,
   `Set`, `fs`, `path`, `process`, `time`, `json`, `http`, `regex`,
   `random`, `hash`, `args`, `log`, `test`, `sqlite`, `tls`.

## Open

- Whether `Iterator` adaptors take `fn(ref T)` or `fn(T)` for trivial `T`.
- `sort_by` with a three-way comparator alongside `sort_by_key`.
- Operator traits (`Add`, `Index`) for user types.
- `Shared[T]` atomicity: one type with an atomic count, or `Shared` and
  `SharedAtomic`.
