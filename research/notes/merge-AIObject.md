# AIObject.cpp: 14 units -> 2, and what stops 1 (cleanup cC, 2026-12-14)

Landed as `AIObject` (everything but the constructor and destructor) and `AIObject_ctor`. The drafts named below are in
scratch/cleanup/cC/ (not committed); everything needed to resume is stated here.

Landing draft AIObject.cpp (14 units -> 2; everything but AIObject_ctor): code exact, .rodata/.data/.sbss the same as the
image, .sdata2 pooled. aio3.cpp is the whole file in one unit (regenerate: mk_aio.py vt, then aio2/aio3 edits: the
IsObjectInLineOfSight(CAIObject*) overload replaced by CanSee). What still stops 14 -> 1 (SPAN 0x800478a8-0x8004f16c):
(AIObject.cpp is newer than aio3: the target-dropping blocks are SetTarget(0), and IsObjectInLineOfSightFromEye sits after
IsObjectInLineOfSight, which gives the original order of the height arrays.)
1. ~CAIObject inlines RemoveFromGlobalList (424 B, original 324 B with a bl). Tried without effect: loop forms, accessors,
   extra statements, a larger body. So it isn't the cost limit. Open.
2. .sdata2: 0.08726646f (5 degrees, @6128) sits between UpdateTargetPosition's and TestGrenadeShot's constants but only the
   constructor uses it. INFERRED: a function standing there was stripped by the linker. Not invented; question for the user.
UpdateTargetPosition needs a vector without a user default constructor (CAIFilterTrackVector, the fragment's old view).
