# Testing in the Dolphin emulator

The project's proof is the byte comparison, not a play test. An emulator run answers a different question: does a changed
image behave like the original? It was used while functions were unfinished, and it is how to test an image that is
not identical to the original. This page has the method. The tools run Dolphin for Windows from WSL.

**State on 2026-12-16:** the exact image needs no test of its own, because its bytes are the original's. The image built
from source alone was played that day, through the opening of Mission 1 (below). The other results are from November and
December 2026, when some functions were still drafts.

## The two images

**The original with replaced functions.** `research/tools/add_probes.py FILE...` compiles the files, adds them to the original
image in an extra segment at the old start of free memory, and turns the first instruction of each function they replace
into a branch to the new one. Use it for test code (the probes below), and for a changed copy of a game file: a function
may have another size, because nothing else moves. The file's first line names its compiler settings and `// replaces:`
lines name the functions. `--coverage` logs `COVER name` when a replaced function first runs.

### The image built from source alone

`research/tools/pure_link.py` links every unit with GNU `ld` at a fresh layout, with no bytes from the original. Besides
the units it uses `research/data/`, which holds the one named constant that no unit defines (`DEFAULT_FOV`). Ten functions
that only dropped code refers to get a stub. The output is `build/pure/Moh2RelGC_pure.elf`. Run `tools/reconstruct.py` first.

`research/tools/source_link.py` resolves the same files without linking, and lists what is undefined or defined twice. On
2026-12-16 nothing was undefined. How the link works and each problem it had are in [`pure-link.md`](../research/notes/pure-link.md).

## Running an image

```sh
python3 research/tools/dolphin_boot.py prepare --iso "<your disc image>" --dolphin "<Dolphin.exe>" --work /mnt/c/.../work
python3 research/tools/dolphin_boot.py run --work /mnt/c/.../work <image.elf> --secs 240
```

`prepare` copies the disc image into a work directory on the Windows side and writes a Dolphin profile with logging on,
the speed limit off and 64 MB of memory. `run` puts the ELF on that disc, boots it and prints one JSON line. It empties
the memory card first, because a save changes the next run. Run one Dolphin at a time, and check free memory first.

## Input

`research/tools/input_script.py` turns a small script into input, in one of two forms. Its docstring lists the commands.

- **A probe** (`SCRIPT.txt OUT.cpp`) replaces the pad driver's `iPAD_update` and plays the script one step per game update.
  Two images then get the same input however fast they run. Use this to compare images.
- **A Dolphin movie** (`SCRIPT.txt OUT.dtm`, then `run --movie`) needs no change to the image, so it also plays the
  untouched original. Its times are controller polls, not game updates. Loading takes longer than in a probe run: the main menu
  appears after about 180 s.

Keep stick values within -72 to 72. `devicemgr.cpp` scales them by 1.76 into a byte, so larger values wrap round.

| Input | Action on foot |
| --- | --- |
| Main stick, C stick | move, look |
| R | fire |
| X | jump |
| D-pad up and down | change weapon |

### Routes

A route is a script that goes from boot into a level and plays the first minutes. All 27 levels have one: 19
single-player (missions 1 to 6) and 8 multiplayer (7_1 to 7_8).

- `research/probes/scripts/m1_opening.txt`: boot to the beach of Mission 1.
- `research/movies/route_M_S.txt`: mission M, level S. Each needs `research/probes/levels/level_M_S.cpp`, which makes the
  shell start that level.
- `route_7_N.txt`: a two-player match. `pads 2` in the script keeps a second controller connected.
- `route_menu.txt`: the shell's menus. `route_quit_1_2.txt`: aborting a mission. `route_carry_1_3.txt`: ammunition carried
  over from the previous level.
- `hooks_*.txt`: test calls that `research/tools/probe_hooks.py` adds to a probe, for functions no route reaches.

`research/tools/bs_find.py` lists which level scripts call a script built-in, after `gcdisc.py` has extracted the level archives
into `scratch/`.

## Comparing two images

Link these probes into both images (`add_probes.py FILE...` or `pure_link.py --probe FILE...`):

- `research/probes/clock_probe.cpp` removes timing from the game's state. `CScreen::Wait` holds each frame to exactly three
  vertical retraces and reports three, and the random generator gets a fixed seed. Every 30th frame it logs a hash of
  the finished picture.
- `research/probes/arena_probe.cpp` keeps the game's heap below 32 MB. With more memory, palettes above 32 MB are read from the
  wrong address, and menu pictures differ between images.
- The input probe logs a `TRACE` line every 30 updates: pad, player position and direction, weapon, ammunition and a hash
  of the player object.

### The parity trace: comparing with the PC port

`research/probes/parity_trace.cpp` prints the game's state in a form the PC port (`moh-frontline-pc`) prints too: the
port compiles the same file with clang and writes the same lines to a file (`--trace`), so the original in Dolphin and
the port can be compared update by update. It reads named members through the headers, not offsets. Every 30
updates it prints the pad, the shell and level, the game's random generator (a hash of `seed`) and MSL's `rand` state
and draw count, the objectives, the player (position, view, velocity, health, flags, weapon, every weapon's clip and
reserve) and every AI object (kind, team, position, health, flags, target); and it prints events the update they
happen: the shell, the game-state bits, the level, the player appearing, dying and respawning, health, weapon,
objectives, the buddies' checkpoint, the level's end. Floats are printed as their bits. It replaces `PAD_update`, to
run after the input probe's `iPAD_update`, and `rand` and `srand` with MSL's own, to keep their state readable.

```sh
python3 research/tools/input_script.py research/movies/route_1_2.txt build/parity/route_1_2.cpp
python3 research/tools/add_probes.py build/parity/route_1_2.cpp research/probes/clock_probe.cpp \
    research/probes/arena_probe.cpp research/probes/levels/level_1_2.cpp research/probes/parity_trace.cpp \
    --output build/parity/route_1_2.elf
python3 research/tools/dolphin_boot.py run --work WORK build/parity/route_1_2.elf --secs 480 --tag route_1_2_a
```

The `PT` lines in `WORK/route_1_2_a.log` then compare with the port's trace (`tools/trace_compare.py` in the port).
`--until N` ends the run as soon as the trace reaches update N (about 2 to 3 minutes for a route), instead of after
`--secs`.

The trace also logs the end of every disc read (`PT u D n=N vi=V`: the update, the read's number since boot and the
retraces since that update's pad read), from `cbForReadAsync`. Reads take emulated time in Dolphin and the game keeps
updating while it waits for some (a level's world, movies, streams), so the port replays these ends
(`--dvd-schedule`) to make as many updates as the original does while it loads.

Two optional parts are compiled in with `add_probes.py --define`, which puts `#define NAME[=VALUE]` at the top of
each probe file (`--include DIR` adds a header folder). The default image is byte-identical without them.

- `--define PT_PICTURES=U,U,...` prints the frame buffer after each of those updates, at the next pad read: the half of
  `g_screen`'s double buffer the video interface shows, as the YUYV words it scans out (`PIC U begin WxH`, then
  `PIX U OFFSET WORDS` in 64-word chunks, `=WORD` for a chunk of one value, then `PIC U end hash=H`). A picture costs
  Dolphin about 30 retraces (a `SLIP` line), so the port replays that run's own log as its schedule.
- `--define PT_SOUND --include include/dolsdk2001` prints a line for each of EA's sound voices whenever what it plays
  changes: `PT u N v=VOICE st=STATE h=HANDLE patch= bank= rm= type= rate= pitch= vol= dry= az= fx=`, and for a voice
  the DSP plays, its AX voice: `ax=STATE ratio= mix=L,R,S,AL,AR,AS ve=VOLUME`. The port prints the same with
  `--trace-sound`.

The port's `tools/picture_check.py` and `tools/sound_check.py` build these images, run them and compare.

For an image from `add_probes.py`, the **control** is the same ELF with every replaced function except the probes
switched back to the original (`dolphin_boot.py control`, with `--keep` for a probe it does not know), so the memory layout is the same in both. Then:

- `dolphin_boot.py diff TEST.log CONTROL.log` names the first line that differs.
- `dolphin_boot.py bisect --reference CONTROL.log` halves the set of replaced functions until it finds the one that causes the difference.

The same image gives the same log on every run. Differences that are not bugs:

- **Frames 1500 and 1530** are in an intro movie, whose frames follow the audio stream's timing. Use `--ignore-frames 1500,1530`.
- **In-level pictures can depend on speed.** The GPU reads some memory while the CPU still changes it. For a drawing
  function, compare its graphics commands instead: `research/probes/gx_capture_probe.cpp` logs their length and hash.
- **Stale stack memory.** Some original code reads stack memory it never wrote, so the player object's hash can differ
  after a change of stack use. Use `--no-hash`.

## What was tested

**Source-only image, 2026-12-16 (commit 291c1b8c).** It ran `m1_opening.txt` from boot through the shell to the beach, against the original with
the same probes (input, clock, arena). It did not crash. All 777 common `TRACE` lines agree in pad, position, direction, flags, weapon
and ammunition. The player object's hash differs from the moment the player exists; it covers pointers, whose values depend on the link, so
compare with `--no-hash`. Of 779 common `FRAME` hashes one differs: 1500, in the intro movies. Only this route was repeated with the final source.

Nearly every function that was a draft at the time ran on a route or in a probe and gave the same trace as the original.
Three real bugs were found that way, all in drafts and all fixed:

- A drawing function kept a value in register f19 across `CMatrix::Multiply`, whose hand-written assembly overwrites f14
  to f19 without saving them.
- A file declared two pointer variables as arrays, so its scratch stack overwrote other data.
- A class view had its virtual table pointer in the wrong place, which crashed level loading.

Functions the routes cannot reach were called by probes. `CCDBVolBox::TestCollision(const CTriangle&)`,
`RCMP_SYSTEM`'s destructor, `YUV_WriteRow` and `TRKSuppAccessFile` are unreachable in the game. The record of runs is in
[`pure-link.md`](../research/notes/pure-link.md) and, for the earlier ones, in the work log of the tag `pre-cleanup-2026-12-16`.

## The debugger

Dolphin's GDB stub gives breakpoints, stacks and write watchpoints. Set `[General] GDBPort` in `Dolphin.ini`, start the run,
then attach from Windows, because the firewall blocks WSL:

```powershell
research/tools/dolphin/gdbpeek.ps1 -Port 2345 -Log LOG -Pattern REGEX -Out OUT [-Watch HEXADDR]
```

It runs the game until a line of Dolphin's log matches, then writes the registers and the chain of callers. The game runs
about ten times slower. Remove the `GDBPort` setting afterwards, or the next `dolphin_boot.py` run waits for a client.
