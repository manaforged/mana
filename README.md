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

The full program is section 0 of `docs/surface.md`.

## Commands

| Command | Effect |
| --- | --- |
| `./mana bootstrap` | Assemble the snapshot and the C leaf into `.mana/build/mana` |
| `./mana init NAME` | Create a project: `mana.toml`, `src/`, `tests/accept/` |
| `./mana build file.mana -o out` | Build a program; with no file, the nearest `mana.toml` entry |
| `./mana run file.mana [-- args]` | Build and run; with no file, run the project entry |
| `./mana check file.mana [--json]` | Diagnostics; `W_` codes do not fail |
| `./mana holes file.mana [--json]` | List `todo` holes |
| `./mana inspect file.mana --json` | Syntax, types, bindings, IR, examples, holes |
| `./mana emit file.mana -o out` | Write assembly without linking |
| `./mana fmt file.mana [--check]` | Format files in place; `--check` only reports |
| `./mana test [filter...]` | Run the test cases, or a project's `tests/` |
| `./mana check-style` | Width, indent, file length |
| `./mana snapshot` | Regenerate `bootstrap/mana-<os>-<arch>.s` |
| `./mana verify` | Style, bootstrap, fixpoint, examples, cases |

The full list with every flag is in `docs/repo-map.md`.

## Authority

A parameter is READ unless spelled `write` or `own`. The call spells the
same word on a named value. A temporary can only move, so it passes bare.

```mana
fn rename(user: write User, name: str) { user.name = name; }
fn enqueue(user: own User) { queue.push(own user); }
enqueue(build_user());
```

## Documentation

Each topic has one authority page. When two pages disagree, the page in
this table wins for its topic, and the other page is a defect.

| Topic | Authority |
| --- | --- |
| Why Mana exists | [docs/vision.md](docs/vision.md) |
| Invariants and design rules | [docs/pillars.md](docs/pillars.md) |
| Spelling of everyday code | [docs/surface.md](docs/surface.md) |
| Language rules, one statement each | [docs/spec.md](docs/spec.md) |
| Views, regions, loans | [docs/regions.md](docs/regions.md) |
| Agent queries, identity, transactions | [docs/agents.md](docs/agents.md) |
| Standard library API shape | [docs/api-contract.md](docs/api-contract.md) |
| Versions and compatibility | [docs/versioning.md](docs/versioning.md) |
| Compiler representation | [docs/compiler-model.md](docs/compiler-model.md) |
| Layout, owners, commands, cases | [docs/repo-map.md](docs/repo-map.md) |
| Source style | [docs/style.md](docs/style.md) |
| Current state and evidence | [docs/status.md](docs/status.md) |
| Milestones, gates, order of work | [docs/roadmap.md](docs/roadmap.md) |
| Decisions not yet on a design page | [docs/handoff.md](docs/handoff.md) |

Reading order: vision, pillars, surface, spec, regions, status, roadmap.
Before you change source, read repo-map and style.

## Limits

`mana build` and `mana run` emit native assembly and link with `as` + `ld`;
`cc` is used only for the C runtime leaf (`std/rt/tgen_rt.c`) and the checked-in
assembly snapshot. No profiler, no workspace process, no persistent ids, no
`mana diff`.

## License

MIT
