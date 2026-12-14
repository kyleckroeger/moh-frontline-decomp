# Row 5 SFILTER_unpackxalf (508 B): code-exact, waiting for a ruling (2026-12-14, loop16 nD)

Not landed. `research/drafts/pending/SFILTER_unpackxalf.history.cpp`: 0 lines, against 1 with the draft. As the whole unit supxalf
(724 B, trial manifest, removed again) one_unit says VERIFIED.

The earlier runs looked for a dead 8-byte object between `saved` (24) and `discard` (40). The maintainer's lead was to doubt the draft's
sizes instead. The 8 bytes are the front of the buffer itself:

    float discard[2 + 28];
    ...
    skipped = &discard[2];

## Evidence
- **The hoisted address.** The original computes r1+40 once, before the loop. The draft needed an invented local for that
  (`buffer = discard;`). With the offset the compiler hoists it unaided, so that local is gone. Forms that get the gap another way
  (`XAFSTATE saved[2]`, a 16-byte `saved`) still need it: 128 lines without. So do 28 floats at the start of a larger struct.
- **Only two floats fit.** An offset of 1, 3 or 4 floats gives 1, 7 and 7 lines.
- **The decoder needs the room.** SND::decodexac, matched and in src/ea/eaxadecf.cpp, begins by storing its two history samples at
  `out[-2]` and `out[-1]` (`stfs f0,-8(r6)`, `stfs f0,-4(r4)`), and Decode passes the caller's pointer on when it decodes whole blocks.

## Against
- In this call the two floats are never written. `skip` is at most 27, so Decode takes its path for less than a block, which decodes into
  the decoder's own buffer and copies. Nothing else in the function touches r1+32 to r1+39. Any form must therefore leave the 8
  bytes unused here, or use them only in code the compiler deletes.
- The ruling of 2026-10-25 declined unused array elements in this function (`XAFSTATE saved[2]`): fine only if every element has a real use.

**Question:** is the two-float room in front of `discard` acceptable? It follows the decoder's contract, removes an invented local and adds no
code, but this call never uses the room. Leaning: accept.

The same code comes from `struct { XAFSTATE state; float samples[28]; }` with `samples` as the target. The array is the plainer spelling; which of
the two the original had is not known. The pending file also declares Feed as returning int, as in eaxadecf.cpp.

To land: copy the pending file over src/ea/supxalf.cpp, then `tools/port_unit.py supxalf src/ea/supxalf.cpp --like
config/GMFE69/supxalf.json --original-file supxalf.cpp --category reconstructed_game`.
