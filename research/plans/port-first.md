# Port-first decomp work (2026-12-05)

The port session (moh-frontline-pc) recommended, and the maintainer accepted on 2026-12-05 ("finish, then
pivot"): the running tier B/C matching agents (research/plans/tierBC-agents.md) finish their capped boxes; no new
matching lanes are launched after them. Matching items already done: tier A (research/plans/tierA-agents.md) and the
known-unmatched list (research/notes/known-unmatched.md). Decomp work now goes, most useful to the port first:

1. **Shared class headers.** About 790 files still declare their own view of shared classes. clang builds class
   layouts and vtables from those declarations, so any view that disagrees can cause PC-only bugs; this is the
   biggest thing stopping a PC link. Moves stay byte-checked (research/tools/try_header.py, move_header.py,
   one_unit.py), so agents verify their own work. Status per class: research/notes/shared-headers.md.
2. **Route coverage.** About 17 levels have no recorded route. Each route proves the drafts it reaches and later
   doubles as a test the port reuses (docs/PortReadiness.md "Routes").
3. **Disc-file struct conversions.** 32-bit pointer and big-endian conversions of the structs loaded from disc
   files, done in the decomp one file format at a time.
4. **Unowned data.** Named tables and buffers that no source file defines yet (research/tools/unowned_data.py);
   the port can't link without them.

Agents: one per item, shared-checkout protocol and landing lock as research/plans/matching-agents.md, run directory
`scratch/port1/NAME/`, commit tag `[port NAME]`. Everything image-identical (land.sh). PC-only work (hooks, SDK)
stays in moh-frontline-pc.

## State

- 2026-12-05: hA (item 1, shared headers) started; items 2-4 start as the matching agents finish.

## Unattended run (2026-12-05, maintainer away ~12 h)

Coordinator rules while the maintainer is away:
- Up to 4 port agents at once (memory). Matching agents bA-bD and tF finish; each slot they free goes to the next
  port item: rA (item 2, routes), dA (item 3, disc-file structs), uA (item 4, unowned data). Launch line:
  > Read research/plans/port-first.md and follow it as agent NAME on item N.
  Item agents follow the hA brief: measure first and write the ranked list in scratch/port1/NAME/notes.md, work
  down it, land only image-identical changes under the lock with land.sh, record results in the item's
  research/notes file in the same commit, stop after ~3 h or an hour without a landing.
- An item agent that stops after landing something is relaunched fresh on the same item (it reads its
  predecessor's notes.md). One that stops with nothing landed and no new lead is not relaunched; its slot goes to
  the next item.
- Agents killed by a usage limit are resumed (not relaunched) after the reset. A LANDLOCK held on a clean tree
  whose commit exists is released by the coordinator.
- Reversible choices: the coordinator decides. Policy questions are queued in "Questions" below for the maintainer.

## Questions for the maintainer (unattended run)
1. (bB, row 28 PATHI_seeknextnode) Is getnode written as a `#define` acceptable? All three landed path.c users
   (path_fadevolume, path_queuenode, path_serviceproject) stay byte-exact with it (one body for every user, not the
   declined per-fragment macro). Moot until the row reaches 0 (62/11 with it, 73/0 without). Coordinator's
   reversible call: row 28's queue score is to be re-based 63 -> 73 (63 rested on a choosebranch declaration order
   that differs from the landed body), same reasoning as the row 31 ruling; done at the run's wrap-up.
2. (bA, rows 62/63 random/iSNDrandom, now 1 line each) Step 1 passes `SNDIrandseed[4]` as an extra parameter and
   reuses the carry-in parameter `c` as the sum, with `unsigned int b = c;` copying c's first web. Acceptable, or a
   declined "copy that only steers registers"? Moot until the rows reach 0.

Coordinator process rule (after bA's report): coordinator commits use `git commit -m ... -- <path>` so they never
sweep another agent's staged changes, even when that agent holds the lock.
3. (bD, rows 59 aim_cb 18 and 27 UpdateBoundingBox 47, a7e83087) "Broadcast then componentwise multiply" spelling
   (`cf.x = c; cf.x *= forward.x`; `CVector3 at(t2, t2, t2); at.MulV(sa)`): no storage or instructions added, but no
   out-of-line CVector3 method attests a componentwise multiply. Acceptable? Also UpdateBoundingBox's inferred
   single-purpose inlines `Sec`/`Kin` under the "small value-returning helpers" ruling? Note: aim_cb still uses its
   own CVector3 view (on the shared header it scores 525), to settle before it can land.
4. (tF, row 71 CStaticMesh::DrawNode, 800 B, code-exact at 1 = reloc line) May it land with a dead initialiser
   `double f0, f1 = 0.0, f2;` (or `f2 = f1 = 0.0;`)? Emits no code or pool constant; it only makes f1 first-defined
   so its split web is numbered first. Not the accepted "redundant zeroing" form (that needs instructions in the
   original). If accepted, it lands at once (research/drafts/DrawNode.800f2090.cpp). Details: tierBC-agents.md.
5. (hA, item 1) May a unit move onto a shared header when it only needs pointer casts at the use sites where it
   reads a header field or result through its own view type (11-13 hdrdraft precedent for drafts)? Would unblock
   ~12 BSGO_Basic, ~8 CAIFilterObject and several CPlayerObject/CFont units.

Coordinator decisions (reversible, 12-05 23:20, hA's report): (a) run layout_lint (regenerating build/layout/views.json,
research/layout/classes.tsv, conflicts.tsv) before try_header, and land the regenerated tables when the image stays
identical; (b) CSprite.h may get the inline placement `operator new` that AnimObjFactory/player_respawn declare
(inline, so no symbol; same as the DWI operator new already in a header) if every user stays byte-exact; (c) header
agents land in small batches (hA's seven-commit apply conflicted with dA/uA landings).

Rulings (maintainer, 2026-12-06):
1. (Q1, row 28 `#define getnode`) Accepted. One body shared by all users = same as a static inline in C; not the
   declined per-fragment macro (which produced different fragments per call site).
2. (Q2, rows 62/63 extra-param + `unsigned int b = c`) Accepted. `b` holds the carry-in independently while `c`
   becomes the sum; `b` has algorithmic role, so this is not a "copy that only steers registers."
3. (Q3, rows 59/27 broadcast-componentwise multiply + Sec/Kin inlines) Accepted. Both forms are already documented
   as the confirmed IR mechanism in matching-rules.md. Sec/Kin are single-purpose inlines under the small-
   value-returning-helpers ruling.
4. (Q4, row 71 DrawNode dead initialiser `double f0, f1 = 0.0, f2`) Accepted. Emits no code and no pool constant
   (byte-identical). The original's web ordering required some first-definition of f1; this is the simplest
   plausible source form. Land research/drafts/DrawNode.800f2090.cpp at once.
5. (Q5, hA pointer-cast-only units onto shared headers) Accepted, provided try_header.py confirms byte-identical
   output (pointer-to-pointer casts between standard-layout types must compile away). Extends the 11-13 hdrdraft
   precedent to landings.
