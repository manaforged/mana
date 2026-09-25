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
`encoding.EncodingError` (`Invalid(offset)`), and `utf8.Utf8Error`
(`Invalid(offset)`). Parser errors render
`json 3:7: expected ':'` and `toml line 2: duplicate key name`; the
others render `operation: reason`, for example
`compile regex at offset 4: unclosed group` and
`inflate: corrupt data`.

`cli.parse(spec) -> CliArgs` prints help or the error and exits.
`cli.try_parse(spec) -> CliArgs ! CliError` and
`cli.try_parse_args(spec, arguments)` return the error instead.
`CliParser.new()` starts the parser that `@derive(Command)` fills.
`CliError`: `Help`, `Unknown(option)`, `Unexpected(argument)`,
`MissingValue(option)`, `BadValue(option, value)`.
`CliArgs.value(name) -> Option[str]`; a declared default fills the value,
so `.None` means the option has no default and was not given.

A missing value is `Option`, a failure with a cause is `Result`, and a
broken precondition panics. No public function returns `-1` or `""` for
absent. Keyed and indexed lookup is `at`.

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
| `contains` | `[T: Eq] (self, value: T) -> bool` |
| `sort` | `[T: Ord] (write self)` |
| `sort_by_key` | `[K: Ord] (write self, key: fn(T) -> K)` |
| `sort_by` | `(write self, compare: fn(T, T) -> Ordering)` |
| `iter` | `(self) -> SliceIter[T]`, an `Iterator[ref T]` that does not copy the list |
| `clear` | `(write self)` |
| `take` | `(write self) -> List[T]`, leaves the list empty |
| `with_capacity`, `reserve`, `capacity` | `(count: int) -> List[T]`, `(write self, count: int)`, `(self) -> int` |

`Iterator` is `next(write self) -> Option[T]`; an impl supplies only
`next`. The trait provides the rest once. The lazy adaptors `map(f)`,
`filter(keep)`, `enumerate()`, `take(count)`, and `zip(other)` take
`own self` and an `own` function; an adaptor holds the region of the
iterator it consumes. The consumers `to_list`, `count`, `fold(initial,
f)`, `any(test)`, `all(test)`, `find(test) -> ref(self) Option[T]`,
`position(test)`, and `join(separator)` take `write self`. A consumer
works on a temporary: `xs.iter().count()` needs no `var`. `to_list`
into a `List[str]` result copies each `ref str` element. `Drop` is
`drop(write self)`, compiler known. Both need unit 8. A READ parameter of generic type `T` is spelled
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
| `split` | `(self, separator: str) -> ref(self, separator) Split`, an iterator of `ref str` |
| `split_whitespace` | `(self) -> Split` |
| `lines` | `(self) -> Lines`, an iterator of `ref str` |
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
ref V`, `keys -> SliceIter[K]`, `values -> SliceIter[V]`, `iter -> Iterator[(ref K, ref V)]`, `Map()`
empty under an expected type, `Map.from(pairs: own List[(K, V)])`. `Set[T: Hash + Eq]`: `len`, `insert`,
`remove`, `contains`, `iter -> SliceIter[T]`, `Set.from`.

## `Array` and `Slice`

`Array[T, N]`: `len`, `[i]`, `slice`, `iter`, and every `Slice` method
through conversion. `Slice[T]`: `len`, `is_empty`, `[i]`, `first`,
`last`, `iter`, `contains`, `sort`, `sort_by_key`, `sort_by`, `reverse`,
`swap` (write), `slice`, `to_list`. `List[T]` converts to `Slice[T]`, so these
are the one definition for all three.

There is no `Buffer[T]`. Capacity lives on `List`.

## `fs`, `path`, `process`, `io`, `time`

One IO surface (Pillar 9): each signature below is the only one. Bytes are
the default; the `_str` suffix marks the UTF-8 form.

| Function | Signature |
| --- | --- |
| `fs.read` | `(path: str) -> List[u8] ! IOError` |
| `fs.read_str` | `(path: str) -> str ! IOError`; a file that is not UTF-8 is `InvalidInput` |
| `fs.write`, `fs.append` | `(path: str, data: Slice[u8]) ! IOError` |
| `fs.write_str`, `fs.append_str` | `(path: str, text: str) ! IOError` |
| `fs.open` | `(path: str) -> File ! IOError`, read only |
| `fs.create` | `(path: str) -> File ! IOError`, creates or truncates |
| `fs.exists` | `(path: str) -> bool ! IOError` |
| `fs.is_file`, `fs.is_dir` | `(path: str) -> bool`; `false` on any error |
| `fs.mkdir`, `fs.remove` | `(path: str) ! IOError` |
| `fs.rename` | `(from: str, to: str) ! IOError` |
| `fs.list` | `(path: str) -> List[str] ! IOError`, sorted names |
| `fs.walk` | `(root: str) -> List[str] ! IOError`, sorted file paths |
| `fs.stat` | `(path: str) -> Metadata ! IOError` |
| `path.join` | `(base: str, name: str) -> str` |
| `path.parent`, `path.basename`, `path.stem`, `path.extension` | `(value: str) -> Option[ref str]`; `.None` when the component is absent, and `parent("/")` is `.None` |
| `process.args` | `() -> List[str]`, element 0 is the program |
| `process.run` | `(command: List[str]) -> int ! IOError` |
| `process.capture` | `(command: List[str], out: str, err: str, timeout: Option[Duration]) -> int ! IOError` |
| `process.exit` | `(code: int) -> Never` |
| `process.env` | `(name: str) -> Option[str]` |
| `process.cwd`, `process.platform`, `process.sysroot` | `() -> str` |
| `io.stdin`, `io.stdout`, `io.stderr` | `() -> Stdin`, `() -> Stdout`, `() -> Stderr` |
| `io.copy_stream` | `[R: Reader, W: Writer](reader: write R, writer: write W) -> int ! IOError` |
| `time.now` | `() -> Instant` |
| `time.sleep` | `(duration: Duration)` |
| `time.system_now` | `() -> SystemTime` |

`Metadata`: `size`, `is_file`, `is_dir`, `modified` (Unix seconds).

`IOError`: `NotFound(path)`, `PermissionDenied(path)`,
`InvalidInput(message)`, `Os(operation, path, code)`, `Net(NetError)`,
`Compress(CompressError)`. `IOError` implements `From[NetError]` and
`From[CompressError]`.

No public signature carries a time quantity as `int`. A span is
`Duration`, a monotonic point is `Instant`, a wall-clock point is
`SystemTime`, and no limit is `Option[Duration]` `.None`. A parameter
named `timeout` is relative to the call.

`Duration`: `Duration.seconds(n)`, `Duration.millis(n)`, `as_millis`,
`as_seconds`. `Instant`: `elapsed(self) -> Duration`. `SystemTime`:
`unix_millis`, `unix_seconds`.

`Reader` and `Writer` are traits. Each byte stream implements the
required method; the trait provides the rest once.

| Trait | Method | Signature |
| --- | --- | --- |
| `Reader` | `read` (required) | `(write self, buffer: write List[u8], max: int) -> int ! IOError`; appends up to `max` bytes, `0` at end of stream |
| `Reader` | `read_all` | `(write self) -> List[u8] ! IOError` |
| `Reader` | `read_to_str` | `(write self) -> str ! IOError` |
| `Reader` | `read_line` | `(write self) -> Option[str] ! IOError`; strips `\n` and `\r\n` |
| `Writer` | `write` (required) | `(write self, data: Slice[u8]) -> int ! IOError`; may write part of `data` |
| `Writer` | `write_all` | `(write self, data: Slice[u8]) ! IOError` |
| `Writer` | `write_str` | `(write self, text: str) ! IOError` |
| `Writer` | `flush` | `(write self) ! IOError` |

`Reader`: `Stdin`, `fs.File`, `net.Conn`, `tls.Tls`. `Writer`: `Stdout`,
`Stderr`, `fs.File`, `net.Conn`, `tls.Tls`, `Sha256`, `Sha384`, `Sha512`, `Hmac[H]`,
`str.Builder`, `List[u8]`, `compress.Compressor`, `compress.Decompressor`. A
function over any stream takes a bound: `fn f[R: Reader](source: write
R)`. `File` closes on drop; `close(own self) ! IOError` reports the
close error. `Builder.new()` makes an empty builder. `Compressor.deflate(out:
own W)` and `Compressor.gzip(out: own W)` wrap any `Writer` and take input
through `Writer`; each `write` passes the compressed bytes to `out`.
`own c.finish() -> W ! IOError` ends the stream and returns `out`.
`Decompressor.finish(write self) -> List[u8]` returns the output so far.
`Decompressor.new(limit: int)` makes a decompressor; a negative `limit`
means no limit.

## `json`

| Function | Signature |
| --- | --- |
| `json.parse` | `(text: str) -> Json ! JsonError` |
| `json.parse_with` | `(text: str, limits: JsonLimits) -> Json ! JsonError` |
| `json.encode` | `(value: Json) -> str` |

`Json` is `Null`, `Bool(value)`, `Number(value: str)`, `String(value)`,
`Array(items)`, `Object(fields: Map[str, Json])`. Methods:
`at(key) -> Option[ref Json]` with a `str` key for objects or an `int`
index for arrays (`json.JsonKey`), `j[key]` with the same keys through
`Index` (panics when the value is absent),
`len() -> int` (array items or object fields), `as_list() ->
Option[ref List[Json]]`, `keys() -> Option[SliceIter[str]]` (`None` unless an object), `as_bool`, `as_int`,
`as_str`.

## `http`

| Function | Signature |
| --- | --- |
| `http.get` | `(url: str) -> Response ! HttpError` |
| `http.post` | `(url: str, content_type: str, body: str) -> Response ! HttpError` |
| `http.send` | `(method: str, url: str, headers: Map[str, str], body: Slice[u8], config: ClientConfig) -> Response ! HttpError` |
| `http.bind` | `(host: str, port: int) -> Server ! HttpError` |
| `Response.plain`, `Response.json` | `(status: int, body: str) -> Response` |
| `Response.new` | `(status: int, content_type: str, body: str) -> Response` |
| `Response.bytes` | `(status: int, content_type: str, body: Slice[u8]) -> Response` |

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
`close(own self) ! NetError`. `Conn` implements `Reader` and `Writer`;
a network failure is `IOError.Net`. `Conn` also has
`set_read_timeout(write self, timeout: Option[Duration])`,
`set_write_timeout(write self, timeout: Option[Duration])`, `close(own self) ! NetError`.

`Tls` owns the `Conn` it wraps and closes it. `TlsConfig`: `roots: str`
(a PEM file; empty uses the system roots), `timeout: Option[Duration]`
(default `.None`). `TlsServerConfig`: `certificate`, `key`, `timeout`. `Tls`
implements `Reader` and `Writer` and has `close(own self) ! NetError`
(sends `close_notify`).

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

## `crypto` and `encoding`

`std/crypto/` is a public namespace. Each primitive is one module,
imported as `crypto.<module>`. Helpers marked `pub(std)` stay internal.

| Module | Item | Signature |
| --- | --- | --- |
| `crypto.digest` | `Digest` (trait) | `create() -> Self`, `block_size() -> int`, `size() -> int`, `update(write self, data: Slice[u8])`, `finish(write self) -> List[u8]` |
| `crypto.digest` | `digest[H: Digest]` | `(data: Slice[u8]) -> List[u8]` |
| `crypto.sha256` | `Sha256.new`, `Sha256.portable` | `() -> Sha256` |
| `crypto.sha256` | `sha256_file` | `(path: str) -> List[u8] ! IOError`, streamed in 64 KiB chunks |
| `crypto.sha512` | `Sha512.new`, `Sha384.new` | `() -> Sha512`, `() -> Sha384` |
| `crypto.hmac` | `Hmac[H].new` | `(key: Slice[u8]) -> Hmac[H]`; `update`, `finish -> List[u8]` |
| `crypto.hmac` | `hmac[H: Digest]` | `(key: Slice[u8], data: Slice[u8]) -> List[u8]` |
| `crypto.hkdf` | `extract[H]` | `(salt: Slice[u8], ikm: Slice[u8]) -> List[u8]` |
| `crypto.hkdf` | `expand[H]` | `(prk: Slice[u8], info: Slice[u8], length: int) -> List[u8] ! CryptoError` |
| `crypto.hkdf` | `expand_label[H]` | `(secret: Slice[u8], label: str, context: Slice[u8], length: int) -> List[u8] ! CryptoError` (RFC 8446 section 7.1) |
| `crypto.aead` | `Aead` (trait) | `nonce_size`, `tag_size`, `seal(self, nonce, plaintext, aad) -> List[u8] ! CryptoError`, `open(self, nonce, ciphertext, aad) -> List[u8] ! CryptoError` |
| `crypto.chacha20_poly1305` | `ChaCha20Poly1305.new` | `(key: Slice[u8]) -> ChaCha20Poly1305 ! CryptoError` (RFC 8439) |
| `crypto.aes_gcm` | `AesGcm.new` | `(key: Slice[u8]) -> AesGcm ! CryptoError`; 16-, 24-, or 32-byte key |
| `crypto.subtle` | `constant_time_eq` | `(left: Slice[u8], right: Slice[u8]) -> bool` |
| `crypto.error` | `CryptoError` | `Authentication`, `KeySize(size)`, `NonceSize(size)`, `OutputSize(size)` |
| `crypto.error` | `KeyError` | `Length(expected, actual)`, `Range`, `NotOnCurve`, `Identity`, `Format`, `Size(bits)`, `Exponent` |
| `crypto.error` | `SignatureError` | `Invalid`, `Format`, `Digest(expected, actual)`, `Fault` |
| `crypto.random` | `random_bytes` | `(count: int) -> List[u8] ! IOError` |
| `crypto.random` | `random_int` | `(low: int, high: int) -> int ! IOError` |
| `encoding` | `hex`, `base64` | `(data: Slice[u8]) -> str` |
| `encoding` | `unhex`, `unbase64` | `(text: str) -> List[u8] ! EncodingError` |

`Sha256`, `Sha384`, `Sha512`, and `Hmac[H]` implement `Writer`. `seal`
returns the ciphertext followed by the 16-byte tag. `open` checks the tag
in constant time before it decrypts, and returns
`CryptoError.Authentication` without plaintext when the tag does not
match. AES uses a bitsliced constant-time implementation; GHASH uses
constant-time carry-less multiplication. Hash text as
`hex(digest[Sha256](text.bytes()))`.

### Public-key cryptography

The modules under `std/crypto/` are written in Mana. Operations on secret
values run in constant time. Key and point inputs fail with `crypto.error.KeyError`;
signature checks fail with `crypto.error.SignatureError`. Both implement `Display`.

| Function | Signature |
| --- | --- |
| `x25519.x25519` | `(scalar: Slice[u8], point: Slice[u8]) -> List[u8] ! KeyError` (RFC 7748) |
| `X25519PrivateKey.from_bytes`, `.generate` | `(data: Slice[u8]) ! KeyError`, `() ! IOError` |
| `X25519PrivateKey.public_key`, `.shared_secret` | `(self) -> List[u8]`, `(self, peer: Slice[u8]) -> List[u8] ! KeyError` |
| `P256PublicKey.from_bytes` | `(data: Slice[u8]) -> P256PublicKey ! KeyError` (uncompressed SEC 1 point) |
| `P256PublicKey.verify` | `(self, digest: Slice[u8], signature: EcdsaSignature) ! SignatureError` |
| `P256PrivateKey.from_bytes`, `.generate` | `(data: Slice[u8]) ! KeyError`, `() ! IOError` |
| `P256PrivateKey.sign` | `(self, digest: Slice[u8]) -> EcdsaSignature` (RFC 6979 nonce from `hmac[Sha256]`) |
| `P256PrivateKey.shared_secret` | `(self, peer: P256PublicKey) -> List[u8] ! KeyError` (ECDH x-coordinate) |
| `EcdsaSignature.from_der`, `.from_bytes` | `(data: Slice[u8]) -> EcdsaSignature ! SignatureError` |
| `EcdsaSignature.to_der`, `.to_bytes` | `(self) -> List[u8]` |
| `RsaPublicKey.new` | `(modulus: Slice[u8], exponent: Slice[u8]) -> RsaPublicKey ! KeyError` (2048 to 4096 bits) |
| `RsaPublicKey.verify_pkcs1v15` | `(self, hash: SignatureHash, digest, signature) ! SignatureError` |
| `RsaPublicKey.verify_pss` | `(self, hash: SignatureHash, digest, signature, salt_length: int) ! SignatureError` |
| `RsaPrivateKey.new` | `(modulus, public_exponent, private_exponent, prime1, prime2) ! KeyError` |
| `RsaPrivateKey.sign_pss` | `(self, hash: SignatureHash, digest) -> List[u8] ! IOError \| SignatureError` |

`SignatureHash` names the digest of a signature scheme. `.Sha256` is the one
variant today. RSA signing uses the Chinese remainder theorem with a
fixed-window exponentiation and a random exponent blind, and checks the result
with the public key before it returns.

## Text and bytes

`str` is always valid UTF-8. Binary data is `List[u8]`, read through
`Slice[u8]` views. `text.bytes()` is a `Slice[u8]` view of a string with
no copy, `text.to_bytes()` copies it. `utf8.decode(data)` returns
`str ! Utf8Error` (`Invalid(offset)`), and `utf8.decode_lossy(data)`
replaces each invalid sequence with U+FFFD. `os.bytes.append(write list,
data)` appends a slice. `Reader.read` appends to a `List[u8]`;
`compress.*` and the digests return `List[u8]`; `Writer.write` takes
`Slice[u8]`. Text from the system (arguments, environment, directory
names, SQLite text) is decoded lossily at the boundary. The `_str`
reader methods reject bytes that are not UTF-8 with `InvalidInput`.

## `thread` and `sync`

| Function | Signature |
| --- | --- |
| `thread.spawn` | `(task: own own fn()) -> Thread` |
| `Channel.new` | `() -> Channel[T]` |
| `Channel.bounded` | `(capacity: int) -> Channel[T]` |
| `AtomicInt.new` | `(value: int) -> AtomicInt` |
| `Mutex.new` | `(value: own T) -> Mutex[T]` |
| `RwLock.new` | `(value: own T) -> RwLock[T]` |
| `Shared.new` | `(value: own T) -> Shared[T]` |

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
let hits = Mutex.new(0);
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
- Operator traits (`Add`, `Index`) for user types.
