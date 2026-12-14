# compartment.cpp whole-file merge: state and blockers (loop13 mX3, 2026-12-07)

Not landed. Span 0x80073ac0-0x8007761c (15,196 B), 25 code units today (`compartment` places only
`__sinit_compartment_cpp`, the file's .data, .bss; the other 24 fragments place the code). Every function of the
span is already matched (row 4 landed in mK 649d6cca, row 60 in mX2 466f2c2b), so the merge lands no new code:
it is consolidation (25 units -> 1, one source, the shared views) plus decision (eq) (the matched DrawNode body
instead of the file-duplicate draft).

Files: `compartment-merge/merged.cpp` (the whole file as one TU, every head body ported onto the shared headers),
`compartment-merge/dwi_outofclass.diff` (the probe change to include/game/DwiContainers.h: fast_vec's
ctor(int), push_back, begin, end, size, reserve(T*,int) and destructor defined out of class as plain templates),
`compartment-merge/comp.py` (compile with the compartment profile, `OVL=dir` overlays headers) and
`compartment-merge/fcmp.py` (per function: compiled bytes vs the image at the function's address, relocated
words masked). From the repository root:

    OVL=<dir holding game/DwiContainers.h> python3 research/notes/compartment-merge/comp.py \
        research/notes/compartment-merge/merged.cpp /tmp/x.o
    python3 research/notes/compartment-merge/fcmp.py /tmp/x.o

## What works

- The head bodies port onto the shared headers without new views: CCPTMatBin::Link (compartment_render's
  light/fog views become CPTNode::m_lights / CLightPoolEntry, the bin's texture/tlut fields are compartment.cpp's
  byte arrays cast to GXTexObj/GXTlutObj), Draw (CMatrix/CVector3 file statics directly, m_header for the view's
  m_data), DrawShadows/SetShadowTexture (CCptShadowBin's +0x20 is the shadow texture, `m_texture`), the matched
  DrawNode (material list through CCPTMatBin::m_nodes). One ConfigView for g_config (+1 world draw off, +2
  shadows off) and one FogView.
- With the overlay applied, every function of the span but HandleExplosion (66 of 67) compiles to the image's
  bytes; with the destructor kept in class, every function but DrawNode does.
- GetLocal/GetWorldBoundingVolume as `inline` (in place of `__declspec(weak)` definitions) come right after the
  bins' destructors, where the image has them; as weak definitions they compile at their source position.

## Blocker 1: fast_vec<CLight*> members are called, the other fast_vecs' are inlined

The image's DrawNode calls fast_vec<CLight*>'s ctor(int), size (9x), reserve, begin, end, push_back and
destructor out of line (the weak copies at 0x80076f68..0x80077110 exist only for CLight* in the whole image).
HandleExplosion inlines fast_vec<const CDBTri*>'s and fast_vec<int>'s destructors (two MEM_free calls) and
everything else of theirs. With the shared header (members defined in class) the merged DrawNode inlines all of
them (1,740 B vs 1,704). Tried:
- inline budget 800..6300: the large helpers (IsOutside, Touches, LinkLights) go out of line first; the fast_vec
  members stay inlined at every value. Not the budget.
- `template class dwi::fast_vec<CLight*>;` present or removed: no change.
- members defined out of class with `inline`: still inlined.
- members defined out of class WITHOUT `inline` (dwi_outofclass.diff): DrawNode calls them, 1,704 B, exact; but
  then HandleExplosion calls fast_vec<int>/<CDBTri*> members too. Writing HandleExplosion's begin/end/push_back
  as member accesses gives the same bytes, so only the destructor is left: out of class, HandleExplosion is 712 B
  (calls both destructors; image inlines them); in class, DrawNode is 1,720 B (inlines it; image calls it).
- DrawNode declared `inline` in CCompartment's class: no change.
So one member (~fast_vec) must be inlined for two instantiations and called for the third in the same TU. No
spelling of the header found does that. Unexplained; candidate idea not tried: the instantiation point (the image
emits all fast_vec<CLight*> copies with the end-of-TU instances, as if the class's members were instantiated
only after DrawNode was compiled).
Also: dwi_outofclass.diff is a shared-header change; other includers would have to be verified (it can only land
if every includer stays byte-identical, which out-of-class non-inline members almost certainly break).

## Blocker 2: order of the end-of-TU instances

Image, from the bins on: Link(CUcodeRenderBin), Render/Link(CRenderBin), ~CCptShadowCleanUpBin, ~CCptShadowBin,
~CCptSimpleBin, GetLocal-, GetWorldBoundingVolume, fast_vec<CLight*> ctor, push_back, begin, end, size,
offsetPtr<ShapeFile>, <CPTTexSwap>, <gcVertex>, <s>, <Sc>, <CPTTexSwap*>, <CPTNode>, <CPTChunk>, <CCPTMatBin>,
fast_vec<CLight*> reserve, destructor, __sinit, ~CSPRStack.
Merged TU (with the overlay): ... GetLocal, GetWorld, fast_vec<CLight*> ctor, dtor, reserve, begin, end, size,
push_back, then offsetPtr <CPTTexSwap> ... <CCPTMatBin>, <ShapeFile> LAST, __sinit, ~CSPRStack. Reordering the
out-of-class definitions doesn't change it (not definition order). The landed tail TU (HEAD's compartment.cpp)
has the same offsetPtr order (ShapeFile last); it was never checked, since that unit places only the sinit.
(offsetPtr<Ul>, <f>, <v> are weak duplicates and drop out.)

## Not reached

.data/.sdata order with the real head code (mK's order was obtained with the file-duplicate head), the function
statics in .sbss (Link's prevVertFormat, Draw's g_DefaultHW and guard, InitClass's guard bytes), the unit
config (port_unit with the whole span), one_unit, reconstruct.

## 2026-12-14 (cleanup agent cD): the first part is one unit (25 -> 16 units)

- `compartment_head` holds 0x80073ac0-0x80075024 (26 functions, to Draw), made from this note's draft without DrawNode
  and the tail. `static inline` on IntersectNode gives the image's order (IntersectNode, then the weak GetBox,
  CVector3 copy and CVolBox constructors); as a plain static the three come first.
- With today's shared headers the whole draft compiles to the image's bytes except DrawNode (1,740 vs 1,704), and the
  six fast_vec<CLight*> copies are not emitted; no DwiContainers overlay is needed any more. Explicit specialisations
  of those members, declared without `inline` before DrawNode and defined after it, change nothing.
- The tail (0x800756cc-0x80076f68, HandleExplosion to GetWorldBoundingVolume, 9 units) can also be one unit, but only
  from nearly the whole of compartment.cpp again: without the bins' code CCompartment::Init (the CCPTMatBin
  constructor's expansion) and the weak copies' order differ. Not done: it would be a second copy of that source.
  It needs either two manifests sharing one source (no unit does that today) or the rest of the file merging first.
