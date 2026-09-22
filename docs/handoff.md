# Handoff: current state

2026-09-21. Tip: `c3e0fbb` on `main`. `./mana verify` passes 102 cases on
macOS ARM64 and Linux x86-64. `docs/status.md` is current as of this tip.

Landed since the M11 job below: `Map[K, V]` and `Set[T]` in Mana
(`std/map.mana`, `c3e0fbb`), replacing the `map_*`/`set_*` intrinsics and
their C backing; generic-impl method calls (`fbfad8e`); runtime failures
tagged with a static source location (`0060d70`).

Next work: unit 2b, compiler speed. The brief is
`docs/reviews/2026-09-21-resume-brief.md`; the unfinished bisect state
lives on branch `wip/inline-int`. Open review items from `c3e0fbb`: the
`at`-then-`insert` quadratic CoW (19 GB on a 300 KB input, a drop-timing
suspect), name-based `Map`/`Set` interception in construction, indexing,
and `for`, scalar `Option[write ref T]` write-through, and `xor8` at ~70%
of `freq3` self time.

# Handoff: land the AOT backend (M11) — DONE

Done 2026-09-20; evidence and deviations in
`docs/reviews/2026-09-20-m11-aot-landed.md`. The text below is the
pre-landing brief, kept for context.

Date: 2026-09-20. Repository: `manaforged/mana`, private. Branch: `main`.
Tip: `2f89e6c`, 40 commits ahead of origin. **Do not push.** This page is
the entry point for the implementer. The full brief for this job is
`docs/reviews/2026-09-20-aot-handoff.md`; read it right after this page.
The earlier job on this page, landing the locked surface, is done.

## State of the tree

Units 1 to 10 of `docs/implementation-plan.md` landed (`a248210`,
`a0ca7aa`, `3a9554e`, and their predecessors). At the tip `./mana verify`
prints `verification passed` with 101 cases on macOS ARM64 and Linux
x86-64, and the cold-read program `tests/accept/cold_read.mana` is in the
corpus. `docs/status.md` predates the last three commits and undercounts
what exists.

Two build paths share `compiler/driver.mana` `build_native`:

| Path | What runs | Pieces |
| --- | --- | --- |
| `--cxx` | `clang++` on the emitted C++ | `compiler/emitter.mana`, `compiler/cpp_*.mana` |
| default | MNIR image packed around a `mana-rt` stub | `compiler/image*.mana`, `std/vm.c` |

The default path interprets checked IR. Pillar 6 is ahead-of-time native
machine code, no VM; the conflict and the decision are recorded in
`docs/reviews/2026-09-20-vm-vs-pillar6.md`. M11 replaces the pack with
AOT. It does not grow the interpreter.

## What the last implementer left

The session stopped after the runtime leaf. All of it is uncommitted on
this laptop checkout; neither the macOS test host nor the Linux test host has it.

| Artifact | State |
| --- | --- |
| `std/runtime.c` (1121 lines) | LANDED this session: uniform `Val*` ABI (`void mana_x(Val *out, Val *a0, ...)`), 48-byte `Val` (`kind@0, tag@4, i@8, s@16, items@24, n@32, cap@36, ref@40`, static_assert), checked int128 arithmetic, UTF-8 slice checks, single-wrap `IOError` mapping, posix_spawn `run`, plus the ASM-reachable annex (`mana_vmove/str_lit/rec/list/item/fail/bind/pl_local/pl_field/field`) and a `mana_vassign` fixed to write through `V_REF` places. `mana_list_map` calls the `V_FN` code pointer. Compiles clean, arm64. |
| `mana` launcher, one added line | `bootstrap` also compiles `std/runtime.c` to `.mana/build/runtime.o`. |
| `compiler/aot.mana` (324 lines) | STARTED: the arch-dispatch shell, `native` entry, string pool, `slot_of`, `entry_wrapper`. Imports `aot_walk`, `aot_arm64`, `aot_x64`, which do not exist yet, so it cannot compile and nothing imports it. |
| Nothing else | No `aot_walk`/`aot_arm64`/`aot_x64`, no native branch in `build_native`, nothing links `runtime.o`, no evidence logs, no report under `docs/reviews/`. |

`runtime.o` is referenced nowhere and `mana_entry` is undefined: linking
the object fails. The bootstrap has never run with the new launcher line
on any host, so even that line is unexercised.

The earlier defects (dead `strchr` guards, unchecked float read, cast-to-function-pointer
`mana_list_map`) are fixed in the rewrite. `std/vm.c` still exists beside it; retire it
once AOT lands. `./mana check-style` does not scan `.c` files, so neither runtime is
width-checked.

## Manifest (this session)

1. DONE. `std/runtime.c` rewrite as described above; `main` captures argv and
   calls `mana_entry(&r)`.
2. Recon DONE. The contract the emitters must keep:
   - ABI: internal `mana_f<fid>(Val *out, Val *a0, ...)` by `types.functions`
     index; externs call `mana_<spelling>`; `compiler.entry` emits as
     `mana_entry`. Closure IR is real functions: `Closure.body` IS the fid,
     `Invoke.arguments` is captures then call args, callee `V_FN.ref` holds the
     code pointer (`mana_list_map` uses the same 1-arg shape).
   - Frame: slots are binding ids (`Local`/`Bind` names, params at
     `parameters.start + i`); per-function max slot + a small per-node temp pool
     (child j of a node at depth d lives at `d+1+j`); frame zeroed via memset;
     params `vcopy`'d in, `Bind` plain-stores (`mana_vmove`), `Assign` goes
     through `mana_vassign`.
   - `field_off` copied verbatim from `std/vm.c`: unwrap `.View` once, then
     rebase `fi - fields.start` when `fi >= fields.start`. `Coalesce.field` and
     `Construct` `Argument.field` are already relative. `Break`/`Continue` have
     no slots: innermost loop only.
   - vm.c is the shape oracle but has known gaps the C++ reference wins:
     `&&`/`||` short-circuit, defers run at scope exit (static defer stack,
     reverse at block end and on Return/Failure/Break/Continue), pattern
     bindings materialize via `mana_bind` (copies; safe under use-after-move
     checking). Wildcard arm = `variant < 0`, matches unconditionally.
   - Entry epilogue: C++ `mana_display_*` is generated C++, NOT a Mana fid, so
     there is no callable to_str. On main returning `.Err`: exit 1. The suite
     never observes that stderr. `Todo` prints `todo reached` without the C++
     location suffix; accepted.
   - Literals: `text_len`/`text_byte` are importable externs (`std/text.mana`),
     so number literals parse in the emitter with a digit loop. Strings pool as
     `.asciz` + `mana_str_lit(out, label, len)`.
3. NEXT. Write `compiler/aot.mana` (entry, arch pick via `uname -m`, string
   pool), `aot_walk.mana` (op switch), `aot_arm64.mana` + `aot_x64.mana`
   (x20/x21 = frame/out on arm64, r15/r14 on x64; calls load ABI regs from
   frame slots; stack args for params past reg counts).
4. `build_native` native branch writes `<out>.s`, runs `as` + `ld` with
   `.mana/build/runtime.o`; macOS `ld -arch arm64 -l System -syslibroot
   $(xcrun --show-sdk-path) -e _main`; linux needs crt1/crti/crtn +
   `-dynamic-linker` discovered by `fs_exists` probing; MNIR pack retired;
   `--cxx` stays. Root launcher drops the `mana-rt` line once verify agrees.
5. Native hello, PATH-blocked compiler probes, native self-host, then
   `./mana verify` on the macOS test host and the Linux test host, snapshot, commit.

## What the job is

1. `compiler/aot*.mana`: lower checked IR to arm64 Darwin assembly
   first, x86_64 SysV second. One owner, files within style limits, no
   comments. A boxed `Val*` ABI calling `mana_f_<id>` and the runtime
   helpers; locals on the native stack.
2. `compiler/driver.mana` `build_native`: default writes `.s`, runs `as`
   and `ld` with `.mana/build/runtime.o`, and stops packing MNIR. Keep
   `--cxx` as the comparison path. Extend this function; it is the owner.
3. Prove it: build `mana.mana` to machine code with `clang++`, `clang`,
   and `c++` wrapped to exit 127 on `PATH`, run hello under the same
   restriction, rebuild compiler stages with the native compiler and
   match artifacts, then `./mana verify` green on both hosts.

The five criteria and the done-artifact list are in the brief.

## Read in this order

1. `README.md`, `docs/status.md`, `docs/repo-map.md`.
2. `docs/reviews/2026-09-20-aot-handoff.md`: the brief for this job.
3. `docs/reviews/2026-09-20-vm-vs-pillar6.md`: why the pack is not the
   backend.
4. `docs/surface.md`, `docs/regions.md`, `docs/pillars.md` as the
   lowering touches their rules.
5. `compiler/ir.mana` (checked IR), `compiler/driver.mana` (build),
   `std/vm.c` and `std/runtime.c` (runtime leaves).
6. `AGENTS.md`: process rules, commit shape, hosts.

## Rules that decide most questions

- The checked-in bootstrap must compile the compiler. New surface
  spelling needs two commits and two snapshots; AOT emit in existing
  syntax needs one snapshot after it compiles.
- One owner per rule. `build_native` owns build invocation with the root
  `mana` launcher; `ir.mana` owns checked IR; the C++ emitter stays as
  the comparison. Do not add a second emitter or a second build path.
- No comments in source. No tests outside a named case step. Files at or
  under 400 lines and 100 columns for `compiler/*.mana`; `./mana
  check-style` enforces it, but see the `.c` gap above.
- Do not edit `docs/pillars.md` or `docs/surface.md`. Record a conflict
  under `docs/reviews/`.
- Every diagnostic gets a code, a span, and a message naming the
  construct; `mana check --json` emits it.
- Commit only when authorized, one commit per unit, in the shape
  `AGENTS.md` gives. Never push.

## Hazards

- **The interpreter is not the backend.** The packed compiler image ran
  about 304s and was killed (exit 137). Do not retry it as the compiler
  execution model, and do not grow `std/vm.c`.
- **The brief's "uncommitted vm.c patches" are already inside
  `2f89e6c`.** The working tree is clean for `std/vm.c`. Nothing to
  discard there.
- **`runtime.o` dead-ends.** The one launcher line produces an object
  nothing links. Wire it in `build_native`'s native branch or the leaf
  stays decoration.
- **Remote hosts are rsync targets, not clones.** the macOS test host and
  the Linux test host hold copies without `.git` and both predate the last
  session. Sync sources before checking, exclude `.mana` and `.git`, and
  pull `bootstrap/mana.cpp` back after a snapshot.
- **Laptop `.mana/build` is stale.** The compiler binary there predates
  `3a9554e`; rebuild before trusting any local probe, and keep
  interactive work off the laptop.
- **Writes under `tests/` are denied in this workspace.** Ask before
  writing case files the way earlier units did.

## Reporting

Deliver the brief's scratch artifacts: the PATH-blocked self-build log,
the no-cxx hello run, both hosts' `./mana verify` tails with the case
count, the native stage-rebuild comparison, and the exact wrapper
command. A criterion with no log did not happen. Record anything you
could not implement as written under `docs/reviews/`.
