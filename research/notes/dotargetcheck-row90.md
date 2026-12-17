# DoTargetCheck (row 90): landed 2026-12-12 (loop14 mAI2)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Landed into unit bsbifunc_targetsearch, prepended (0x8001e59c, before DoTargetSearch; one_unit VERIFIED, full
reconstruct identical). Score history: 96 -> 2 (loop10 mC, reference bound to a temporary) -> 0 (mAI2).

How it closed (scratch/loop14/mAI2/r90/, notes in scratch/loop14/mAI2/notes.md):
- The original converts the other node's position (by-value CVector3 copy at 8, CAIFilterRealPosition at 24/28/32)
  and never reads the conversion: dx/dy read otherPosition (40/44). CW drops stores to an unread local unless they
  are written through a pointer cast (the old ctorcast form did that inside the shared constructor, which changes
  AIFilter_queries, AIObject_reachable and bsbifunc_getobjinfo: not one body, so declined).
- Lead (row 29, AIFilter_visit): a position local written or indexed through a float pointer stays in memory.
  Here the conversion is a single-use out-reference inline (decision (cy)) writing `((float*)&out)[i]` (decision
  (de), ruling 5 cast family); the shared constructor is untouched:
      inline void ToFilterPosition(CAIFilterRealPosition& out, CVector3 v) { ((float*)&out)[0] = v.d.v[0]; ... }
      CAIFilterRealPosition targetPosition; ToFilterPosition(targetPosition, otherPosition);
  An operator[] member or a Set(CVector3) member written through operator[] score 0 as well (U1, U2); the free
  helper with the cast was kept (no new member on the shared class). The conversion through the constructor with
  operator[] (T4) is the ctorcast family again.
- Unit changes: .text 0x8001e59c (1352 B), extab +8, extabindex +12; the bias double is now the unit's first
  .sdata2 item (pool references renumbered); new externals CheckFieldOfViewModeObject, CheckLineOfSightModeObject,
  CheckVisionSeekingMode, GetPosition (weak duplicate of ISceneNode::GetPosition).
