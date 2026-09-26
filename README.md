# Mana

Mana is a native language for the period in which agents write most code.
Its goals and design rule are in [docs/vision.md](docs/vision.md). What
exists today is in [docs/status.md](docs/status.md).

## Requirements

- `cc` as the assembler and linker driver for `./mana bootstrap`
- macOS ARM64 or Linux x86-64 to bootstrap

Windows x86-64 builds and runs the compiler, but it has no bootstrap
snapshot. The per-target toolchain is in
[docs/status.md](docs/status.md), section What exists.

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

`./mana check file.mana` prints diagnostics, and `./mana test` runs the
test cases. The full command list is in
[docs/repo-map.md](docs/repo-map.md), section Commands.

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

The compiler has no profiler, no workspace process, no persistent IDs, and
no `mana diff`.

## License

MIT
