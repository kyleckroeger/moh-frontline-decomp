# Row 73 CShellMenu::ResetShell (860 B): LANDED 2026-12-14 into unit ShellMenu_dtor

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Found by loop15 mAP (2026-12-13); the maintainer accepted the dead `++` on 2026-12-14. ResetShell is appended to ShellMenu_dtor.cpp (0x800e7a7c, right after
the destructor), on the shared headers (CShellMenu.h, Cheats.h): 0 lines, against 11 with the plain inline.

The only difference left was one r3/r4 swap: the language value 1 must be numbered before the 0 of the two flag clears
that precede it, although its store comes after them. CW propagates the constant argument of SetLanguage(1) to its use, so
the `li` is made at the store. The form that fixes it, in the shared inline:

    inline void CShellMenu::SetLanguage(int language) {
        switch (m_language = language++) {

The value of a postfix ++ is a compiler temp, and the IR does not propagate a constant into it. The increment itself is dead.
With this one body in all three units that compile SetLanguage, ShellMenu_ctor and ShellMenu_cardquery stay VERIFIED.
one_unit on ShellMenu_dtor with ResetShell: ShellMenu_dtor: VERIFIED.

Ruled out (all leave the swap, 11 lines, unless noted): `t = type` with later redefinition; pre-increment; `type |= 1`; clamps and
validating helpers with one, two or three returns; dead branches on constant arguments; do-while(0) and one-pass loops;
bool, float, long long, pointer and sizeof conversions; Max by value; a class with a conversion operator by reference; every
base type for the bit-fields; bool/int/char setters for the clears; clears inside a value-returning helper. Worse: a union
(156), Store() returning a reference (162), a by-value class (157), chained bit-field clears (160), `i++` in the caller (140).
