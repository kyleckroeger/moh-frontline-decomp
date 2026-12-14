# Row 51 DisplayHint (400 B): LANDED 2026-12-14 (loop16 nC), unit bsbifunc_displayhint

    slot = g_HintTextArray[objective - 1];      // const char* [20][3], as bsbifunc.cpp and bsbifunc_level.cpp declare it
    texts = slot++;
    if (texts[next = *(int*)++slot]) {

The original keeps `texts` as a real copy (`mr r31,r30`) while the same pointer moves on in place (`addi r30,r30,8`). The draft's
record struct with `&hint->next` was the wrong assumption: the row is three slots, and the code walks it.

**Mechanism (read from IRO dumps).** IRO_ExpressionPropagation works on assignment nodes. `p += 2` and a statement `p++;` have become
`p = p + n` by then, are folded into the later uses as `[p + 8]`, and the copy goes with them. An increment whose VALUE is used stays
an EPOSTINC/EPREINC node, isn't folded, and keeps the copy. The countdown loop worked for the same reason (its `data++` was an
EPOSTINC), so the loop was never needed. The backend merges the two steps into one `addi 8`.

The index is assigned inside the subscript (accepted 2026-11-30): as its own statement the load gets a CSE temp and an extra `mr` (60).
Declaration order texts, slot, objective, next gives the registers.

**Layout rechecked** (maintainer's lead): BIFunc_AddHint stores at [level-1][slot-1] with a 12-byte stride, the resets clear +8, +0, +4
of 20 rows, and the table is 0xF0 bytes. Two texts, then the index: the fields were right, the access path was not.

| Form | Lines |
| --- | ---: |
| `texts = slot++;` then `*++slot` in the subscript | 0 |
| `texts = *p++;` with p a pointer to `const char*[2]` | 0 (not used: steps from the texts onto the next member) |
| `texts = slot; ++slot;` then `*++slot` | 59 |
| `texts = slot++; slot++;` | 2 (`addi 4` and `stw 4`) |
| `texts = slot; slot += 2;` or two `slot++;` statements | 95 |
| one `int i` for the objective and the index, `p += 2` | 95 (the copy survives the IR, the step doesn't) |

# History: the declined countdown form (2026-12-13, loop15 mAR)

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
