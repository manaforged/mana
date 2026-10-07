# Errors

In Mana, a function that can fail says so in its signature, and the
caller handles the failure or passes it on. There are no exceptions, so
you can see every way a call can go wrong by reading its signature. In
this chapter you'll build a loader for a small settings file:

```text
# limits
workers = 8
timeout = 30
```

```mana
import fs;
import io.{IOError};
import process;

enum ConfigError {
    @display("line {line}: expected key = value")
    Syntax(line: int);
    @display("line {line}: {key} must be a number")
    Number(line: int, key: str);
}

struct Setting {
    key: str;
    value: int;
}

fn parse_line(text: str, line: int) -> Setting ! ConfigError {
    guard .Some(pair) = text.split_once("=") else {
        return .Err(.Syntax(line = line));
    }
    let key = pair.0.trim().to_str();
    guard .Some(value) = pair.1.trim().to_int() else {
        return .Err(.Number(line = line, key = key));
    }
    return Setting(key = key, value = value);
}

@effects(fs)
fn load(path: str) -> List[Setting] ! IOError | ConfigError {
    let text = fs.read_str(path)?;
    var settings: List[Setting] = [];
    var line = 0;
    for row in text.lines() {
        line += 1;
        if row.trim() == "" || row.starts_with("#") {
            continue;
        }
        settings.push(parse_line(row, line)?);
    }
    return settings;
}

@effects(fs, process)
fn main() {
    let args = process.args();
    let path = args.at(1) ?? "limits.conf";
    match load(path) {
        .Ok(settings) => {
            for setting in settings {
                print(f"{setting.key} = {setting.value}");
            }
        },
        .Err(error) => {
            eprint(f"{path}: {error}");
            process.exit(1);
        },
    }
}
```

```text
$ mana build config.mana -o config
$ ./config
workers = 8
timeout = 30
$ ./config bad.conf
bad.conf: line 2: timeout must be a number
$ ./config missing.conf
missing.conf: not found: missing.conf
```

`@effects(fs)` declares filesystem calls. A caller includes the effects
of the functions it calls, so `main` declares both `fs` and `process`.
Error sets describe failures separately.

## Error sets

`-> Setting ! ConfigError` means the function returns a `Setting` or
fails with a `ConfigError`.

An error type is an enum that can display itself. You give it text in
one of two ways:

- Put `@display` on each variant, with the variant's fields in braces.
- Write `@derive(Display)` on the enum to print the variant and its
  fields as they are.

`f"{error}"` uses that text.

A function can fail in more than one way. `load` lists both sets:
`! IOError | ConfigError`.

A failing function returns `.Err(value)`. A successful one returns its
value directly.

## Passing errors on with `?`

`fs.read_str(path)?` gives you the text, or returns the error from
`load` right away. `?` works when the caller's error set includes the callee's
error, as `IOError | ConfigError` includes `IOError`.

## Handling errors with `match`

When you call a failing function, you get a `Result`. A `match` on
`.Ok` and `.Err` handles both cases. Here `main` prints the error and
exits with status 1.

## Defaults with `??`

`args.at(1)` returns an `Option[ref str]`: `.Some(value)` or `.None`.
`args.at(1) ?? "limits.conf"` gives the value, or the fallback when it
is `.None`.

`??` also works on a `Result`. The fallback can stop the program:

```mana
fn main() {
    let port = "8080".to_int() ?? panic("port must be a number");
    print(f"port {port}");
}
```

`??` works when the left side holds a value. For a call that returns
only success or an error, such as `fs.remove(path)`, use `?`, `match`, or
`.expect("message")`, which panics with the message on an error.

Write parentheses when you combine `??` with a comparison, `&&`, `||`,
or another `??`: `(name ?? "") == "admin"`, and
`first ?? (second ?? "none")`. Without them the compiler stops with
`E_PARSE`.

`guard .Some(pair) = ... else { ... }` binds `pair` when the value
matches and runs the `else` block otherwise. The `else` block must leave
the function, loop, or block.

## Panics

`panic("message")` stops the program with the message, its location, and
a backtrace. Use it for bugs, and use errors for input that can be
wrong. Indexing
past the end of a list and dividing by zero also panic.

Next: [A command-line tool](04-cli.md).
