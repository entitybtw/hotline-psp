# Testing

Every check, what it needs, and what a pass does and does not prove.

## Inputs and builds

The checks use the source project in `data/gmx/` and the generated packs in
`data/pack/` and `data/psp/`. The language checks also use `data/lang/`,
extracted from the owner's `HotlineMiami_GL.wad` by
`tools/extract_languages.py` (ignored by git). Music comes from `data/music/`.

```sh
./build_mac.sh              # build/hm (Mac reference, software renderer)
./build_psp.sh              # build/psp/HOTLINE, HMBENCH, HMPACKED, HMBENCH6
./build_check.sh            # build/hm_check (ASan/UBSan memory checker)
```

The Mac tests use the project's Python and a C++ toolchain. The PSP tests need
pspdev (`PSPDEV`, default `~/pspdev`) and PPSSPP (`PPSSPPHeadless` on `PATH`
or `PPSSPP_BIN`). `tools/pspmodel/` runs the PSP program instruction by
instruction on the Mac for timing; it is a model, not a console (see
`docs/PSPMODEL.md`).

`SMALL=1` runs with the PSP-1000 memory limit in a separate PPSSPP folder and
clears the emulator's extra-memory request (`tools/no_extra_memory.py`). To
simulate the ~43.9 MB real heap of a PSP-3000, temporarily set
`PSP_HEAP_THRESHOLD_SIZE_KB(9216)` in `runtime/psp_main.cpp` (the log then says
`memory for the game: 43851 KB`) and restore `4096` before the final build.

## `./check_all.sh [quick|full]`

Builds and runs the checks side by side, printing one PASS/FAIL line each.
Logs are in `build/run/all/`, the previous run in `build/run/all.prev/`.
`quick` runs the core Mac, PPSSPP and model checks; `full` adds collision,
monkey, picture, button-script and clear-path chapters in both memory sizes
and takes several minutes. Builds are refused while it runs; if it was killed
hard, delete `build/check_all.lock`.

## Individual checks

| Check | What it checks | Notes |
|---|---|---|
| `./build_mac.sh` | Translates `data/gmx/` to `build/gen/` and builds `build/hm`. | Run before Mac tests or `./build_psp.sh`. |
| `./build_psp.sh` | Builds `build/psp/HOTLINE/EBOOT.PBP`, `HMBENCH`, `HMPACKED` and `HMBENCH6`. | Logs build sizes; checks import tables. |
| `./build_check.sh` | Builds `build/hm_check` with ASan/UBSan memory checking. | Used by `check_monkey.sh` and chapter checks. |
| `./check_rooms.sh` | Runs all 159 rooms for about 300 steps on the Mac and lists crashes, warnings and room changes. | About 85 s. |
| `python3 tests/data.py data right` | Reads `data/psp/` with independent code and compares pictures, masks, rooms and sounds against `data/pack/` and `data/gmx/`. | Ends with `data right`. |
| `python3 tests/lifts.py [build/hm]` | Rides every lift up and down, walks off and checks the room stays correct. | 4 lifts, 0 failed. |
| `./build/hm data/pack --fast --replay data/replays/metro.hmr` | Plays the reference Metro replay and prints checksum differences. | Do not add `--unlock`: it changes the replay state/checksums. Expected `0 of 207 checksums differ`. |
| `./check_translation.sh data/gmx [seeds]` | Runs every script through a separate GML interpreter and the compiled C++ and compares the results. | `9628 runs ... 0 differ` at 2 seeds. |
| `./check_collisions.sh` | Answers collision questions both with the map of still things and by checking everything, and counts differences. | Full check: 1.41 million questions, 0 differ. |
| `./check_chapters.sh [steps] [first] [last]` | Starts chapters from chapter select unlocked, the bot plays and records `.hmr` files into `build/run/chapters/` (or `OUT=`). | `CLEAR=300 OUT=...` removes enemies to reach later floors; used to make recordings for `check_psp.sh`. |
| `./check_psp.sh [first] [last] [at once]` | Replays chapter recordings on the PSP build; every 60 steps must match the Mac checksum. | `IN=` selects recordings; `OUT=` logs; `SMALL=1` PSP-1000 memory; `SLOW=1` logs slow steps; `REAL=1` runs at real speed. |
| `./check_pictures.sh [at once]` | Compares Mac and PSP pictures for the scripts in `tests/pictures.txt` (44 rooms, 164 pictures). | Uses the exact renderer; `USUAL=1` uses the usual emulator renderer. Fails over the tolerance. |
| `./check_pads.sh [at once]` | Plays all 21 button scripts in the PSP version and checks state every 60 steps against `tests/expect/`. | `SMALL=1` PSP-1000 memory. `NEW=1` rewrites expectations after an intentional game change only. Includes save/load, pause, stick-aim and sleep/wake scripts. |
| `./check_monkey.sh [steps] [seed]` | Presses random buttons in every room with the memory checker on. | Needs `build_check.sh`. Normally run by `check_all.sh full`. |
| `./check_long.sh [seconds]` | Plays all chapter and clear recordings one after another in one PSP-1000-memory run (about 187 minutes of game time). | Allows the known `path_index=0` checksum differences in chapters 4 and 7; checks memory floors and no OOM. |

`tests/check_music.py` (recorded PSP mix against Mac effects) and
`tests/check_songs.py` (song ends/loops against the originals) are optional
audio checks; see `docs/RESULTS.md` for how they were run. `RECORD=1`,
`SONGS=1`, `SLOW=1`, `NOSOUND=1`, `DIRECT=1` and `SAVING` options of
`run_ppsspp.sh` are described in its header.

## What the checks mean

- **Mac/Mac comparisons** (replays, chapter recordings, translation,
  collisions, data) prove the translated rules and data are coherent on the
  host. They say nothing about the PSP's timing or memory.
- **PPSSPP/PSP checks** prove that the same state and pictures are produced
  in the emulator for the scripts, and that memory use fits the normal or
  PSP-1000 configuration. They do not prove gameplay difficulty, timing,
  rendering races or memory on a real PSP: PPSSPP hides hardware limits.
- **The PSP model** estimates CPU/GE timing from counted instructions/points
  and must be checked against real hardware; it is not a console.
- **Real PSP** checks are needed for frame timing, pause smoothness, sleep/
  wake, memory headroom and anything the emulator renders differently. Record
  the hardware/firmware, what was measured and what remains unverified in
  `docs/RESULTS.md`.

## Reporting

Name the commands actually run and their results. Say what was not run and
what still needs a look on screen or on the device. Do not call a PPSSPP or
model result a hardware result.
