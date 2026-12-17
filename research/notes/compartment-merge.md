# compartment.cpp: one unit (2026-12-16, cleanup dA)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

The file is one unit, 0x80073ac0-0x8007761c (67 functions, 15,196 B), with every data section. It took 25 units until 2026-12-14 and 16
until 2026-12-16. Both blockers were questions of **where a function is defined**, not of the compiler's options:

1. **DrawNode calls the `dwi::fast_vec<CLight*>` members that every other user expands.** DrawNode is an inline function that the source
   defines after its first caller, Draw. With that order the compiler leaves all seven members out of line in DrawNode and emits their
   copies at the end of the file, while HandleExplosion, which is not inline, expands the same members of `fast_vec<const CDBTri*>` and
   `fast_vec<int>`. With DrawNode defined before Draw all of them are expanded (1,740 B for 1,704).
2. **The order of the copies at the end.** offsetPtr's instances come out in the reverse order of their first use in the source:
   `offsetPtr<ShapeFile>` is the first, so CCPTMatBin::Load, which uses it, is defined after CCompartment::Init(). reserve(T*, int) and the
   destructor of fast_vec come after all other instances because they call another inline member; DwiContainers.h has it as
   `release()` (the name and the split are inferred from this order). push_back is declared before begin in the class.

The file's .sbss statics are in the source too. Dropped by the original linker, as before: the
constructors of CCPTMatBin and CCptShadowBin, `~fast_vec<int>`, IVolume's type record and its name string.

What did not matter (tried by mX3 and cD before): inline budgets, explicit instantiation or specialisation of fast_vec<CLight*>, members
defined out of class. Also without effect: a forward declaration of fast_vec before its definition, DrawNode defined in the class.
The earlier drafts and their compare scripts are in the history at 68dade54 (research/notes/compartment-merge/).
