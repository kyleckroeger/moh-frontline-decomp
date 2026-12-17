# BSFileReadClass (row 85, landed 2026-12-07 into unit bsfile): notes

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

## loop12 mO3, 2026-12-07: 19 -> 0, LANDED into unit bsfile (draft removed)

Probes: scratch/loop12/mO3/ (re.cpp = the landed form; sc.py scorer).
InheritLists takes the function's own top-level `unsigned int j` (already reused by the three opcode loops) as an
out-reference and owns the base load:
`inline void InheritLists(BSClass_struct** result, BSClass_struct* parent, int s, unsigned int index, unsigned int& j)
{ BSState* base = parent->m_states; for (j = 0; j < index; j++) ...; }`. j's web there is a later web of a reused
variable, so it is a late '@' temp numbered below the loop IVs (Tier B rule bA), which is what fit.py asked for
(index below the IV copy 145): base r3, IV copy r4, j r5 as the original. `j = 0;` before the base load (rb) scores
the same. The 2 blind lines were the "%s.sin"/"%s.cbs" .sdata2 relocations; one_unit.py bsfile VERIFIED and the full
reconstruct is identical, so no Dolphin re-proof was needed. Inert/worse here: j by reference with base still a
caller local (33), the loop written in the caller on the function's j (33), j declared before base without init (23).

## loop12 mO2, 2026-12-07: 110 -> 19, blind 2, no undefined behaviour

Probes: scratch/loop12/mO2/ (F19b.cpp = the draft; steps h1, P6, Afb, U4, O2).

What changed, in order:
1. Header swaps in an inline `SwapHeader(BSClass_struct* cls)` (int fields through `ChangeEndian(*reinterpret_cast<int*>(..))`,
   m_strings through the long template), with the m_numStates short swap SPELLED OUT inside it (macro
   CHANGE_ENDIAN_SHORT): its bytes[2] is then SwapHeader's own depth-1 local and keeps the short slot (32) that the
   ChangeEndian(short&) call loses at depth 2 (mO's c3/c4). cls r4 as in the original: 110 -> 88.
2. Param loop in `inline void SwapParams(BSParam* param, int count)` called with
   `SwapParams(param, state->m_opcodes[j]->m_numParams)` (the count EXPRESSION, not the caller's `count`, which
   adds `mr r6,r9`); m_value/m_extra via `ChangeEndian(*reinterpret_cast<long*>(..))` (depth 3 as before), m_type
   by the macro (depth 1 local, as before): 88 -> 42. Passing `count` or `const int&`/`int&` count: len +1 (542).
3. Arg loop the same way, `SwapArgs(state->m_opcodes[j]->m_args, state->m_opcodes[j]->m_numArgs)`; the caller's
   `int count` stays for the offset: 42 -> 21. (`SwapArgs(arg, count)`: 621.)
4. Question 18 resolved without the dangling reference: count is a plain user local
   (`int count = *(int*)(data + offset); SwapInPlace(count);`) and the two version swaps become user locals too
   (`int v1 = *(int*)(code + 0x20); SwapInPlace(v1); *(int*)(code + 0x20) = v1;`, same for v2/data), with
   `BSClass_struct* parent; unsigned long lists;` declared at the top. User addressed locals take slots in
   DECLARATION order from the top of the user region: parent 116, lists 112, v1 108, v2 104, count 100 = the
   original. (With only count a user local it lands above the inline region's two ChangeEndian temps: 108 vs 100,
   30 lines; every lifetime-extended temporary / struct / union / class-temp spelling also takes the user region;
   the final loop in an inline taking count by value is defined but 181+.) 21 -> 21.
5. `offset = 100; int count = *(int*)(data + offset); offset += 4; SwapInPlace(count);`: the 104 constant is now
   made late, so `li r6,0` (s*28 IV) precedes `li r7,104` as in the original: 21 -> 19.

Left (19): InheritLists j (orig r5, ours r3) and base (orig r3, ours r5). j and base have IDENTICAL neighbour sets
(degree 67 each), so the tie goes by index; fit.py on the draft finds no single index or degree change that gains.
Lead (scratch/loop12/mO2/V1.cpp, 23): pass `parent` and define `unsigned int j = 0;` BEFORE
`BSState* base = parent->m_states;` inside the inline: j now interferes with the parent load, base becomes r3 as in
the original, and only j (r4 vs r5) and its j*4 IV copy `mr` (@452, r5 vs r4) are swapped. fit.py on V1: all 4 nodes
fixed with j at index 136.5-144.5 (just after the IV-strength-reduction temps @452-@461) or >= 570.5 (unroller
temps), i.e. j would have to be an IR-phase temp, not a frontend/inline variable. V1 loop-body variants (while, ++j,
named value, `to`/`from` pointers, base + s): all 23. Inert/worse: j as a 5th param passed 0 (19), param order (19), `int j` (22-24), `!=` (179),
do-while (178), `++j`, `index > j`, dst/val locals (19), the function's own `j` (33), parent passed (33),
`parent->m_states` argument (33), hand-written loop (27), `&parent->m_states[s]` (23).

## loop12 mO, 2026-12-07: 209 (draft) / 187 (scratch/loop7/dC/BEST187.cpp) -> 110, blind 4

Probes: scratch/loop12/mO/ (b161, b130, b116, b110 = the draft).

What changed, in order:
1. Final loop back in BSFileReadClass (no ReadLists inline): `s` and `s*28` get their own `li` (named `s`), the
   return is a straight `li r3,0` / `li r3,5`, and the count is read as
   `const int& count = Swapped(*(int*)(data + 100));` with
   `inline const int& Swapped(int v) { SwapInPlace(v); return v; }`: `v` is the third depth-1 inline slot (100),
   the loop test reads it from memory and the hoisted load lands in r11 as in the original. The compiler warns
   (reference to a local returned). Every form that reads a register count (`int count = ...; ChangeEndian(count)`,
   `int count = Swapped(..)`) still gives r0 (293 on this base); a reference to a returned value temp adds a store.
   Pointer / `int&` spellings of the same thing are identical (167 at that step).
2. The two ChangeEndian calls in the final loop back to the template forms (`ChangeEndian(lists)`,
   `ChangeEndian(list[k])`): with the loop in BSFileReadClass they are depth 2 and take slots 76/72 as in the
   original (the direct `ChangeEndian(int&)` spelling was only right while the loop sat in an inline). 307 -> 167.
3. The "+4 byte local" behind frame 544 vs 528 is message[]: the original's buffer is 4+ bytes shorter. Every
   visible slot already matched; message[264] or [256] gives frame 528 (167 -> 161). [256] kept.
4. The list swap loop in an inline `SwapList(long* list, int n)` calling `ChangeEndian(*reinterpret_cast<int*>(&list[k]))`
   (fit.py: k wanted an inline-temp index): 161 -> 130. The template call inside the inline is depth 3 and moves
   the slot (350).
5. InheritLists called with a caller local `BSState* base = parent->m_states;` (keeps the `mr` IV copy of the
   original, which the hand-written loop loses): 130 -> 116.
6. Final loop head: `unsigned int index = (*result)->m_states[s].m_numLists;` before `BSState* state = ...`: 116 -> 110.

Left (110): cls r3 vs r4 over the header swaps (fit: cls wants an index among the header's pcode temps, 280-304;
a SwapHeader(cls) inline gives cls r4 but moves the m_numStates short slot to the end of the short region:
c4 163 / c3 291); arg loop arg.p r10 vs r9; param loop (opcode reload, count, param permuted; fit: param to index
~425); InheritLists j (r3 vs r5) / base (r5 vs r3); the `li r7,104` scheduled before `li r8,0; li r6,0`.
Inert: InheritLists parameter orders, reference params, counter as a param, base declaration position;
param/count declaration orders and `BSOpcode* op` copy; arg loop for/while/struct variants; offset as a new
variable at four positions. Worse: arg or param loop in an inline (649-707), struct-field param (564),
indexed `param[k]` forms (564-627), no `state` local (124).
Policy: step 1's Swapped returns a reference to its own by-value parameter (dangling in standard C++, no code or
storage added). Question raised in the mO report.
