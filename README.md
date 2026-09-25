# Mana

Mana is a native language for the period in which agents write most code.
It aims for the safety and speed of Rust, the ease and build times of Go
and Python, and a standard library and toolchain that cover a complete
application. One rule serves all three: every fact about a declaration is
local to that declaration, so the compiler can answer an agent's questions
exactly. The full statement is [docs/vision.md](docs/vision.md); what
exists today is [docs/status.md](docs/status.md).

## Requirements

- `cc` with C11
- macOS ARM64 or Linux x86-64

## Build

```sh
./mana bootstrap
./mana build mana.mana -o .mana/build/mana
```

The first compiler is the generated snapshot in `bootstrap/`. After that,
Mana builds Mana. Output goes under `.mana/build/`.

## Run

```sh
./mana run examples/stdlib.mana
```

Locked everyday spelling (from `docs/surface.md`):

```mana
import process;

fn main() ! TodoError {
    var tasks: List[Task] = [];
    add(write tasks, "Buy milk", .High);
    complete(write tasks, 0)?;
    print(summary(tasks));
    return .Ok;
}
```

The full program is `tests/diagnostics/cold_read.mana`. Three remaining
diagnostics are named in `docs/reviews/2026-09-19-u10-diagnostics.md`.

## Commands

| Command | Effect |
| --- | --- |
| `./mana bootstrap` | Assemble `bootstrap/mana-<os>-<arch>.s` and `std/rt/tgen_rt.c` into `.mana/build/mana` |
| `./mana init NAME` | Create a project: `mana.toml`, `src/`, `tests/accept/` |
| `./mana build file.mana -o out` | Build a program; with no file, build the nearest `mana.toml` entry |
| `./mana run file.mana [-- args]` | Build and run; with no file, run the project entry |
| `./mana check file.mana [--json]` | Diagnostics; `W_` codes do not fail |
| `./mana holes file.mana [--json]` | List `todo` holes |
| `./mana inspect file.mana --json` | Syntax, types, bindings, IR, examples, holes |
| `./mana emit file.mana -o out` | Write assembly without linking |
| `./mana fmt file.mana [--check]` | Format files in place; `--check` only reports |
| `./mana test [filter...]` | Run the test cases, or a project's `tests/`; flags in `docs/repo-map.md` |
| `./mana check-style` | Width, indent, file length |
| `./mana snapshot` | Regenerate `bootstrap/mana-<os>-<arch>.s` |
| `./mana verify` | Style, bootstrap, fixpoint, examples, cases |

## Authority

A parameter is READ unless spelled `write` or `own`. The call spells the
same word.

```mana
fn rename(user: write User, name: str) { user.name = name; }
fn enqueue(user: own User) { queue.push(own user); }
```

## Limits

`mana build` and `mana run` emit native assembly and link with `as` + `ld`;
`cc` is used only for the C runtime leaf (`std/rt/tgen_rt.c`) and the checked-in
assembly snapshot. No profiler, no workspace process, no persistent ids, no
`mana diff`.

## License

MIT
