# Which products MWCC fuses (for the PC port)

Found while comparing the original with the PC port update by update (the parity trace, `docs/Emulator.md`), 2026-12-19.

The game's units build with `-fp_contract on`, so MWCC 1.3.2 turns `a*b + c` into `fmadds` (one rounding). Clang does the
same with `-ffp-contract=on`, but the two compilers don't fuse the same products, and a product rounded once more or once
less changes a length by an ulp. Movement and collision then drift apart a few hundred updates later, which the port's
traces showed in every level.

## The rule

MWCC doesn't fuse a product that is a **common subexpression**:

- the square of a value it loads from memory in the same expression, such as `p->x * p->x` or a member squared through
  `this`: it loads the value once and multiplies it by itself, unfused;
- a product it computes once and uses in more than one expression. Examples are `rkDir[i0] * rkPmE[i0]` and
  `rkDir[i2] * rkDir[i2]` in `box.cpp`'s `Face`, which appear in several of its sums.

It fuses every other product into the sum around it, including the square of a value already in a register from an
earlier statement, or of a register local.

For `a*b + c*d + e*f`, where all three fuse, the order is `fmuls c*d`, `fmadds a*b + that`, `fmadds e*f + that`. When the
first product can't fuse, MWCC computes it with `fmuls` and fuses the second onto it. When a late-loaded third square
can't fuse, it is added apart: `fma(x, x, y*y) + z*z`, as in `sphere.cpp`, `thrown_obj.cpp` and the plane test.

Evidence:

- The weak `CVector3::Length` (`Length__8CVector3CFv`, 0x8006c3a4) has three `fmuls` and two `fadds`. The same sum on
  locals in registers is two `fmadds`, for example `CPlayerObject::ConstrainVelocity`'s crease axis.
- Small test files compiled with the original compiler (`GC/1.3.2`, the same flags) give the same pattern.
- `CLine3::GetSquaredDistanceBetweenSegments` (`line.cpp`), the two parallel cases that end in `fT * (...)`: `fT` is a
  reference parameter, stored and then loaded again, and the expression uses it twice. The outer product is `fmuls`
  and then `fadds` in both: `fA00 + 2*fB0 + fC + fT * (fA11*fT + 2*(fA01 + fB1))` is
  `fma(2, fB0, fA00) + fC`, `fma(fA11, fT, 2*(...))`, then a separate `fT * that` added on; and
  `fC + fT * (2*fB1 + fA11*fT)` rounds `fA11*fT`, fuses `2*fB1` onto it and adds `fT * that` unfused. clang fused the
  outer product, one rounding fewer: a capsule against a nearly vertical edge got a squared distance 1 ulp larger, which
  chose another closest point and contact normal (`route_7_3` at update 5849, `route_1_4` and `route_2_2` too). The
  port writes those products `pcMul`.
- **The same source text can compile differently at two sites.** In `box.cpp`'s `Face`, the `fLSqr` sum of its first
  branch fuses, but the identical line in the second branch does not, because the second branch reuses those squares.
  So each site needs checking against the original's code.

## How to check a site

Compile the unit again with the normal flags plus `-sym on`. The code is the same, and the object then has DWARF line
tables. MWCC attributes inlined code to the line of the call. Reading the object per line gives, for each source line,
which products are `fmuls` and which are `fmadds`. This was done for every same-operand square in the 312 contract-on
units, and for the reused products in `Face`.

## What the port does

A PC patch writes each product the original leaves unfused as `pcSquare(x)` or `pcMul(a, b)`. These are small inline
functions, and clang never fuses a product across a call. `CVector3` in the port has unfused `LengthSq`, `Length`,
`Normalize` and `Unitize`, as the weak copies are. Its `...Fused` forms are for sites where the original keeps the vector
in registers.

With this, 20 of the port's 29 parity routes match the original to their end (10 before). The Mission 1 route matches a
Dolphin log of the original at all of its 693 points.
