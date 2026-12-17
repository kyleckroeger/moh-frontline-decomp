# Row 75 SNDVOICEI_alloc (1,700 B): landed 2026-12-13 (loop15 mAL)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

44 -> 0, in unit salloc (salloc.c is now a whole-file unit). Found with the traced replay (research/tools/alloc/ctrace.py,
colobj.py): the replay was exact (274/274 nodes), so index hypotheses could be tested in milliseconds.

1. Hypothesis that fitted (score 55 -> 12 in simulation, index moves only): the first pass's voice table pointer, `v`
   and `out`, and the steal pass's table pointer, flag and counter, sit in the user band, not among the late codegen
   temps. Earlier runs had concluded that no index order works, because they only moved the nodes of our own forms one
   at a time.
2. First pass: `voices = sndgs.voices;` before the loop and `voices[voice].field` inside, with no pointer variable. A
   named table pointer with several uses is not propagated; the compiler makes the moving pointer itself (the
   `first << 7` hoist and `addi r8,r8,128` come out the same). With a source-level `v` pointer, a named `voices` is
   either propagated or turns the whole `add` into a hoisted invariant. 44 -> 35.
3. Steal pass written in the function the same way, with the priority read into its own unsigned char. The original's
   `li r23,-1; mr r24,r23` there, against two `li` in the first pass, proves that best and besttime are the first
   pass's variables: only compiler temps (here later webs) get li -> mr. Later webs are coloured in the order of their
   variables' first definitions: out, voices, n, best, besttime, voice.
4. The flag byte at sndgs+0x3c had to be coloured between out and the table pointer, i.e. be an IR temp. With `char sndgs[]` and
   casts the IR does not hoist it. With a struct view and the steal pass storing through
   `sndvoicereserved[reserved] = best; reserved++;` it does, and the table pointer needs no name there: 0.

Scoring note: the old 44 counted five `addi rX,r13,N` lines that are our relocated `li rX,0` (39 real lines).
