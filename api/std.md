# Standard library API

Every public std item with its signature. `mana doc` writes this file, and `mana doc --check` fails when it is stale.

## arena

- `arena.Arena.contains`: `pub fn contains(self, id: Id[T]) -> bool`
- `arena.Arena.get_mut`: `pub fn get_mut(mut self, id: Id[T]) -> ref(self) Option[mut ref T]`
- `arena.Arena.get`: `pub fn get(self, id: Id[T]) -> ref(self) Option[ref T]`
- `arena.Arena.insert`: `pub fn insert(mut self, value: own T) -> Id[T]`
- `arena.Arena.len`: `@noalloc pub fn len(self) -> int`
- `arena.Arena.remove`: `pub fn remove(mut self, id: Id[T]) -> Option[T]`
- `arena.ArenaIter`: `pub struct ArenaIter[T] { }`
- `arena.Arena`: `pub struct Arena[T] { }`
- `arena.Id`: `pub struct Id[T] { }`

## binary

- `binary.append_u16_be`: `pub fn append_u16_be(out: mut List[u8], value: u16)`
- `binary.append_u16_le`: `pub fn append_u16_le(out: mut List[u8], value: u16)`
- `binary.append_u32_be`: `pub fn append_u32_be(out: mut List[u8], value: u32)`
- `binary.append_u32_le`: `pub fn append_u32_le(out: mut List[u8], value: u32)`
- `binary.append_u64_be`: `pub fn append_u64_be(out: mut List[u8], value: u64)`
- `binary.append_u64_le`: `pub fn append_u64_le(out: mut List[u8], value: u64)`
- `binary.read_u16_be`: `@noalloc pub fn read_u16_be(data: Slice[u8], at: int) -> u16`
- `binary.read_u16_le`: `@noalloc pub fn read_u16_le(data: Slice[u8], at: int) -> u16`
- `binary.read_u32_be`: `@noalloc pub fn read_u32_be(data: Slice[u8], at: int) -> u32`
- `binary.read_u32_le`: `@noalloc pub fn read_u32_le(data: Slice[u8], at: int) -> u32`
- `binary.read_u64_be`: `@noalloc pub fn read_u64_be(data: Slice[u8], at: int) -> u64`
- `binary.read_u64_le`: `@noalloc pub fn read_u64_le(data: Slice[u8], at: int) -> u64`

## char

- `bool.to_str`: `pub fn to_str(self) -> str`
- `char.code`: `@noalloc pub fn code(self) -> int`
- `char.is_alpha`: `@noalloc pub fn is_alpha(self) -> bool`
- `char.is_alphanumeric`: `@noalloc pub fn is_alphanumeric(self) -> bool`
- `char.is_ascii_digit`: `@noalloc pub fn is_ascii_digit(self) -> bool`
- `char.is_lower`: `@noalloc pub fn is_lower(self) -> bool`
- `char.is_numeric`: `@noalloc pub fn is_numeric(self) -> bool`
- `char.is_upper`: `@noalloc pub fn is_upper(self) -> bool`
- `char.is_whitespace`: `@noalloc pub fn is_whitespace(self) -> bool`
- `char.to_digit`: `@noalloc pub fn to_digit(self, radix: int) -> Option[int]`
- `char.to_lower`: `@noalloc pub fn to_lower(self) -> char`
- `char.to_str`: `pub fn to_str(self) -> str`
- `char.to_upper`: `@noalloc pub fn to_upper(self) -> char`
- `f32.to_str`: `pub fn to_str(self) -> str`
- `f64.to_str`: `pub fn to_str(self) -> str`

## cli

- `cli.CliArgs.all`: `pub fn all(self, name: str) -> List[str]`
- `cli.CliArgs.flag`: `pub fn flag(self, name: str) -> bool`
- `cli.CliArgs.positionals`: `pub fn positionals(self) -> List[str]`
- `cli.CliArgs.value`: `pub fn value(self, name: str) -> Option[str]`
- `cli.CliArgs`: `pub struct CliArgs { }`
- `cli.CliError`: `pub enum CliError { @display("help requested") Help; @display("unknown option {option}") Unknown(option: str); @display("unexpected argument {argument}") Unexpected(argument: str); @display("option --{option} requires a value") MissingValue(option: str); @display("option --{option} has invalid value '{value}'") BadValue(option: str, value: str); }`
- `cli.CliOption`: `pub struct CliOption { pub name: str; pub short: Option[str] = .None; pub takes_value: bool = false; pub default: Option[str] = .None; pub help: Option[str] = .None; }`
- `cli.CliParser.new`: `@effects(process) @lang(cli_start) pub fn new() -> CliParser`
- `cli.CliParser`: `pub struct CliParser { }`
- `cli.CliValue`: `pub struct CliValue { }`
- `cli.Cli`: `pub struct Cli { pub program: str; pub options: List[CliOption] = []; pub positional: Option[str] = .None; pub summary: Option[str] = .None; pub arguments: Option[List[str]] = .None; }`
- `cli.Command.parse`: `@effects(process) fn parse() -> Self`
- `cli.Command`: `@lang(cli) pub trait Command`
- `cli.exit`: `@effects(process) pub fn exit(spec: Cli, error: CliError) -> Never`
- `cli.help_text`: `pub fn help_text(spec: Cli) -> str`
- `cli.parse`: `@effects(process) pub fn parse(spec: Cli) -> CliArgs ! CliError`

## cmp

- `cmp.Eq.eq`: `fn eq(self, other: Self) -> bool`
- `cmp.Eq`: `@lang(eq) pub trait Eq`
- `cmp.Ord.cmp`: `fn cmp(self, other: Self) -> Ordering`
- `cmp.Ord`: `@lang(ord) pub trait Ord`
- `cmp.Ordering`: `@derive(Eq) @lang(ordering) pub enum Ordering { Less; Equal; Greater; }`

## codec

- `codec.Decode.absent`: `fn absent() -> Option[Self]`
- `codec.Decode.decode`: `fn decode(value: Json, path: str) -> Self ! JsonError`
- `codec.Decode`: `@lang(decode) pub trait Decode`
- `codec.Encode.encode_json`: `fn encode_json(self, out: mut str)`
- `codec.Encode`: `@lang(encode) pub trait Encode`

## compress

- `compress.CompressError`: `pub enum CompressError { @display("inflate: output exceeds limit of {limit} bytes") Limit(limit: int); @display("inflate: {stop}") Data(stop: Stop); @display("deflate: stream already finished") Finished; }`
- `compress.Compressor.deflate`: `pub fn deflate(out: own W) -> Compressor[W]`
- `compress.Compressor.finish`: `pub fn finish(own self) -> W ! IOError`
- `compress.Compressor.gzip`: `pub fn gzip(out: own W) -> Compressor[W]`
- `compress.Compressor`: `pub struct Compressor[W] { }`
- `compress.Decompressor.finish`: `pub fn finish(own self) -> List[u8] ! CompressError`
- `compress.Decompressor.new`: `pub fn new(max_bytes: Option[int]) -> Decompressor`
- `compress.Decompressor`: `pub struct Decompressor { }`
- `compress.Stop`: `@derive(Eq) pub enum Stop { @display("truncated input") Need; @display("corrupt data") Corrupt; @display("output limit") Limit; @display("preset dictionary required") Dictionary; }`
- `compress.decode`: `pub fn decode(data: Slice[u8], max_bytes: Option[int]) -> List[u8] ! CompressError`
- `compress.deflate_encode`: `pub fn deflate_encode(data: Slice[u8]) -> List[u8] ! CompressError`
- `compress.gzip_encode`: `pub fn gzip_encode(data: Slice[u8]) -> List[u8] ! CompressError`

## crypto.aead

- `crypto.aead.Aead.nonce_size`: `fn nonce_size(self) -> int`
- `crypto.aead.Aead.open`: `fn open(self, nonce: Slice[u8], ciphertext: Slice[u8], aad: Slice[u8]) -> List[u8] ! CryptoError`
- `crypto.aead.Aead.seal`: `fn seal(self, nonce: Slice[u8], plaintext: Slice[u8], aad: Slice[u8]) -> List[u8] ! CryptoError`
- `crypto.aead.Aead.tag_size`: `fn tag_size(self) -> int`
- `crypto.aead.Aead`: `pub trait Aead`

## crypto.aes_gcm

- `crypto.aes_gcm.AesGcm.new`: `pub fn new(key: Slice[u8]) -> AesGcm ! CryptoError`
- `crypto.aes_gcm.AesGcm.portable`: `pub fn portable(key: Slice[u8]) -> AesGcm ! CryptoError`
- `crypto.aes_gcm.AesGcm`: `pub struct AesGcm { }`

## crypto.chacha20_poly1305

- `crypto.chacha20_poly1305.ChaCha20Poly1305.new`: `pub fn new(key: Slice[u8]) -> ChaCha20Poly1305 ! CryptoError`
- `crypto.chacha20_poly1305.ChaCha20Poly1305`: `pub struct ChaCha20Poly1305 { }`

## crypto.digest

- `crypto.digest.Digest.block_size`: `fn block_size() -> int`
- `crypto.digest.Digest.create`: `fn create() -> Self`
- `crypto.digest.Digest.finish`: `fn finish(own self) -> List[u8]`
- `crypto.digest.Digest.size`: `fn size() -> int`
- `crypto.digest.Digest.update`: `fn update(mut self, data: Slice[u8])`
- `crypto.digest.Digest`: `pub trait Digest`
- `crypto.digest.digest`: `pub fn digest[H: Digest](data: Slice[u8]) -> List[u8]`

## crypto.ecdsa

- `crypto.ecdsa.EcdsaSignature.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> EcdsaSignature ! SignatureError`
- `crypto.ecdsa.EcdsaSignature.from_der`: `pub fn from_der(data: Slice[u8]) -> EcdsaSignature ! SignatureError`
- `crypto.ecdsa.EcdsaSignature.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.ecdsa.EcdsaSignature.to_der`: `pub fn to_der(self) -> List[u8]`
- `crypto.ecdsa.EcdsaSignature`: `pub struct EcdsaSignature { }`

## crypto.error

- `crypto.error.CryptoError`: `pub enum CryptoError { @display("message authentication failed") Authentication; @display("invalid key size {size}") KeySize(size: int); @display("invalid nonce size {size}") NonceSize(size: int); @display("invalid output size {size}") OutputSize(size: int); }`
- `crypto.error.KeyError`: `pub enum KeyError { @display("key: expected {expected} bytes, got {actual}") Length(expected: int, actual: int); @display("key: value out of range") Range; @display("key: point is not on the curve") NotOnCurve; @display("key: result is the identity") Identity; @display("key: unsupported encoding") Format; @display("key: unsupported size {bits} bits") Size(bits: int); @display("key: unsupported public exponent") Exponent; }`
- `crypto.error.SignatureError`: `pub enum SignatureError { @display("signature: verification failed") Invalid; @display("signature: malformed encoding") Format; @display("signature: expected a {expected}-byte digest, got {actual}") Digest(expected: int, actual: int); @display("signature: signing produced an invalid result") Fault; }`

## crypto.hkdf

- `crypto.hkdf.expand_label`: `pub fn expand_label[H: Digest](secret: Slice[u8], label: str, context: Slice[u8], length: int) -> List[u8] ! CryptoError`
- `crypto.hkdf.expand`: `pub fn expand[H: Digest](prk: Slice[u8], info: Slice[u8], length: int) -> List[u8] ! CryptoError`
- `crypto.hkdf.extract`: `pub fn extract[H: Digest](salt: Slice[u8], ikm: Slice[u8]) -> List[u8]`

## crypto.hmac

- `crypto.hmac.Hmac.finish`: `pub fn finish(own self) -> List[u8]`
- `crypto.hmac.Hmac.new`: `pub fn new(key: Slice[u8]) -> Hmac[H]`
- `crypto.hmac.Hmac.update`: `pub fn update(mut self, data: Slice[u8])`
- `crypto.hmac.Hmac`: `pub struct Hmac[H: Digest] { }`
- `crypto.hmac.hmac`: `pub fn hmac[H: Digest](key: Slice[u8], data: Slice[u8]) -> List[u8]`

## crypto.p256

- `crypto.p256.P256PrivateKey.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> P256PrivateKey ! KeyError`
- `crypto.p256.P256PrivateKey.generate`: `@effects(random) pub fn generate() -> P256PrivateKey ! IOError`
- `crypto.p256.P256PrivateKey.public_key`: `pub fn public_key(self) -> P256PublicKey`
- `crypto.p256.P256PrivateKey.shared_secret`: `pub fn shared_secret(self, peer: P256PublicKey) -> List[u8] ! KeyError`
- `crypto.p256.P256PrivateKey.sign`: `pub fn sign(self, digest: Slice[u8]) -> EcdsaSignature`
- `crypto.p256.P256PrivateKey.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.p256.P256PrivateKey`: `pub struct P256PrivateKey { }`
- `crypto.p256.P256PublicKey.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> P256PublicKey ! KeyError`
- `crypto.p256.P256PublicKey.from_spki`: `pub fn from_spki(data: Slice[u8]) -> P256PublicKey ! KeyError`
- `crypto.p256.P256PublicKey.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.p256.P256PublicKey.verify`: `pub fn verify(self, digest: Slice[u8], signature: EcdsaSignature) ! SignatureError`
- `crypto.p256.P256PublicKey`: `pub struct P256PublicKey { }`

## crypto.p384

- `crypto.p384.P384PrivateKey.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> P384PrivateKey ! KeyError`
- `crypto.p384.P384PrivateKey.generate`: `@effects(random) pub fn generate() -> P384PrivateKey ! IOError`
- `crypto.p384.P384PrivateKey.public_key`: `pub fn public_key(self) -> P384PublicKey`
- `crypto.p384.P384PrivateKey.shared_secret`: `pub fn shared_secret(self, peer: P384PublicKey) -> List[u8] ! KeyError`
- `crypto.p384.P384PrivateKey.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.p384.P384PrivateKey`: `pub struct P384PrivateKey { }`
- `crypto.p384.P384PublicKey.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> P384PublicKey ! KeyError`
- `crypto.p384.P384PublicKey.from_spki`: `pub fn from_spki(data: Slice[u8]) -> P384PublicKey ! KeyError`
- `crypto.p384.P384PublicKey.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.p384.P384PublicKey.verify`: `pub fn verify(self, digest: Slice[u8], signature: EcdsaSignature) ! SignatureError`
- `crypto.p384.P384PublicKey`: `pub struct P384PublicKey { }`

## crypto.random

- `crypto.random.random_bytes`: `@effects(random) pub fn random_bytes(count: int) -> List[u8] ! IOError`
- `crypto.random.random_int`: `@effects(random) pub fn random_int(low: int, high: int) -> int ! IOError`

## crypto.rsa

- `crypto.rsa.RsaPrivateKey.new`: `pub fn new(modulus: Slice[u8], public_exponent: Slice[u8], private_exponent: Slice[u8], prime1: Slice[u8], prime2: Slice[u8]) -> RsaPrivateKey ! KeyError`
- `crypto.rsa.RsaPrivateKey.public_key`: `pub fn public_key(self) -> RsaPublicKey`
- `crypto.rsa.RsaPrivateKey.sign_pss`: `@effects(random) pub fn sign_pss(self, hash: SignatureHash, digest: Slice[u8]) -> List[u8] ! IOError | SignatureError`
- `crypto.rsa.RsaPrivateKey`: `pub struct RsaPrivateKey { }`
- `crypto.rsa.RsaPublicKey.bits`: `pub fn bits(self) -> int`
- `crypto.rsa.RsaPublicKey.from_spki`: `pub fn from_spki(data: Slice[u8]) -> RsaPublicKey ! KeyError`
- `crypto.rsa.RsaPublicKey.new`: `pub fn new(modulus: Slice[u8], exponent: Slice[u8]) -> RsaPublicKey ! KeyError`
- `crypto.rsa.RsaPublicKey.verify_pkcs1v15`: `pub fn verify_pkcs1v15(self, hash: SignatureHash, digest: Slice[u8], signature: Slice[u8]) ! SignatureError`
- `crypto.rsa.RsaPublicKey.verify_pss`: `pub fn verify_pss(self, hash: SignatureHash, digest: Slice[u8], signature: Slice[u8], salt_length: int) ! SignatureError`
- `crypto.rsa.RsaPublicKey`: `pub struct RsaPublicKey { }`

## crypto.sha256

- `crypto.sha256.Sha256.new`: `pub fn new() -> Sha256`
- `crypto.sha256.Sha256.portable`: `pub fn portable() -> Sha256`
- `crypto.sha256.Sha256`: `pub struct Sha256 { }`

## crypto.sha512

- `crypto.sha512.Sha384.new`: `pub fn new() -> Sha384`
- `crypto.sha512.Sha384`: `pub struct Sha384 { }`
- `crypto.sha512.Sha512.new`: `pub fn new() -> Sha512`
- `crypto.sha512.Sha512`: `pub struct Sha512 { }`

## crypto.signature_hash

- `crypto.signature_hash.SignatureHash.digest_info`: `pub fn digest_info(self) -> List[u8]`
- `crypto.signature_hash.SignatureHash.digest`: `pub fn digest(self, data: Slice[u8]) -> List[u8]`
- `crypto.signature_hash.SignatureHash.expand_label`: `pub fn expand_label(self, secret: Slice[u8], label: str, context: Slice[u8], length: int) -> List[u8] ! CryptoError`
- `crypto.signature_hash.SignatureHash.extract`: `pub fn extract(self, salt: Slice[u8], ikm: Slice[u8]) -> List[u8]`
- `crypto.signature_hash.SignatureHash.hmac`: `pub fn hmac(self, key: Slice[u8], data: Slice[u8]) -> List[u8]`
- `crypto.signature_hash.SignatureHash.size`: `pub fn size(self) -> int`
- `crypto.signature_hash.SignatureHash`: `@derive(Eq) pub enum SignatureHash { Sha256; Sha384; Sha512; }`

## crypto.subtle

- `crypto.subtle.constant_time_eq`: `pub fn constant_time_eq(left: Slice[u8], right: Slice[u8]) -> bool`

## crypto.x25519

- `crypto.x25519.X25519PrivateKey.from_bytes`: `pub fn from_bytes(data: Slice[u8]) -> X25519PrivateKey ! KeyError`
- `crypto.x25519.X25519PrivateKey.generate`: `@effects(random) pub fn generate() -> X25519PrivateKey ! IOError`
- `crypto.x25519.X25519PrivateKey.public_key`: `pub fn public_key(self) -> List[u8]`
- `crypto.x25519.X25519PrivateKey.shared_secret`: `pub fn shared_secret(self, peer: Slice[u8]) -> List[u8] ! KeyError`
- `crypto.x25519.X25519PrivateKey.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `crypto.x25519.X25519PrivateKey`: `pub struct X25519PrivateKey { }`

## encoding

- `encoding.EncodingError`: `pub enum EncodingError { @display("decode: invalid input at offset {offset}") Invalid(offset: int); }`
- `encoding.base64_decode`: `pub fn base64_decode(text: str) -> List[u8] ! EncodingError`
- `encoding.base64_encode`: `pub fn base64_encode(data: Slice[u8]) -> str`
- `encoding.hex_decode`: `pub fn hex_decode(text: str) -> List[u8] ! EncodingError`
- `encoding.hex_encode`: `pub fn hex_encode(data: Slice[u8]) -> str`

## fs

- `fs.File.close`: `@effects(fs) pub fn close(own self) ! IOError`
- `fs.File.sync`: `@effects(fs) pub fn sync(self) ! IOError`
- `fs.File`: `pub struct File { }`
- `fs.Metadata`: `pub struct Metadata { pub size: int; pub is_file: bool; pub is_dir: bool; pub modified: SystemTime; }`
- `fs.append_str`: `@effects(fs) pub fn append_str(path: str, text: str) ! IOError`
- `fs.append`: `@effects(fs) pub fn append(path: str, data: Slice[u8]) ! IOError`
- `fs.copy_file`: `@effects(fs) pub fn copy_file(from: str, to: str) ! IOError`
- `fs.create_dir`: `@effects(fs) pub fn create_dir(path: str) -> bool ! IOError`
- `fs.create`: `@effects(fs) pub fn create(path: str) -> File ! IOError`
- `fs.exists`: `@effects(fs) pub fn exists(path: str) -> bool ! IOError`
- `fs.is_dir`: `@effects(fs) pub fn is_dir(path: str) -> bool`
- `fs.is_file`: `@effects(fs) pub fn is_file(path: str) -> bool`
- `fs.list`: `@effects(fs) pub fn list(path: str) -> List[str] ! IOError`
- `fs.lock`: `@effects(fs) pub fn lock(path: str, blocking: bool) -> File ! IOError`
- `fs.mkdir`: `@effects(fs) pub fn mkdir(path: str) ! IOError`
- `fs.open`: `@effects(fs) pub fn open(path: str) -> File ! IOError`
- `fs.read_str`: `@effects(fs) pub fn read_str(path: str) -> str ! IOError`
- `fs.read`: `@effects(fs) pub fn read(path: str) -> List[u8] ! IOError`
- `fs.remove_all`: `@effects(fs) pub fn remove_all(path: str) ! IOError`
- `fs.remove`: `@effects(fs) pub fn remove(path: str) ! IOError`
- `fs.rename`: `@effects(fs) pub fn rename(from: str, to: str) ! IOError`
- `fs.set_permissions`: `@effects(fs) pub fn set_permissions(path: str, mode: int) ! IOError`
- `fs.stat`: `@effects(fs) pub fn stat(path: str) -> Metadata ! IOError`
- `fs.temp_dir`: `@effects(process) pub fn temp_dir() -> str`
- `fs.walk`: `@effects(fs) pub fn walk(root: str, excluded: List[str]) -> List[str] ! IOError`
- `fs.write_atomic`: `@effects(fs) pub fn write_atomic(path: str, stage: str, data: Slice[u8]) ! IOError`
- `fs.write_str`: `@effects(fs) pub fn write_str(path: str, text: str) ! IOError`
- `fs.write`: `@effects(fs) pub fn write(path: str, data: Slice[u8]) ! IOError`

## hash

- `hash.Hash.hash`: `fn hash(self) -> int`
- `hash.Hash`: `@lang(hash) pub trait Hash`

## http

- `http.ClientConfig`: `pub struct ClientConfig { pub timeout: Duration = Duration.seconds(30); pub max_body: int = 67108864; pub roots: Option[str] = .None; }`
- `http.HttpError`: `pub enum HttpError { @display("http url: {error}") Url(error: UrlError); @display("http: {error}") Net(error: NetError); @display("http protocol: {message}") Protocol(message: str); @display("http config: {message}") Config(message: str); }`
- `http.Method`: `@derive(Eq, Variants) pub enum Method { @display("GET") Get; @display("HEAD") Head; @display("POST") Post; @display("PUT") Put; @display("PATCH") Patch; @display("DELETE") Delete; @display("OPTIONS") Options; }`
- `http.Request.body_str`: `pub fn body_str(self) -> str ! Utf8Error`
- `http.Request.header`: `pub fn header(self, name: str) -> Option[str]`
- `http.Request.param`: `pub fn param(self, name: str) -> Option[str] ! UrlError`
- `http.Request.path`: `pub fn path(self) -> str ! UrlError`
- `http.Request.segments`: `pub fn segments(self) -> List[str] ! UrlError`
- `http.Request`: `pub struct Request { pub method: Method = .Get; pub url: str; pub headers: Map[str, str] = Map(); pub body: List[u8] = []; }`
- `http.Response.body_str`: `pub fn body_str(self) -> str ! Utf8Error`
- `http.Response.bytes`: `pub fn bytes(status: Status, content_type: str, body: Slice[u8]) -> Response`
- `http.Response.header`: `pub fn header(self, name: str) -> Option[str]`
- `http.Response.json`: `pub fn json(status: Status, body: str) -> Response`
- `http.Response.new`: `pub fn new(status: Status, content_type: str, body: str) -> Response`
- `http.Response.plain`: `pub fn plain(status: Status, body: str) -> Response`
- `http.Response.stream`: `pub fn stream(status: Status, content_type: str, chunks: own Channel[List[u8]], producer: own thread.Thread) -> Response`
- `http.Response`: `pub struct Response { pub status: Status; pub headers: Map[str, str]; pub body: List[u8]; pub chunks: Option[Channel[List[u8]]] = .None; pub producer: Option[thread.Thread] = .None; }`
- `http.Server.port`: `pub fn port(self) -> int`
- `http.Server.serve`: `@effects(fs, network, random) pub fn serve(self, handler: @effects(fs) fn(Request) -> Response, settings: ServerConfig) ! HttpError`
- `http.Server.shutdown_handle`: `pub fn shutdown_handle(self) -> ServerHandle`
- `http.ServerConfig`: `pub struct ServerConfig { pub workers: int = 8; pub max_requests: Option[int] = .None; pub timeout: Duration = Duration.seconds(30); pub max_body: int = 16777216; pub compress: bool = true; pub max_per_connection: int = 100; }`
- `http.ServerHandle.shutdown`: `@effects(network) pub fn shutdown(self)`
- `http.ServerHandle`: `pub struct ServerHandle { }`
- `http.Server`: `pub struct Server { }`
- `http.Status.reason`: `pub fn reason(self) -> str`
- `http.Status`: `pub struct Status { pub code: int; }`
- `http.format_date`: `pub fn format_date(time: SystemTime) -> str`
- `http.get`: `@effects(fs, network, clock, random) pub fn get(address: str) -> Response ! HttpError`
- `http.listen_tls`: `@effects(network) pub fn listen_tls(host: str, port: int, certificate: str, key: str) -> Server ! HttpError`
- `http.listen`: `@effects(network) pub fn listen(host: str, port: int) -> Server ! HttpError`
- `http.parse_date`: `pub fn parse_date(text: str) -> Option[SystemTime]`
- `http.post`: `@effects(fs, network, clock, random) pub fn post(address: str, content_type: str, body: str) -> Response ! HttpError`
- `http.send`: `@effects(fs, network, clock, random) pub fn send(request: Request, config: ClientConfig) -> Response ! HttpError`

## int

- `i16.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: i16) -> i16`
- `i16.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: i16) -> i16`
- `i16.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: i16) -> i16`
- `i32.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: i32) -> i32`
- `i32.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: i32) -> i32`
- `i32.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: i32) -> i32`
- `i8.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: i8) -> i8`
- `i8.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: i8) -> i8`
- `i8.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: i8) -> i8`
- `int.abs`: `@noalloc pub fn abs(self) -> int`
- `int.hex_value`: `@noalloc pub fn hex_value(self) -> Option[int]`
- `int.is_ascii_alphanumeric`: `@noalloc pub fn is_ascii_alphanumeric(self) -> bool`
- `int.is_ascii_digit`: `@noalloc pub fn is_ascii_digit(self) -> bool`
- `int.is_ascii_whitespace`: `@noalloc pub fn is_ascii_whitespace(self) -> bool`
- `int.max`: `@noalloc pub fn max(self, other: int) -> int`
- `int.min`: `@noalloc pub fn min(self, other: int) -> int`
- `int.to_hex`: `pub fn to_hex(self) -> str`
- `int.to_str`: `pub fn to_str(self) -> str`
- `int.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: int) -> int`
- `int.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: int) -> int`
- `int.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: int) -> int`

## io

- `io.BytesReader.from_str`: `pub fn from_str(text: str) -> BytesReader`
- `io.BytesReader.new`: `pub fn new(data: own List[u8]) -> BytesReader`
- `io.BytesReader.remaining`: `pub fn remaining(self) -> int`
- `io.BytesReader`: `pub struct BytesReader { }`
- `io.Errno`: `pub struct Errno { pub code: int; }`
- `io.IOError`: `pub enum IOError { @display("not found: {path}") NotFound(path: str); @display("permission denied: {path}") PermissionDenied(path: str); @display("{message}") InvalidInput(message: str); @display("{operation} {path}: {code}") Os(operation: Operation, path: str, code: Errno); @display("{error}") Net(error: NetError); @display("{error}") Compress(error: CompressError); }`
- `io.Operation`: `@derive(Eq) pub enum Operation { @display("open") Open; @display("create") Create; @display("close") Close; @display("read") Read; @display("write") Write; @display("remove") Remove; @display("rename") Rename; @display("stat") Stat; @display("list") List; @display("mkdir") Mkdir; @display("chmod") Chmod; @display("resolve") Resolve; @display("random") Random; @display("spawn") Spawn; @display("wait") Wait; }`
- `io.Reader.read_all`: `fn read_all(mut self) -> List[u8] ! IOError`
- `io.Reader.read_line`: `fn read_line(mut self) -> Option[str] ! IOError`
- `io.Reader.read_to_str`: `fn read_to_str(mut self) -> str ! IOError`
- `io.Reader.read`: `fn read(mut self, buffer: mut List[u8], max: int) -> int ! IOError`
- `io.Reader`: `pub trait Reader`
- `io.Stderr`: `pub struct Stderr {}`
- `io.Stdin`: `pub struct Stdin { }`
- `io.Stdout`: `pub struct Stdout {}`
- `io.Writer.flush`: `fn flush(mut self) ! IOError`
- `io.Writer.write_all`: `fn write_all(mut self, data: Slice[u8]) ! IOError`
- `io.Writer.write_str`: `fn write_str(mut self, text: str) ! IOError`
- `io.Writer.write`: `fn write(mut self, data: Slice[u8]) -> int ! IOError`
- `io.Writer`: `pub trait Writer`
- `io.copy_stream`: `pub fn copy_stream[R: Reader, W: Writer](reader: mut R, writer: mut W) -> int ! IOError`
- `io.stderr`: `pub fn stderr() -> Stderr`
- `io.stdin`: `pub fn stdin() -> Stdin`
- `io.stdout`: `pub fn stdout() -> Stdout`

## iter

- `iter.Enumerated`: `pub struct Enumerated[I, T] { }`
- `iter.Filtered`: `pub struct Filtered[I, T] { }`
- `iter.Mapped`: `pub struct Mapped[I, T, U] { }`
- `iter.SliceIter`: `pub struct SliceIter[T] { }`
- `iter.Taken`: `pub struct Taken[I, T] { }`
- `iter.Zipped`: `pub struct Zipped[I, J, T, U] { }`

## json

- `json.Json.as_bool`: `pub fn as_bool(self) -> Option[bool]`
- `json.Json.as_float`: `pub fn as_float(self) -> Option[f64]`
- `json.Json.as_int`: `pub fn as_int(self) -> Option[int]`
- `json.Json.as_str`: `pub fn as_str(self) -> Option[str]`
- `json.Json.at`: `pub fn at[K: JsonKey](self, key: K) -> ref(self) Option[ref Json]`
- `json.JsonError`: `@lang(json_error) pub enum JsonError { @display("json {path}: {message}") Field(path: str, message: str); @display("json {line}:{column}: {message}") Syntax(line: int, column: int, message: str); @display("json {line}:{column}: nesting exceeds depth limit {limit}") Depth(line: int, column: int, limit: int); @display("json: input of {size} bytes exceeds size limit {limit}") Size(limit: int, size: int); }`
- `json.JsonKey.json_in`: `fn json_in(self, value: Json) -> ref(value) Option[ref Json]`
- `json.JsonKey`: `pub trait JsonKey`
- `json.JsonLimits`: `pub struct JsonLimits { pub depth: int = 128; pub bytes: int = 67108864; }`
- `json.Json`: `@lang(json) pub enum Json { Null; Bool(value: bool); Number(value: str); String(value: str); Array(items: List[Json]); Object(fields: Map[str, Json]); }`
- `json.decode`: `pub fn decode[T: Decode](text: str) -> T ! JsonError`
- `json.encode`: `pub fn encode[T: Encode](value: T) -> str`
- `json.parse_with`: `pub fn parse_with(text: str, limits: JsonLimits) -> Json ! JsonError`
- `json.parse`: `pub fn parse(text: str) -> Json ! JsonError`

## list

- `List.at_mut`: `pub fn at_mut(mut self, index: int) -> Option[mut ref T]`
- `List.at`: `@noalloc pub fn at(self, index: int) -> Option[ref T]`
- `List.capacity`: `@noalloc pub fn capacity(self) -> int`
- `List.clear`: `pub fn clear(mut self)`
- `List.extend`: `pub fn extend(mut self, other: own List[T])`
- `List.filled`: `pub fn filled(count: int, value: T) -> List[T]`
- `List.insert`: `pub fn insert(mut self, index: int, value: own T)`
- `List.is_empty`: `@noalloc pub fn is_empty(self) -> bool`
- `List.len`: `@noalloc pub fn len(self) -> int`
- `List.pop`: `pub fn pop(mut self) -> Option[T]`
- `List.push`: `pub fn push(mut self, value: own T)`
- `List.remove`: `pub fn remove(mut self, index: int) -> T`
- `List.reserve`: `pub fn reserve(mut self, count: int)`
- `List.set`: `pub fn set(mut self, index: int, value: own T)`
- `List.take`: `pub fn take(mut self) -> List[T]`
- `List.with_capacity`: `pub fn with_capacity(count: int) -> List[T]`

## log

- `log.Field.new`: `pub fn new(key: str, value: str) -> Field`
- `log.Field.secret`: `pub fn secret(key: str, value: str) -> Field`
- `log.Field`: `pub struct Field { }`
- `log.Level`: `pub enum Level { Debug; Info; Warn; Error; Off; }`
- `log.debug`: `pub fn debug(message: str, fields: List[Field])`
- `log.enabled`: `pub fn enabled(level: Level) -> bool`
- `log.error`: `pub fn error(message: str, fields: List[Field])`
- `log.info`: `pub fn info(message: str, fields: List[Field])`
- `log.record`: `pub fn record(level: Level, message: str, fields: List[Field])`
- `log.warn`: `pub fn warn(message: str, fields: List[Field])`

## map

- `map.Map.at_mut`: `pub fn at_mut(mut self, key: K) -> ref(self) Option[mut ref V]`
- `map.Map.at_or_insert`: `pub fn at_or_insert(mut self, key: own K, fallback: own V) -> mut ref V`
- `map.Map.at`: `pub fn at(self, key: K) -> ref(self) Option[ref V]`
- `map.Map.clear`: `pub fn clear(mut self)`
- `map.Map.contains`: `pub fn contains(self, key: K) -> bool`
- `map.Map.from`: `pub fn from(pairs: own List[(K, V)]) -> Map[K, V]`
- `map.Map.insert`: `pub fn insert(mut self, key: own K, value: own V) -> Option[V]`
- `map.Map.is_empty`: `@noalloc pub fn is_empty(self) -> bool`
- `map.Map.keys`: `pub fn keys(self) -> SliceIter[K]`
- `map.Map.len`: `@noalloc pub fn len(self) -> int`
- `map.Map.remove`: `pub fn remove(mut self, key: K) -> Option[V]`
- `map.Map.values`: `pub fn values(self) -> SliceIter[V]`
- `map.MapIter`: `pub struct MapIter[K, V] { }`
- `map.Map`: `pub struct Map[K: Hash + Eq, V] { }`
- `map.Set.clear`: `pub fn clear(mut self)`
- `map.Set.contains`: `pub fn contains(self, item: T) -> bool`
- `map.Set.from`: `pub fn from(items: own List[T]) -> Set[T]`
- `map.Set.insert`: `pub fn insert(mut self, item: own T) -> bool`
- `map.Set.is_empty`: `@noalloc pub fn is_empty(self) -> bool`
- `map.Set.len`: `@noalloc pub fn len(self) -> int`
- `map.Set.remove`: `pub fn remove(mut self, item: T) -> bool`
- `map.Set`: `pub struct Set[T: Hash + Eq] { }`

## net

- `net.Conn.close`: `@effects(network) pub fn close(own self) ! NetError`
- `net.Conn.set_read_timeout`: `pub fn set_read_timeout(mut self, timeout: Option[Duration])`
- `net.Conn.set_write_timeout`: `pub fn set_write_timeout(mut self, timeout: Option[Duration])`
- `net.Conn`: `pub struct Conn { }`
- `net.Datagram`: `pub struct Datagram { pub size: int; pub host: str; pub port: int; }`
- `net.Listener.accept`: `@effects(network) pub fn accept(self) -> Conn ! NetError`
- `net.Listener.close`: `@effects(network) pub fn close(own self) ! NetError`
- `net.Listener.port`: `pub fn port(self) -> int`
- `net.Listener`: `pub struct Listener { }`
- `net.NetError`: `pub enum NetError { @display("{operation}: connection refused") Refused(operation: Operation); @display("{operation}: timed out") TimedOut(operation: Operation); @display("{operation}: connection reset") Reset(operation: Operation); @display("{operation}: connection closed") Closed(operation: Operation); @display("resolve {host}: {message}") Dns(host: str, message: str); @display("{operation}: {code}") Os(operation: Operation, code: Errno); @display("{operation}: {message}") Tls(operation: Operation, message: str); }`
- `net.Operation`: `pub enum Operation { @display("connect {address}") Connect(address: str); @display("listen {address}") Listen(address: str); @display("accept") Accept; @display("read") Read; @display("write") Write; @display("close") Close; @display("resolve {host}") Resolve(host: str); @display("tls handshake {peer}") TlsHandshake(peer: str); @display("tls read {peer}") TlsRead(peer: str); @display("tls write {peer}") TlsWrite(peer: str); @display("tls certificate {path}") TlsCertificate(path: str); }`
- `net.UdpSocket.bind`: `@effects(network) pub fn bind(host: str, port: int) -> UdpSocket ! NetError`
- `net.UdpSocket.close`: `@effects(network) pub fn close(own self) ! NetError`
- `net.UdpSocket.port`: `pub fn port(self) -> int`
- `net.UdpSocket.recv_from`: `@effects(network) pub fn recv_from(self, buffer: mut List[u8], max: int) -> Datagram ! NetError`
- `net.UdpSocket.send_to`: `@effects(network) pub fn send_to(self, data: Slice[u8], host: str, port: int) -> int ! NetError`
- `net.UdpSocket.set_read_timeout`: `pub fn set_read_timeout(mut self, timeout: Option[Duration])`
- `net.UdpSocket.set_write_timeout`: `pub fn set_write_timeout(mut self, timeout: Option[Duration])`
- `net.UdpSocket`: `pub struct UdpSocket { }`
- `net.connect_unix`: `@effects(network) pub fn connect_unix(path: str, timeout: Option[Duration]) -> Conn ! NetError`
- `net.connect`: `@effects(network) pub fn connect(host: str, port: int, timeout: Option[Duration]) -> Conn ! NetError`
- `net.listen_unix`: `@effects(network) pub fn listen_unix(path: str) -> Listener ! NetError`
- `net.listen`: `@effects(network) pub fn listen(host: str, port: int) -> Listener ! NetError`
- `net.resolve`: `@effects(network) pub fn resolve(host: str) -> List[str] ! NetError`

## option

- `option.Option.expect`: `pub fn expect(own self, message: str) -> T`
- `option.Option.is_none`: `@noalloc pub fn is_none(self) -> bool`
- `option.Option.is_some`: `@noalloc pub fn is_some(self) -> bool`
- `option.Option.map`: `pub fn map[U](self, f: fn(T) -> U) -> Option[U]`
- `option.Option.ok_or`: `pub fn ok_or[E](self, error: own E) -> Result[T, E]`
- `option.Option.take`: `pub fn take(mut self) -> Option[T]`
- `option.Option.unwrap_or`: `pub fn unwrap_or(own self, fallback: own T) -> T`
- `option.Option`: `@lang(option) pub enum Option[T] { None; Some(value: T); }`

## path

- `path.absolute`: `@effects(fs) pub fn absolute(path: str) -> str ! IOError`
- `path.basename`: `pub fn basename(path: str) -> Option[ref str]`
- `path.extension`: `pub fn extension(path: str) -> Option[ref str]`
- `path.join`: `pub fn join(left: str, right: str) -> str`
- `path.parent`: `pub fn parent(path: str) -> Option[ref str]`
- `path.stem`: `pub fn stem(path: str) -> Option[ref str]`
- `path.strip_prefix`: `pub fn strip_prefix(path: str, base: str) -> ref(path) Option[ref str]`
- `path.to_slash`: `pub fn to_slash(path: str) -> str`

## prelude

- `prelude.Array`: `@lang(array) pub struct Array {}`
- `prelude.Copy`: `@lang(copy) pub trait Copy`
- `prelude.Display.display`: `fn display(self) -> str`
- `prelude.Display`: `@lang(display) pub trait Display`
- `prelude.Drop.drop`: `fn drop(mut self)`
- `prelude.Drop`: `@lang(drop) pub trait Drop`
- `prelude.From.from`: `fn from(value: own E) -> Self`
- `prelude.From`: `@lang(from) pub trait From[E]`
- `prelude.Frozen`: `@lang(frozen) pub trait Frozen`
- `prelude.Independent`: `@lang(independent) pub trait Independent`
- `prelude.Index.index`: `fn index(self, key: K) -> V`
- `prelude.IndexSet.set_index`: `fn set_index(mut self, key: own K, value: own V)`
- `prelude.IndexSet`: `@lang(index_set) pub trait IndexSet[K, V]`
- `prelude.Index`: `@lang(index) pub trait Index[K, V]`
- `prelude.Iterable.iter`: `fn iter(self) -> I`
- `prelude.Iterable`: `@lang(iterable) pub trait Iterable[I]`
- `prelude.Iterator.all`: `fn all(mut self, test: fn(T) -> bool) -> bool`
- `prelude.Iterator.any`: `fn any(mut self, test: fn(T) -> bool) -> bool`
- `prelude.Iterator.count`: `fn count(mut self) -> int`
- `prelude.Iterator.enumerate`: `fn enumerate(own self) -> Enumerated[Self, T]`
- `prelude.Iterator.filter`: `fn filter(own self, keep: own (fn(T) -> bool)) -> Filtered[Self, T]`
- `prelude.Iterator.find`: `fn find(mut self, test: fn(T) -> bool) -> ref(self) Option[T]`
- `prelude.Iterator.fold`: `fn fold[A](mut self, initial: own A, f: fn(A, T) -> A) -> A`
- `prelude.Iterator.join`: `fn join(mut self, separator: str) -> str`
- `prelude.Iterator.map`: `fn map[U](own self, f: own (fn(T) -> U)) -> Mapped[Self, T, U]`
- `prelude.Iterator.next`: `fn next(mut self) -> Option[T]`
- `prelude.Iterator.position`: `fn position(mut self, test: fn(T) -> bool) -> Option[int]`
- `prelude.Iterator.take`: `fn take(own self, count: int) -> Taken[Self, T]`
- `prelude.Iterator.to_list`: `fn to_list(mut self) -> List[T]`
- `prelude.Iterator.zip`: `fn zip[J: Iterator[U], U](own self, other: own J) -> ref(self, other) Zipped[Self, J, T, U]`
- `prelude.Iterator`: `@lang(iterator) pub trait Iterator[T]`
- `prelude.List`: `@lang(list) pub struct List {}`
- `prelude.Ptr`: `@lang(ptr) pub struct Ptr {}`
- `prelude.Result`: `@lang(result) pub enum Result[T, E] { Ok(value: T); Err(error: E); }`
- `prelude.Send`: `@lang(send) pub trait Send`
- `prelude.Slice`: `@lang(slice) pub struct Slice {}`
- `prelude.Sync`: `@lang(sync) pub trait Sync`
- `prelude.Variants.from_ordinal`: `fn from_ordinal(index: int) -> Option[Self]`
- `prelude.Variants.ordinal`: `fn ordinal(self) -> int`
- `prelude.Variants.variants`: `fn variants() -> List[Self]`
- `prelude.Variants`: `@lang(variants) pub trait Variants`

## process

- `process.ExitStatus.code`: `pub fn code(self) -> Option[int]`
- `process.ExitStatus.success`: `pub fn success(self) -> bool`
- `process.ExitStatus`: `@derive(Eq) pub enum ExitStatus { Exited(code: int); Signaled(signal: int); TimedOut; }`
- `process.Output`: `pub struct Output { pub status: ExitStatus; pub stdout: str; pub stderr: str; }`
- `process.ProcessConfig`: `pub struct ProcessConfig { pub env: List[(str, str)] = []; pub timeout: Option[Duration] = .None; pub dir: Option[str] = .None; }`
- `process.alive`: `@effects(process) pub fn alive(pid: int) -> bool`
- `process.args`: `@effects(process) pub fn args() -> List[str]`
- `process.cwd`: `@effects(process) pub fn cwd() -> str`
- `process.env`: `@effects(process) pub fn env(name: str) -> Option[str]`
- `process.executable`: `@effects(process) pub fn executable() -> str ! IOError`
- `process.exit`: `@effects(process) pub fn exit(code: int) -> Never`
- `process.id`: `@effects(process) pub fn id() -> int`
- `process.output`: `@effects(fs, process) pub fn output(arguments: List[str], config: ProcessConfig) -> Output ! IOError`
- `process.platform`: `pub fn platform() -> Os`
- `process.run`: `@effects(fs, process) pub fn run(arguments: List[str]) -> ExitStatus ! IOError`
- `process.set_env`: `@effects(process) pub fn set_env(name: str, value: str)`
- `process.sysroot`: `@effects(fs, process) pub fn sysroot() -> str`

## regex

- `regex.Match`: `pub struct Match { pub start: int; pub end: int; pub text: str; }`
- `regex.Regex.captures`: `pub fn captures(self, text: str) -> Option[List[str]]`
- `regex.Regex.find_from`: `pub fn find_from(self, text: str, from: int) -> Option[Match]`
- `regex.Regex.find`: `pub fn find(self, text: str) -> Option[Match]`
- `regex.Regex.is_match`: `pub fn is_match(self, text: str) -> bool`
- `regex.Regex.replace_all`: `pub fn replace_all(self, text: str, with: str) -> str`
- `regex.RegexError`: `pub enum RegexError { @display("compile regex at offset {offset}: {message}") BadPattern(offset: int, message: str); }`
- `regex.Regex`: `pub struct Regex { }`
- `regex.compile`: `pub fn compile(pattern: str) -> Regex ! RegexError`

## result

- `Result.err`: `pub fn err(own self) -> Option[E]`
- `Result.expect`: `pub fn expect(own self, message: str) -> T`
- `Result.is_err`: `@noalloc pub fn is_err(self) -> bool`
- `Result.is_ok`: `@noalloc pub fn is_ok(self) -> bool`
- `Result.map_err`: `pub fn map_err[F](own self, f: fn(E) -> F) -> Result[T, F]`
- `Result.map`: `pub fn map[U](own self, f: fn(T) -> U) -> Result[U, E]`
- `Result.ok`: `pub fn ok(own self) -> Option[T]`
- `Result.unwrap_or`: `pub fn unwrap_or(own self, fallback: own T) -> T`

## signal

- `signal.Signal`: `@derive(Eq, Variants) pub enum Signal { @display("interrupt") Interrupt; @display("terminate") Terminate; @display("hangup") Hangup; }`
- `signal.Signals.wait`: `@effects(process, blocking) pub fn wait(self) -> Signal`
- `signal.Signals`: `pub struct Signals { }`
- `signal.notify`: `@effects(process) pub fn notify(signals: List[Signal]) -> Signals ! IOError`

## slice

- `Slice.contains`: `pub fn contains(self, value: T) -> bool`
- `Slice.first`: `@noalloc pub fn first(self) -> Option[ref T]`
- `Slice.is_empty`: `@noalloc pub fn is_empty(self) -> bool`
- `Slice.last`: `@noalloc pub fn last(self) -> Option[ref T]`
- `Slice.len`: `@noalloc pub fn len(self) -> int`
- `Slice.reverse`: `@noalloc pub fn reverse(mut self)`
- `Slice.slice`: `@noalloc pub fn slice(self, start: int, end: int) -> Slice[T]`
- `Slice.sort_by_key`: `pub fn sort_by_key[K](mut self, key: fn(T) -> K)`
- `Slice.sort_by`: `pub fn sort_by(mut self, compare: fn(T, T) -> Ordering)`
- `Slice.sort`: `pub fn sort(mut self)`
- `Slice.swap`: `@noalloc pub fn swap(mut self, first: int, second: int)`
- `Slice.to_list`: `pub fn to_list(self) -> List[T]`

## sqlite

- `sqlite.Bind.bind_code`: `fn bind_code(self, stmt: Stmt, index: int) -> int`
- `sqlite.Bind`: `pub trait Bind`
- `sqlite.Db.changes`: `pub fn changes(self) -> int`
- `sqlite.Db.close`: `@effects(fs) pub fn close(own self) ! SqliteError`
- `sqlite.Db.exec`: `@effects(fs) pub fn exec(self, sql: str) ! SqliteError`
- `sqlite.Db.last_insert_rowid`: `pub fn last_insert_rowid(self) -> int`
- `sqlite.Db.prepare`: `@effects(fs) pub fn prepare(self, sql: str) -> Stmt ! SqliteError`
- `sqlite.Db.transaction`: `@effects(fs) pub fn transaction[T](mut self, body: @effects(fs) fn(Db) -> Result[T, SqliteError]) -> T ! SqliteError`
- `sqlite.Db`: `@not_sync pub struct Db { }`
- `sqlite.Operation`: `pub enum Operation { @display("open {path}") Open(path: str); @display("close") Close; @display("exec") Exec; @display("prepare") Prepare; @display("bind") Bind; @display("step") Step; @display("reset") Reset; }`
- `sqlite.SqliteError`: `pub enum SqliteError { @display("{operation}: {message}") Sqlite(operation: Operation, code: int, message: str); }`
- `sqlite.Stmt.bind`: `pub fn bind[T: Bind](mut self, index: int, value: T) ! SqliteError`
- `sqlite.Stmt.close`: `@effects(fs) pub fn close(own self) ! SqliteError`
- `sqlite.Stmt.column_count`: `pub fn column_count(self) -> int`
- `sqlite.Stmt.column_float`: `pub fn column_float(self, index: int) -> f64`
- `sqlite.Stmt.column_int`: `pub fn column_int(self, index: int) -> int`
- `sqlite.Stmt.column_name`: `pub fn column_name(self, index: int) -> str`
- `sqlite.Stmt.column_null`: `pub fn column_null(self, index: int) -> bool`
- `sqlite.Stmt.column_str`: `pub fn column_str(self, index: int) -> str`
- `sqlite.Stmt.reset`: `@effects(fs) pub fn reset(mut self) ! SqliteError`
- `sqlite.Stmt.step`: `@effects(fs) pub fn step(mut self) -> bool ! SqliteError`
- `sqlite.Stmt`: `@not_sync pub struct Stmt { }`
- `sqlite.open`: `@effects(fs) pub fn open(path: str) -> Db ! SqliteError`

## str

- `str.Builder.finish`: `pub fn finish(own self) -> str`
- `str.Builder.len`: `@noalloc pub fn len(self) -> int`
- `str.Builder.new`: `pub fn new() -> Builder`
- `str.Builder.push_byte`: `pub fn push_byte(mut self, byte: int)`
- `str.Builder.push`: `pub fn push(mut self, text: str)`
- `str.Builder`: `pub struct Builder { }`
- `str.Chars`: `pub struct Chars { }`
- `str.Lines`: `pub struct Lines { }`
- `str.Split`: `pub struct Split { }`
- `str.append`: `pub fn append(mut self, suffix: str)`
- `str.byte`: `@noalloc pub fn byte(self, index: int) -> u8`
- `str.bytes`: `@noalloc pub fn bytes(self) -> Slice[u8]`
- `str.chars`: `@noalloc pub fn chars(self) -> Chars`
- `str.contains`: `@noalloc pub fn contains(self, needle: str) -> bool`
- `str.ends_with`: `pub fn ends_with(self, suffix: str) -> bool`
- `str.find_from`: `@noalloc pub fn find_from(self, needle: str, start: int) -> Option[int]`
- `str.find`: `@noalloc pub fn find(self, needle: str) -> Option[int]`
- `str.is_empty`: `@noalloc pub fn is_empty(self) -> bool`
- `str.join`: `pub fn join(self, parts: Slice[str]) -> str`
- `str.len`: `@noalloc pub fn len(self) -> int`
- `str.lines`: `@noalloc pub fn lines(self) -> Lines`
- `str.lower`: `pub fn lower(self) -> str`
- `str.quote`: `pub fn quote(self) -> str`
- `str.repeat`: `pub fn repeat(self, count: int) -> str`
- `str.replace`: `pub fn replace(self, before: str, after: str) -> str`
- `str.rfind`: `@noalloc pub fn rfind(self, needle: str) -> Option[int]`
- `str.slice`: `pub fn slice(self, start: int, end: int) -> ref str`
- `str.split_once`: `pub fn split_once(self, separator: str) -> Option[(str, str)]`
- `str.split_whitespace`: `pub fn split_whitespace(self) -> Split`
- `str.split`: `pub fn split(self, separator: str) -> ref(self, separator) Split`
- `str.starts_with`: `pub fn starts_with(self, prefix: str) -> bool`
- `str.to_bytes`: `pub fn to_bytes(self) -> List[u8]`
- `str.to_f32`: `pub fn to_f32(self) -> Option[f32]`
- `str.to_float`: `pub fn to_float(self) -> Option[f64]`
- `str.to_int`: `pub fn to_int(self) -> Option[int]`
- `str.to_str`: `pub fn to_str(self) -> str`
- `str.trim_end`: `pub fn trim_end(self) -> ref str`
- `str.trim_start`: `pub fn trim_start(self) -> ref str`
- `str.trim`: `pub fn trim(self) -> ref str`
- `str.upper`: `pub fn upper(self) -> str`

## sync

- `sync.Guard.value`: `pub fn value(mut self) -> mut ref T`
- `sync.Guard`: `@not_send @not_sync pub struct Guard[T] { }`
- `sync.Mutex.lock`: `pub fn lock(self) -> Guard[T]`
- `sync.Mutex.new`: `pub fn new(value: own T) -> Mutex[T]`
- `sync.Mutex.share`: `pub fn share(self) -> Mutex[T]`
- `sync.Mutex`: `@sync @handle pub struct Mutex[T] { }`
- `sync.ReadGuard.value`: `pub fn value(self) -> ref T`
- `sync.ReadGuard`: `@not_send @not_sync pub struct ReadGuard[T] { }`
- `sync.RwLock.lock`: `pub fn lock(self) -> WriteGuard[T]`
- `sync.RwLock.new`: `pub fn new(value: own T) -> RwLock[T]`
- `sync.RwLock.read`: `pub fn read(self) -> ReadGuard[T]`
- `sync.RwLock.share`: `pub fn share(self) -> RwLock[T]`
- `sync.RwLock`: `@sync @handle pub struct RwLock[T] { }`
- `sync.Shared.new`: `pub fn new(value: own T) -> Shared[T]`
- `sync.Shared.share`: `pub fn share(self) -> Shared[T]`
- `sync.Shared.value`: `pub fn value(self) -> ref T`
- `sync.Shared`: `@sync @frozen pub struct Shared[T] { }`
- `sync.WriteGuard.value`: `pub fn value(mut self) -> mut ref T`
- `sync.WriteGuard`: `@not_send @not_sync pub struct WriteGuard[T] { }`

## task

- `task.Handle.done`: `pub fn done(self) -> bool`
- `task.Handle.wait`: `@effects(blocking) pub fn wait(own self) -> T`
- `task.Handle`: `@handle pub struct Handle[T] { }`
- `task.Scope.cancel`: `pub fn cancel(self)`
- `task.Scope.join`: `@effects(blocking) pub fn join(self)`
- `task.Scope.new`: `pub fn new() -> Scope`
- `task.Scope.spawn`: `@send @effects(fs, network, process, blocking, clock, random, unsafe) pub fn spawn[T: Send](self, work: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn() -> T) -> Handle[T]`
- `task.Scope.token`: `pub fn token(self) -> Token`
- `task.Scope.with_workers`: `pub fn with_workers(workers: int) -> Scope`
- `task.Scope`: `@sync @handle pub struct Scope { }`
- `task.Token.cancel`: `pub fn cancel(self)`
- `task.Token.cancelled`: `pub fn cancelled(self) -> bool`
- `task.Token.new`: `pub fn new() -> Token`
- `task.Token.share`: `pub fn share(self) -> Token`
- `task.Token`: `@sync @handle pub struct Token { }`
- `task.race`: `@send @effects(fs, network, process, blocking, clock, random, unsafe) pub fn race[T: Send](left: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn(Token) -> T, right: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn(Token) -> T) -> T`
- `task.scope`: `@effects(fs, network, process, blocking, clock, random, unsafe) pub fn scope(body: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn(Scope))`
- `task.with_workers`: `@effects(fs, network, process, blocking, clock, random, unsafe) pub fn with_workers(workers: int, body: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn(Scope))`

## term

- `term.Color`: `@derive(Eq) pub enum Color { Black; Red; Green; Yellow; Blue; Magenta; Cyan; White; }`
- `term.Size`: `pub struct Size { pub columns: int; pub rows: int; }`
- `term.Stream`: `@derive(Eq) pub enum Stream { Stdin; Stdout; Stderr; }`
- `term.bold`: `pub fn bold(text: str) -> str`
- `term.colors_enabled`: `@effects(process) pub fn colors_enabled(stream: Stream) -> bool`
- `term.is_terminal`: `pub fn is_terminal(stream: Stream) -> bool`
- `term.paint`: `pub fn paint(text: str, color: Color) -> str`
- `term.size`: `pub fn size(stream: Stream) -> Option[Size]`

## thread

- `thread.AtomicInt.add`: `pub fn add(self, delta: int) -> int`
- `thread.AtomicInt.compare_exchange`: `pub fn compare_exchange(self, expected: int, desired: int) -> bool`
- `thread.AtomicInt.load`: `pub fn load(self) -> int`
- `thread.AtomicInt.new`: `pub fn new(value: int) -> AtomicInt`
- `thread.AtomicInt.share`: `pub fn share(self) -> AtomicInt`
- `thread.AtomicInt.store`: `pub fn store(self, value: int)`
- `thread.AtomicInt`: `@sync @handle pub struct AtomicInt { }`
- `thread.Channel.bounded`: `pub fn bounded(capacity: int) -> Channel[T]`
- `thread.Channel.close`: `pub fn close(self)`
- `thread.Channel.new`: `pub fn new() -> Channel[T]`
- `thread.Channel.recv`: `pub fn recv(self) -> Option[T]`
- `thread.Channel.send`: `pub fn send(self, value: own T)`
- `thread.Channel.share`: `pub fn share(self) -> Channel[T]`
- `thread.Channel`: `@sync @handle pub struct Channel[T] { }`
- `thread.Thread.join`: `pub fn join(own self)`
- `thread.Thread`: `@handle pub struct Thread { }`
- `thread.spawn`: `@send pub fn spawn(task: own once @effects(fs, network, process, blocking, clock, random, unsafe) fn()) -> Thread`

## time

- `time.Duration.as_millis`: `pub fn as_millis(self) -> int`
- `time.Duration.as_seconds`: `pub fn as_seconds(self) -> int`
- `time.Duration.millis`: `pub fn millis(count: int) -> Duration`
- `time.Duration.seconds`: `pub fn seconds(count: int) -> Duration`
- `time.Duration`: `pub struct Duration { }`
- `time.Instant.elapsed`: `@effects(clock) pub fn elapsed(self) -> Duration`
- `time.Instant`: `pub struct Instant { }`
- `time.SystemTime.from_unix_seconds`: `pub fn from_unix_seconds(seconds: int) -> SystemTime`
- `time.SystemTime.unix_millis`: `pub fn unix_millis(self) -> int`
- `time.SystemTime.unix_seconds`: `pub fn unix_seconds(self) -> int`
- `time.SystemTime`: `pub struct SystemTime { }`
- `time.now`: `@effects(clock) pub fn now() -> Instant`
- `time.sleep`: `@effects(blocking) pub fn sleep(duration: Duration)`
- `time.system_now`: `@effects(clock) pub fn system_now() -> SystemTime`

## tls

- `tls.Tls.close`: `pub fn close(own self) ! NetError`
- `tls.TlsConfig`: `pub struct TlsConfig { pub roots: Option[str] = .None; pub timeout: Option[Duration] = .None; }`
- `tls.TlsServerConfig`: `pub struct TlsServerConfig { pub certificate: str; pub key: str; pub timeout: Option[Duration] = .None; }`
- `tls.Tls`: `pub struct Tls { }`
- `tls.accept`: `@effects(fs, random) pub fn accept(conn: own Conn, config: TlsServerConfig) -> Tls ! NetError`
- `tls.connect`: `@effects(fs, clock, random) pub fn connect(conn: own Conn, host: str, config: TlsConfig) -> Tls ! NetError`

## toml

- `toml.Toml.as_bool`: `pub fn as_bool(self) -> Option[bool]`
- `toml.Toml.as_float`: `pub fn as_float(self) -> Option[f64]`
- `toml.Toml.as_int`: `pub fn as_int(self) -> Option[int]`
- `toml.Toml.as_str`: `pub fn as_str(self) -> Option[str]`
- `toml.Toml.at`: `pub fn at[K: TomlKey](self, key: K) -> ref(self) Option[ref Toml]`
- `toml.TomlError`: `pub enum TomlError { @display("toml {path}: {message}") Field(path: str, message: str); @display("toml line {line}: {message}") Syntax(line: int, message: str); @display("toml line {line}: duplicate key {key}") Duplicate(line: int, key: str); }`
- `toml.TomlKey.toml_in`: `fn toml_in(self, value: Toml) -> ref(value) Option[ref Toml]`
- `toml.TomlKey`: `pub trait TomlKey`
- `toml.Toml`: `pub enum Toml { String(value: str); Integer(value: int); Float(value: f64); Boolean(value: bool); Array(items: List[Toml]); Table(fields: Map[str, Toml]); }`
- `toml.decode`: `pub fn decode[T: Decode](text: str) -> T ! TomlError`
- `toml.parse`: `pub fn parse(text: str) -> Toml ! TomlError`

## uint

- `u16.count_ones`: `@noalloc pub fn count_ones(self) -> int`
- `u16.leading_zeros`: `@noalloc pub fn leading_zeros(self) -> int`
- `u16.swap_bytes`: `@noalloc pub fn swap_bytes(self) -> u16`
- `u16.trailing_zeros`: `@noalloc pub fn trailing_zeros(self) -> int`
- `u16.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: u16) -> u16`
- `u16.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: u16) -> u16`
- `u16.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: u16) -> u16`
- `u32.count_ones`: `@noalloc pub fn count_ones(self) -> int`
- `u32.leading_zeros`: `@noalloc pub fn leading_zeros(self) -> int`
- `u32.rotate_left`: `@noalloc pub fn rotate_left(self, count: int) -> u32`
- `u32.rotate_right`: `@noalloc pub fn rotate_right(self, count: int) -> u32`
- `u32.swap_bytes`: `@noalloc pub fn swap_bytes(self) -> u32`
- `u32.trailing_zeros`: `@noalloc pub fn trailing_zeros(self) -> int`
- `u32.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: u32) -> u32`
- `u32.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: u32) -> u32`
- `u32.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: u32) -> u32`
- `u64.count_ones`: `@noalloc pub fn count_ones(self) -> int`
- `u64.leading_zeros`: `@noalloc pub fn leading_zeros(self) -> int`
- `u64.rotate_left`: `@noalloc pub fn rotate_left(self, count: int) -> u64`
- `u64.rotate_right`: `@noalloc pub fn rotate_right(self, count: int) -> u64`
- `u64.swap_bytes`: `@noalloc pub fn swap_bytes(self) -> u64`
- `u64.trailing_zeros`: `@noalloc pub fn trailing_zeros(self) -> int`
- `u64.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: u64) -> u64`
- `u64.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: u64) -> u64`
- `u64.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: u64) -> u64`
- `u8.count_ones`: `@noalloc pub fn count_ones(self) -> int`
- `u8.hex_value`: `@noalloc pub fn hex_value(self) -> Option[int]`
- `u8.is_ascii_alphanumeric`: `@noalloc pub fn is_ascii_alphanumeric(self) -> bool`
- `u8.is_ascii_digit`: `@noalloc pub fn is_ascii_digit(self) -> bool`
- `u8.is_ascii_whitespace`: `@noalloc pub fn is_ascii_whitespace(self) -> bool`
- `u8.leading_zeros`: `@noalloc pub fn leading_zeros(self) -> int`
- `u8.trailing_zeros`: `@noalloc pub fn trailing_zeros(self) -> int`
- `u8.wrapping_add`: `@noalloc pub fn wrapping_add(self, other: u8) -> u8`
- `u8.wrapping_mul`: `@noalloc pub fn wrapping_mul(self, other: u8) -> u8`
- `u8.wrapping_sub`: `@noalloc pub fn wrapping_sub(self, other: u8) -> u8`

## url

- `url.Url.target`: `pub fn target(self) -> str`
- `url.UrlError`: `pub enum UrlError { @display("parse url {text}: {message}") Invalid(text: str, message: str); @display("decode url {text}: invalid escape at offset {offset}") Escape(text: str, offset: int); @display("decode url {text}: {error}") Utf8(text: str, error: Utf8Error); }`
- `url.Url`: `pub struct Url { pub scheme: str; pub host: str; pub port: int; pub path: str; pub query: Option[str]; }`
- `url.decode`: `pub fn decode(component: str) -> str ! UrlError`
- `url.encode`: `pub fn encode(component: str) -> str`
- `url.parse`: `pub fn parse(text: str) -> Url ! UrlError`

## utf8

- `utf8.Utf8Error`: `pub enum Utf8Error { @display("decode utf-8: invalid byte sequence at offset {offset}") Invalid(offset: int); }`
- `utf8.char_width`: `pub fn char_width(data: Slice[u8], index: int) -> Option[int]`
- `utf8.decode_lossy`: `pub fn decode_lossy(data: Slice[u8]) -> str`
- `utf8.decode`: `pub fn decode(data: Slice[u8]) -> str ! Utf8Error`
- `utf8.encode`: `pub fn encode(code: int) -> Option[str]`
