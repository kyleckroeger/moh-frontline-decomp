# Row 79 CPathNodeList constructor (1,916 B): landed 2026-12-13

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

52 -> 7 (loop15 mAN), 7 -> 0 (loop15 mAQ), appended to unit PathNodeList_closest.

1. **The probe step is `p = Next(p);`** in find and insert, the member include/game/DwiHashMap.h already has and uses in
   erase. It modifies its own pointer parameter and returns it, so each use leaves a coalesced copy: the +2 stale degree
   on the map's base that every earlier run was missing. 56 -> 7 (SCORE_REGS=1) with the old draft's key spellings.
   The shared header can take the same change: with Next() in all four probe loops, all 60 users found in src/game
   compile to the same object code (compiler label numbers aside). Not landed, since nothing needs it yet.
2. **Key table.** With `MakeKey(x + dx, y + dy)` for all nine cells the score is 40: the second table's `y - 1` term must
   not be shared with the first cell's. The old draft used MakeKeyB/MakeKeyC for that. Spelling only the first cell
   `MakeKey(GetX(key) - 1, GetY(key) - 1)`, in both tables, gives 7 without them.
3. **The table pointer in the insertion is a kept inline local** (mAQ). With `m_data` read at each use the IR makes one
   late CSE temp for it, numbered after the key table's temps (r22, original r23). The replay wanted an index among the
   inlines' own locals. What gives it, without changing any instruction:
       value_type* data = Data();                       // a getter: `value_type* data = m_data;` is propagated
       value_type* p = data + (unsigned long)key % m_size;
       while (...) p = Next(p, data);                    // by value; Next tests ++p == data + m_size
   The loop's `data + m_size` and `p = data` must stay expressions the IR can hoist to the preheader: a reference local
   (`value_type*& data = m_data`) also keeps the pointer but leaves the end test to the backend (17 lines), and the
   test written out in the loop loses item 1's copies (55).
4. **It can't be the shared insert.** With this body in DwiHashMap.h's insert, 4 of 60 users change (PathNodeList_disable,
   publisher_publish, toilet, publisher_reset: erase's reinsertion and the direct callers); no insert body in a 325-form
   grid gives both. So the unit's own map view has it as `add` (name inferred), and DwiHashMap.h is unchanged:
   decision (fb) was not needed. The unit's find takes Next(p) and its other five functions stay exact.

Before item 3 (all 7):
Inert (7): insert as index, hash local, `p +=`, for loop; find as for loop; Next with a separate increment or a local;
node pointer/reference forms in either loop; unsigned k/total; the iterator for end() in a local.
Worse: Hash()/Home() helpers in insert (219), value by const reference (234), m_count first (24), Next with two returns
(48), a reference to the map (286), corner-based or min/max key locals (40-293), GetX/GetY in other cells (48-90).
