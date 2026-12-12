# A web service

In this chapter you'll build a JSON API for notes. It stores the notes
in SQLite, serves them over HTTP, and shuts down cleanly on Ctrl+C or
`SIGTERM`. Everything it uses comes with the standard library. Here's
what the service answers:

| Request | Result |
| --- | --- |
| `GET /notes` | `200` and a JSON list of notes |
| `POST /notes` with `{"text": "..."}` | `201` and the new note |
| Invalid JSON | `400` and an error message |
| Any other method | `405` |

```mana
import http;
import http.{Request, Response, ServerConfig, Status};
import json;
import process;
import signal;
import signal.{Signal};
import sqlite;
import sqlite.{Db, SqliteError};
import thread;

const DATABASE: str = "notes.db";

@derive(Decode)
struct NewNote {
    text: str;
}

@derive(Encode)
struct Note {
    id: int;
    text: str;
}

@effects(fs)
fn open() -> Db ! SqliteError {
    let db = sqlite.open(DATABASE)?;
    db.exec("CREATE TABLE IF NOT EXISTS notes (id INTEGER PRIMARY KEY, text TEXT NOT NULL)")?;
    return db;
}

@effects(fs)
fn list_notes() -> List[Note] ! SqliteError {
    let db = open()?;
    var query = db.prepare("SELECT id, text FROM notes ORDER BY id")?;
    var notes: List[Note] = [];
    while query.step()? {
        notes.push(Note(id = query.column_int(0), text = query.column_str(1)));
    }
    return notes;
}

@effects(fs)
fn add_note(text: str) -> Note ! SqliteError {
    let db = open()?;
    var insert = db.prepare("INSERT INTO notes (text) VALUES (?)")?;
    insert.bind(1, text)?;
    insert.step()?;
    return Note(id = db.last_insert_rowid(), text = copy(text));
}

fn failure(code: int, message: str) -> Response {
    return Response.json(Status(code = code), f"{{\"error\":{message.quote()}}}");
}

@effects(fs)
fn create(request: Request) -> Response {
    let body = request.body_str() ?? "";
    match json.decode[NewNote](body) {
        .Ok(input) => {
            match add_note(input.text) {
                .Ok(note) => return Response.json(Status(code = 201), json.encode(note)),
                .Err(error) => return failure(500, f"{error}"),
            }
        },
        .Err(error) => return failure(400, f"{error}"),
    }
}

@effects(fs)
fn route(request: Request) -> Response {
    let path = request.path() ?? "";
    if path != "/notes" {
        return failure(404, "not found");
    }
    match request.method {
        .Get => {
            match list_notes() {
                .Ok(notes) => return Response.json(Status(code = 200), json.encode(notes)),
                .Err(error) => return failure(500, f"{error}"),
            }
        },
        .Post => return create(request),
        _ => return failure(405, "method not allowed"),
    }
}

@effects(fs, network, process, blocking, random)
fn main() {
    let port = (process.env("PORT") ?? "8080").to_int() ?? 8080;
    let signals = signal.notify([Signal.Interrupt, Signal.Terminate]) ?? panic("no signals");
    let server = http.listen("127.0.0.1", port) ?? panic("cannot listen");
    let handle = server.shutdown_handle();
    let watcher = thread.spawn(once fn() {
        let received = signals.wait();
        eprint(f"{received}: shutting down");
        handle.shutdown();
    });
    eprint(f"listening on http://127.0.0.1:{server.port()}");
    match server.serve(route, ServerConfig(workers = 4)) {
        .Ok => {},
        .Err(error) => eprint(f"serve: {error}"),
    }
    watcher.join();
}
```

Run it, then send it requests from another terminal:

```text
$ mana build notes_api.mana -o notes_api
$ ./notes_api
listening on http://127.0.0.1:8080
```

```text
$ curl -s -X POST -d '{"text":"buy milk"}' http://127.0.0.1:8080/notes
{"id":1,"text":"buy milk"}
$ curl -s http://127.0.0.1:8080/notes
[{"id":1,"text":"buy milk"}]
$ curl -s -X POST -d '{"txt":1}' http://127.0.0.1:8080/notes
{"error":"json text: missing field"}
```

Now press Ctrl+C in the server terminal. The server finishes the
requests in progress and exits:

```text
interrupt: shutting down
```

## The server

The server takes three calls to set up:

- `http.listen(host, port)` binds the socket.
- `server.serve(handler, config)` accepts connections until the server
  shuts down.
- Each worker thread calls the handler, a function from `Request` to
  `Response`.

The server keeps connections alive and reads chunked request bodies. It
compresses responses with gzip when the client accepts it.

You tune it with `ServerConfig`, which sets:

- the worker count
- the read timeout
- the largest accepted body
- `max_requests`, which stops the server after that many requests

The server answers `HEAD` with the headers of the matching `GET` and no
body. Your handler can treat `HEAD` like `GET`. To skip reading a large
file for `HEAD`, return an empty body and set `content-length` yourself.

`Response.json`, `Response.plain`, and `Response.new` build a response
from a status and a body. To send a body in parts, pass
`Response.stream` a channel of chunks and the thread that fills it.

## Graceful shutdown

`signal.notify([...])` catches the listed signals. After that,
`signals.wait()` returns the next one instead of ending the process.

On Windows, console events arrive as these signals:

| Event | Signal |
| --- | --- |
| Ctrl+C or Ctrl+Break | `Interrupt` |
| Closing the console | `Hangup` |
| Logoff or system shutdown | `Terminate` |

`server.shutdown_handle()` returns a handle that another thread can use.
`handle.shutdown()` stops `serve` from accepting new connections. `serve`
then waits for its workers and returns.

## Logging

`log.info(message, fields)` writes one line to standard error, like
`INFO request method=GET path=/notes status=200`. `log.debug`,
`log.warn`, and `log.error` work the same way.

- `MANA_LOG` sets the lowest level written: `debug`, `info` (the
  default), `warn`, `error`, or `off`.
- A field value with a space, `=`, a quote, or a control character is
  quoted and escaped, so a value from a request can't forge another log
  line. The message itself is written as is, so don't put request data
  in it.
- `Field.secret(key, value)` writes `***` instead of the value.

## HTTPS

To serve HTTPS, call `http.listen_tls(host, port, certificate, key)`
with PEM files. Certificate renewal needs no restart:

- The server reads both files for each new connection. A renewed
  certificate takes effect without a restart.
- Write new files under temporary names, then rename them into place.
  That way no handshake reads a new certificate with an old key.

For the client side, you call `http.get`, `http.post`, and
`http.send`. They verify server certificates with the operating
system's trust store.

## A client in Mana

You can talk to the service from Mana too. This program sends the same
requests as the `curl` commands above:

```mana
import http;
import http.{ClientConfig, HttpError, Method, Request};
import process;

@effects(fs, network, clock, random)
fn show(method: Method, url: str, body: str) ! HttpError {
    let request = Request(method = method, url = url, body = body.bytes().to_list());
    let response = http.send(request, ClientConfig())?;
    print(f"{response.status.code} {response.body_str() ?? "?"}");
    return .Ok;
}

@effects(fs, network, process, clock, random)
fn main() ! HttpError {
    let base = "http://127.0.0.1:" + (process.env("PORT") ?? "8080") + "/notes";
    show(.Post, base, "{\"text\":\"buy milk\"}")?;
    show(.Get, base, "")?;
    show(.Delete, base, "")?;
    return .Ok;
}
```

```text
201 {"id":2,"text":"buy milk"}
200 [{"id":1,"text":"buy milk"},{"id":2,"text":"buy milk"}]
405 {"error":"method not allowed"}
```

Next: [Packages and tests](08-packages.md).
