# Library draft

Provisional method inventories for the `alloc` and `sys` tiers. Shapes are
locked by [surface.md](surface.md): `push` takes OWN, `slice` returns a
view, indexing is a runtime failure out of range. Names and exact signatures
lock only after traits land (unit 8). The unit 7 region corpus is now
conformance cases. Until unit 8 a row here is a proposal, and a migration
entry if it changes.

Every fallible signature names its set. Every `ref` return derives from
`self` unless the signature says otherwise. `Display` is implemented for
every error enum listed here, and `Display` is the only formatter: one
line, lower case, `operation path: reason`, then `: ` and the cause when
the variant wraps one. An OS failure is an `Os(operation, code)` variant
that renders the system text for `code`. An error from a lower module is
a typed variant (`HttpError.Net(NetError)`), not a string. Errors from
several modules combine through a union (`fn run() ! IOError |
SqliteError`) and `?`.

Each error type lives in its public module: `json.JsonError`
(`Syntax(line, column, message)`, `Depth(line, column, limit)`,
`Size(limit, size)`), `toml.TomlError` (`Syntax(line, message)`,
`Duplicate(line, key)`), `url.UrlError` (`Invalid(text, message)`),
`regex.RegexError` (`BadPattern(offset, message)`),
`compress.CompressError` (`Limit(limit)`, `Data(code)`, `Stream(code)`),
and `utf8.Utf8Error` (`Invalid(offset)`). Parser errors render
`json 3:7: expected ':'` and `toml line 2: duplicate key name`; the
others render `operation: reason`, for example
`compile regex at offset 4: unclosed group` and
`inflate: corrupt data`.

`cli.parse(spec) -> CliArgs` prints help or the error and exits.
`cli.try_parse(spec) -> CliArgs ! CliError` and
`cli.try_parse_args(spec, arguments)` return the error instead.
`CliError`: `Help`, `Unknown(option)`, `Unexpected(argument)`,
`MissingValue(option)`, `BadValue(option, value)`.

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
| `chars` | `(self) -> Chars`, an iterator of `char` |
| `to_int`, `to_float` | `(self) -> Option[int]`, `(self) -> Option[f64]` |
| `append` | `(write self, suffix: str)` |
| `quote` | `(self) -> str` |

Lengths and offsets are bytes; `slice` on a non-boundary offset is a
runtime failure; `split_whitespace` and `trim` use Unicode `White_Space`;
`lower` and `upper` are full simple case mapping and allocate; `lines`
splits on `\n` or `\r\n` with no empty tail; `f` strings and `+` allocate
once.

`char`: `code -> int`, `is_digit`, `is_upper`, `is_lower`, `is_alpha`,
`is_alphanumeric`, `is_whitespace`, `to_digit -> Option[int]`,
`to_upper`, `to_lower`, `to_str`. `int(c)` and `char(n)` convert
between a `char` and its code point. `print('A')` prints `A`.

`int`: `to_str`, `abs`, `min(other)`, `max(other)`. `f64`: `to_str`.

`print` and `eprint` take one or more `Display` values and separate
them with one space. A user type prints once it has
`impl Display for T { fn display(self) -> str }`, or `@derive(Display)`
on an enum.

## `Option[T]` and `Result[T, E]`

`Option`: `is_some`, `is_none`, `unwrap_or(own T)`, `expect(str)`,
`ok_or(own E) -> Result[T, E]`, `map`, `take(write self) -> Option[T]`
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
-> bool`, `at_or_insert(write self, key: own K, fallback: own V) -> write
ref V`, `keys`, `values`, `iter -> Iterator[(ref K, ref V)]`, `Map()`
empty under an expected type, `Map.from(pairs: own List[(K, V)])`. `Set[T: Hash + Eq]`: `len`, `insert`,
`remove`, `contains`, `iter`, `Set.from`.

## `Array` and `Slice`

`Array[T, N]`: `len`, `[i]`, `slice`, `iter`, and every `Slice` method
through conversion. `Slice[T]`: `len`, `is_empty`, `[i]`, `first`,
`last`, `iter`, `contains`, `position`, `sort`, `reverse`, `swap`
(write), `slice`, `to_list`. `List[T]` converts to `Slice[T]`, so these
are the one definition for all three.

There is no `Buffer[T]`. Capacity lives on `List`.

## `fs`, `path`, `process`, `io`, `time`

One IO surface (Pillar 9): each signature below is the only one. `Reader`,
`Writer`, `Duration`, and `Instant` need traits and land after unit 8.

| Function | Signature |
| --- | --- |
| `fs.read` | `(path: str) -> str ! IOError`; a file that is not UTF-8 is `InvalidInput` |
| `fs.read_bytes` | `(path: str) -> List[u8] ! IOError` |
| `fs.write_bytes` | `(path: str, data: Slice[u8]) ! IOError` |
| `fs.write`, `fs.append` | `(path: str, text: str) ! IOError` |
| `fs.exists` | `(path: str) -> bool ! IOError` |
| `fs.is_file`, `fs.is_dir` | `(path: str) -> bool` |
| `fs.mkdir`, `fs.remove` | `(path: str) ! IOError` |
| `fs.rename` | `(from: str, to: str) ! IOError` |
| `fs.list` | `(path: str) -> List[str] ! IOError`, sorted names |
| `fs.walk` | `(root: str) -> List[str] ! IOError`, sorted file paths |
| `fs.stat` | `(path: str) -> Metadata ! IOError` |
| `path.join` | `(base: str, name: str) -> str` |
| `path.parent`, `path.basename`, `path.extension` | `(value: str) -> ref str` |
| `process.args` | `() -> List[str]`, element 0 is the program |
| `process.run` | `(command: List[str]) -> int ! IOError` |
| `process.capture` | `(command: List[str], out: str, err: str, timeout: Option[Duration]) -> int ! IOError` |
| `process.exit` | `(code: int) -> Never` |
| `process.env` | `(name: str) -> Option[str]` |
| `process.cwd`, `process.platform`, `process.sysroot` | `() -> str` |
| `io.stdin`, `io.stdout`, `io.stderr` | `() -> Reader`, `() -> Writer` |
| `time.now` | `() -> Instant` |
| `time.sleep` | `(duration: Duration)` |
| `time.system_now` | `() -> SystemTime` |

`Metadata`: `size`, `is_file`, `is_dir`, `modified` (Unix seconds).

`IOError`: `NotFound(path)`, `PermissionDenied(path)`,
`InvalidInput(message)`, `Os(operation, path, code)`.

No public signature carries a time quantity as `int`. A span is
`Duration`, a monotonic point is `Instant`, a wall-clock point is
`SystemTime`, and no limit is `Option[Duration]` `.None`. A parameter
named `timeout` is relative to the call.

`Duration`: `Duration.seconds(n)`, `Duration.millis(n)`, `as_millis`,
`as_seconds`. `Instant`: `elapsed(self) -> Duration`. `SystemTime`:
`unix_millis`, `unix_seconds`.

`Reader`: `read_line(write self) -> Option[str] ! IOError`,
`read_all(write self) -> str ! IOError`. `Writer`: `write(write self,
text: str) ! IOError`, `flush(write self) ! IOError`.

## `json`

| Function | Signature |
| --- | --- |
| `json.parse` | `(text: str) -> Json ! JsonError` |
| `json.parse_with` | `(text: str, limits: JsonLimits) -> Json ! JsonError` |
| `json.encode` | `(value: Json) -> str` |

`Json` is `Null`, `Bool(value)`, `Number(value: str)`, `String(value)`,
`Array(items)`, `Object(fields: Map[str, Json])`. Methods:
`get(key) -> Option[ref Json]`, `at(index) -> Option[ref Json]`,
`len() -> int` (array items or object fields), `as_list() ->
Option[ref List[Json]]`, `keys() -> List[str]`, `as_bool`, `as_int`,
`as_str`.

## `http`

| Function | Signature |
| --- | --- |
| `http.get` | `(url: str) -> Response ! HttpError` |
| `http.post` | `(url: str, content_type: str, body: str) -> Response ! HttpError` |
| `http.send` | `(method: str, url: str, headers: Map[str, str], body: Slice[u8], config: ClientConfig) -> Response ! HttpError` |
| `http.bind` | `(host: str, port: int) -> Server ! HttpError` |
| `http.text`, `http.json` | `(status: int, body: str) -> Response` |
| `http.response` | `(status: int, content_type: str, body: str) -> Response` |
| `http.binary` | `(status: int, content_type: str, body: Slice[u8]) -> Response` |

`Server.serve(self, handler: fn(Request) -> Response, settings:
ServerConfig) ! HttpError` runs `settings.workers` threads (default 8);
`limit` stops after that many connections, `timeout: Duration`
(default 30 s) and `max_body` bound each request. `ClientConfig`:
`timeout: Duration` (default 30 s), `max_body`, `roots`; `http.get` and
`http.post` use `ClientConfig()`. Every config field is public. `Server.port()` returns the bound port.

`Request`: `method`, `path`, `query`, `headers`, `body: List[u8]`;
`text() -> str` (invalid UTF-8 becomes U+FFFD),
`header(name) -> Option[str]`, `param(name) -> Option[str]`,
`segments() -> List[str]` (`/notes/12/done` gives `notes`, `12`,
`done`). `Response`: `status`, `headers`, `body: List[u8]`, `text()`,
`header(name)`. The head of a message must be UTF-8.
HTTPS uses `tls`.

`HttpError`: `Url(UrlError)`, `Net(NetError)`, `Protocol(message)`.
`HttpError` implements `From[NetError]` and `From[UrlError]`, so `?`
converts both.
`NetError`: `Refused`, `TimedOut`, `Reset`, `Closed` (each
`operation`), `Dns(host, message)`, `Os(operation, code)`,
`Tls(operation, message)`. `net.*` and `tls.*` fail with `NetError`.
`SqliteError`: `Sqlite(operation, code, message)`, where `message`
comes from the engine.

## `net`, `tls`, `sqlite`

A free function acquires a handle; every other operation is a method on
the handle. Each handle has private fields and a `Drop` impl that
releases it. `close()` takes the handle by OWN and reports the release
error; after it the handle cannot be used. No public signature carries
an OS or engine handle.

| Function | Signature |
| --- | --- |
| `net.connect` | `(host: str, port: int, timeout: Option[Duration]) -> Conn ! NetError` |
| `net.listen` | `(host: str, port: int) -> Listener ! NetError` |
| `net.resolve` | `(host: str) -> List[str] ! NetError` |
| `tls.connect` | `(conn: own Conn, host: str, config: TlsConfig) -> Tls ! NetError` |
| `tls.accept` | `(conn: own Conn, config: TlsServerConfig) -> Tls ! NetError` |
| `sqlite.open` | `(path: str) -> Db ! SqliteError` |

`Listener`: `port() -> int`, `accept() -> Conn ! NetError`,
`close(own self) ! NetError`. `Conn`: `read(write self, max: int) ->
List[u8] ! NetError` (empty at end of stream), `write_all(write self,
data: Slice[u8]) ! NetError`, `set_read_timeout(write self, timeout: Option[Duration])`,
`set_write_timeout(write self, timeout: Option[Duration])`, `close(own self) ! NetError`.

`Tls` owns the `Conn` it wraps and closes it. `TlsConfig`: `roots: str`
(a PEM file; empty uses the system roots), `timeout: Option[Duration]`
(default `.None`). `TlsServerConfig`: `certificate`, `key`, `timeout`. Methods:
`read(limit: int) -> List[u8] ! NetError`, `write_all(data: Slice[u8])
! NetError`, `close(own self) ! NetError` (sends `close_notify`).

`Db`: `exec(sql) ! SqliteError`, `prepare(sql) -> Stmt ! SqliteError`
(one statement), `changes() -> int`, `last_insert_rowid() -> int`,
`transaction(write self, body: fn(Db) -> Result[T, SqliteError]) -> T
! SqliteError`, `close(own self) ! SqliteError`. `Stmt`:
`bind(write self, index: int, value: T) ! SqliteError` for `T: Bind`
(`int`, `f64`, `str`, and `Option[T]`, where `.None` binds NULL),
`step(write self) -> bool ! SqliteError` (`true` for a row),
`reset(write self) ! SqliteError`, `column_count()`, `column_name(i)`,
`column_null(i)`, `int(i)`, `float(i)`, `str(i)`, and `close(own self)`.

```mana
var stmt = db.prepare("SELECT id, text FROM notes WHERE tag = ?")?;
stmt.bind(1, tag)?;
while stmt.step()? {
    print(f"{stmt.int(0)} {stmt.str(1)}");
}
```

## `crypto`, `sha256`, `encoding`

| Function | Signature |
| --- | --- |
| `crypto.sha256` | `(data: Slice[u8]) -> List[u8]` |
| `crypto.sha256_hex` | `(data: Slice[u8]) -> str` |
| `crypto.hmac_sha256` | `(key: Slice[u8], data: Slice[u8]) -> List[u8]` |
| `crypto.random_bytes` | `(count: int) -> List[u8] ! IOError` |
| `crypto.random_int` | `(low: int, high: int) -> int ! IOError` |
| `sha256.sha256_new` | `() -> Sha256` |
| `sha256.sha256_file` | `(path: str) -> List[u8] ! IOError`, streamed in 64 KiB chunks |
| `encoding.hex`, `encoding.base64` | `(data: Slice[u8]) -> str` |
| `encoding.unhex`, `encoding.unbase64` | `(text: str) -> Option[List[u8]]` |

`Sha256` streams: `update(write self, data: Slice[u8])`,
`finish(write self) -> List[u8]` (32 bytes), `finish_hex(write self) ->
str`. Hash text as `crypto.sha256_hex(text.bytes())`.

## Text and bytes

`str` is always valid UTF-8. Binary data is `List[u8]`, read through
`Slice[u8]` views. `text.bytes()` is a `Slice[u8]` view of a string with
no copy, `text.to_bytes()` copies it. `utf8.decode(data)` returns
`str ! Utf8Error` (`Invalid(offset)`), and `utf8.decode_lossy(data)`
replaces each invalid sequence with U+FFFD. `bytes.append(write list,
data)` appends a slice. `Conn.read`, `Tls.read`, `compress.*`, and the
digests return `List[u8]`; `Conn.write_all` and `Tls.write_all` take
`Slice[u8]`. Text from the system (arguments, environment, directory
names, standard input, SQLite text) is decoded lossily at the boundary.

## `thread` and `sync`

| Function | Signature |
| --- | --- |
| `thread.spawn` | `(task: own own fn()) -> Thread` |
| `thread.channel` | `[T]() -> Channel[T]` |
| `thread.atomic` | `(value: int) -> AtomicInt` |
| `sync.mutex` | `[T](value: own T) -> Mutex[T]` |
| `sync.rwlock` | `[T](value: own T) -> RwLock[T]` |
| `sync.shared` | `[T](value: own T) -> Shared[T]` |

`spawn` is `@send` and the constructors below require `T: Send`
(spec section 13); `Guard`, `ReadGuard`, and `WriteGuard` are
`@not_send`. `Channel[T]`: `send(own T)`, `recv() -> Option[T]` (`.None` once closed
and empty), `share()`, `close()`. `AtomicInt`: `load`, `store`, `add`,
`compare_exchange`. `Thread.join(own self)` waits for the thread;
`Drop` joins too.

`Mutex`, `RwLock`, and `Shared` are handles to one heap value with an
atomic reference count. `share()` returns another handle; the value
drops with the last handle. `Mutex.lock()` returns a `Guard[T]`;
`guard.value()` is a `write ref T` that cannot outlive the guard, and the
guard unlocks when it drops at the end of its block. `RwLock.read()`
returns a `ReadGuard[T]` with `value() -> ref T`; `RwLock.lock()` returns
a `WriteGuard[T]`. `Shared.value()` is a `ref T` with no lock. A lock
call allocates nothing; Linux uses a futex, macOS uses
`os_unfair_lock`.

```mana
let hits = sync.mutex(0);
let worker_hits = hits.share();
let worker = thread.spawn(own own fn() {
    var guard = worker_hits.lock();
    let count = guard.value();
    count += 1;
});
worker.join();
```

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
