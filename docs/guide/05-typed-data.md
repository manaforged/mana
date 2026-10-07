# Typed data

Most programs read settings and exchange data as JSON and TOML. Mana
decodes both formats straight into your structs, and when a field
doesn't fit, it tells you the path to that field.

In this chapter you'll build an inventory tool. It reads
`settings.toml`:

```toml
store = "Corner shop"
```

and `items.json`:

```json
[{"name":"pen","count":10,"price":1.5},
 {"name":"book","count":2,"price":12.0,"tags":["paper"]}]
```

```mana
import fs;
import io.{IOError};
import json;
import json.{JsonError};
import toml;
import toml.{TomlError};

@derive(Decode)
struct Settings {
    store: str;
    currency: str = "EUR";
}

@derive(Decode, Encode)
struct Item {
    name: str;
    count: int;
    price: f64;
    tags: List[str] = [];
    note: Option[str];
}

fn total(items: List[Item]) -> f64 {
    var sum = 0.0;
    for item in items {
        sum += item.price * f64(item.count);
    }
    return sum;
}

@effects(fs)
fn run() ! IOError | JsonError | TomlError {
    let settings = toml.decode[Settings](fs.read_str("settings.toml")?)?;
    var items = json.decode[List[Item]](fs.read_str("items.json")?)?;
    print(f"{settings.store}: {items.len()} items, {total(items)} {settings.currency}");
    items.push(Item(name = "lamp", count = 1, price = 30.0, note = .Some("new")));
    fs.write_str("items.json", json.encode(items))?;
    return .Ok;
}

@effects(fs)
fn main() {
    match run() {
        .Ok => {},
        .Err(error) => eprint(f"inventory: {error}"),
    }
}
```

```text
$ mana run inventory.mana
Corner shop: 2 items, 39 EUR
```

After the run, `items.json` holds three items:

```json
[{"name":"pen","count":10,"price":1.5,"tags":[],"note":null},
 {"name":"book","count":2,"price":12,"tags":["paper"],"note":null},
 {"name":"lamp","count":1,"price":30,"tags":[],"note":"new"}]
```

## Deriving Decode and Encode

- `@derive(Decode)` makes a struct readable from JSON and TOML.
- `@derive(Encode)` makes it writable as JSON.

Importing `json` or `toml` is all you need. The derive finds the traits
without an import of `codec`.

Each field maps to the key with the same name:

- A field with a default, such as `currency` or `tags`, may be missing.
- An `Option` field may be missing or `null`, and decodes to `.None`.
- Any other missing field is an error.
- Nested structs, `List`, `Map[str, T]`, and the integer, float, `bool`,
  and `str` types all decode.

`json.decode[List[Item]](text)` names the target type in brackets.
`json.encode(value)` writes compact JSON.

## Errors name the field

When a value doesn't fit, the error gives you the path to it, so you
can find the bad field right away:

```text
$ echo '[{"name":"pen","count":"ten","price":1.5}]' > items.json
$ mana run inventory.mana
inventory: json $[0].count: expected an integer
```

`toml.decode` reports errors the same way, by key.

## Untyped values

Sometimes you want to walk a document without a struct. For that,
`json.parse(text)` returns a `Json` value, and `toml.parse(text)`
returns a `Toml` value. Both have
`at(key)` to look up a member and `as_str`, `as_int`, `as_float`, and
`as_bool` to read a leaf.

```mana
import json;
import json.{JsonError};

fn main() ! JsonError {
    let doc = json.parse("{\"server\":{\"port\":8080}}")?;
    if let .Some(server) = doc.at("server") {
        if let .Some(port) = server.at("port") {
            print(f"port {port.as_int() ?? 0}");
        }
    }
    return .Ok;
}
```

Next: [Threads](06-threads.md).
