# Row 79 CPathNodeList constructor (1,916 B): 52 -> 7, parked 2026-12-13 (loop15 mAN)

Replay exact (347/347 webs); the new draft colours 235 of 236 webs as the original.

1. **The probe step is `p = Next(p);`** in find and insert, the member include/game/DwiHashMap.h already has and uses in
   erase. It modifies its own pointer parameter and returns it, so each use leaves a coalesced copy: the +2 stale degree
   on the map's base that every earlier run was missing. 56 -> 7 (SCORE_REGS=1) with the old draft's key spellings.
   The shared header can take the same change: with Next() in all four probe loops, all 60 users found in src/game
   compile to the same object code (compiler label numbers aside). Not landed, since nothing needs it yet.
2. **Key table.** With `MakeKey(x + dx, y + dy)` for all nine cells the score is 40: the second table's `y - 1` term must
   not be shared with the first cell's. The old draft used MakeKeyB/MakeKeyC for that. Spelling only the first cell
   `MakeKey(GetX(key) - 1, GetY(key) - 1)`, in both tables, gives 7 without them.
3. **Left:** insert's load of m_data is r22, original r23 (lines 283, 289, 290, 298). One index move closes it: that web
   later by about ten temporaries, or the second table's `y + 1` term earlier by about ten.

Inert (7): insert as index, hash local, `p +=`, for loop; find as for loop; Next with a separate increment or a local;
node pointer/reference forms in either loop; unsigned k/total; the iterator for end() in a local.
Worse: Hash()/Home() helpers in insert (219), value by const reference (234), m_count first (24), Next with two returns
(48), a reference to the map (286), corner-based or min/max key locals (40-293), GetX/GetY in other cells (48-90).
