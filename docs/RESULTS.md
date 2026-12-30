# Phase 0 results: speed tests on the PSP-3000

Moved out of PLAN.md on 2026-12-20. Raw logs and screenshots are in spike/results/.

## Phase 0 in detail: enemy AI first

Build order:
1. Mac: export rmHighballer's walls, doors, glass, furniture and enemies. Write the original sight check and the
   grid version, then compare them on thousands of positions in every room. Mismatches must be explained or fixed.
2. PSP benchmark, AI only: 5, 10, 18 and 30 enemies. Modes: original method, grid on main CPU, grid on ME.
   Include the worst case: a bullet hit making every enemy check sight in one step.
3. Add tiles, walls, sprites and blood to the same program for the full speed gate.

AI fixes: grid sight with early stop; wall-type tags instead of switching `solid`; nearby-object lookup;
dropped-weapon list; capped path requests per step. Shared distance map only if paths are still too slow.

Where to test: PPSSPP for crashes, visuals and matching results. PSP-3000 for every speed number, at 333 MHz,
logged to a file on the memory stick (average, worst and 99th-percentile step time).

### AI test (spike/)

- Sight now uses a precomputed map of every position where the 16x16 enemy box touches something, not a coarse grid.
  Compared with the script logic at 9.54 million random positions in all 159 rooms: 0 mismatches. 67 room simulations
  match step for step (`spike/check.sh`). "Original" means our reading of the scripts with whole-pixel positions; it has
  not been compared with the real PC game.
- PPSSPP (not valid for speed): 16 of 16 main-CPU runs give the same results as the Mac. Its Media Engine part cannot run
  there, so that code is untested until it runs on the PSP.
- Paths: each room's connected open areas are labelled in advance, so an unreachable goal is refused at once instead of
  searching the whole floor (rmPoliceHQFloor3 did this every step). 477,000 random paths in 159 rooms: identical to before.
  Labels must be rebuilt when a door, wall or window changes the path grid.
- Media Engine mode answers "can this enemy reach the player" on the main CPU at once, so only the path itself arrives a
  step late. Repeat sight checks within one step reuse the first answer.
- The 12 ms peak at step 0 of the all-alert runs is the test waking everyone together, not normal play.
- Left out of the test: sprites, bullets, sound, swinging doors, unarmed enemies, dogs. A* replaces GameMaker's path search.
- Build: `spike/build_psp.sh` -> spike/build/psp/PSP/GAME/HMAITEST

### PSP-3000 results, run 1 (spike/results/psp3000_ai_test_1.log)

- Main CPU, 30 enemies in rmHighballer: original 6.36 ms average, 57.8 ms 99%, 85.7 ms worst; new 0.17 / 1.02 / 2.06 ms.
  All 32 main-CPU runs match the Mac.
- All 30 forced alert: 21.9 -> 0.67 ms average. Worst new step 17.6 ms is step 0, where the test wakes everyone at once.
- Real PSP is about 1.6x slower than PPSSPP reported for this code.
- Media Engine works on the PSP-3000 through MIST: same speed as the main CPU for this work, about 40 us per hand-off.
- Decision: enemy AI stays on the main CPU. Keep the Media Engine for bigger jobs (sound, large batches).
- 8 rmHighballer Media Engine runs differed: path results were 772 bytes, and the PSP ignores cache invalidates that are not
  whole 64-byte lines. Fixed with alignas(64) plus a compile-time check and confirmed on the PSP in floor run 1.

### Full-floor drawing test (spike/, HMFLOOR)

- `tools/export_scene.py` exports a room's art; `spike/src/draw.cpp` draws it; `tools/check_shots.py` compares pictures with a
  Mac reference made straight from the project files. Static rooms: 0 visibly different pixels in PPSSPP (4 views, 2 rooms).
- Floor tiles are merged into 256x256 blocks. Sprites share one 256-colour palette (no colour loss), and shadows and glows use
  the same blend state, so a frame needs about 10-80 draw calls instead of 2,400-3,500.
- Settled blood and bodies are stamped once into a room-sized layer, as the original does with surfaces (1x here, 2x there).
- Shows 480x272 room pixels. rmHighballer's own view is 453x255, most rooms use 480x270.
- Left out: real combat, HUD and text, screen fades, sound, dogs, swinging doors. Three effects in rmHouse3Basement are
  not drawn (objShadowV, objSpotlight, objToken).
- `spike/run_ppsspp.sh HMFLOOR floor_test.log 60 pictures` captures the comparison pictures.

### PSP-3000 floor results, run 1 (spike/results/floor1/)

- Total per step (CPU and graphics one after the other), 18 enemies: 13.5 ms rmHouse3Basement, 13.0 ms rmHighballer.
  30 enemies, a kill every 10 steps: 15.6 / 14.9 ms average, 19.3 / 18.1 ms 99%, 108 / 88 of 600 steps late.
- Game code plus draw preparation is only 0.8-1.8 ms on average. The rest is the graphics chip.
- WRONG ASSUMPTION: 256x256 floor blocks are slow. One draw per 16x16 tile, with blood as separate sprites, took 6.6 / 8.1 ms
  against 12.6 / 12.1 ms. Suspected cause: texture cache misses on large quads and on the unswizzled blood layer.
- 16-bit colour saves only about 1 ms: stay with 32-bit.
- Live demo (18 enemies, 60 fps lock): 2 missed of 1,200. PSP pictures: 0 visibly different pixels against the reference.
- Media Engine hand-off fix confirmed on hardware: 0 of 8 runs wrong.
- Run 2 (on the card) draws floor and blood in 16/32/64 px cells, skips empty ones, and times each part separately.

### PSP-3000 floor results, run 2 (spike/results/floor2/): speed gate PASSED

- 32 px cells: 18 enemies 6.1 / 5.8 ms average, 7.1 / 6.5 ms 99%, 0 late. 30 enemies with constant kills 8.4 / 8.3 ms average,
  9.8 / 10.1 ms 99%, 0 / 1 late of 600. (rmHouse3Basement / rmHighballer; CPU and graphics one after the other.)
- 256 px blocks repeated run 1 (13.6 / 13.0 ms), so the gain comes from the cells. 32 and 64 px are about equal, 16 px is slower.
- Decision: 32 px cells, 32-bit colour.
- Graphics cost, rmHighballer massacre: background 0.6, floor +0.8, blood layer +2.8, sprites +2.1 ms. The blood layer is the
  largest and is unswizzled, so it is the first place to look if time gets short.
- One step per rmHighballer massacre run reaches ~22 ms. Likely step 0 (all enemies path at once, 1,000 marks settle);
  the log does not record which step.
- Live massacre demo at 60 fps: 1 missed frame of 1,200.
- NOT covered: translated game scripts, HUD, text, fades, sound, streaming.

# Phase 1 results

## Step 1: translator (2026-12-20)

| Check | Result |
|---|---|
| Pieces translated | 4,805 of 4,805 (events with several code actions now count as one; phase 0 counted 4,895) |
| Compiles | Mac about 10 s, PSP about 10 s, no errors |
| Code size on the PSP (-Os) | 2.03 MB |
| C++ against a separate GML interpreter, 24 random states each | 115,320 runs, 0 differences |
| Statements reached by those runs | 36,482 of 41,759 (87%) |
| Our own sine/cosine/angle functions | within 1e-7 / 0.00002 degrees of exact |

- `check_translation.sh <gmx> [seeds]` repeats the comparison (30 s at 8 seeds). It compares every changed variable and every
  engine call with its arguments. Odd seeds flip half the `if` results to reach more code.
- It proves the translation matches our reading of GML. It cannot prove that reading matches GameMaker itself: that needs the PC game.
- 13% of statements were not reached, mostly deep in objPlayerController, objPigButcher, objDeadBody and scrPlayerShoot.
- Bugs it found: comparing two mixed-type variables that both held text; sine results that depended on the maths library.
- The project has 20 drag-and-drop actions the old survey skipped. Weapon pickup and firing depend on them; they are now translated.

### Step 2: rooms, events, collision, input, camera, drawing (2026-12-21)

| Check | Result |
|---|---|
| The Metro, played by a test bot in 4 runs | all 4 clear both floors, take the briefcase, beat the train ambush, finish the alley and reach the score screen |
| Bot deaths on the way (die, R, checkpoint restart) | 2 or more in the runs checked; restarts work |
| Same input 3 times, one of them with full painting | identical, whole chapter |
| Every room, about 300 steps each | 159 of 159 run, 0 crashes |
| Translation comparison after the runtime changes | 38,440 runs (8 seeds), 0 differences |
| PSP build with the runtime included | compiles, 2.15 MB code; not run on a PSP |
| Mac cost of game logic plus drawing calls, without filling pixels | about 0.2 ms a step (says nothing about PSP speed) |

- Play it: `build/hm data/pack --play` (WASD, mouse, space, R). No sound yet.
- `check_rooms.sh` repeats the room sweep (about 85 s). `tests/scripts/chapter1.txt` replays the chapter with the bot (`--fast` skips filling pixels).
- The chapter runs jump to rmSequence1 and then the first floor. Starting from the menu as a new player was not tested to the end.
- Remaining warnings (objects reading a missing player in 5 rooms, arrays in rmScore/rmUnlock) appear when a test jumps straight
  into a room without the setup before it. The rmScore one was traced to that; the others were not traced.
- The bag from the briefcase is itself the weapon and cannot be swapped: that is the game's own rule, not a bug.
- Not compared with the PC game yet. Not tested: dogs, bosses, most guns, other chapters, sound.

## Phase 2: the Metro on the PSP (2026-12-21)

All numbers are from PPSSPP. **Its times are not real PSP times, and it does not time the graphics chip at all.**

| Check | Result |
|---|---|
| Recorded Metro run (3,930 steps) replayed by the PSP program | 65 of 65 checksums equal to the Mac |
| 13 pictures against the Mac, one-pixel edge shifts allowed | 0.01% to 1.4% of pixels differ, brightness equal within 0.4 of 255 |
| Memory in use | about 30 MB, needs the PSP-2000/3000 large memory |
| CPU per step, both station floors | 8 to 10 ms average; 1% to 6% of steps over 16.7 ms, almost all from game logic |
| Menu, tutorial talk and first steps with PSP buttons only (scripted) | works |
| All 159 rooms on the Mac after the drawing rewrite | run, no crashes; the PSP drawing was checked in the Metro, menu and tutorial only |

- Object size went from 3.2 KB to 752 bytes. Textures: 23.6 MB, 4- and 8-bit; 10 of 9,681 pictures are not exact (worst 16x16 block off by 6 of 255).
- `build_psp.sh` builds both programs, `run_ppsspp.sh HMBENCH 100 pictures` runs the check, `PAD=tests/scripts/pad_start.txt ./run_ppsspp.sh HOTLINE` plays scripted buttons.
- Mistakes the picture comparison caught: score text drawn outside a frame was lost; one palette for a whole tile sheet turned floors grey
  (hidden by an average error of 2 of 255, so the checker now reports the worst block); gradients took the wrong corner colour.
- The enemy step is the most expensive event: about 1.3 ms per enemy in the tutorial.
- Translation check: 87% of statements reached is for 24 random states per piece; the quick run with 8 reaches 76%.
- Not done: sound, save files, PSP names in the tutorial and hint texts.

### Real PSP, run 1 (2026-12-21)

- 65 of 65 checksums equal; the console's pictures are closer to the Mac's than PPSSPP's (0.001% to 0.27% of pixels differ).
- CPU per step, average (99%): entrance 18.7 (33), downstairs 23.2 (54), alley 13.5 (17), tutorial 17.1 (36) ms. GE 4 to 6 ms on the floors, 10 in the tutorial, 19 in the menu.
- Real CPU times were about 2.3 times PPSSPP's. The user found it sluggish: a step over 16.7 ms waited for the next refresh, which halved the game's speed.
- Lines across the speed test were tearing: it ran without screen sync. The test now syncs.

Changes since (PPSSPP, average CPU per step): entrance 8.1 -> 2.8, downstairs 10.0 -> 4.3, alley 5.5 -> 2.4 ms; worst step downstairs 30 -> 8 ms.
Tile layers are ready-made vertex chunks moved by the GE; event tables instead of tree searches; remembered bounding boxes;
instance fields ordered by use (64-byte lines); late steps leave out a picture instead of slowing the game (never two in a row).
Checks after it: Mac replay and 13 pictures identical, 38,440 translation runs with 0 differences, 159 rooms with 0 failures.

### Real PSP, run 2 (2026-12-21)

- 65 of 65 checksums equal, pictures as close to the Mac as in run 1. The user played menu, tutorial, The Metro, score, store and the start of chapter 2; no crash.
- CPU per step, average (99%): entrance 8.9 (12), downstairs 10.0 (18), alley 7.7 (10), tutorial 10.2 (13) ms. Run 1: 18.7, 23.2, 13.5, 17.1.
- Steps over 16.7 ms in the speed test: 10 of 783 downstairs, 1 of 713 and 0 of 890 on the entrance floor, 1 of 657 in the alley.
- Downstairs 383 pictures were skipped in the test, and 264 of 1,048 in one visit but 5 of 1,309 in another. Likely cause: after one late step,
  a skipped step plus a painted one just miss the refresh again, so skipping keeps itself going.
- GE too slow in the main menu: 33 to 35 ms (19 to 21 in run 1, before wide pictures were cut into 32 px slices). rmScoreDetails 22 ms.
- Memory grew from 27 to 32 MB over about 17,000 steps; not looked into.

### Fixes after run 2 (2026-12-21, not yet run on the real PSP)

- Menu: the 32 px slices were not the cause (single pictures took 14.8 ms against 15.2 in run 1). Skipped pictures still had their off-screen text drawn.
  Surfaces now wait until something shows them, and a clear throws the waiting work away. Their used areas are marked in 32x16 cells per letter.
- Skipping: simulation with the lower floor's timings, 2,000 steps: one late step skipped 975 pictures before, 2 now.
- Memory: the game makes new surfaces without freeing old ones (menu). The engine now frees surfaces nothing refers to at each room change.
  Mac test, 8 rounds of 5 rooms: 50 -> 213 MB before, flat at 60.7 MB after the second round now.
- Pictures identical to before in PPSSPP (33 of 33 at 0.001% or less), 65 of 65 checksums, 159 rooms, 38,440 translation runs with 0 differences.

### Real PSP, run 3 (2026-12-21): crash at start, both programs

- Black screen, then power off. Logs end at "started"; files on the card were intact.
- Most likely cause: `surfaceSweep` compared all game memory as floats, and that memory also holds pointers and whole numbers (10+ NaN patterns at step 1).
  PSP programs start with FPU stops for invalid/zero-divide/overflow switched on (control word e00). PPSSPP and the Mac ignore them, so no check caught it.
- Fix: the sweep compares whole numbers; `main` switches the stops off and logs the control word before and after; room changes are logged.
- All checks repeated and passed; run 4 on the real PSP pending.

### Real PSP, run 4 (2026-12-21): crash fixed, lower floor fixed, menu not

- No crash; bench 65 of 65 checksums; pictures 0.001-0.27% different from the Mac; user played menu to chapter 2, left normally.
- Pictures skipped, run 2 -> run 4: lower floor 264 of 1,048 -> 94 of 2,354 (bench 383 -> 60 of 868); rmScoreDetails 102 of 206 -> 29 of 330 (GE avg 21.5 -> 15.6 ms); tutorial 319 -> 1.
- Memory 27 -> about 32 MB by the lower floor, then level (31.3-32.5 MB) to the end, including the return to the menu.
- Menu still skipped 754 of 1,569 (GE avg 22.7, was 33.1 ms). Cause: the logo is 37 copies x up to 2 layers of a 400x78 picture, 1.2-2.3 Mpx per picture.

### Menu fix after run 4 (not yet run on the real PSP)

- `CHANGES` in tools/project.py: logo keeps every 4th copy of the big letters, every 2nd of the small text; score text every 2nd; last copies always. Same game state.
- Wide pictures are drawn without their empty rows (`rowsOf`), same picture. Logo now 0.22-0.29 Mpx.
- All checks repeated and passed. Before/after: build/run/cmp_menu2.png.

### Speedups after run 4 (2026-12-21, PPSSPP only, not yet on the real PSP)

- Slow lower-floor steps were not pathfinding (0 paths) but up to 341 collision checks per step, each over ~56 instances. Now a map of still things in 64 px cells (`near` in engine.cpp);
  every write to a position goes through a setter that takes the instance off the map. `check_collisions.sh` asks each question both ways: 1.41 million, 0 differ.
- Scanlines are one prepared mesh (`beTiled`). Runs of still walls and furniture are one mesh each (`runMesh`), rebuilt when something in them changes; walls outside the view are skipped; the draw order is reused when unchanged.
- Room changes: much of the pause was the log (about 10 ms per line for opening the file; 20 warnings when rmScore opens). A low-priority thread writes it now; rooms.bin stays open.
- CPU per step in PPSSPP, before -> after: lower floor avg 4.41 -> 2.62, 99% 7.19 -> 4.32 ms; upper floor 2.83 -> 1.71; alley 2.46 -> 1.41. Room changes 85-324 -> 22-46 ms.
- Checks: 65 of 65 checksums on both, 13 Mac pictures identical, PPSSPP pictures within 0.004%, 38,440 translation runs 0 differ, 159 rooms 0 failed.

### PSP prompts, English logo, direct exit (2026-12-21, PPSSPP only)

- `tools/psp_art.py`: button icons as extra characters (codes 1-8, 14) in fntScore, fntScoreUpdate and fntMenu, and the HOTLINE MIAMI logo. Text and code changes are in `CHANGES` in `tools/project.py` (now also for scripts).
- Exit Game (and Circle on the title) ends the program without rmBandCredits. The controls page lists the PSP controls plus Aim and Lock On; key setup removed. Hold L skips dialogue (in the tutorial: the whole tutorial, as on the PC).
- Checks: 65 of 65 checksums on both, 159 rooms 0 failed, 38,440 translation runs 0 differ; changed Mac pictures differ only in the prompt strip. New scripts: pad_controls, pad_quit, pad_skip.
- Next copy to the card needs EBOOTs AND data/meta.bin + tex.bin.

### Title menu (2026-12-21, PPSSPP only)

- Start Game, Continue, Controls, Volume, Exit Game. Options and Leaderboards are gone; the volume is kept when its page is left (in memory until real save files exist).
- Cross was sent as Enter AND a click, so menus acted twice: guarded in objTitleUpdated, no click in objLevelSelect (its high score / intro page was skipped before).
- Checks: 65 of 65 checksums on both, 159 rooms 0 failed, 38,440 translation runs 0 differ. New scripts: pad_menu, pad_chapters.

### Audit (2026-12-21, PPSSPP only)

- Pause: Resume, Restart and Quit did nothing, the game had to be closed. Pictures taken from the screen have numbers below -1 and `newSprite` refused them. Fixed; `pad_pause` pauses three times, resumes and quits.
- Buttons: a button still held when talking, a menu or dying begins or ends no longer counts until pressed again (START on the last line opened the pause menu).
- Tutorial: L also throws and picks up; holding it skipped the whole tutorial. The skip now has to begin while the man talks (`pad_skip`, `pad_noskip`).
- Progress: saves.dat, achievements.dat and volume.dat are kept in `save.dat` next to the EBOOT, with a checksum, written by the log thread as `save.new` first. A damaged file is kept as `save.bad`.
  Checkpoints inside a chapter are still in memory only. Scripted runs save only with `SAVING=new|keep`.
- Power: using only the stick keeps the screen on; the clock is set again after sleep. Neither can be checked in PPSSPP.
- Long sessions: finished sounds and closed files are forgotten.
- Size: data 30.5 -> 2.8 MB (`meta.z`, `rooms.z`, `tex.z`, runtime/pack.cpp). Loading in PPSSPP 0.9 s; not measured on the real PSP.
- New checks: `build_check.sh` (memory checker), `check_monkey.sh STEPS SEED` (random buttons in all 159 rooms): 0 stopped badly, no memory errors.
- Left as it is: "array read out of range" and "division by zero" in rmScore / rmUnlock. Those tables are filled by the title menu (scrLoadUnlocked), which the replay and the monkey skip.
- Checks: 65 of 65 checksums on both, 159 rooms 0 failed, 38,440 translation runs 0 differ, 1.41 million collision questions 0 differ.
- Next copy to the card: both EBOOTs and data/*.z; remove the old data/{meta,rooms,tex}.bin there.

### Sound (2026-12-21, PPSSPP only)

- Effects: `tools/sounds.py` packs all 75 into `sound.bin` (3.8 MB, 44.1 kHz ADPCM). `runtime/mixer.cpp` mixes up to 24 at once and turns the mix down briefly when it would overload. Same code on the Mac.
- Music: `runtime/snd_psp.cpp`, Sony's MP3 decoder (runs on the Media Engine), 0.37 s decoded ahead. `tools/music.py FOLDER` turns the songs of the user's PC copy into `data/music`; `build_psp.sh` copies them along. 22 songs from the user's copy: 90 minutes, 108 MB at 160 kbit/s. Bridal, Lady, Lemuria and Song are not there (bonus chapter or missing in the source too).
- The source we have adds a hundredth of the asked music volume instead of multiplying, so its fades did nothing. Restored in `CHANGES` (sxeasy_setVolume).
- Memory kept free for the system: 0.7 -> 4.3 MB (PSP_HEAP_THRESHOLD_SIZE_KB), needed by Sony's decoder on a real PSP; PPSSPP does not show a shortage. About 16 MB left for the game.
- Measured in PPSSPP over the Metro replay: 0 gaps, music never late, 7 loops without a seam (difference about 1% of the tone), mixing about 0.16 ms per 11.6 ms. Reopening the song as after sleep: no silence, one small joint.
- Checks: 65 of 65 checksums on both, 159 rooms 0 failed, 38,440 translation runs 0 differ, collisions 0 differ, monkey 0 stopped badly, no memory errors, all pad scripts. `tests/check_music.py` reads a recording (`RECORD=1 ./run_ppsspp.sh HMBENCH 100`). Test runs are silent unless `LOUD=1`.
- Every song's end and loop compared with the original (`SONGS=1 RECORD=1`, `tests/check_songs.py`): no errors, joints exact to the sample.
- To do: real PSP run (decoder start, memory, gaps, sleep), then E1.

### Second audit and all chapters (2026-12-21, PPSSPP only)

- Sound code reviewed: thread handoffs, song changes, restarts after a checkpoint, missing files. No faults found; the random-button test now also runs the mixer under the memory checker in check_chapters.
- `check_chapters.sh [steps] [first] [last]`: the test player starts chapters 1-15 from chapter select (`hm --unlock`) and records each run (`build/run/chapters/cN.hmr`). No crash, no new warnings. The player itself is weak past The Metro (police, hospital, some routes), so it says little about difficulty.
- All 15 chapter recordings replayed in the PSP build (`REPLAY=... UNLOCK=1 ./run_ppsspp.sh HMBENCHn`, up to four at once): every checksum the same as the Mac.
- Chapter 6 (hotel) was too heavy: the fat men and Uzi waiters check sight every step, 4 px at a time. Two exact changes:
  scrLook stops testing for glass/furniture once seen (CHANGES), and `sweep_begin`/`sweep_end` let the line ask the collision map once. Logic in PPSSPP: avg 3.57 -> 2.07 ms, 99% 13.7 -> 9.0, worst 28.9 -> 11.8, steps over 16.7 ms 18 -> 0.
  `check_collisions.sh` and the chapter replays under CHECK_NEAR: 1.7 million answers, 0 differ.
- Left: one 22 ms step in chapter 13 (first attack in the level, once). Steps over budget while dead are hidden by the restart fade.
- `hm --slow MS` lists slow steps with the events that cost most; with ROOM=name it sums a room.
- Checks: Metro 65 of 65 on both, 13 Mac pictures identical, 159 rooms 0 failed, 38,440 translation runs 0 differ, monkey 0 stopped badly, memory checker clean, all pad scripts, saving.

### Third audit: later floors, reviewers, long sessions (2026-12-21, Mac and PPSSPP only)

Test player
- `--clear N` removes the enemies N steps into each room and, if the player cannot walk to an exit, puts them on it; both are part of the recording (replay.h: -2 and -10-n), so the PSP build replays them too.
- `CLEAR=300 OUT=build/run/clear ./check_chapters.sh 12000 0 19` reaches the later floors, score, shops, interludes and homes. Chapters 16-19 (biker) are included now; "chapter 0" is really The Metro (macOS `seq 1 0` counts down).
- `check_psp.sh [first] [last] [at once]` replays recordings in the PSP build; `IN=build/run/clear` picks the other set. `SLOW=1` logs steps over 12 ms with their events and number of collision questions. `NOSOUND=1` turns the sound threads off.
- PPSSPP keeps its own time: running eight at once gives the same numbers as one.

Speed, all exact (12 million collision answers and 2.4 million pixel tests compared old against new, 0 differ)
- The first version of sweep_begin made long sight lines slow (about 150 things looked at per point). It now keeps only what the line can touch, boxes side by side, solid things apart. Hotel worst 19.4 -> 6.1 ms, House4 20.5 -> 6.6.
- Pixel test: what is common to a row or column is worked out once (`Scan`). Police HQ worst 61 -> 16 ms.
- scrCollisionLine/Double/Ext stop at the first hit; scrDogLook stops once "blocked" (glass after furniture still counts, unlike scrLook).
- scrChase and scrDogChase walked a point out of the walls (up to 3,600 checks in one step) and never used it: removed. This changes the run of random numbers, so all recordings are new; the old Metro one is data/replays/metro_before_chase.hmr.
- With those: all 20 chapters, first floors and later floors, 0 checksums differ and 0 steps over 16.7 ms in the later-floor set.
- Then: list of places per colliding object, inline kind test, one-instruction rounding on the PSP, -fno-threadsafe-statics.

Bugs fixed
- Finished rooms stayed in memory for the whole session, copied again by every checkpoint: thousands of objects by chapter 10, probably out of memory on the PSP. Dropped on entering rmScore, rmChapter, rmMCChapter.
- Leaving the game during a save could replace save.dat with an empty file.
- Pause picture (0.5 MB) lost on every Restart or Quit from the pause menu; one list lost per shot.
- The road in the ending did not move (room background speeds).
- The first pause on a floor threw its blood and bodies away.
- The police siren could go on in the menu after Quit.
- After sleep: room loading retries for 5 s, music keeps its place for 5 s and gives up after 10. Failing music calls are logged with their code. Sound output errors can no longer hang the console. The decoder is closed before leaving.
- HOLD no longer keeps the PSP awake. Music buffer 0.37 -> 0.74 s.

PSP menu: name "Hotline Miami"; EBOOT resources ICON0, ICON1.PMF, PIC0, PIC1 and SND0.AT3 from the owner's PSP demo ISO, with PIC1 replaced by the owner's supplied background art; fallback icon and menu-background PIC1 come from `tools/psp_icons.py`. Private like the rest of data/psp.

Second round of reviewers (same day)
- PSP: progress made in the very last step could be lost on exit (saveCheck only tried the lock once): now waits, saves first, then closes the sound. Failed decodes, sound output errors, room entry time, battery and firmware are in log.txt.
- Lock-on also moves the pointer to objPanther and objMiscEnemy, as the game's own does.
- Face buttons aim at once (was 40% of the gap per step, about 100 ms); the stick stays smoothed. Letting go of a diagonal keeps it for 4 steps, because two buttons never lift together.
- `direct` file next to the EBOOT: the picture is shown one refresh (16.7 ms) earlier while step + drawing fit in 14.5 ms, else back to normal. Off by default until tried on a real PSP. PPSSPP: 32 pictures identical to normal.
- Not done: extra 2 MB of video memory. sceGeEdramSetSize is kernel only, and floors need just 4-6 ms of GE.
- `check_pads.sh`: all button scripts side by side in their own copies (71 s, was about 5 minutes).
- PPSSPP started several times in the same instant switches some copies to OpenGL, whose pictures differ slightly: run_ppsspp.sh now spaces the starts by 1.2 s.
- fmath.cpp must compile alone (check_translation.sh): rounding helpers are in runtime/round.h.

Faster development (third reviewer, 2026-12-21)
- **`./check_all.sh [quick|full]`** builds and runs every check side by side, one PASS/FAIL line each (logs in build/run/all, the run before in all.prev). Builds are refused while it runs; if it was killed hard, delete build/check_all.lock.
- PPSSPP runs as fast as it can when an empty file `fast` is next to the EBOOT (kemulator devctl 0x30; run_ppsspp.sh does it, REAL=1 for real speed). Its own clock is unchanged: 5,571 timings against the real-time run, averages within 0.10 ms, single worst steps within 0.84 ms. 20 chapters: 11 minutes -> 59 s.
- Mac drawing gathered a run of walls again for every wall in it: long replays 4-13 times faster.
- The translator puts each script in a fixed file (32), and one.sh rebuilds only what includes a changed file or when compiler options change: one script edit rebuilds 1 file instead of 15.
- check_psp.sh first replays each recording on the Mac, so an outdated recording is not mistaken for a PSP difference.

Finishing every chapter (bug hunter, second round, 2026-12-21)
- **Chapters 7 and 18 could not be finished.** Once a step had asked for another room, the remaining objects of that step still got their events in the old room; the lift (and stairs) then asked for the way back. Now nothing else runs in a step that leaves the room, and that step is not drawn. `tests/lifts.py` rides both lifts of both chapters up and down: passes now, fails 4 of 4 on the engine before. In chapter 18 the lifts stay shut until the desk upstairs is searched: that is the story.
- All recordings are new because of this (old: build/run/old, data/replays/metro_before_roomfix.hmr).
- Letter puzzle (pause menu): closing it left the player stuck; on the PSP it could not be solved. Stick or D-pad moves the pointer, CROSS or R held drags a letter, CIRCLE leaves. `tests/scripts/pad_puzzle.txt`.
- Last talk of chapter 19: the question could not be chosen with buttons. Up/down chooses, CROSS asks. `tests/scripts/pad_ending.txt`. Button scripts can now jump to rooms (`ACTS="step action"` for run_ppsspp.sh, a file acts.txt next to the EBOOT).
- The test player (hm.cpp) found no way to cars standing on the room's edge, missed the car's door and never listened to the answering machine, so no recording ever left the apartment. Fixed: the Metro recording now covers chapters 1 and 2 with home and shop between them (12,453 steps, 207 checksums), and the cleared runs see up to 23 rooms instead of 11.
- Not bugs: the car lets you in only at its door, and at home only after the message is heard. "array read out of range" on the Metro's score screen comes from starting the recording in rmSequence1; through Start game it is gone.
- Full check afterwards (281 s): 15 passed, 0 failed, with the cleared runs now 20,000 steps. PPSSPP over all recordings: 682,974 steps, none over 16.7 ms; worst CPU total 12.73 ms (rmPoliceHQFloor3), worst 99% logic 5.38 ms (rmBossClubFloor2). A real PSP needs 2.7-3x that, so single steps in the busiest rooms may still run late there.

Optimizer, second round (2026-12-21, evening)
- Six patches (build/opt4/patches4; code from before: build/opt4/before): the draw list is kept until something in it changes, fewer walks over all instances, freed instances reused, one surface scan per checkpoint, tile meshes kept across a restart, no colour mixing for quads of one colour. Plus -Os for the game's generated code only: EBOOT 5.7 -> 4.4 MB, same speed.
- In the reviewer's instruction-level PSP model (23 recordings; within about 10% of one real run): average step 5.47 -> 4.03 ms, heaviest 1% 22.2 -> 17.5, steps over 16.7 ms 3,546 -> 2,267 of 420,855, over 33.3 ms 549 -> 89.
- **Rule from now on:** engine code must change visible, depth and image_* of an instance through the setters (or bump rt_listVer/rt_lookVer), or an old picture stays on screen.
- Checked here: 4,522 pictures from 41 recordings, before against after: none different.
- Left: rmHouse3Basement has 1,687 of the 2,267 slow steps (objDanceFloor draws from 151 instances, about 3.9 ms). Best next step. Restarts after a death: up to 48 ms (67 before).
- Tried without gain: rejecting off-screen sprites early (7-G.diff), walls on the map at once after a restart, inlining boxOf, placing the drawing code together.

Builder (2026-12-21)
- `make_port.command [folder]` builds the whole port from the public GameMaker source, no game files needed. For the owner's personal use: not to be passed on, nor its result.
- Fixed version of the source (git checks every file), fixed release of the PSP tools (SHA-256). Works in its own folder (default ~/HotlineMiamiPSP), with a copy of runtime/, tools/, tests/. Nothing is written to this project.
- From an empty folder: 90 s, 8 s when nothing changed. Compared with the port built here: program, art, rooms, sounds and all 22 songs bit for bit the same; only the menu icon differs (new picture of the title screen). With the pip ffmpeg instead of Homebrew's the songs differ by rounding, same sizes.
- Tested: damaged and missing source files are fetched again, missing PSP tools and ffmpeg are downloaded, copy to a (disk image) card keeps save.dat and other games and removes the old .bin files.
- Full check with the speedups (252 s): 15 passed, 0 failed. PPSSPP over 682,974 steps: average CPU total 2.16 -> 1.86 ms, worst 12.73 -> 12.61. PPSSPP does not model the caches, so the real gain should be larger.
- Built with make_port.command into ~/HotlineMiamiPSP (56 s): program and data the same as the checked ones.

Dance floor, restarts, sizes (2026-12-21, night; code from before: build/opt5/before)
- Dance floor (danceFloor in gfx.cpp): all tiles, then all frames, then all lights, same random numbers in the same order. Some spots hold up to 8 tiles: those are drawn in layers. rmHouse3Basement 11.59 -> 7.78 ms on average, steps over 16.7 ms 1,690 -> 66 of 11,190 (PSP model).
- Objects that draw themselves no longer make the remembered walls invalid when their picture changes (rt_plain, rt_looks).
- Restart after a death: the copy of the checkpoint for the next restart is made ahead, 10 instances per step, stored floors included; the old instances are freed 40 per step (readyStep in engine.cpp). 88 restarts of rmPhoneHomUpstairs: average 36.5 -> 7.5 ms, worst 48.2 -> 19.2. Dying again before the copy is ready costs up to what it did before.
- Order of the code: tools/hot.txt + tools/link.awk, made by tools/pspmodel/order.py from the model's profile, so that busy functions do not push each other out of the 16 KB instruction cache. Sorting by heat alone was not enough; it searches for the fewest collisions.
- All together, 7 recordings, 113,399 steps: average 5.00 -> 4.40 ms, heaviest 1% 17.8 -> 12.4, steps over 16.7 ms 1,923 -> 155, over 33.3 ms 101 -> 12 (almost all room changes and loading).
- Sound effects: sound.z, 3.78 -> 2.58 MB, unpacks to the same bytes.
- Packed program: tools/pack_prx.py, 4.42 -> 1.42 MB, header the same as psp-packer's. The installed PPSSPP 1.20.4 cannot start it (its current source can), so it is **not tested**: HMPACKED is a menu entry of its own that uses HOTLINE's data. HOTLINE stays unpacked until HMPACKED has started on the real PSP. Its contents, unpacked, run in PPSSPP.
- The PSP model is now in tools/pspmodel (README there).
- Checks: 15 passed, 0 failed (230 s); 5,763 pictures from 41 recordings, before against after: none different. Built with make_port.command: program and data the same.

### PSP-1000 memory (2026-12-21)

Pictures, masks, checkpoints and sounds are kept packed; one program for all models. Numbers, tests and what is left to try on a real console: [PSP1000.md](PSP1000.md).

### Seven audits (2026-12-21, late; code from before: build/opt7/before)

Seven agents, each with its own copy: pictures, checkpoints, sound and threads, real hardware, speed, stress, tools and tests. Every finding below was checked again before it was changed.

Fixed
- **Rooms stayed in memory** (`here->inst = {}` keeps a vector's memory): up to 4.3 MB. A PSP-1000 ran out after 56 to 100 minutes; the bigger models leaked too, harmless for hours. Path grids also stayed. `check_long.sh`: 187 minutes in one run, never under 3.8 MB free.
- **PSP-1000: out of memory after the credits.** Two blur layers (5.4 MB) stayed until a later room. Now freed when the credits end (tools/project.py); same pictures.
- **Draw list full in the credits** (131-137 KB of 160, guard at 136): up to 14 drawings missing. The guard now draws what is there and goes on (`spill`); bigger lists on the bigger models.
- **Sleep, PSP-1000:** HOLD or the charger at the wrong moment froze the game for 10 s after waking; a system that needed over 10 s never got its memory. The speed test could not sleep.
- `direct` file: pictures were never unpacked ahead (steps up to 26 ms in PPSSPP).
- `rooms.z` missing or cut short: black screen or an empty room later; now a message at the start. A failed `new` ended the program without a word; now it frees, retries, and says so.
- Small: checkpoint restart with little memory needed two sets of objects; log buffer race; save.new could be written over while it was the only good copy; a locked 4 MB block at the start no longer waits for ever; sound table used after a failed load.

Faster (patch of the speed agent, measured again after merging; PSP model, 7 recordings, 113,399 steps)
- average 4.51 -> 4.46 ms, 99% 12.3 -> 11.7, **steps over 16.7 ms 154 -> 28, over 33.3 ms 12 -> 1, worst 61.6 -> 36.9**.
- How: what stands still goes on the collision map in the first step after a room change or restart; rooms we left are packed once and shared by all checkpoints; surface names are noted while packing; the date of a home (200 texts between two pictures, never visible) is skipped.
- `tools/hot.txt` made again (label p3).

Tests that passed with something broken: button scripts (no room or place was checked), sound data, short recordings, colours. Now: `tests/expect` (whole state every 60 steps; `NEW=1 ./check_pads.sh` after a wanted change), scripts "fight" and "credits", `tests/data.py`, stricter `check_psp.sh`, quoted paths. Tried with a dead attack button, swapped colours and garbage sound: all found.

Not a bug: a flat cyan square on the floor of chapters/c8 (steps 1904-2040) in PPSSPP. Same program, same commands: its fast renderer gets one blood splat wrong in most runs, its exact one (SoftwareRenderer = True) never.

Left
- Fragmentation on a PSP-1000: the largest free piece shrinks from 5.7 to about 1.3 MB in three hours, then stays.
- Worst step left: room change with a checkpoint, 36.9 ms (clear/c8 step 1993). Packing the left room a few objects per step could save about 5 ms.
- Card pulled out during a room change: freezes about 5 s, then an empty room.
- ARK's exit combination L+R+DOWN+START is made of game buttons.

### Button layouts and the one-page Controls screen (2026-12-22; code from before: build/opt9/before)

- **Controls** on the title menu is one page now (objShowControls rewritten in tools/project.py; the page before showed one move at a time). Left/right: layout, CROSS: aim assist, CIRCLE: back. Kept in save.dat (`layout.dat`: layout and assist, one digit each).
- Layouts (runtime/layout.h): **MODERN** (what a new player gets, with assist), **CLASSIC** (the first scheme; with the assist off exactly as before), **D-PAD** (MODERN with stick and D-pad changed over, for a stick that drifts).
- MODERN: L tapped picks up or throws, held it looks ahead and keeps the aim; R also finishes who lies underfoot (not with a loaded gun); UP is a tap; the stick walks at any angle.
- Aim assist: the aim bends to an enemy in sight, up to 24 degrees off (14 with the stick); the first shot waits up to 4 steps for the turn. Simulated gun duels (tests/thumbs.h, new seeds, two rooms): won 20-34% without, 50-54% with it. Fists and bats: no clear difference.
- One table (runtime/layout.cpp, `prompt("look")` in the game's code) names the buttons for the page, the tutorial and the hints, so they always agree. New button pictures: stick, D-pad, stick pushed; clearer arrows.
- controls.txt next to the EBOOT: `layout modern|classic|dpad` to start with, and single settings that always count, e.g. `assist 15` (runtime/controls.h).
- Tests: recordings go past the buttons and are unchanged. Button scripts play CLASSIC unless `LAYOUT=` says otherwise. New: "modern" and "dpad" (the same script with stick and D-pad changed over, tests/swap_pad.py: must play the same wherever a player is there), and the choice on the page must be there after a restart.
- build_mac.sh now also makes the pictures anew when tools/psp_art.py has changed.
- Not merged yet, ready in build/opt8/resume_volume_wake.patch: resume after switching off, effects volume, pause after sleep.

### Two audits in twelve parts (2026-12-22, Mac and PPSSPP only; code from before: build/opt10/before)

Two rounds, each with a look at fighting, controls, progress and saving, engine, picture and sound; round one also the story from start to end, round two the real PSP's limits and a review of round one. Every finding was checked again before it went in. Patches: build/opt10/*.patch.

Mistakes of the port
- Things made during an event also got that same event. In GameMaker they wait for the next one (YoYo's HTML5 runner and Butterscotch agree). Changes nearly every recording.
- Things on a path kept a speed of their own; slanted steps and end points of paths; same depth: the oldest is underneath.
- PSP picture: untouched parts of a cleared surface were left black (the disco house in chapter 9: up to 93% of the points wrong), the bike ending mixed two views, see-through text on surfaces kept the wrong strength.
- One system call was not linked (language and button order). build_psp.sh now stops when that happens.
- The new layouts: a quick shot flew where the player walked, L tapped with R held did nothing, a talk turned the player round.
- No restart with CROSS after burning, after dying while the stairs fade, or after vanishing in an execution. Lock-on held on to enemies far away. A worn stick (34-44 off the middle) walked on for ever: still for 20 steps now counts as let go. controls.txt: read line by line, notes, `=` and `:`, silly values limited.

Flaws of the original, fixed in `CHANGES` (tools/project.py)
- Restart in a shop or home forgot the chapter just finished and saved over it (`newer`, `again`).
- The solved letter puzzle was forgotten after a death on the same floor (`puzzled`).
- A bullet during an execution could make the player vanish without a body.
- The chapter list opened with the map of the first chapter.
- Music stayed quiet after a Restart from the pause menu and after R in the bomb's explosion.
- French letters the Phil mask's font does not have.
- The date that runs backwards is drawn at its own size: same picture (at most 0.2% of the points differ, while it shakes), a ninth of the surface.

Seen working with PSP buttons only
- Whole game by a test player with most enemies removed, all three layouts. Hotel with window, ledge and kill; police chief shot, keys, prisoner's two talks, files, chapter clear; the SWAT raid, also when the last three enemies die at once and it never comes.
- 16 letters, hidden masks 17, 19, 21, 22, 25, 16 weapons, both endings, second new game.

Left as in the original
- 7 of 21 patrol dogs jitter; a worn-out shield loses the gun; Willem ignores the M16; closing the last line of a talk also fires a loaded gun.
- No date screen before the homes: it is missing in the source.

Left
- Credits: fading names and light trails weaker on the PSP (16-bit surfaces), and by estimate too slow on a real one. build/opt10/hardware_credits.patch makes them fast but the streaks in the background change: the user decides.
- (Done 2026-12-22: slanted letters' dark lines; masks 23 and 24 tested.)
- New: `check_pictures.sh` (44 rooms, Mac against PSP, part of `check_all.sh full`); script commands in tests/hm.cpp and tests/thumbs.h (`pad`, `padbot`, `at`, `hold`, `spawn`, `kill`, `who`, ...).
- Checks: `check_all.sh full` 21 passed, 0 failed (525 s), PSP-3000 and PSP-1000 memory; all 41 recordings made again, 0 checksums differ between Mac and PPSSPP. `make_port.command` from the source: same program, only the menu icon differs. The agents' notes: build/opt10/notes.

## Credits and ten more audits (2026-12-22)
The credits' light is now worked out at the room's size on the PSP instead of three times that (`glow_*`, runtime/gfx.h), and the names' transparency is kept in a picture of its own. Against the original, at most 0.26% of a picture's points are off (up to 3.1% in the first two seconds; before: 11-18%). The Mac draws the original's version, smooth scaling included.
Ten agents looked at masks, weapons, enemies, levels, points, texts, homes, the biker, sound and odd moments. Fixed: the siren (and ringing phone) went on after Pause > Restart; Trauma's title card said "Eleventh chapter"; the last talk repeated a page and showed the PC's mouse pointer; an empty talk box in the secret sewer with Phil's mask. The masks from bodies (Carl, Jake) work.
What is open, and how to go on: `build/opt11/STATE.md`; the agents' notes: `build/opt11/notes/`.
The thin dark lines of the slanted letters (title, Controls, chapter list) are now drawn exactly: see `alphaTile()` in runtime/gfx_ge.cpp. If the chip has no time for it in a room, that room goes back to the old way.

## Four suspects (2026-12-22)
Three were real and are fixed: aim assist and lock-on ignored Jacket and the janitors when playing the biker; Pause > Restart from a shop, a home or a boss fight kept the wrong song for the chapter; after the bomb the music could stay at 10%. The fourth, a player stuck in a wall after finishing off an enemy, did not happen with really punched enemies (0 of 228).

## Three agents: fights, story and saves, levels (2026-12-22)
Notes, patches and test scripts: `build/opt12/notes`, `build/opt12/tests`. Merged:
- Turning straight back at a staircase could start the next room without a player, stuck for good (House4: 14 of 100 timings, now 0 of 100). `objPlayer` alarm 0.
- Switched off on the score or unlock screens, during the credits after SHOWDOWN, or during "THE END": the finished chapter, grade, mask or weapon was lost. Saved at once now (`objScoreStats`, `objCredits`, `objBikeEnding`).
- A card error while reading the save at the start: tried again for two seconds (`saveRead`, runtime/psp_main.cpp). Only simulated.
- Restart in a home or dream from the chapter list, in the tutorial and the first dream did nothing or went to another chapter. `tests/expect/sleep.txt` was written anew for this.
- Aim assist and lock-on also turn to SWAT, the prisoner and the fat men while they can be hit.
- A shot fired from inside a solid froze the game (`scrHearPlayer`): 1000 tries at most.
- The test program has the agents' commands: `where`, `solids`, `walk`, `via`, `hunt`, `talk`, `pano`, `dump`, `--save FILE` and others (tests/hm.cpp).
Open: blood and settled bodies of a failed try stay after a retry when the checkpoint was made in mid-level (metro train, office van; surfaces are not part of a checkpoint). A fix needs a copy of the blood layer per checkpoint.

### Green broken letters before a mission (2026-12-22)
The exact slanted letters need a chip that takes one memory for two picture formats. PPSSPP's usual renderer cannot and showed pieces of the logo in green. The program now tries it once and otherwise draws the old way (`tryKinds`, runtime/gfx_ge.cpp; "letters: exact/plain" in log.txt). New check: `USUAL=1 ./check_pictures.sh`, 164 pictures of 44 rooms in the usual renderer, in the full test too.

### Real PSP, run 5 (version of 2026-12-21 11:16, read 2026-12-22) and a quick audit
- Logs and pictures: build/run/card_2026-12-22. No crash; bench 65 of 65 checksums; menu to chapter 2, left normally; memory level at 31.2 MB over an hour.
- Menu fix works: 1 of about 530 pictures skipped (before 754 of 1,569), GE 12.2 ms. Lower floor 18 of 3,582 and 5 of 960. All other rooms 0-5 skipped.
- But the menu fell to every second picture for 54 minutes after one late visit (GE 12.8 -> 17.8 ms). Likely cause: a skipped picture left its layer work to the next one, which was then too slow again. Today's code drops the work of a cleared layer: with every second picture skipped the stamps halve exactly (107,407 -> 53,656). To confirm on the next run.
- The check for exact letters (`tryKinds`) now runs in `gfxInit`, not in the middle of a picture.
- Long session (187 minutes, PSP-1000 memory): 5 checksums differ, c4 1 and c7 4, all from `0 < path_index` (path 0 counts as none); the Mac program with path 0 used up shows the same. `check_long.sh` expects them now.
- Builder: program byte for byte the same as ours; only the menu icon and background picture differ.

### Sleep and wake (2026-12-22, PPSSPP only)
- Waking counts from the first sign of it. "Resume complete" may come only with the next power event, minutes later; the music and the clock waited for it, and a PSP-1000 could stand still that long. If every event is lost, the calendar clock tells, because it goes on during sleep.
- No sleep in the middle of writing progress (`sceKernelPowerLock`); what is still to be written goes to the card before the PSP sleeps; the card is told to finish writing (`sceIoSync`). Log lines wait for the card up to 3 s.
- After waking the game pauses if he is in a level (3 steps later, so the pause menu has a picture). Not in talks, menus or cutscenes.
- The clock is set again if it is ever found below 330 MHz; the sound output is opened anew after 50 errors in a row, the music decoder after 25 failed tries.
- New button script `wake`: files closed, video memory wiped, clock down, no "resume complete" or a late one; title, two levels, a home, the credits. PPSSPP cannot really sleep, so the real PSP has the last word.
- Full test: 22 of 22.

### Menus (2026-12-22, PSP model and PPSSPP; the chip's times are estimates from counted points, fitted to times of the real PSP)
The user found opening the pause menu laggy. The menu itself was cheap; the step that opens it was not: 17.6 ms of CPU, plus two waits for the GE.
- The picture behind the menu is now copied by the GE inside the normal drawing list, without waiting and without the CPU touching every point. The search for unused surfaces (5 ms) is left out on the way into the pause menu and back.
- Times are kept as counts instead of lists, so the report about a room no longer sorts thousands of numbers (9 ms), and it is written 45 steps after the room was left. New line in the log: `enter ROOM took N ms, ...; then the worst step ..., GE ..., pictures skipped`.
- Text layers are copied only where they hold something (blocks of 8 x 4 points), and their five copies share the corners. Neighbouring pieces must share corners on a tilted copy: without that, rounding leaves gaps (seen as bright and black lines in the credits' names; fixed by `cellsOf`/`around`).
- Scan lines are drawn as lines without a texture, in every room: 1.6 -> 0.3 ms. The credits' light spots are drawn within their outline instead of the whole square.

| ms | opening | back | pause | title | controls | levels | score | unlock | credits | band |
|---|---|---|---|---|---|---|---|---|---|---|
| CPU before | 17.6 | 9.9 | 6.6 | 10.8 | 10.1 | 7.8 | 8.9 | | 9.2 | 9.2 |
| CPU now | 6.9 | 10.0 | 5.9 | 8.5 | 8.8 | 7.4 | 10.3 | | 9.5 | 10.6 |
| GE before | | | 6.0 | 16.3 | 15.5 | 9.8 | 11.7 | 9.8 | 19.7 | 9.7 |
| GE now | | | 3.8 | 13.3 | 8.6 | 7.2 | 9.8 | 7.2 | 14.3 | 8.9 |

Pictures against v1.0 (285, exact renderer): pause, level select, chapter, unlock and most others identical to the point; tilted text differs by rounding in up to 0.8% of the points; distance to the Mac's pictures the same or smaller (0.397/0.491/0.411/1.954% of points off; v1.0: 0.397/0.495/0.412/1.954%). Two level pictures had the first scan lines one row off in v1.0 and are right now.
Tools: `COUNT=1 ./build_psp.sh` (counts points, runtime/gecount.h), `tools/menus.py` (recordings of menus), `tools/gefit.py` (points to time).

### Pause menu again (2026-12-22, model and PPSSPP; the user still saw it lag on the PSP)
The change above only made the calculations faster. The PSP model and PPSSPP do not time the memory card, and the logs of the real PSP show 37-113 ms for changing rooms. Pausing is a change of rooms.
- The pause menu's room (28 bytes) was read from the card at every pause. It now stays in memory from the start: pausing and going on read nothing (counted: 0 reads).
- For 1.5 s after pausing or going on, the log is not written to the card. Before, that came within 0.2 s, in the middle of the opening.
- Lateness is forgotten when the menu opens or closes, so no pictures are left out to catch up.
- The menu is there at once instead of sliding in for 20 steps (the user's wish; `CHANGES` of objPauseUpdated in tools/project.py). Closing is unchanged. It can also be closed at once now; before, only after the 20 steps.
- Expected results of the scripts `modern`, `dpad` and `fight` are new: shorter pauses, so other random numbers. Same rooms in the same order.

### Screen tearing (2026-12-22; somebody playing on the PSP thought there was a lot of it)
- Possible before, on a real PSP: the game waited for the refresh and then changed the picture itself. The sound threads go first; if they held it up for longer than about 0.8 ms, the change came while the screen was being drawn. How often is not known: mixing was only ever timed in PPSSPP (0.16 ms per 11.6 ms).
- Now the change is handed over before the wait and the system makes it at the refresh (`show` before `vblank` in gfx_ge.cpp). No picture comes later or earlier than before.
- Checked in PPSSPP with a throwaway build that held the game up for 3 ms after every refresh: 12300 of 12300 pictures changed at the refresh, none missed. 0 of 207 checksums differ.
- The log line "refresh noticed too late N times" counts the moments that would have torn before.
- Not tearing, and unchanged: the scan lines jump to a random place at every step (as in the original), and with the view tilted by a degree or so, straight lines get steps of one point that wander along.

### Main control preset from the PSP demo (2026-12-27)

- Read `HMPSP-demo1---.ISO` (`PSP_GAME/USRDIR/games/game.psp`, GameMaker Studio `FORM`/`GEN8` data): its `init_controls` script, `game.ini` PSPSDK mappings, title controls screen (`ctrl_text`/`ctrl_subtext`), tutorial text and player/camera scripts define one main PSP preset: D-pad walks and aims; Cross executes/interacts; Circle skips dialogue; Square locks the aim (holds the facing while moving); Triangle locks onto the nearest enemy; L picks up/throws; R attacks; Start pauses; analog stick unused.
- **Modern** (the PSP default for a new save) is now that main preset. **Classic** is unchanged, and **D-Pad** keeps the earlier Modern tuning with stick and D-pad changed over for drifting sticks.
- `runtime/controls.cpp`: the Modern base scheme gives the preset its bindings and tuning (D-pad only, no face aiming, Cross finish, Triangle lock, Square look/aim hold, Circle skip). `runtime/controls.h` turns the D-pad into the 8-way walk/aim stick and ignores the analog stick; Square freezes the aim direction while moving (and still looks ahead while standing); Circle skips dialogues, the tutorial and dream cutscenes; Cross sends Space for execution/ground kills and a separate interaction channel.
- `runtime/engine.cpp`: that interaction channel (and the related flags on `Input`) makes Cross use the original mouse interaction events (right/left press, held clip/dumpster/computer events) while R only attacks through the player's held-button handler and L only picks up/throws/skips for players and skip objects. Normal presets and replays keep the old mouse event flow unchanged.
- `runtime/layout.cpp` and `tools/project.py`: Controls page, tutorial and HUD prompts now name the chosen buttons: Aim shows the D-pad, Look shows Hold Square, Lock shows Tap Triangle, Finish/Human Shield Show Cross, Pick Up shows L, Skip Dialogue shows Hold Circle (new `skip` binding, also in `controls.txt`). The Controls page screenshot for Modern was checked.
- Tests: Metro replay 0 of 207 checksums differ; `tests/data.py data right`; `tests/lifts.py` 4/4; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20 (the `modern` script now exercises the demo preset; the old Modern script is kept as `pad_legacy_modern.txt` for the D-Pad swap test, and the obsolete Modern = D-Pad identity check was removed because the presets are now different); `./check_pictures.sh 4` and `USUAL=1 ./check_pictures.sh 4` both 164/164.

### Real PSP crash at the main menu with Russian language (2026-12-27)

- The user's real PSP (firmware 6.60, PSPLink) crashed at the `rmDennatonSplash` -> `rmMenu` transition: `Exception - Address load/inst fetch`, EPC inside `locS()` (`0x08A54DDC`), BadVAddr `0x08B9527E`, RA inside `e_objTitleUpdated_0_0`.
- `data/lang` puts each language's offset table directly after variable-length code and name strings, so most tables (including Russian at 2-byte alignment) are not 4-byte aligned. `translated()` dereferenced them as `const uint32_t*`; the PSP emitted `lw` and raised an alignment exception on the first translated string in the main menu. English happened to skip `translated()`, and PPSSPP did not trap it.
- `runtime/lang.cpp` now keeps the offsets as byte pointers and reads both offsets with `memcpy()`; the PSP compiler emits safe `lwl`/`lwr` pairs for every language.
- Verified on the real PSP through PSPLink with the user's Russian save: full intro, main menu reached and ran through its 360-step report, then entered the tutorial (1900+ steps total) without any exception. `python3 tests/data.py data right` and Metro replay 0 of 207 checksums differ; Mac and PSP builds pass.

### Modern preset: walking on the analog stick (2026-12-27)

- **Modern** (the PSP demo / Maxim's port preset) now walks with the **analog stick** in any direction (`full = 1`, `rest = 34`) and aims with the **D-pad**; the rest of the preset is unchanged: R attacks, L picks up/throws, Cross executes/interacts, Circle skips dialogue, Square holds the aim (and looks ahead while standing), Triangle locks onto the nearest enemy, Start pauses.
- `runtime/controls.h`: the D-pad is no longer turned into a virtual analog stick in Modern; it feeds the eight-way aim direction while the stick drives movement. `runtime/controls.cpp` / `controls.h`, `runtime/layout.cpp` / `layout.h`: Modern tuning and prompts now show Walk = stick, Aim = D-pad.
- `tools/project.py`: the French-mask controls line also asks `prompt("aim")` so it names the D-pad for Modern (same face-button icons for Classic/D-Pad).
- Updated tests: `tests/scripts/pad_modern.txt` drives walking with stick coordinates instead of D-pad bits; its state history still matches `tests/expect/modern.txt` step for step (the exact 8-direction stick positions reproduce the old D-pad movement).
- Verified: Metro replay 0 of 207 checksums differ; `tests/data.py data right`; `tests/lifts.py` 4/4; `./check_translation.sh data/gmx 2` 9628 runs, 0 differ; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20. Manual Mac check confirmed stick walking, D-pad aiming while standing, and strafing with stick + D-pad; Modern Controls page shows the stick for Walk and the D-pad for Aim.
- Rebuilt `build/hm`, `build/hm_check`, `build/psp/HOTLINE/EBOOT.PBP` (also HMBENCH and HMPACKED) and the PSPLink debug copy.

### Code readability pass (2026-12-27)

- Added `.clang-format` (LLVM base, 2-space indent, left-aligned pointers, 120-column limit, comments reflowed, short blocks/functions/ifs/lambdas kept on separate lines, includes never reordered) and `pyproject.toml` (`black`, 120 columns).
- Formatted the hand-written C++ (`runtime/*.cpp`, `runtime/*.h`, `tests/*.cpp`, `tests/*.h`, `tools/pspmodel/mx.cpp`) with `clang-format`: the manual code no longer packs several statements or long float expressions on one line; all formatted C++ lines are at most 120 characters (previously up to 926). Generated `build/gen` code and vendored `spike/third_party` are left untouched.
- Formatted the Python tools and tests with `black`; all Python compiles. `docs/BUILDING.md` now records the formatting commands.
- Behavior is unchanged: Mac and PSP rebuilds have the same code/data/bss sizes as before the formatting pass; Metro replay 0 of 207 checksums differ; `tests/data.py data right`; `tests/lifts.py` 4/4; `check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20; `./check_pictures.sh 4` 164/164 pictures of 44 rooms, 0 failed. Rebuilt `build/hm`, `build/hm_check`, `build/psp/HOTLINE`, `HMBENCH`, `HMPACKED` and the PSPLink debug copy.

### Pause menu in every room (2026-12-28)

- Rooms using `objEffectorInstant` (the bonus and community rooms `rmTestLevel*` and `rmNew*`) restarted the floor on Esc/Start instead of opening the pause menu. They now enter `rmPause` like the main rooms.
- Pausing no longer creates a checkpoint. The pause menu leaves `global.paused=1` until the room starts again: `objEffector` consumes it there to skip `scrCheckpoint()`, while `objEffectorHouse`, `objEffectorHospital` and `objEffectorInstant` clear it in their Room Start events so every room resumes cleanly. Only real room starts and checkpoints save `tempsave.sav` now.
- Verified pause, resume and movement in normal rooms (`rmTutorial`, `rmAlley`, `rmHouse1Downstairs`, `rmHospitalTopFloor`) and in `rmTestLevel1` and `rmNew2` in PPSSPP.
- `./check_pads.sh 6`: 20/20 button scripts pass.

### Pause menu smoothness on the real PSP (2026-12-28)

- The remaining pause stutter depended on the room: the CPU snapshot in `beGrab()` waited for the previous GE frame (up to about 9 ms in busy rooms) and then copied, downsampled and wrote the picture back (up to another 4.5 ms). `beGrab()` now appends a GE pass that draws the currently displayed buffer directly into the reserved 256x128 video-memory snapshot tiles, with the same horizontal sampling as before so the Mac/PSP picture check stays within its limit. The pause-opening step takes 1-3 ms on the real PSP and shows its first picture without a skipped frame.
- The log thread now writes neither the log nor a pending `save.dat` while the pause room is open; sleep and leaving the game still flush both. A real-PSP test with `trace` enabled showed the log file unchanged for the whole 9-second pause, then flushed on exit.
- Real PSP (PSP-3000, firmware 6.60, PSPLink) pause measurements in `rmTutorial`, `rmHouse1Downstairs`, `rmAlley`, `rmPoliceHQFloor1`, `rmEurogamer` and `rmTestLevel1`: `enter rmPause` 1-3 ms (7 ms once in `rmEurogamer`), pause menus ran at 60 Hz with 0 skipped pictures (199-499 frames per run), CPU average 3.8 ms, GE average 9.5 ms (worst 12.6 ms). Three pause/resume cycles in one room also opened in 2 ms each without a crash or skipped picture. The snapshot was also checked in direct mode against the normal renderer (12 of 129,600 pixels differed).
- `./check_pads.sh 6`: 20/20 button scripts pass. `./check_pictures.sh 5`: 164/164 pictures of 44 rooms pass (worst `rmTrainstationDownstairs` pause frames 2.9%, limit 5%).
- The local `EBOOT.PBP` now packs only `ICON0.PNG`, `PIC0.PNG` and `PIC1.PNG`; the `ICON1.PMF` and `SND0.AT3` slots are empty, those two source files are removed from `data/psp`, and `build_psp.sh` leaves those slots empty.

### Pause menu animation, full-resolution background and resume camera (2026-12-28)

- The pause menu uses its original slide/fade appearance animation again: `tools/project.py` no longer overrides `blacky`, `blur` and `textdir2` to their end values on `objPauseUpdated` creation. Selecting Resume (Cross or the menu's pause key) while the menu is still animating in now closes it from wherever the fade has reached instead of ignoring the press until the animation finishes.
- The pause background is captured at the full 480x270 game resolution by a GE pass that draws the displayed frame 1:1 into five reserved video-memory tiles as a 512x270 linear RGB565 texture, which the pause menu samples unswizzled. The chip does the copy and the RGBA8888 to RGB565 conversion without a CPU copy, a CPU read of video memory or an extra main-RAM allocation; the old 256x128 snapshot and its two reserved tiles are gone, leaving nine surface tiles available. In PPSSPP the pause-opening step takes 0 ms and the pause menu shows the picture from its first animated frame. Real-PSP timing of the full-resolution snapshot is still pending because the PSP was disconnected from USB.
- The final fade-out frame no longer clears the screen: the pause menu schedules the return to the game room but keeps drawing its last frame instead of deleting the background and returning early from its Draw event, which had produced one black frame on every resume. The snapshot sprite is dropped after the room switch, when the frame has been drawn and the texture is no longer needed.
- Room Start camera setup is skipped while `global.paused=1` in `objPlayerMouseHouse`, `objPlayerHospital`, `objPlayerShieldMouse`, `objPlayerController`, `objMCBartender` and `objTrain`, so returning from the pause menu no longer snaps the camera back to the player in the pizzeria cutscene and the same house/hub rooms. `objPlayerMouseHouse` still clears `global.maskon` on resume.
- `tests/expect/dpad.txt` and `tests/expect/fight.txt` were updated for the new pause timing. `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4`: 20/20 button scripts pass. `./check_pictures.sh 5`: 164/164 pictures of 44 rooms pass (pause frames 0.2% of points off, within the 5% limit). `clang-format --dry-run --Werror runtime/gfx_ge.cpp` passes.

### Fade final frames, pause return and first pause (2026-12-28)

- Every fade that finishes inside a Draw event now ends its final frame black instead of showing one un-faded or previous frame: `tools/project.py` appends a guarded full-screen white subtract rectangle at the end of the fade-drawing Draw events when `fade`/`endfade` is 1 and the fade amount has reached 0. `objEffectorHouse`, `objEffectorInstant` and `objDizzy` keep the fade flag on for that transition frame; `objDizzy` runs the guard inside `with objEffectorHospital`, whose fade variables it draws. `objEffector` (whose fade advances in Step) has the same end-of-Draw guard, and `objTitleUpdated` uses `scrMainMenuFadingDraw(c_white, c_white, c_white, c_white)` for its final title-fade frame. Fade-in-only objects need no guard.
- When a Step event changes room before the next draw (`if (!pend) drawFrame()` is skipped), the PSP runtime now presents the picture already drawn (`gfxPresentSkip` -> `bePresentSkip`) instead of leaving an earlier frame on screen. In direct mode it waits for the refresh; in normal mode it waits for the GE, shows the ready buffer and refreshes. Captured title fade frames 125-126 are pure black with fade-in starting at 127; pause Quit frames 1615-1617 are pure black before the menu fades in; forced room transitions show only the new fade. On pause resume the final pause frame is drawn on the return step and no black frame appears.
- The first pause after Start Game no longer has to unpack the pause menu's fonts: `gfxWarmFont`/`beWarmPicture` unpack the sheets of `fntUnlock` and `fntMenu` when the layout and language are read at startup (`schemeRead`) and after changing language (`lang_set`), using the pack's picture count instead of relying on spare-time art loading. In `rmTutorial` the art counter before the first pause is now 14 sheets / 432 KB (13 / 304 KB before) and stays there without unpacking during the pause; `enter rmPause` takes 0-3 ms in PPSSPP on the first and later pauses. Real-PSP measurement of the first pause is still pending because the PSP was disconnected.
- Returning from the pause menu preserves the game's random sequence again: the pause draw used to consume two extra `random()` calls in `drawVignette()` after scheduling the room change, which changed later state checksums. `objPauseUpdated` now reuses the previous frame's cached vignette circle and colour on its final return frame and schedules `room=global.lastroom` at the end of Draw; `drawVignette` stores the colour it drew. State histories (`tests/expect`) match without changes.
- Verification: Metro replay 0 of 207 checksums differ; `tests/data.py` data right; `tests/lifts.py` 4 lifts, 0 failed; `./check_translation.sh data/gmx 2` 9628 runs, 0 differ; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20 button scripts pass; `./check_pictures.sh 5` 164 pictures of 44 rooms compared, 0 failed. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP` and `build/psp/HMBENCH` were rebuilt; `build/run/pspdebug/HOTLINE` was refreshed with the current `EBOOT.PBP` and `hotline.prx`; the PSPLink host folder has no test files.

### Score screen speed and house transitions (2026-12-28)

- The score screen (`objScoreStats`) redrew its whole text surface every Step and the PSP spent much of the score-stats and final-total phase on CPU text work and graphics-chip work. Changes:
  - `runtime/core.cpp`: `str()` uses a fast integer path for whole numbers and keeps the exact `snprintf` formatting for fractional values.
  - `runtime/gfx.cpp`: `text()` avoids per-line string allocations for simple single-line text, computes line width and the glyph transform once per string, skips per-glyph colour merges when all four colours are equal, and emits glyph quads directly.
  - `runtime/gfx_ge.cpp`: surface tile clear/copy scissoring now stays inside the surface's real edge tiles instead of always using a full 128x128 tile.
  - `tools/project.py`: `objScoreStats` keeps every second stacked wave copy and bottom-total copy (plus the last copy), and hoists repeated trigonometry and number-string conversions out of the per-copy loops. The animated echo is slightly sparser; the same score numbers and colours are shown.
- On a 500-step synthetic score-screen recording (zero rows, then the bottom total), the PSP model's CPU time fell from 5.30 to 3.86 ms per step in the rows phase and from 6.60 to 4.61 ms in the bottom-total phase. The fitted GE estimate fell from 8.84 to 7.98 ms (rows) and from 10.76 to 9.82 ms (bottom total). In `check_pictures.sh 5`, `rmScore` went from 1.54 to 0.83 ms logic, 2.19 to 1.40 ms CPU total, 148 to 117 batches, and 11,019 to 7,725 blood stamps; score pictures stayed within 0.1% of the pixels (limit 5%).
- The house transition freeze was a fade-guard regression: when `objEffectorHouse`, `objEffectorInstant` and the wrapped `objDizzy` stopped clearing `fade` in their else branch, the guarded fade-out reset `fade=0` in the same Draw event before the next frame could execute the room-change else branch, leaving the persistent player/effector state stuck on black. The else branch now sets `fadeEnd=1`, the guard keeps `fade` through that frame and resets `fade=0; fadeEnd=0` only when `fadeEnd=1`, so the room change runs on the next frame.
- Verified repeated crossings rmSequence2 -> rmSequence2Downstairs -> rmSequence2 -> rmSequence2Downstairs and the same for rmSequence1, plus rmHouse2Downstairs <-> rmHouse2Upstairs; every crossing reached the opposite room and stayed there.
- Full checks after the changes: Metro replay 0 of 207 checksums differ; `tests/data.py` data right; `tests/lifts.py` 4 lifts 0 failed; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20; `./check_pictures.sh 5` 164/164 pictures of 44 rooms pass. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP`, `build/psp/HMBENCH` and the counting build were rebuilt. The PSP was not connected to USB, so real-hardware timing remains to be checked.

### Tutorial lighting corner and pause opening (2026-12-28)

- The wall visible at the bottom-right in the tutorial was a lighting-surface coverage gap: the view is tilted by `view_angle` (up to about 2.7 degrees at the room corners), which pushes the rotated 480x270 viewport about 6 px sideways and 11 px vertically beyond its axis-aligned rectangle. The night/light overlays (`objTutorialLight`, `objLightingEngine`, `objSequence12Light`) were 500x288 or 500x272 at `view_x-16, view_y-16`, leaving only 4 px on the right and 2 px (or less) at the bottom, so the wall below the surface showed without the subtract darkening. All three now use a 512x304 surface (16 px margin on every side; the tutorial fallback also uses 512x304 instead of 432x288). In the Mac tutorial capture with the player at (160, 80) looking at the bottom-right corner, the bottom-right 30x30 corner changed from max brightness 13 (visible wall) to 0.
- The pause menu's stacked text copies are thinned like the title and score text: every second copy plus the last one remain, preserving the animation while lowering the pause menu's estimated GE cost on the 320-step model recording from 7.81 to 7.59 ms average and from 8.42 to 8.10 ms peak.
- The pause menu font sheets (`fntUnlock`, `fntMenu`) are pinned in the unpacked-art arena so they cannot be evicted and unpacked again on the first pause after a heavy room or on PSP-1000 memory; switching language unpins and rewarms them, and waking from sleep rewarms them before the automatic pause.
- Pausing now moves the room's tile and hidden-layer vectors into the persistent stash when nothing else shares them, instead of copying up to 2560 tiles (about 92 KB in the largest room) on entry and again on resume; checkpoints that share the stash still get a copy.
- The log/save thread is put into quiet mode before the Start step that opens the pause menu, and the flag is cleared if pausing is not possible (for example during a room fade), so a memory-card log write cannot start during the pause opening step.
- Checks after these changes: Metro replay 0 of 207 checksums differ; `tests/data.py` data right; `tests/lifts.py` 4 lifts 0 failed; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 4` both 20/20; `./check_pictures.sh 5` 164/164 pictures of 44 rooms pass. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP` and the counting build were rebuilt. Real-hardware timing of the pause opening remains to be checked because the PSP was not connected.

### Level memory leaks (2026-12-28)

- Long sessions could hit `The game ran out of memory.` in the middle of a level. The leaks and retention were:
  - `game_load` created a new path and grid on every reload and never reused or freed the old ones; path tracking entries stayed in `pathAt` after their instances were gone. Paths and grids now reuse slots, instance paths are released when the instance is destroyed, and unreferenced paths, grids and path entries are swept at room changes, checkpoints and resets.
  - Persistent rooms kept full live `Instance` copies in `Stash` beside the packed checkpoint copies, and `readyFor` prefetched copies of those live stash rooms for every checkpoint, so `pad_fight` under PSP-1000 memory had only 867 KB free. Persistent rooms are now stored only as packed `Kept` data and restored from it, and checkpoints prefetch only the current room.
  - Old runtime checkpoints (`tempsave.sav`, `restart.dat`) stayed allocated across level transitions and restarts. They are now dropped when a level ends (score/chapter rooms) or the game restarts/resets, and their unreferenced saves, paths and grids are freed.
  - The global `ds_list` objects (`roomlist`, `bonuslist`, `showlist`) were recreated on every title/level without freeing the old ones; they are created once and cleared instead. `objSurfaceManager.surflist` is destroyed in its Destroy event and cleared at Room Start; game restarts also clear all lists and reset the global list handles.
  - Each pause appended a new sprite entry and a new graphics picture slot even after dropping the previous pause background. The pause screenshot now reuses one sprite slot and dropped picture slots are reused in both backends; picture drops also bounds-check their IDs.
- Full-game stress: all 20 chapter recordings chained in one PSP-1000 run (71 minutes of game time) finished with 0 checksum differences, 0 dropped rooms or pictures and no out-of-memory; least free memory stayed at 3.1 MB. Repeated pause/resume and fight runs under PSP-1000 memory also end cleanly with 20/20 scripts passing.
- Verification: `./check_translation.sh data/gmx 2` 9628 runs, 0 differ; `python3 tests/data.py data right`; Metro replay 0 of 207 checksum diffs; `./check_pictures.sh 5` 164 pictures of 44 rooms pass; `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 6` both 20/20 button scripts pass. PSP-1000 least free memory rose from 867 to 4126 KB in `pad_fight`, 1648 to 4032 KB in `pad_modern` and 1960 to 3866 KB in `pad_dpad`. Repeated death/reload runs on the Mac stay flat at about 10.85 MB instead of growing.

### Pause menu per-frame cost (2026-12-29)

- The pause menu's background was drawn twice per frame from the same snapshot texture, two translucent copies with the same tint and subpixel offsets. Two normal alpha layers with alphas a1 and a2 equal one layer with alpha `1 - (1 - a1)(1 - a2) = 0.96 + d*d`; the Draw event now draws one full-screen sprite with that combined alpha and drops the unused offset trigonometry. The menu animation and its random sequence are unchanged, and the single draw is at the snapshot's centre.
- On the 1600-step, four-room model recording with two pause/resume cycles per room, the fitted GE cost of the 79 pause frames fell from 7.59 to 5.49 ms on average and from 8.10 to 5.99 ms peak (`COUNT=1 ./build_psp.sh`, `tools/gefit.py`). The first pause frame fell from 5.98 to 3.87 ms; that frame also carries the GE snapshot copy, so the extra headroom keeps the opening picture inside one refresh even on real hardware.
- Checkpoint prefetch and old-checkpoint freeing (`readyStep`) now pause while the pause room is open; they resume in gameplay and cannot add checkpoint copies or frees to the pause menu's frames.
- Verification: `./check_translation.sh data/gmx 2` 9628 runs, 0 differ; `python3 tests/data.py data right`; `tests/lifts.py` 4 lifts, 0 failed; Metro replay 0 of 207 checksums differ; `./check_pictures.sh 5` 164 pictures of 44 rooms pass (the `rmTrainstationDownstairs` pause frames' difference from the Mac went from 0.2% to 0.0%); `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 6` both 20/20 button scripts pass; the UBSan/ASan checker ran pause/resume cycles in `rmTutorial` with no diagnostics.

### Original gamepad lock-on (2026-12-29)

- The Modern/D-Pad lock button now follows the original game's gamepad lock-on instead of the earlier assisted/limited version:
  - a tap toggles a hard lock;
  - acquisition takes the enemy nearest to the cursor point (`player + cursor offset`, including the original look-ahead factor), with no distance limit, no cone and no line-of-sight/wall check;
  - while locked the aim follows the target at any distance/off-screen until the target is gone or the button is tapped again, like the original `global.enemy`;
  - there is no D-pad target switching while locked (the original does not switch targets);
  - the lock owns the game's `global.enemy`, so the original red cursor and `sndLock`/`sndRelease` effects now play; enemy scripts that hand the lock to a new instance are followed through `global.enemy`, and leaving play/pausing clears it;
  - our expanded target coverage (SWAT, prisoners, fat men while hittable, and the biker's extra enemies) is kept.
- Updated `tests/expect/modern.txt`, `dpad.txt` and `fight.txt` for the intended lock behavior; the other button scripts produce the same states.
- Verification: focused Mac script checks nearest-cursor lock, cursor position, `sndLock`/`sndRelease` and unlock; `./check_pads.sh 6` 20/20 and `SMALL=1 ./check_pads.sh 6` 20/20; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `python3 tests/data.py data right`; `tests/lifts.py` 4 lifts 0 failed; Metro replay 0 of 207 checksums differ; `./check_pictures.sh 5` 164 pictures of 44 rooms pass.

### Sleep and power callback (2026-12-29)

- The power callback now classifies events by their documented flags: `POWER_SWITCH`, `SUSPENDING` and `STANDBY` request sleep (setting `tired` once and poking the `hurry` semaphore to flush log and progress), `RESUMING` wakes at once, and `RESUME_COMPLETE` wakes only while still tired as a fallback if `RESUMING` was missed. Sleep bits are checked before `RESUME_COMPLETE`, so a deferred resume-complete combined with the next `POWER_SWITCH` does not hide the new sleep request. `AC_POWER`, battery and `HOLD_SWITCH` events are ignored instead of being mistaken for wake. The calendar-clock fallback (`slept()`) remains if every wake event is lost.
- The callback is registered on an automatic slot (`scePowerRegisterCallback(-1, ...)`, failure logged), and the log/save thread plus its `hurry` semaphore are created before the callback thread starts so a sleep request during launch can still flush.
- Verification: `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 6` both pass 20/20 (the wake script still completes five simulated deep sleeps with files closed, video memory wiped and clock lowered; on PSP-1000 memory the sleep script still releases the borrowed memory four times). Real-PSP sleep/wake remains to be confirmed on hardware.

### Chapter memory crashes and pause opening (2026-12-29)

- The real PSP-3000 heap is about 43.9 MB (the emulator normally gives 48.9 MB). Two changes keep enough headroom through chapters 7, 8 and 10 (`Hot & Heavy`):
  - `runtime/gfx_ge.cpp`: the unpacked picture arena is capped at 12 MB on the larger-memory PSP instead of allocating room for all 26.9 MB of sheets; spare-time prefetching loads every sheet ahead only when the whole set fits. Free tile caches are capped at 8 small and 4 full tiles (video-memory tiles still return to their pool), so tiles no longer accumulate in RAM after busy rooms.
  - `runtime/gfx.cpp`, `runtime/gfx.h`, `runtime/engine.cpp`, `runtime/engine.h`, `runtime/gfx_ge.cpp`, `runtime/gfx_soft.cpp`: `surfaceSweep` now receives the surfaces still named by live globals and instances as well as every surface named by stashes and checkpoints. Surfaces kept only by a stash or checkpoint release their pixels (`beForget`) while keeping their surface number valid and remembering the last clear colour, instead of holding tiles through every room of a chapter. The software backend clears them the same way.
  - `runtime/engine.cpp`: packed checkpoints shrink their word, index and path vectors when they have more than a quarter spare (previously only in PSP-1000 mode); `runtime/gfx_ge.cpp`: the credits glow's hull cache is cleared on stop.
- On a simulated real PSP-3000 heap (`PSP_HEAP_THRESHOLD_SIZE_KB(9216)`, logged `memory for the game: 43851 KB`), clear-path replays through the previously crashing chapters finished with no out-of-memory, dropped picture or missing room:
  - chapter 7: 20,811 steps, 0 of 346 checksums differ, least free 18,122 KB;
  - chapter 8: 20,821 steps, 0 of 347 checksums differ, least free 17,609 KB;
  - chapter 10 (`Hot & Heavy`): 20,841 steps, 0 of 347 checksums differ, least free 18,053 KB;
  - all 20 chapter recordings run through `check_psp.sh`: 20 recordings, 0 failed, least free 17,519 KB.
- Pausing no longer packs the gameplay room into the stash and rebuilds it on resume. The room's live objects, tiles, hidden layers and view variables stay suspended while `rmPause` runs, and resume puts the same objects back sorted by id; persistent objects stay live as before. Paths used by suspended objects are retained by `sweepPaths` and `keptPath`, and a checkpoint or restart while suspended is handled by dropping or packing them. On the PPSSPP timing logs, `enter rmPause` fell from 2-6 ms to 0-2 ms and resuming a busy room from up to 46 ms to 0-2 ms; all state histories in `tests/expect` are unchanged.
- Final build at the normal 4 MB heap threshold: `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 6` both 20/20 button scripts pass; `./check_pictures.sh 5` 164 pictures of 44 rooms, 0 failed; `./check_translation.sh data/gmx 2` 9628 runs, 0 differ; `python3 tests/data.py data right`; `tests/lifts.py` 4 lifts, 0 failed; Metro replay 0 of 207 checksums differ. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP` (including HMBENCH/HMPACKED) and `build/run/pspdebug/HOTLINE` were rebuilt.
- Grade/unlock sound was checked against the original game data and Linux executable: `objScoreDetails` has no hit/grade sound, `objMaskUnlock` has no sound, and `objWeaponUnlock` plays `sndSplashFace`; no sound was added to the score grade.
- The full black frame at floor transitions was checked against the original fade code: `objEffector` fades `amount` from 180 to 0, draws a subtract-white black frame at 0, then changes room on the next step while the old fade state also draws black; the PSP runtime's present-skip shows that black frame for the same two refresh intervals before the new room's fade-in starts at amount 5. No change was made to the fade.

### Steam achievements (2026-12-29)

- Full local implementation of the 35 Steam achievements: `tools/achievements.py` holds their API names, hidden flags, progress thresholds, all nine localizations and icon hashes. The Steam schema only ships English names/descriptions; the other eight languages are authored translations, checked against the language font atlases (`data/lang/fonts.json`) and simulated for every name, description and UI label without truncation.
- `runtime/ach.cpp` loads `data/pack/ach.bin` (packed as `data/psp/ach.z`), keeps unlocked bits and the five progress stats in `achv.dat` inside `save.dat`, and exposes `ach_unlock`, `ach_inc_stat`, `ach_check_final` and `ach_open`. `tools/project.py` routes the game's `SteamSetAchievement` / `SteamIncStat` / `SteamCheckFinal` scripts to those builtins, so all 29 existing game calls and the five progress stats trigger as on Steam; `ACH_ACHIEVEMENT_WHORE` unlocks when the other 34 are set. Mac checks covered direct unlocks, progress stat increments, the 1989+whore threshold case and save persistence.
- Icons come from the owner's local Steam cache or Steam's public image CDN on export, are reduced to 64x64 small-palette PNGs under the git-ignored `data/ach/icons/`, and are packed as 36 dummy font pictures (35 unlocked + one shared locked icon) after the game's fonts, leaving existing sheet indices unchanged (`tools/art_hints.txt` updated to 1721 sheets).
- Main menu has a localized **Achievements** tab (all nine languages); the page lists unlocked/locked entries, hidden `???` entries, progress bars and a detail panel. The presentation was redesigned away from cyan/rainbow/scanline styling to a warm Miami palette: wine/maroon panels, hot-pink selection, amber accents, cream text, native-size bitmap fonts and no scaling. The unlocked pop-up is 240x60 at the top-left, slides in from the left, uses the achievement icon, localized label/name and sound, and wraps long names to two lines. Native fonts are used instead of scaling a 0.75 pixel font because nearest-neighbour downscaling on the PSP lost thin letter strokes; one German name with a single word wider than the detail column falls back to the smaller native display font so it does not split mid-word.
- `tests/scripts/pad_save1.txt` gained one extra Down press because EXIT moved from index 3 to 4 after adding the Achievements item; existing expected state histories are unchanged.
- Checks after the final rebuild: `python3 tests/data.py data right` (9731 exact / 10 reduced pictures, 0 bad; 1721 sheets, 9741 pictures); `python3 tests/lifts.py` 4 lifts, 0 failed; Metro replay 0 of 207 checksums differ; `./check_translation.sh data/gmx 2` 9628 runs of 4814 pieces, 0 differ; `./check_pads.sh 6` 20/20 button scripts pass; `./check_pictures.sh 5` 164 pictures of 44 rooms compared, 0 failed. Mac screenshots verified the redesigned English/Russian/German/Japanese/other localized pages and pop-ups, including the longest three-line detail names.
- PPSSPP verified the final build: localized Achievements page rendered and navigated, English pop-up rendered from the left with localized name and sound, Russian page rendered with the language font, and the PSP-1000-memory screen opened with 12 sheets (438 KB) unpacked and 6442 KB least free memory, no dropped pictures. With all other achievements unlocked except `ACH_ACHIEVEMENT_WHORE` in a test save, loading automatically unlocked it and showed the pop-up; screen art reported 12 sheets (438 KB), pop-up 9 sheets (426 KB), `left the game normally`, `sound closed`. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP`, `HMBENCH` and `HMPACKED` were rebuilt.
- Not yet tested on real PSP hardware: screen/pop-up visual polish, input feel, memory headroom with achievements open in a real chapter, and save/sleep persistence across real memory-card writes. PPSSPP results are not hardware results.

### Achievements page redesigned like the Controls page (2026-12-29)

- The main menu now lists **Achievements** above **Options** (`START GAME`, `CONTINUE`/`CHAPTERS`, `ACHIEVEMENTS`, `OPTIONS`, `EXIT GAME`); `tools/project.py` swaps the indices and the old Escape path that selected the wrong item is corrected to select EXIT (index 4). `tests/scripts/pad_menu.txt`, `pad_controls.txt`, `pad_save1.txt` and `pad_save2.txt` gained one extra Down press for the new Options index; expected state histories are unchanged.
- Entering and leaving the Achievements page no longer plays a sound (the `r_sndMenuAccept` open sound and `r_sndMenuBack` close sound are removed from `runtime/ach.cpp`); list Up/Down sounds remain, and the achievement pop-up sounds are unchanged.
- The page now follows the Controls screen's look: a deep red field with dark palm silhouettes, thin black top/bottom bands, a centered gold-gradient `ACHIEVEMENTS` title, lime count/progress, quiet dark-red panes with thin gold top edges, orange/salmon list names, a translucent orange selection bar with yellow edge, lime check marks for unlocked entries, thin lime progress bars, warm shadowed detail text, and one centered yellow `↑↓ SCROLL    ○ BACK` hint line like the Controls footer. Long names still wrap within the detail column, with the single German over-wide word using the smaller native font as before.
- The slide-in achievement pop-up was redesigned to match: 260x66 at the top-left, dark burgundy gradient with a gold/copper double border and warm left stripe, a gold-framed 40x40 icon, orange/gold gradient `ACHIEVEMENT UNLOCKED` label, and cream-gold wrapped name (single-line names vertically centered next to the icon). It still slides in from the left and keeps its sound.
- Verification on the final build: `python3 tests/data.py data right`; `python3 tests/lifts.py` 4 lifts 0 failed; Metro replay 0 of 207 checksums differ; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` 20/20; `./check_pictures.sh 5` 164 pictures of 44 rooms 0 failed. Mac screenshots checked all nine languages on the page and pop-up, including the longest three-line detail names. PPSSPP checked the final PSP build in English and Russian: page rendered with 12 sheets (438 KB English, 596 KB Russian), pop-up rendered with 9 sheets (426 KB), 0 dropped pictures, `left the game normally`, `sound closed`; opening/leaving the page logged no extra sound starts. Not yet checked on real PSP hardware.

### Achievements animated background and blue pop-ups (2026-12-29)

- The Achievements page background now animates in the main menu's style: a slowly cycling deep red/plum/crimson sky gradient and a pulsing additive palm-tree tunnel that grows out from the centre and resets, generated deterministically from the page's `screenAge` without touching the game's random numbers. Five palm pairs are drawn behind the translucent panes, with slightly darker header/footer shading so the Controls-style foreground, gold title, lime checks and orange labels stay readable through the brightness cycle. The old static palm silhouettes are gone.
- The in-game achievement pop-up now uses a blue design that matches the title/game palette: deep navy glass gradient, cyan outer rim and soft halo, cool highlight line and blue/cyan left stripe, cyan-framed 40x40 icon, ice-blue gradient `ACHIEVEMENT UNLOCKED` label and cool white name (still 260x66, top-left, sliding in from the left; all names wrap to at most two lines in all nine languages; single-line names are vertically centred).
- Verification on the final build: `./check_pads.sh 6` 20/20 after the animated background/pop-up changes; Mac screenshots checked several animation phases and English/Russian/Japanese/German/Spanish pop-ups; PPSSPP checked the final PSP build: animated page rendered with 12 sheets / 438 KB and no dropped pictures (`CPU total` avg 3.58 ms, 0 frames over 16.7 ms in the scripted run), blue pop-up rendered with 9 sheets / 426 KB, `left the game normally`, `sound closed`, no extra sound starts on entering/leaving the page. Not yet checked on real PSP hardware.

### Achievements entry fade and vertical text centering (2026-12-29)

- Opening the Achievements page now plays the same Controls-style fade-in: a subtract-blended full-screen rectangle starts with the Controls `c_amount` teal/fuchsia/white transition at 10 and steps by 10 to 180 (about 18 frames), revealing the animated page from black without any sound. The overlay replicates the exact Controls colour formula and is skipped once complete.
- Text next to markers and icons is vertically centred using the actual glyph bitmap height (`textVisualH` / `topForCenter`) rather than assuming font line height: list row names and locked progress values centre on the row, lime check marks shift down one pixel to match, the detail `UNLOCKED`/`LOCKED` label centres on its square marker at y=70.5, header title and count share the same visual centre, footer hints centre in the bottom band, and single-line pop-up names centre on the icon frame. The same helper respects every localized font's glyph heights.
- Final checks: `./check_pads.sh 6` 20/20 after the changes; Mac captured the fade-in frames and verified aligned labels/list rows; PPSSPP final build rendered a mid-fade frame (`r00240`), the finished animated page and the blue pop-up with 12 sheets / 438 KB page and 9 sheets / 426 KB pop-up, 0 dropped, `left the game normally`, `sound closed`; `build/hm`, `build/psp/HOTLINE/EBOOT.PBP`, `HMBENCH` and `HMPACKED` rebuilt. Real PSP still pending.

### Achievements transitions match Controls; warm pop-up (2026-12-29)

- The previous single overlay fade was not the whole Controls transition; it is replaced with the same two-stage transition Controls uses:
  - Entry: selecting Achievements now lets the title menu run its own normal fade-out (`fade=1`, `c_amount` decreasing by 5 with the main-menu subtract tint, through `scrMainMenuSelections` -> `ach_open`). Once the menu is black, the Achievements page fades in with the Controls room formula (`c_amount` 10→180 by 10, aqua/fuchsia/white subtract, corners `color1,color2,color2,color1`). No sound is played.
  - Exit: Circle/Back starts the Controls room fade-out (`c_amount` 180→0 by 5 with the subtract corners `color2,color1,color1,color2`). When black, the page closes and the title menu instance is reset to `select=0`, `fade=0`, `c_amount=0` so the game itself fades the main menu back in from black (same as returning from the Controls room), selecting START GAME. No sound is played.
- The slide-in achievement pop-up is recoloured to the Achievements screen palette (deep wine glass gradient, gold rim and icon frame, orange/gold label, cream-gold name, left orange-to-gold stripe, and a small lime check matching the list checks) instead of blue, so it matches the all-achievements screen while remaining distinct over gameplay/title. Geometry, left slide, sound and vertical centring are unchanged; all nine-language wrapping still fits within two lines.
- Checks after the final build: `./check_pads.sh 6` 20/20; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `python3 tests/data.py data right`; `tests/lifts.py` 4/4; Metro replay 0/207. Mac frame captures confirmed the title fade-out -> black -> page fade-in entry and page fade-out -> black -> title fade-in exit with START GAME selected. PPSSPP confirmed mid-exit fade and clean return to the menu, warm pop-up rendering, 12 sheet page / 438 KB, 9 sheet pop-up / 426 KB, 0 dropped, `left the game normally`, `sound closed`. Real PSP still pending.

### Achievements letter heights and uppercase layout (2026-12-29)

- The game's native bitmap fonts draw lowercase letters shorter than uppercase letters (for example `fntDetails` uppercase ink is 7 px, lowercase 5 px), so mixed-case achievement names such as `Combo Master` showed visibly different letter heights. `tools/achievements.py` now exports all achievement names and descriptions in capitals (the existing authored translations stay intact in source; only the packed display strings are uppercased). All Latin/Cyrillic capitals and the localized font variants now render at one visual cap height.
- Layout was adjusted for the wider uppercase strings: the list pane widened to x10..236 with row names at x46 up to 170 px, the detail pane ended at x472 with 216 px name/description lines, and the pop-up widened to 290x66 with 218 px wrapped names (check accent moved with it). The detail title still falls back from `fntMenu` to `fntFeats` for over-wide words; `TIERKAMPFGERÄUSCHE` now fits on one line in both detail and pop-up.
- Fixed `wrap()` in `runtime/ach.cpp` so a line break caused by a trailing space no longer drops that space and joins the next word (for example `ANIMALS` + `FIGHTING` or `TWO BIRDS WITH` + `ONE STONE`); the rewritten wrapper still splits over-long words and preserves Japanese character wrapping. Simulation over all 35 achievements in all nine languages reports no overflow, truncation, bad word split or pop-up over two lines.
- Checks after the final rebuild: `python3 tests/data.py data right`; `python3 tests/lifts.py` 4/4; Metro replay 0/207; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` 20/20. Mac screenshots for all nine languages covered `COMBO MASTER`, the long names (`SOUNDS OF ANIMALS FIGHTING`, Russian/Polish/German/Japanese variants) and all nine warm pop-ups; PPSSPP verified the uppercase `COMBO MASTER` page (14 sheets / 446 KB for the all-unlocked save) and uppercase warm pop-up (9 sheets / 426 KB), 0 dropped, `left the game normally`, `sound closed`. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP`, `HMBENCH` and `HMPACKED` were rebuilt. Real PSP hardware verification is still pending.

### Achievements uniform glyph heights via international fonts (2026-12-29)

- Uppercasing removed the lowercase/uppercase height difference, but the English `fntMenu`/`fntFeats` glyphs themselves have hand-drawn varying cap heights (16-18 px in `fntMenu`, 12-14 px in `fntFeats`) and shorter/uneven digits (10-11 px in `fntFeats`), so `COMBO INTERMEDIATE` and the header `0 / 35` still showed letters/digits of different heights. The game's international font variants (`_INT`) already draw regular capitals and digits at one uniform height.
- Achievement UI now resolves `fntMenu` and `fntFeats` through the `_INT` variant in every non-Japanese language, including English (`langFontIntl`), while keeping the native English `fntDetails` small font for body/list/description text. All 35 English detail titles now fit in `fntMenu` (no `COMBO INTERMEDIATE` fallback to the smaller `fntFeats`), giving every English achievement the same title font and uniform 15 px letter/digit height; `fntFeats` popup/count text uses the uniform 11 px `_INT` digits.
- Pack metadata now stores per-glyph ink bounds (`inkTop`/`inkBot`, computed from the atlas alpha in `export_pack.py`; `export_psp.py` and `tests/data.py` parse the extended glyph records). `textInk`/`topForCenter` in `runtime/ach.cpp` centre text by its real ink box instead of the cell height, and the header count draws its digits in the uniform feature font with a pixel slash spanning the same ink height instead of the taller international slash glyph.
- Checks after the final rebuild: all 35 achievements in all nine languages simulated with the resolved fonts, `0` overflow/truncation/split/pop-up-over-two-lines problems; English detail titles all use `fntMenu` (35/35). Mac screenshots for all nine languages covered `COMBO INTERMEDIATE`, `COMBO MASTER`, `SOUNDS OF ANIMALS FIGHTING`, and all nine pop-ups; `35 / 35` and `0 / 35` counts render with uniform digits and a matching-height slash. PPSSPP rendered the `COMBO INTERMEDIATE` page (16 sheets / 610 KB on the normal memory build; 11 sheets / 590 KB with `SMALL=1`, least free 6311 KB on PSP-1000 memory) and the warm pop-up (9 sheets / 450 KB), 0 dropped, `left the game normally`, `sound closed`. `python3 tests/data.py data right`; `python3 tests/lifts.py` 4/4; Metro replay 0/207; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` 20/20. `build/hm`, `build/psp/HOTLINE/EBOOT.PBP`, `HMBENCH` and `HMPACKED` rebuilt; real PSP still pending.

### Achievements UI spacing and alignment polish (2026-12-29)

- Detail title moved 2 px up (cell top y=132); the separator line is now placed from the chosen title font's actual ink bottom plus descenders and the 2 px warm shadow, leaving two clear blank rows under the shadow instead of touching the letters (`COMBO INTERMEDIATE`, `GET A LIFE`, secret two-line titles and Japanese/Russian/German titles all checked). Description placement is ink-aware too: its first ink row keeps a consistent gap below the separator in native English `fntDetails` and `_INT`/`_JP` variants, with line count derived from the remaining panel height.
- Header title and count are centred on y=25 (the 9..40 header band between the top bar and the gold progress line) instead of sitting low against the line.
- The detail icon frame is symmetric (68x68: 1 px gold rim + 1 px dark padding around the 64x64 icon), the status square centres on the status text's ink, and description/line spacing was checked for a progress row (`0 / 1989`), hidden `SECRET ACHIEVEMENT`, long three-line names and fallback titles.
- Verification on the final build: all 35 achievements in all nine languages simulated with the final separator/description bounds (max description bottom y=222 inside the y=234 panel), 0 truncations/overlaps; Mac screenshots for all nine languages (`COMBO INTERMEDIATE`, `COMBO MASTER`, `SOUNDS OF ANIMALS FIGHTING`, progress `0 / 1989`, hidden and pop-up); PPSSPP final page (16 sheets / 610 KB, 0 dropped, clean quit/sound close) and pop-up (9 sheets / 450 KB, clean quit/sound close). `python3 tests/data.py data right`; `tests/lifts.py` 4/4; Metro replay 0/207; `./check_translation.sh data/gmx 2` 9628 runs 0 differ; `./check_pads.sh 6` 20/20. `build/hm`, `EBOOT.PBP`, `HMBENCH` and `HMPACKED` rebuilt; real PSP still pending.

### Fork synced with upstream: Classic restored, stick aim and points fix (2026-12-30)

- All six open pull requests (#19 sleep callback, #20 original lock-on, #21 pause snapshot draw, #22 memory cap/pause room, #23 original title/intro, #24 languages and achievements) are merged into upstream `main`. The combined upstream tree was built and checked before merging (Mac/PSP builds, `tests/data.py` data right, `tests/lifts.py` 4/4, translation 9628 runs 0 differ, 21/21 button scripts in PPSSPP, 164/164 pictures in 44 rooms, 0 of 207 Metro checksums differ).
- Fork `main` synced with that state while preserving the fork's own work (formatted tree, documentation reorganisation, pause-font warming, achievements UI extensions and PSP-demo Modern/D-Pad presets):
  - Restored upstream's **Classic** preset as a visible, selectable built-in layout instead of hiding it: `layoutNext` offers it, saves in `layout.dat` load it back, custom presets based on Classic keep their base and `bind` lines for Classic are read, `controls.txt` accepts `layout classic`, and the Controls page displays it in the cycle (Modern -> D-Pad -> Classic). No duplicate Classic preset is defined.
  - Ported upstream's aiming-with-the-stick option: `aim.dat` in the save, Up / Down on the Controls page (`layout_aim()`), `aimstick` in `controls.txt`, `AIM WITH` prompt/copy and `the stick aims` log line. In Classic the stick aims at any angle and the face buttons that aimed walk; in Modern/D-Pad it swaps the stick and D-pad roles. `tests/scripts/pad_stick.txt`, `stick1`/`stick2` expectations and the `stick` button-script test cover choosing and keeping it.
  - Ported the `scrGetFactor` fix from upstream: points are multiplied by 1 + alerted armed enemies instead of starting from 0. Kill points, grades and unlocks now match upstream; affected expected state histories were regenerated.
  - Kept the fork's game-source part titles without full stops (`PART ONE`, `PHONECALLS`, ...), updated `tools/source.sha256` to that source tree, restored `PPSSPP_BIN` priority in `run_ppsspp.sh`, and updated README / INSTALL / TESTING texts for the three built-in layouts (Classic, Modern, D-Pad), stick aiming and 21 button scripts.
- Verification on the synced fork build (Mac and PPSSPP only; no real PSP):
  - `PY=python3 ./build_mac.sh`, `PY=python3 ./build_psp.sh` (EBOOT 5.19 MB) pass; `tests/data.py data right`; `tests/lifts.py` 4/4; `check_translation.sh data/gmx 2` 9628 runs 0 differ.
  - Metro replay 0 of 207 checksums differ on the Mac, in PPSSPP (normal and PSP-1000 memory); `check_chapters.sh 12000 0 19` 20/20 chapters.
  - `./check_pads.sh 6` and `SMALL=1 ./check_pads.sh 6` both pass 21/21 button scripts, including the Controls page cycle through Classic and the stick-aim choice kept across restarts.
  - `./check_pictures.sh 5` 164 pictures of 44 rooms, 0 failed. Controls page and stick-aim prompts checked by the scripted page state; manual Mac script checks confirmed Classic face buttons walk with stick aim, stick aims at any angle, and Modern stick walking works.
  - `./check_all.sh quick`: 9 of 10 checks pass; the room sweep fails in this checkout only because the ignored `build/run/roomlist.txt` / per-room scripts are not present (pre-existing local data gap, same as the previous `all.prev` run), not due to the game code.
