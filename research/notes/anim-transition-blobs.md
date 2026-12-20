# Shared transition records are swapped more than once (for the PC port)

Found while comparing the original with the PC port update by update (the parity trace, `docs/Emulator.md`), 2026-12-19.

`AnimFileRelocate` (`animemot.cpp`) swaps each transition's data record (`EndianSwap(AnimTransBlob_t&)`) once for every
transition that points to it. The transitions share their records: the soldiers' animation file has 269 pointers to 22
records. A record is left byte-swapped once for each pointer, so one with an even number of pointers stays in the disc's
little-endian order and is read with its bytes reversed. Nothing guards against it. `EndianSwapAnimPlugIn` does have a
guard, `version < 256`, so plug-in data shared the same way is swapped only once.

`_AnimTranDoTransition` then reads such a record's `type` as 0x300 rather than 3, or 0x100 rather than 1. That matches no
case of its switch, so the transition isn't made. The state fades out over 10 frames instead, as when no transition is
found. Only type 0 reads the same either way. `CopyBlob` (the animation database's copies) reads the record's `length`
reversed too, so it allocates and copies that many bytes, for example 0x1004 rather than 0x14.

Evidence: a probe that replaces `_AnimTranDoTransition` with the same source plus `OSReport` (`add_probes.py` with a
changed copy of `animtran_quickscan.cpp`). In `route_4_1`, at update 2811 two soldiers change state from 14323 to 14301.
The original finds the transition record and reads `type=768 frames=7680 fileNum=0 anim=52737`. The port read
`type=3 frames=30 anim=462` from the same record and played animation 462 as a transition. The soldiers moved by about
0.003 there, while the original's stayed still.

## What the port does

The disc is little-endian, like the PC, so the port skips the game's swaps (`GAME_LITTLE_ENDIAN`). After relocating a
file, the port reverses each record once for every pointer to it after the first, which is `k - 1` swaps for `k`
pointers. The bytes then read as the original reads them after its `k` swaps.
