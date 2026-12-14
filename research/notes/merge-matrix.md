# matrix.cpp: three units, not one (cleanup cA, 2026-12-14)

7 units became 3: `matrix_ps` (0x8008e9ec..0x800904e8, 29 functions), `matrix_rotate` (CMatrix::Rotate alone) and `matrix`
(0x80090660..0x80090c84, 15 functions and the file's .data, .bss, .sbss). All use `-inline auto,deferred`.

In one file (the three sources joined in reverse image order) every function except Rotate is exact and in order, and
.data, .bss and .sbss are the original's. Two things are left:

1. **Rotate(CVector3, float)** differs by 83 lines. The copy of BuildRot written out in matrix_rotate.cpp gives the
   original's registers only while CMatrix::Ident's definition is not visible (with it, the inlined constructor's dead
   `Ident()` changes them). The original very likely calls `rot.BuildRot(axis, angle)`, inlined automatically: with
   BuildRot's matched body as an explicit inline, Rotate has the original's instructions in the original's order and only
   the float registers differ (48 lines). Automatic inlining takes fewer than 30 statements, and BuildRot's matched form has
   more, so BuildRot's real source is shorter. Best shorter form: `t = 1 - c`; tx, ty, tz; txx = tx*x, txy = t*x*y,
   txz = tx*z, sy, tyy = ty*y, tyz = t*y*z, sx, sz, tzz = tz*z; the 16 stores with the pos row's three zeros as one chained
   assignment (29 statements). BuildRot then differs in 2 instructions (the operand order of txy's and tyz's products) and
   Rotate in 46 lines, registers only. Tried without gain: other orders of the temporaries and operands (3,240 forms
   hill-climbed from this one), x/y/z copies, no temporaries, a row-setter inline (four calls instead of 16 stores).
2. **.sdata2 order**: the original numbers 1.5707964, 0, -1.5707964 (0x80350238..40); ToEulerXZY's matched form gives
   -1.5707964, 0, 1.5707964, the other 11 constants agree. A local `float s = 1.5707964f`, negated in the -1 branch,
   gives the order but adds one fneg. Inline atan2/asin wrappers, const locals, a double constant, other branch shapes: no change
   or a worse function. So .sdata2 stays pooled even when Rotate is solved, unless this is too.

Facts that hold for any file: an `asm` function is emitted when it is parsed, before every deferred function, so
CMatrix::operator= (whose place in the image is among the deferred ones) is a C++ function with an asm block.
