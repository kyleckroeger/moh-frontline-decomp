# GetClosestWaypointByType (row 29): landed 2026-12-12 (loop14 mAI)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Landed into unit AIFilter_visit (the function follows Visit at 0x8005c6b8; one_unit VERIFIED, full reconstruct
identical). Score history: 88 -> 16 (tier B bB, loop4 regB's WIP) -> 0 (mAI).

How it closed (scratch/loop14/mAI/r29/, notes in scratch/loop14/mAI/notes.md):
- Parameter ranks (type r30, leaf r29, position r28, all r27; 14 lines): the lead was the landed sibling
  ChooseCoverPointByType's walk (AIFilter_astar / AIFilter_runaway: NextCoverPoint -> CoverPointAt ->
  FindCoverPoint / FindNextCoverPoint). Writing the two type-5 scans as their own inlines taking the trigger pointer
  and the type (FindWaypoint, FindNextWaypoint) gives the original's parameter colours. An extra wrapper level alone
  (h1) is inert (16); the scan inlines alone (h2) fix the ranks but move the result web to r5 (67).
- Result web in r3: one `trigger` variable in WaypointAt for the leaf scan, the `all` scan's result and the
  next-scan's result (`trigger = FindNextWaypoint(previous, type); return trigger;`): 67 -> 4. Separate result
  variables (`found`, reuse of `previous`) and the scan-inline body spellings (end local, `trigger = 0; return
  trigger;`) are all 67 (normalised).
- First call's `li r3,12; cmplw r3,r5` (2 lines): FindNextWaypoint must step with `for (trigger++; ...)`; calling
  FindWaypoint(trigger + 1) or `trigger++; return FindWaypoint(trigger, type);` const-folds to `cmplwi r5,12`.
- Point copy (2 lines, stfs order): load the core position into named floats (any order) and store x, y, z (the
  shared CAIFilterRealPosition copy-constructor form). The local must stay in memory: it is indexed through an
  operator[] (`point[2]`), so the unit keeps a 12-byte view class with that operator; the shared 16-byte
  CAIFilterRealPosition with `point.z` is scalarised (frame 96, three callee FPRs: 196).

Shared headers used: CAIFilterGlobal.h (declares the function returning CCoverPoint*; the walk returns
TriggerObject_struct*, cast at the return), BPDRecords.h (MOH_core_Struct: type +0x0c, position[3] +0x10,
crc +0x48), TriggerObject_struct.h, PropBSP.h (the leaf's waypoint list is field24 at +0x24, counted by field04 at
+0x04, read through GAME_FROM_ADDR32 as propdat does).
