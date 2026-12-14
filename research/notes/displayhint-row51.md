# Row 51 DisplayHint (400 B): code-exact, waiting for a ruling (2026-12-13, loop15 mAR)

Not landed. `research/drafts/pending/DisplayHint.countdown.cpp`: 0 lines, against 6 with the draft.
one_unit on a trial unit (manifest like bsbifunc_hinttext, removed again): bsbifunc_displayhint: VERIFIED

The original keeps `texts` as a real copy (`mr r31,r30`) while the same pointer moves on in place (`addi r30,r30,8`) to the
hint's third word. CW's IR replaces every advance it can see with `texts + 8`, which drops the copy. It can't see an advance
made by a loop that is unrolled later:

    data = (int*)GetHint(objective);
    next = data[2];
    texts = (const char**)data;
    text = texts[((HintTextView*)data)->next];
    for (skip = 2; skip > 0; skip--)
        data++;

The loop unrolls to the original's single `addi`. The first text must be read before the loop, with its index loaded through the
struct view (the same expression as `next` gives one more copy, 60 lines).

**Question:** is the countdown loop acceptable? For: no storage and no extra instruction, and it has a readable meaning (step past the
two texts to the index). Against: it is there for the compiler; nobody would need a loop to add 2, and the index is read
through two types. It is probably not the original's text.

To land: copy the pending file to src/game/bsbifunc_displayhint.cpp and draft its manifest with port_unit.py
(`--like config/GMFE69/bsbifunc_hinttext.json --original-file bsbifunc.cpp --category reconstructed_game`).

Same result: `k = 2; while (k--) data++;`. Ruled out: `+= 2`, `++` twice, a loop counting up, a one-pass loop, do-while(0), a loop
to an end pointer, conditional advances, the address of the member, pointer and reference inlines, a cursor struct (56 to 95 lines).
The loop in an inline helper also fails (56).
