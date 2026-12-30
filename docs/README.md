# Documentation

Start here, then open only the page for the task at hand.

## What this project is

A native C++ port of **Hotline Miami** for the Sony PSP, built from the
game's GameMaker: Studio 1.4 project. The port runs the game's translated
code on a new engine written for the PSP, plus a Mac reference build used by
the tests. It is a personal, non-commercial fan project: no sales, no
advertising, no accounts, no telemetry; credits and the legal notice are in
the repository `README.md` and `docs/SOURCES.md`.

The model, in one line: **the source GameMaker project is translated to C++;
the new runtime plays it on the PSP; the Mac build is the reference picture
and state.**

- `runtime/` — the engine: GameMaker event order, instances, rooms,
  collisions, paths, drawing (`gfx_ge.cpp` for the PSP chip, `gfx_soft.cpp`
  for the Mac reference), sound, input, saves, PSP entry point and heap/sleep
  handling.
- `tools/` — the translator (`gml2cpp.py`), converters (`export_pack.py`,
  `export_psp.py`, `sounds.py`, `music.py`, `extract_languages.py`), our
  deliberate changes to the game's code (`project.py`), probes and the PSP
  instruction model (`tools/pspmodel/`).
- `data/gmx/` — the source GameMaker: Studio 1.4 project, from
  `Pi0h1/HotlineMiami.gmx` at commit `d7dc510`.
- `tests/` — the C++ test program (`tests/hm.cpp`), button scripts, picture
  scripts and expected state histories; `check_*.sh` at the repository root
  run the Mac, PPSSPP/PSP and model checks.
- `build/` — ignored generated build output; `build/gen/` is generated C++
  from `data/gmx/` and must not be edited by hand.
- `docs/` — this documentation, the research/measurement history and images.

Generated data (`data/lang/`, `data/pack/`, `data/psp/`, `data/music/`) is
ignored by git; `docs/NEXT.md` is the maintainer's local work queue and is
also ignored and never committed.

The game, its art, music and text belong to their owners. See
`docs/SOURCES.md` and the `README.md` Credits / Permissions & Legal Notice.

## Repository layout

| Path | Contents |
|---|---|
| `runtime/` | The engine. PSP build: `gfx_ge.cpp`; Mac reference: `gfx_soft.cpp`; PSP startup, threads and memory: `psp_main.cpp`. |
| `tools/` | Translator, converters, probes, code generators and `tools/pspmodel/` (instruction-level timing model). |
| `data/gmx/` | GameMaker source project (objects, rooms, scripts, pictures, sounds). |
| `data/replays/` | Reference replay (`metro.hmr`) and test recordings. |
| `tests/` | Mac test program, scripts, `expect/` state histories, helpers. |
| `check_*.sh` | Mac, PPSSPP, PSP-model and long-session checks; see `docs/TESTING.md`. |
| `docs/` | Documentation and the ignored local `docs/NEXT.md`. |
| `spike/` | Early speed/rendering experiments and old results (ignored outputs). |
| `build/` | Generated translation, objects, binaries and logs (ignored). |

## How a build works

1. `tools/gml2cpp.py` reads `data/gmx/` and writes the translated C++ game code
   into `build/gen/`. Our intentional edits to the original code are in
   `tools/project.py`.
2. `tools/export_pack.py` and `tools/export_psp.py` convert pictures, rooms,
   collision masks and language data into compact packs; `tools/sounds.py`
   and `tools/music.py` prepare sound and music data.
3. `./build_mac.sh` builds `build/hm` using the software renderer for the
   reference and tests. `./build_psp.sh` builds `build/psp/HOTLINE/EBOOT.PBP`
   with the PSP `sceGu` renderer, plus `HMBENCH`/`HMPACKED`/`HMBENCH6` test
   variants.
4. `./make_port.command` does the whole conversion, build and test flow on a
   Mac and copies the result to a PSP folder; see `docs/BUILDING.md`.

## Code conventions

- `build/gen/` is generated; change `tools/project.py` or `runtime/`.
- C++ in `runtime/`, `tests/` and `tools/pspmodel/mx.cpp` follows
  `.clang-format`; Python follows `black` (`pyproject.toml`).
- Keep the engine in `runtime/`, tools in `tools/`, tests in `tests/`, docs in
  `docs/`. See `AGENTS.md` for the project rules.

## Checks

```sh
./check_all.sh quick        # build + core Mac/PPSSPP/model checks
./check_all.sh full         # all checks, longer (~7 minutes)
./build_mac.sh              # build/hm
./build_psp.sh              # PSP EBOOT, HMBENCH, HMPACKED, HMBENCH6
./check_pads.sh 6           # 21 button scripts in PPSSPP
SMALL=1 ./check_pads.sh 6   # same with PSP-1000 memory
./check_pictures.sh 5       # Mac vs PSP pictures, 44 rooms
./check_translation.sh data/gmx 2
```

`docs/TESTING.md` explains every check, its inputs and what a pass does and
does not prove. Real-PSP timing, memory and sleep need testing on hardware.

## Pages

| Page | What it covers |
|---|---|
| `docs/TESTING.md` | Checks, configurations, logs and the limits of emulator/model results. |
| `docs/BUILDING.md` | Building on a Mac with `make_port.command`, sources and release steps. |
| `docs/SOURCES.md` | Game credits, source project, third-party tools and permissions. |
| `docs/PLAN.md` | Port plan, phases, design decisions and open questions. |
| `docs/RESULTS.md` | Running history of measurements, audits and verification. |
| `docs/PSP1000.md` | PSP-1000 (24 MB) memory behavior and test notes. |
| `docs/PSPMODEL.md` | How to run and read the PSP instruction model. |
| `docs/NEXT.md` | The maintainer's live work queue (local, git-ignored). |

## Rules of the road

- Preserve existing work; never reset or delete unfamiliar changes.
- Commit, push or publish only when the maintainer asks.
- Report what was implemented, what remains and what was actually tested.
  A PPSSPP pass is not proof of real-PSP gameplay, visual parity, timing or
  memory.
- Real PSP checks are needed for timing, memory, rendering races and
  performance.
- Verify behavior against the original game before changing it.
