# Unowned data: moving data into the units that own it (port-first item 4)

"Unowned" is `research/tools/unowned_data.py`'s measure: a data symbol outside every unit's section
ranges in `config/GMFE69/*.json`. A definition in `research/data/` (pure-source link) does not count;
once a unit defines a symbol, its `research/data/` line is removed so the pure link has one definition.

## Finding the owner (evidence, in this order)
1. Section markers: the original ELF has an STT_SECTION symbol at the start of every file's section
   slice. Symbols between two markers belong to one file. `build/audit/file_map.json` lumps
   neighbours and is wrong for several: `SoundBankHeapStart` (204,800 B) opens sound.cpp's `.bss`
   (marker at 0x801f7470), not Pause.cpp's; `pathxinfo` is pathxSND.c's; `g_scratch_pad` is the
   data-only gcscratchpad.cpp's.
2. Symbol-table grouping: the original's global symbols come grouped per file, the file's data
   first, then its functions. A global data symbol followed by file X's functions is X's
   (`sndaems` -> saems.c, `sndpps` -> spktplay.c, `sndaztospkr` -> satospkr.c).
3. Link order: the slices of `.bss` follow the files' `.text` order, so a slice sits between its
   neighbours' files.
Tools (scratch/port1/uA/): `chunks.py` (slices with owners and referring units), `owner.py`
(grouping), `cobj.py UNIT [src]` (compile with the unit's flags, print the data layout), `cmp.sh`
(old vs new object: data layout and code diff).

## Method for a whole-file unit
Replace the `extern` declarations with definitions in the original's section order (file statics
`static`, as the original's binding says); CW emits data in definition order, a function's statics
where the function is compiled (sound.cpp: gMusicBuf/gMusicBufSize/gMusicMap follow AEMS_Pause,
whose `handle` static precedes them in `.sbss`). A view whose size disagrees with the original
symbol is sized from it (SoundPlayOptsView = EA's 24-byte SNDPLAYOPTS; SNDPPSVIEW 900 B = 32 player
slots). Check the code is unchanged (cmp.sh), then `port_unit.py --like` and `one_unit.py`.

## Runs
- 2026-12-05 uA batch 1: sound (.bss 921,720 B incl. SoundBankHeapStart, .sbss, .sdata, .data),
  bsmessage, Pause, animemot, smixfx (sndfx), satospkr, spktplay (sndpps), sst (sndss), pathxSND
  (pathxinfo), saems (sndaems). unowned_data.py before -> after: .bss 1,079,033 -> 64,264 B
  (88 -> 59 symbols); .sbss 1,215 -> 1,144 B; .sdata 907 -> 882 B; .data 36,284 -> 36,264 B.
