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

- 2026-12-06: run 2 launched (below). Stale uA LANDLOCK (scratch/loop3/LANDLOCK, 12-05 23:20, clean tree) released.

## Run 2 (2026-12-06, maintainer approved "start all now")

Four agents, same rules as the unattended run below (lock scratch/loop3/LANDLOCK, land.sh, small batches,
~3 h or an hour without a landing). Each reads its predecessor's notes.md first, then writes its own in
scratch/port1/NAME/notes.md.

| NAME | Item | Predecessor notes | Work, in order |
|---|---|---|---|
| hA3 | 1 headers | scratch/port1/hA/notes.md (+ notes_landing.md) | land the 7 kept CStaticObject units; Q5 pointer-cast units (BSGO_Basic, CAIFilterObject ChooseTarget/ChooseMMGPoint users); the 4 IMovingSceneNode units now that CStaticObject.h exists; CPlayerObject units blocked only by their own CVector3/ISceneNode view |
| rA2 | 2 routes | scratch/port1/rA/notes.md | first: land row 71 CStaticMesh::DrawNode (research/drafts/DrawNode.800f2090.cpp, ruling 4; it goes into the staticmesh_mshnode_copy unit, the 1 line left is the g_config relocation and must be 0 in the unit). Then re-prove the stale drafts (DrawNode, aim_cb, UpdateBoundingBox on m1_opening; the rest per rA's list); then routes for 3_3, 4_3, 5_2, 5_3, 6_2; then 7_2..7_8 with `pads 2` |
| dA2 | 3 disc formats | scratch/port1/dA/notes.md | object collision, texture pack, BIF, motion data |
| uA2 | 4 unowned data | scratch/port1/uA/notes.md + research/notes/unowned-data.md "What is left" | whole-file merges that free shared file statics (animst, matrix, compartment, dmesh, staticmesh); then the small tables left. Do NOT yet create data-only units or pick owners the evidence doesn't settle (questions 6, 7 below) |

When dA2 or uA2 runs dry, its slot goes to a second header agent (hB, item 1: CWeapon, then CSoldierObject).
uA2 done 12-06 (e57de27c da32f1e7 815167c3 2d67f3d5; .bss 59,340 -> 53,872, .data 20,234 -> 18,650 B unowned). Q6 adds MSL errno; Q7 adds
RuntimeErrorFnc, alpha, giPADStarted/OldCallBack, modlist/conlist/SNDMIXfxv2inited. Slot -> hC: staticmesh header
pass (CMSHMatBin/CMshSimpleBin bases agreed across its 16 units), then the staticmesh whole-file merge that owns its
statics.

Questions queued for the maintainer (run 2):
6. (uA) May the decomp add units that contain only data (gcscratchpad g_scratch_pad, AX DSPCode axDspSlave, the
   input tables)? Without them that data stays unowned.
7. (uA) Owners the evidence doesn't settle (vgPadStatus pad vs ipad, sndfb/sndfxnummodules/filehead, vbltmrsub,
   gFileSysOpts): pick one with the reasoning written down, or leave them for the port?
8. (dA2, item 3) research/notes/disc-formats.md "Questions for the maintainer / port" Q6-Q8 block the rest of
   item 3: BIF's code pointer (Q6), runtime class images/vtables inside file records (Q7: object collision,
   CTexture/CPartBin/CCPTMatBin/CMSHMatBin), `Ptr32<void>` (Q8). Also: keep the `#ifndef GAME_LITTLE_ENDIAN` guard
   on byte-shuffling ChangeEndian bodies everywhere (applied in 17 files, 13b531cf)?

Run 2 progress: dA2 done 12-06 ~15:36 (4c319ef6..13b531cf, 5 commits); slot -> hB (item 1, CWeapon then
CSoldierObject).

hA3 done 12-06 ~15:55 (3eab6b8a, d2ba8fe6, 593c33b0: 39 views moved in 29 units). Slot -> hA4: CVector3's 37
no_compile + 31 lost units (CVector3Data/CVector3Pair copy-semantics views), which block most of CPlayerObject.
9. (hA3, CAIFilterObject) ChooseTarget/ChooseMMGPoint have inferred `void*` returns; bsbifunc_choosetarget and
   bsbifunc_mmg store the result in an int. `(int)` cast at the use site, or change the header's inferred type to
   int and re-verify every user?
10. (hA3) May a unit pass an int to an enum parameter/member through a cast (`SetCollisionId((EClsnId)-1)`,
   `m_collisionId = (EClsnId)25`, `SetTargetMode((aifilter_target_mode)0)`)? Same code; the original's
   enumerator names are unknown. Unblocks player_death, player_health, player_respawn, objcreate_thrown,
   bsbifunc_corpse.
11. (hA3, CPlayerObject) View-only inline accessors with inferred names (GetTeam, GetEyeHeight, IsNoExplosionPush):
   add them to CPlayerObject.h as inlines, or rewrite call sites to read the header field? Unblocks ShellMenu_levels,
   explosion_obstruct, explosion_dtor.

hC done 12-06 ~16:13 (ae344fc2: staticmesh.cpp merged whole, 15 units -> 1, owns its vtables/RTTI/statics;
95.721%). Slot -> dB: item 3, BPD MOH_* records on a shared include/game/BPDFile.h (~40 units; dA2 notes rank 1).
12. (hC) CStaticAnimMesh declared `: private CStaticMesh`, inferred only from its RTTI record having no base list
   (CW writes none for a private base). Acceptable?
13. (hC) Merged units whose evidence shows `-inline auto,deferred` are written in reverse image order (precedent:
   Soldier_object.cpp; staticmesh now too). Confirm as the rule?

rA2 done 12-06 (84513bf4 DrawNode row 71; 8bf1458f, 318c421c routes): all 27 levels have a route, no stale proof
marks left except YUV_WriteRow (unreachable) and RenderSystem (GX capture). Item 2 complete; not relaunched. Slot left
free: the remaining work outside hA4/hB/dB waits on questions 6-13.

Rulings on questions 6-13 (maintainer, 2026-12-06: "use your suggestions"):
6. Data-only units: ACCEPTED. A unit with no .text may define data (gcscratchpad g_scratch_pad, AX DSPCode
   axDspSlave, the input tables, MSL errno) when its bytes are exact and its placement follows the link order
   evidence. Library files keep category restored_library; game files reconstructed_game.
7. Unsettled owners: PICK ONE and write the evidence and the alternative in research/notes/unowned-data.md
   ("owner inferred"). A defined symbol helps the port more than an unowned one, and moving it later is cheap.
8. Disc formats (disc-formats.md Q6-Q8, decomp side; the PC side is a hand-off below):
   - BIF code pointer (Q6): the decomp declares the slot as a plain 32-bit field (`unsigned int`, commented as a
     run-time code pointer) behind one accessor; the PC resolves it through a side table indexed by entry.
   - Class images in records (Q7): convert at load. The decomp declares a separate plain record struct for the
     on-disc image (the vtable slot as a 32-bit field) next to the runtime class; the PC builds native objects
     from it (a 64-bit vtable pointer can't sit in a 32-bit image).
   - `GAME_PTR32(void)` (Q8): keep it in the decomp; the port gives `Ptr32<void>` a specialisation without
     operator*.
   - The `#ifndef GAME_LITTLE_ENDIAN` guard on byte-shuffling ChangeEndian bodies: KEEP everywhere.
9. void* results stored in an int (ChooseTarget/ChooseMMGPoint): keep `void*` in the header. At the two use sites
   store into a pointer-typed variable if the bytes stay identical; only if not, use an `(int)` cast and list it in
   research/notes/shared-headers.md as a PC truncation hazard.
10. Int-to-enum casts (`(EClsnId)-1`, `(aifilter_target_mode)0`): ACCEPTED. Same code; better than inventing
   enumerator names. Name an enumerator only when evidence gives the name.
11. View-only inline accessors (GetTeam, GetEyeHeight, IsNoExplosionPush): ADD them to CPlayerObject.h as inlines
   (no symbol), each commented "name inferred from <unit>"; same as the single-purpose inline ruling.
12. `CStaticAnimMesh : private CStaticMesh` from its base-less RTTI record: ACCEPTED (the CW behaviour was tested).
13. Files with deferred-inline evidence are written in reverse image order: ACCEPTED as the rule (precedent
   Soldier_object.cpp, staticmesh.cpp). Not every game file was compiled deferred; the evidence decides per file.

Hand-off to the port session (moh-frontline-pc), from rulings 8: a `Ptr32<void>` specialisation; a BIF function
side table indexed by entry; load-time conversion of CVolBox/CTexture/CPartBin/CCPTMatBin/CMSHMatBin records into
native objects. disc-formats.md Q1-Q5 are still open and are port-side decisions.

Run 2 after the rulings: uA3 (item 4) takes rulings 6-7; hA4/hB/dB get rulings 9-13 by message; dB moves to
disc-formats Q6/Q7 record declarations after BPD.

Maintainer, 2026-12-06: repos stay focused (PC work only in moh-frontline-pc; this repo's goal is as much matching
as possible). Port-first items run to completion since they are needed anyway; after that, slots return to
matching (closest rows first: 62/63, 59 aim_cb, 27, 28 and the rows the 12-06 rulings unblocked).

Scope (maintainer, 2026-12-06, correcting an over-narrow reading): port-related work in this repo is the decomp
work that helps the port (shared headers incl. consistency moves and tidying, disc structs, data ownership). PC-only
code stays in moh-frontline-pc. Nothing in items 1-4 is skipped.

hB done 12-06 (03d78124..c92f991c, ~132 moves: CWeapon, BSGO_Dummy, CAnimObject, CSoldierObject, CJawController,
CPlayerWeaponObject, CBullet, CVolBox, CCDBObject, CCollision 71 -> 10 own views). Relaunched as hB2.
Coordinator decisions on hB's questions (reversible, 12-06; maintainer may override):
(a) CStaticObject +0x24: type it as a pointer (`CStaticObject* m_link`, cast at weaponfactory's use) if every user stays
    byte-exact; an int holding a pointer is a PC truncation hazard. hA4 owns CStaticObject.
(b) Opaque byte ranges for member objects without a header yet (CAnimSkinned, CAISoldierDoodad, CAnimMorph,
    CCharacterShadow): accepted as interim (CSprite/CTexture precedent); replaced when their headers land.
(c) Member names: the class's defining file wins, except where its name is a placeholder; then the majority of views.

uA3 done 12-06 (83b3f2a4, 35746fd6, d8d68f06): data-only units (port_unit/project_build `data_only`), 11 new units;
.data 18,410 -> 8,146, .bss 53,872 -> 36,672 B unowned. File records (STT_FILE + section markers) settled most owners.
Coordinator decisions on uA3's questions (reversible): (d) the `data_only` manifest flag with 0-function Game.md rows is
the convention; (e) restored SDK headers follow the SDK this image links: set AX_DSP_SLAVE_LENGTH to 3312 when a unit
first includes dolphin/ax.h, noted in the header.
Item 4 is now blocked on unmatched code (merges for compartment, dmesh, anim_callback, player ...), so the slot returns
to matching: agent mA, run dir scratch/loop10/ (rules: research/plans/tierBC-agents.md with loop10 paths, tag
[match mA]). Rows, closest first: 62/63 random/iSNDrandom (1 line each, ruling 2), 59 aim_cb (18, ruling 3),
28 PATHI_seeknextnode (ruling 1), 27 UpdateBoundingBox (47, ruling 3); then the unmatched functions that block the
compartment, dmesh and anim_callback whole-file merges.

hA4 done 12-06 (b9fd22e1..9094f23c: 46 moves in 37 units; CVector3 own views 68 -> 48; ISceneNode data04/08 ->
m_scenePrev/m_sceneNext; CStaticObject +0x24 -> m_link). Relaunched as hA5.
(f) Coordinator decision (reversible) on hA4's question: a view that converts a foreign 3-float record into a CVector3
    through a view-only constructor or mistyped member may write `CVector3(p.x, p.y, p.z)` at the call site with the
    header's existing constructor, when the bytes stay identical. This is preferred to adding a new converting
    constructor to the header. Covers objcreate_createplayer (patch ready), bsbifunc_dump, bsbifunc_mpprompt,
    cdbgeom_volbox_ctor, cdbobject_intersect/_leaf/_trigroups.

dB done 12-06 (353c6c3c..f8844e77: BPDRecords.h/BPDFile.h, 19+ units; BIFFile.h with GAME_BIF_FUNCTION accessors and
the 75 BSBuiltinView copies on BIFEntry; on-disc records CVolBoxRecord, CTextureRecord, CMSHMatBinRecord,
CCPTMatBinRecord, CPartBinRecord). Port hand-off grows by: GAME_BIF_FUNCTION/GAME_SET_BIF_FUNCTION side table, CDMesh
vertex offsets (rebased with `+= this`). Relaunched as dB2.
Coordinator decisions on dB's questions (reversible):
(g) Where propdat and the readers disagree on a field's type, the field's meaning depends on the record kind: use a
    named union (or per-kind record structs) when every user stays byte-exact; otherwise the reader keeps its own view
    for now. No casts that re-interpret bits (they change code).
(h) A view shared by several record kinds is typed as the shared core plus per-kind records; a player record is not
    typed as MOH_enemy_Struct unless their layouts are identical (then a typedef with a comment).

mA done 12-06 17:52 (7ec5d584: random/iSNDrandom rows 62/63, 680 B, 95.769%; aim_cb 18 -> 8 on CVector3.h; rows 27, 74
drafts on the shared headers). No leads left in its lane; slot left free.
14. (mA, row 59 aim_cb) A reference local `CVector3& tr = target;` (no code or storage; makes target address-taken,
   as in the original) takes the row 8 -> 2. Coordinator's suggestion: accept under the 10-30 named-copy rule (no
   added storage/code). Moot until the 2-line addi pair is solved, so not acted on.

dB2 done 12-06 (73d0235f..2ebc48fc: BPD named unions and per-kind records, WeaponProperties.h, level-contents records
11/13). Port hand-off adds: CDMesh vertices from CDMeshVertexRecord at load (no byte-keeping source form in
CDMesh::Init); WeaponProperties +0x28 holds a record index before it holds a pointer. Relaunched as dB3.
(i) Coordinator decision (reversible): where (f) doesn't keep the bytes (bsbifunc_dump, mpprompt), add a
    `CVector3(const float (&)[3])` inline constructor to the shared CVector3.h ("inferred from <unit>", ruling 11) if
    every CVector3.h user stays byte-exact; only if not, those units keep their own view.
(j) objcreate_swap's tank records: `typedef MOH_enemy_Struct MOH_tank_Struct;` with a comment that the layout is
    inferred from the shared health/weapons offsets (decision (h)).

hB2 done 12-06 (cee6420b..409f528f, ~160 moves: IVolume family returns int; CCollision 10 -> 2; new CParticleSystem.h,
CAIDoodad.h, CAISoldierDoodad.h, CCharacterShadow.h, SClsnContact.h). Relaunched as hB3.
Coordinator decisions on hB2's questions (reversible):
(k) SwitchWeapon: the two units compile `slot >> 7` and `slot / 128` differently, so they were different source. Add
    the header inline with one body (the form the most users have); the other unit writes its expression out at the
    call site on the header's field instead of keeping its own view.
(l) Decision (c) refined: the defining file's names win when it uses the fields for what they mean; when it only
    copies them, the readers' use decides (SClsnContact +0 m_normal, +0x10 m_position accepted).
(m) b55b02d3's project_build change is accepted: only externals listed in the unit's weak_duplicates may be
    unreferenced, so the checker stays tight.

hA5 done 12-06 (4b8c350f..0ff94f84, ~40 moves; new UserInterface.h, CAIPlayerDoodad.h; CPlayerObject m_ui/m_doodad
typed). Relaunched as hA6.
Coordinator decisions on hA5's questions (reversible):
(n) Weak copies are evidence of how the original called: a unit whose original emitted ISceneNode's inline
    GetScriptObject/GetRightward as a weak copy calls it through the base on the shared header (`p->ISceneNode::F()` or
    an ISceneNode* local) so the same weak copy is emitted; it does not drop the weak-duplicate entry. If no such form
    keeps the bytes, the unit keeps its own view.
(o) The `(const float(&)[3])` reference cast on CDBVector (cdbobject_intersect/_trigroups) is accepted under ruling 5;
    the disc header CDBFile.h does not get a CVector3 conversion.

dB3 done 12-06 (e7621bd6..28ce73df: decisions (i)(j); level-contents types 1-5, 7, 9, 10, 12, 19, 20, 21 records, so no
source unit keeps its own level-contents view; MOH_mechanicGun_Struct; UISScrData.h, AEMSModuleBank.h). Relaunched as
dB4 for the last item 3 views (.emt AnimFile.h, saemsstr).
Coordinator decisions on dB3's questions (reversible):
(p) Renumbering a unit's stripped `@` labels in its config when a local anonymous union goes away (move_header's
    relabel step) is accepted: they are compiler-generated names, bookkeeping only.
(q) objcreate_thrown's record kind (MOH_mechanic_Struct, from the BSGO_Destructable health evidence) is accepted as an
    inference, written up in disc-formats.md.
(r) A header's `GAME_PTR32(void)` slots stay where they belong; the temporary PC error per includer is accepted until
    the port adds `Ptr32<void>` (hand-off). No splitting headers only for that.

hB3 done 12-06 19:25 (19454916..62be18b6: CAIFilterSoldierObject.h, CAnimated.h, DMRender.h, CAnimSkinned.h,
CAnimMorph.h, CVector4.h; CCollision 2 -> 0 own views; CVolBox m_basis[3] -> m_basisX/Y/Z). Relaunched as hB4.
Finding: inline additions to a shared header renumber `@N` labels in includers; fixable in config only with
scratch/port1/hB3/relabel.py against a saved control object (decision (p) covers it).
(s) Coordinator decision (reversible): units whose holder class embeds CAnimated/CAnimSkinned/CAnimMorph move together
    with the holder class (CAnimObject, CSoldierObject) as combined moves in one landing. Owner: the hB line (hB4),
    which made those headers; hA6 keeps its list.

hA6 done 12-06 (b44a2855..fc233a39: 33 moves; m_collisions as dwi::fast_vec<CClsnInfo>, capsules as CVolCapsule,
CurrentWeapon helpers). Relaunched as hA7.
Coordinator decisions on hA6's questions (reversible):
(t) CurrentWeapon/CurrentPlayerWeapon stay header inlines under ruling 11: impact_dtor is not a player.cpp fragment, so
    same-file auto-inlining can't explain its copy. If a player.cpp merge later shows the fragments there only
    auto-inlined player.cpp's own functions, those fragments call GetCurrentWeapon instead.
(u) Header inlines go where the evidence puts them (in-class or out-of-class); source is not bent to avoid label
    renumbering. Relabel batches are bookkeeping under (p), done with hB4's wrapper script. So hB4 adds CLine3's
    self-checking operator= (the original had it: player_updateai) and relabels its 13 users; hA7 then lands
    player_updateai and player_respawn.

dB4 done 12-06 (b08005d8..4d5567df: AnimFile.h, AEMSModuleBank.h tables, FontFile.h merged, ShapeFile.h Shape/Palette,
bone and attach-node readers, MOH_particle_Struct named). Relaunched as dB5.
Coordinator decisions on dB4's questions (reversible):
(v) The EA sound-bank header/patch views (BANKVER5, SNDBANKSLOT, SNDIPATCHHEADER) are item 3 (loaded from disc): one
    more agent, dB5. Item 3 then hands its slot to matching.
(w) `GAME_PTR32(void)` stays the rule for untyped slots (ruling 8, decision (r)); the port fixes Ptr32<void>. But a
    slot whose real type the evidence shows (e.g. MOH_particle_Struct `shape`, if its readers use it as a Shape) gets
    that type, as better information, when every user stays byte-exact.

hB4 done 12-06 (0bbc0100..a93310eb, ~22 moves; research/tools/header_change.py does header edits with control
compiles and relabels; CLine3 operator=; anim_obj on CAnimObject.h). Relaunched as hB5.
Coordinator decisions on hB4's questions (reversible):
(x) A shared header may order an override's declaration to choose which fragment emits the class's vtable when the
    table layout is unchanged and the choice follows where the original's weak copies lie (CSoldierObject Destroy;
    CParticleSystem next).
(y) Convention: members whose weak copy one fragment places in the original are only declared in the header and
    defined `__declspec(weak)` in that fragment, in the original's order (CAnimObject's 14 in anim_obj,
    GetAIDoodad in bsbifunc_obstacle, SetMood).

dB5 done 12-06 (17a6afba..5e44790a: SNDBank.h, one SNDIPATCHHEADER, MSHAttachNode, mesh views; fixed a 64-bit heap
overflow in ssysinit). ITEM 3 COMPLETE apart from views waiting on item-1 runtime headers (SNDVOICEVIEW, sndgs, anim
runtime records), listed in disc-formats.md "Item 3 status". Slot -> matching: agent mB, scratch/loop10/mB, tag
[match mB]: re-score every unlanded draft (research/drafts/index.tsv) at today's HEAD (many moved onto shared headers
and new rules exist in scratch/loop10/TRICKS.md), then work the best-ranked rows not parked by mA.

hA7 done 12-06 (39e4d223..ed77e23c: CHearingVolume.h; CPlayerObject m_boxA/B, m_hearing, m_weaponNode typed;
player_dtor, player_updateai, player_respawn, player_commit, player_mmg and others). Incident: a stale patch briefly
dropped the hB4 block from this file; restored in cbbc45e4 (coordinator checked every section), and hA7's land.sh now
refuses patches outside config/, src/, include/, research/tools/, research/layout/. Relaunched as hA8.
Coordinator decisions on hA7's questions (reversible):
(z1) CPlayerObject +0x7c8 becomes `CAnimatedPlayer* m_soldier` once hB5's CAnimatedPlayer.h (deriving from
     CSoldierObject) lands, dropping the casts in player_commit and bsbifunc_mpplayer, if bytes stay identical.
(z2) bsbifunc_mpplayer's pointer-in-int: use a pointer-typed variable if the bytes stay identical (as ruling 9);
     otherwise list it in shared-headers.md as a PC truncation hazard for the port.
(z3) A non-weak inline whose body only one fragment has (EjectCasing): the header declares it `inline`, that fragment
     defines it. Same convention as (y).
(z4) Every unit touched by a try_header by-name rename must pass one_unit before landing (no rename lands unverified).
(z5) A weak copy whose caller is not reconstructed: the unit keeps its own view until the caller exists; don't invent a
     caller.

hB5 done 12-06 (254e017c..1974102e: CParticleSystem table from its dtor; aligned(16) CVolBox/CVolSphere members;
CDrawContext.h (22 of 28 views); CAnimatedPlayer.h (enabled (z1), landed by hA8 a1719881); AnimRuntime.h). Relaunched as
hB6.
Coordinator decisions on hB5's questions (reversible):
(aa) AnimObjHdr_t keeps `kind` (+0) and `set` (+2); the header comments the other readers' names (`type`, database id).
(ab) Weak copies a moved unit starts emitting: the original decides. If the original's copy lies in this fragment's
     span, the member is declared only and the fragment defines it weak (decision (y)); if the original's copy is
     elsewhere and this unit's was a stripped duplicate, it goes to weak_duplicates.
(ac) SelectWeapon/SelectFirstWeapon may be added to CSoldierObject.h as view-only inlines under ruling 11
     ("name inferred from <unit>").

mB done 12-06 21:10 (bdafe1c3: CVolBox::GetExtents, row 43, 280 B, 95.789%; 9 drafts improved, incl. row 18
CreateDestructable repaired to 2). Next matching agent: mC.
Coordinator decisions on mB's questions (reversible):
(ad) Row 90 DoTargetCheck: test whether an inline-returned value (mB rule 2) replaces the declined identity `Copy()`.
     That's a new form, not the declined one, so testing it is in bounds; landing it follows the usual checks.
(ae) Where two forms score the same, prefer the shared header's own methods (e.g. Scale in place) over new file-local
     helpers (MulS, Dot3): fewer invented helpers.

mC done 12-06 21:40 (no landing; 09fdb4fb: row 90 DoTargetCheck 96 -> 2 without Copy(), row 45 on the header's
methods at 86). The near matching rows are dry after mA, mB and mC; no new matching agent until a new lever or a
ruling (Q14, Q15, decision rows) opens one.
(ae) clarified: it applies only when the forms score the same; a header-only form that scores worse doesn't replace
     the better draft (row 41 keeps its Mul() helper at 26).
15. (mC, row 90 DoTargetCheck) `const CAIFilterRealPosition& t = CAIFilterRealPosition(otherPosition);`, a reference
   bound to a temporary of an existing class built with its landed constructor: acceptable? No added code; the
   original kept that temporary on the stack. Coordinator's suggestion: accept. Moot until the row reaches 0 (now 2).

hB6 done 12-06 (f236eee8..1c132849: CSoldierObject key function is AttachObject, superseding the Destroy choice under
(x); CSoldierObjectWeapons.h; anim_callback_init, Soldier_object_draw, capsule_capsule, shadow and others moved).
Relaunched as hB7.
Coordinator decisions on hB6's questions (reversible):
(af) CAnimObject::SetAnimationState: bsbifunc_anim's compare shows the original declared a result. Declare it `long` in
     the header. Add a `return` to anim_obj's body only if the bytes stay identical; otherwise keep the matched body
     and list it in shared-headers.md as a PC hazard (a value read from a function with no return), for the port.
(ag) A build-tool change in tools/ (project_build.py / port_unit.py) to keep a file-local function that strip_unused
     drops is allowed, with a test in tests/, like uA3's data-only change. That unblocks cdbgeom_volbox_ctor.

hA8 done 12-06 (a16a766f..0f716630: BSGO_Player.h, m_soldier as CAnimatedPlayer*, m_scriptObject as BSGO_Player,
BSGO_Basic inline ctor and 8 units off their BSGO views, camera, mainloop_game, player_crouch, attachobject). Relaunched as
hA9.
Coordinator decisions on hA8's questions (reversible):
(ah) An inline that only one unit uses goes in the header when the evidence shows it is a member of the class (decision
     (u)); relabel churn is bookkeeping under (p). So BSGO_Basic::Unlink moves into BSGO_Basic.h if it is a member in
     the original; a file-local helper stays only for a function that isn't one.
(ai) PC hazards get one list the port reads: research/notes/pc-hazards.md (pointer stored in an int, missing return
     value, index-then-pointer fields, ...), each entry with unit, line and why. Agents add to it in the same commit
     as the landing. hA9 creates it from the hazards already in shared-headers.md, disc-formats.md and ptr32.md.

hB7 done 12-07 (674f2653, 2f1e3be5, 81cf08e6, 207bfe7a, 02925830, 01345e8e: SetAnimationState returns long, with
identical bytes so no PC hazard; `rooted_locals` build-tool support with a test; IVolume's table placed out of line;
bsbifunc_debug, cdbobject_dtor, cdbgeom_volbox_ctor moved). Relaunched as hB8.
(aj) Coordinator decision (reversible): IVolume's key function is Create (the original proves a key function existed but
     not which; Create is never called directly, so no caller changes). Revisit if evidence names another.
Agent-brief gotcha (12-07): wait loops written as `until ! pgrep -f "PATTERN"` match their own command line and never
exit (12 such loops ran for up to 9 h). Wait on a log line or a PID instead.

hA9 done 12-07 (47f6bb5e pc-hazards.md, 3bd9613b Unlink, ed30b155 BSGO_Player split, d85304da BSObjectTriggerEvent
`bool` everywhere, d8aad9a3 GetScriptData placed by bsbifunc_fog, 4a2cb74a first static_obj_* units). Relaunched as hA10.
(ak) Coordinator decision (reversible): BSGO_Basic::Unlink as a header member is accepted. Every inlined copy unlinks
     `this` through the class's own links from a member Destroy; the bytes can't tell, so the structure decides. The
     regenerated layout tables (views.json, classes.tsv, conflicts.tsv) are rebuilt on a clean tree and landed by the
     next header agent (decision (a)).

## Overnight queue (2026-12-07, maintainer asleep ~8 h)

Same rules as "Unattended run" below: up to 4 agents; an agent that lands something is relaunched fresh on its line (it
reads its predecessor's notes.md); one that stops with nothing landed and no new lead is not relaunched, and its slot
goes to the next queue entry. Agents killed by a usage limit are resumed (SendMessage) after the reset. Reversible
choices: the coordinator decides and records them here as lettered decisions; policy questions are queued as numbered
questions. Nothing is pushed. Wait loops never use `pgrep -f PATTERN`.

Slots and queue, in order:
1. hA line (hA10 running): CStaticObject's own methods (static_obj_*), hearingvolume, layout tables, then the per-unit
   CVector3/CMatrix/ISceneNode losses.
2. hB line (hB8 running): fixweak.py as a tool, cheats header, GetSlotWeapon, CBullet weak copies, objcreate_german, the
   13 CWeapon views, CParticleSystem/CDrawContext/volume leftovers.
3. mD (matching, whole-file merges): player.cpp first (it lands InitMultiplayer, row 91, 1,220 B at score 0, and owns
   player's file statics); measure which player fragments are still unmatched, land the merge if all are, otherwise
   rank the blockers and work them. Then the compartment, dmesh, anim_callback merges in the same way.
4. pD (port hand-off, docs only): bring docs/PortReadiness.md up to date with 12-05..12-07 (items 2 and 3 complete,
   headers, data-only units, rooted_locals, pc-hazards.md) and write research/plans/port-handoff-2026-12-07.md: the list
   for the port session (Ptr32<void>, GAME_BIF_FUNCTION side table, load-time conversion of the *Record structs, CDMesh
   vertex offsets, WeaponProperties +0x28, pc-hazards.md, disc-formats.md Q1-Q5 still open). One agent, then the slot
   goes to entry 5.
5. When a line runs dry: a third header line (hC2) on the classes with the most own views left (re-run layout_lint and
   rank), then more matching (mE) only if mD found new levers.

Q14 and Q15: accepted 12-07 (see Rulings 2026-12-07).

Rulings (maintainer, 2026-12-07): Q14 ACCEPTED (aim_cb reference local `CVector3& tr = target;`: no code or storage,
makes target address-taken as in the original; under the 10-30 named-copy rule). Q15 ACCEPTED (DoTargetCheck
`const CAIFilterRealPosition& t = CAIFilterRealPosition(otherPosition);`, a reference to a temporary built with the
class's landed constructor). Both drafts may use these forms; each still needs its last 2 lines before it lands.

pD done 12-07 (docs/PortReadiness.md updated; research/plans/port-handoff-2026-12-07.md written). Both files landed
inside hB8's 55b6ad4d: land.sh's `git add -A ... docs research` swept them in before pD got the lock (content is
pD's exact working copy). Process note: agents write docs/research files in their worktree or only while holding the
lock, so a landing can't sweep them up half-done. Own views at b596d2d4: 234 of 988 units (CVector3 39, ISceneNode 29,
CMatrix 24, CStaticObject 21, CPlayerObject 15).
Slot -> hC2 (queue entry 5): CVector3 and CMatrix move from the hA line to hC2 (their per-unit code losses); hA10 keeps
ISceneNode, CStaticObject, CPlayerObject and the rest of its list.

mD done 12-07 02:12 (6ec6fef0: aim_cb 8 -> 2 with the Q14 form; new rule: deferred inlining has a per-caller budget,
`#pragma inline_max_total_size`, that halves the largest inlinable callee; research/probes/player_beginupdate_budget.cpp
scores 0). player.cpp: all 30 fragments matched, only InitMultiplayer left; the merge needs header inline costs
(CMatrix ctors <= 32, CVector3(fff) > 32, operator= > 32), 8 units onto the shared headers, RTTI on, reverse order.
Matching continues as mE on the budget lead.
(al) Coordinator decision (reversible): CVector3.h/CMatrix.h may change to give the inline costs the original shows
     (rows as a plain struct or other form with ctor cost <= 32, CVector3(fff) through Set, operator= by value as
     player.cpp's weak __as__ shows), as a header_change.py trial over every includer; it lands only if every
     includer stays byte-exact. hC2 owns it.
16. (mD, row 50 CPartBin::Link) The named temp chain (`CVector3 t = lighting->GetLightPos(i); CVector3 lightPos;
   lightPos = t; ... position = lightPos;`, scratch/loop10/mD/lk/M5.cpp) scores 0. The 12-05 ruling declined temp
   chains for this row, but all three copies' stores (72, 56, 88) exist in the original, so it adds no storage or
   code. Reopen it for row 50? Coordinator's suggestion: yes. This reverses a maintainer ruling, so it waits for
   the maintainer.
   RULED 12-07 by the maintainer: YES. Row 50 lands with the M5 chain form, after hC6's (B) landing (re-spelled
   per U4). Assigned to mF as its first landing.

hA10 done 12-07 (dd5b46c8..3f0dc3f1: one MotionKey; static_obj_setpos/scale/pathbegin/type/dtor/commit/attempt/
setlight; hearingvolume on CHearingVolume.h; objcreate_* and Tank_object; layout tables regenerated, 90 -> 79 conflicts).
Relaunched as hA11.
Coordinator decisions on hA10's questions (reversible):
(am) CStaticObject's size is settled by allocation evidence (the `new` size in staticobjfactory / the factories, and
     where derived classes' first members start). Until that is checked, 0x280 stays; hA11 checks it first.
(an) Mangled names are evidence of the original's names: m_keys points to a nested `CStaticObject::MotionFrame` (a real
     nested struct with MotionKey's layout, since a typedef wouldn't mangle that way), if every user stays byte-exact.
(ao) Base-at-offset-0 casts: between classes that really derive from each other, write static_cast (or the implicit
     upcast), which is right on the PC too; a cast between unrelated types that assumes the layout goes into
     pc-hazards.md.

mE done 12-07 02:36 (2b384d6d: CreateDestructable/CreateDumpObject drafts repaired after BSGO_Basic.h; no landing). The
budget lever reaches no unmatched row. Correction to mD: under GC 1.3.2 plain `-inline auto` already inlines bottom-up,
so the budget isn't tied to deferred mode. One project-wide `inline_max_total_size` of 6220-6380 leaves every unit's
code unchanged except player_beginupdate (scratch/loop10/mE/gbud.py). Matching is dry again, so the slot stays free;
the player.cpp merge is the next matching step, once hC2's (al) trial and the 8 player own-view units are done.
(ap) Coordinator decision (reversible): merged units may carry `#pragma inline_max_total_size(N)` with N in 6220-6380
     (the pragma is already accepted). A global prefix/flag waits until the player.cpp merge lands, together with moving
     player_beginupdate to the probe's shared-header form, re-checked with gbud.py.

hC2 done 12-07 (c77c2575, 78ff4a0d, 423848b2, 165c5a59, 8dca2ed6, 49449160/178cfc60): decision (al) LANDED in 8dca2ed6
(CMatrix rows as CVector3Base, ctor cost 17 / copy 10; CVector3(fff) through Set, 38; operator= by value, 36;
325 includers byte-exact). Own views CVector3 39 -> 34, CMatrix 24 -> 15. Relaunched as hC3. The player.cpp merge now
waits only on the 8 player own-view units (hA11) and the merge itself.
(aq) Coordinator decision (reversible): CVector3's converting constructor and operator= from CVector3Base are accepted
     as this project's spelling (same code as the copies), commented in the header as not attested by the original.

hB8 done 12-07 02:50 (78c3213e..6e69b3e8, 18 batches: research/tools/fixweak.py, Cheats.h (23 units), CWeaponFactory.h,
CBulletFactory.h, BulletProperties.h, CThrownBullet.h, CProjectileBullet.h; GetSlotWeapon; objcreate_german; bullet.cpp
onto CBullet.h). land.sh now commits only its own paths. Relaunched as hB9.
Coordinator decisions on hB8's questions (reversible):
(ar) __vt__19CPlayerWeaponObject (0x80187ee8): the original decides. If that address lies in the data span of the file
     whose fragment defines IsVisible, the table goes into player_weapon_object_head's config (as item 4 placed data,
     decision (x)). If it lies elsewhere, IsVisible is not the key function, and the header's declaration order follows
     the owner's span.
(as) CLightVolumeManager's size is the defining file's (24 bytes, decision (c)). Grow it and shrink the three paddings
     (CStaticObject unknown264, CAnimObject unknown24bc, CThrownBullet unknown0d8) in ONE landing with header_change.
     hB9 makes it and coordinates the CStaticObject part with hA11 through its notes.md before landing.

hA11 done 12-07 (3578eb4e, 03a86e19, 1b4fe57f, e1047c05, b5898e8e, 09ba67a3: CStaticObject is 0x280 (new[] element
size 640); MotionFrame nested; collision, attachobject, AIFilter_tank_dtor/_player, player, player_ctor, player_draw,
scene_now moved; casts scan with 9 units made static_cast, the rest in pc-hazards.md). Relaunched as hA12.
Coordinator decisions on hA11's questions (reversible):
(at) Extends (ap): a fragment whose function the original compiled under the global budget may carry
     `#pragma inline_max_total_size(N)` (N in 6220-6380, 6300 preferred) when that is what keeps it byte-exact on the
     shared headers. First user: player_beginupdate.
(au) project_build may accept a file duplicate as a stripped_object (tools/ change with a test, like (ag)). The hA line
     may make it. It unblocks AIFilter_soldier_dtor.

hC3 done 12-07 (1ee72b3b..1c2727b2: CAIFilterRealVector3.h, 16 bytes and 8-aligned, derived from CAIFilterRealPosition;
CPlane gains GetDistance/Dist; own views CAIFilterRealVector3 18 -> 3, CAIFilterRealPosition 19 -> 12, CPlane 11 -> 7).
(av) Coordinator decision (reversible): AIObject_setlocation's `start = *static_cast<const CAIFilterRealPosition*>(&end)`
     is accepted. It is a real upcast (decision (ao)) and the same address-taken copy as before (spirit of Q14).
17. (hC3) The original CVector3 keeps its components in a union member (player.cpp's out-of-line copy does
   `d = other.d`). plane_ctor's view stops matching with plain floats (246 lines). MWCC has no anonymous structs, so
   the shared header can't hold that union and still keep the x/y/z names. Options: (A) begincrouch, plane_ctor,
   AnimObjFactory, light, cdbgeom, box_sphere and the particlesystem dtor keep their own views; (B) CVector3 changes
   its storage project-wide, with every includer's spelling changed and ~325 matched units re-verified. This also
   decides the player.cpp merge, because player.cpp's own copy needs the union form. Interim: (A). hC4 measures
   (B) in a worktree (no landing) so the maintainer can decide with numbers.
   hC4 MEASURED (B) (f0f63ac6; research/notes/shared-headers.md "Q17 measurement", scratch/port1/hC4/):
   design U4 = CVector3Base { CVector3Data d; } with d a union { double pair[2]; float v[4]; CVector3XYZW c; },
   operator= `d = other.d` by value (exactly player.cpp's weak __as__), members spelled d.v[i] except Set in d.c.
   Rewrite: 3012 sites in 121 files by an AST script. 332 of 335 includers stay exact, 0 fail to compile, 3 change
   (anim_callback_init turn_cb, AIFilter_soldier_update, animmorph UpdateAnimation), and 6 of the 7 blocked units
   match (player_begincrouch, plane_ctor, AnimObjFactory, light, box_sphere, the particlesystem dtor). Cost: every
   member access reads `v.d.v[0]` instead of `v.x`. (B) unblocks player.cpp's CVector3 side; under (A) player.cpp
   keeps its own CVector3 view. Landing (B) needs the 3 changed units re-matched first; hC5 tries that in a worktree
   (no landing). Coordinator suggestion: (B), if hC5 brings the 3 back.
   hC5 DONE (worktree only, scratch/port1/hC5/: fix3.patch, unionB_fix3_full.patch, run2.txt): all 3 are exact again and
   all 340 current CVector3.h includers pass one_unit on U4, with no added storage, slots or code. The forms:
   - turn_cb stores through `CVector3XYZW& t = target.d.c;` (the Q14 reference-local form);
   - the AIFilter_soldier_update copy chains become copy constructions;
   - animmorph drops the 11-12 Assign helper for `CVector3 left = view;`, with extab labels relabelled under (p).
   (B) is landable on the byte-exact rule. The landing re-runs the rewrite on the then-current tree, redoes the 6
   unit moves and lands at a quiet moment under the lock (about 1-2 h for one agent). Coordinator suggestion: (B).
   RULED 12-07 by the maintainer: (B), as suggested. hC6 lands it (rewrite on the then-current tree, the 3 fixes,
   the 6 moves); the CVector3-family headers stay frozen for everyone else until hC6's landing. After it: the hA line
   resumes, and the player.cpp merge (InitMultiplayer) starts.

hB9 done 12-07 (2c2f100c..9bc218d3: CPlayerWeaponObject vtable placed in player_weapon_object_head; CLightVolumeManager
24 bytes; CSoundTable.h, IStudio.h, CUserMessageTable.h, CMemoryCard.h; CShellMenu.h, 6620 bytes, 52 of 75 views).
Relaunched as hB10.
Coordinator decisions on hB9's questions (reversible):
(aw) ShellMenu bit-field containers: one original header can't give both, so first check whether the byte-container
     units (ctor, cheatall, buttons, shellinit, unlock, specialmedals, levelstats) read different records from the
     defining ShellMenu_stars/_unlock. If they do, model both records in the header. If it's one record, the 7 keep
     their own views until the ShellMenu.cpp merge forces one form.
(ax) CMemoryCard result types: the defining file's type goes in the header (decision (c)); callers whose bytes need
     the other type keep their own views for now, noted in shared-headers.md.
(ay) InitControllerFromOptions: the defining body uses `this`, so it's a non-static member. Moh2 calls it through its
     object if that stays byte-exact (check what Moh2 puts in r3); if Moh2's call sets no `this`, Moh2 keeps its own
     view and the mismatch goes into shared-headers.md.

hA12 done 12-07 (757a71ca, 9e2efbf4, df301b79, 5f7d8e91, 513b899f, 09cb2829, 8fde202a: player_beginupdate on the headers under
(at); project_build accepts a file duplicate as stripped_object (with test) and AIFilter_soldier_dtor moved; scene_visit,
scene_query/fast/cmppairs/update, hierobject, bsbifunc_* and box_visibility moved). player_begincrouch now differs only
in SetAxis's CLine3 copy (r30+0x1c0 vs r31), which hangs on question 17. Relaunched as hA13.
Coordinator decisions on hA12's questions (reversible):
(az) hierobject's `m_keys = (CStaticObject::MotionFrame*)motion->keys` reads disc records in place: it stays in
     pc-hazards.md AND joins the port hand-off's load-time *Record conversion list (port-handoff-2026-12-07.md).
(ba) Re-basing pool references when a dropped weak copy's constant goes unreferenced is accepted under (ab) and (p),
     as long as the image stays byte-exact. hA7's pool-order objection is answered by that check.
(bb) CCamera: CFrustum is a real class (its symbols exist). Try it as a member with no user-declared destructor (an
     implicit trivial one emits nothing). If player_ctor stays byte-exact that way, it lands; otherwise
     `CPlane m_planes[10]` stays, with a comment naming CFrustum.

hA13 done 12-07 (e2b71b71, 28dfa066, 3aec8876, 739da137, 052b3788: CWorldObject.h; BSGO_Destructable/Soldier/Tank.h;
scene_reset, scene_draw, proxtrig_messages, explosion_dtor, mainloop, bsbifunc_getobjinfo moved; 91 unused forward
declarations dropped; layout tables 79 -> 64 conflicts). (bb) does not work: ~CPlane is user-declared, so CFrustum's
implicit destructor is non-trivial; CCamera keeps CPlane m_planes[10]. Relaunched as hA14.
(bc) Coordinator decision (reversible): a class with a weak vtable and no key function (BSGO_Dummy) keeps its in-class
     inline bodies in the header. A fragment where the original placed those weak copies (objcreate) keeps its own
     view until the objcreate.cpp merge places them, rather than (y), which would create a key function.

hA14 done 12-07 07:20 (bb01eb4a, 4bceadf4, 3767fdeb, 0130c592, b550e33c, 865c9635: SExtent as a POD SExtentData plus an
empty constructor; skybox and weapon's all-inline weak tables placed; CCamera in 7 more units; AIFilter_queries through
CPlayerObject; DwiContainers.h list unified with world_object's (removes a second dwi::list template); CScene and
BSGO_Basic have no own views left). The hA line is DRY until question 17: nearly every remaining view is gated on
CVector3, (z5), (bb), (bc) or hB-line headers. Not relaunched.
Coordinator decisions on hA14's questions (reversible):
(bd) SExtentData (a project-invented name for the POD base, not attested) is accepted, like CVector3Base (aq), with a
     header comment saying so.
(be) DwiContainers.h and other headers shared by both lines: either line may make byte-exact consistency changes,
     verified over every includer with header_change, with a line in the other line's notes.md.
(bf) data_strip's stripped_objects doesn't keep the alignment of the objects after it. It's noted as a tools backlog item
     in research/notes/shared-headers.md; it gets fixed (tools/ plus a test) the first time a unit needs it.

hB10 done 12-07 07:41 (2e636961..c4074908: about 60 new small class headers (BSObjectView, CRenderList, CMatrixStack,
CAnimatedVolume, CSoundStream, CDualConfig, BS_STRUCT_HitByBulletInfo_struct and others, named from mangled names where
attested); tidies of redundant externs and unused types). Relaunched as hB11.
Coordinator decisions on hB10's questions (reversible):
(bg) Statics of classes with constructors but no __sinit in the original: first test whether an inline empty (or
     member-less) constructor in the header makes CW emit no __sinit for them. If so, that is the form. If not, the
     8 units keep their stand-in views, listed in shared-headers.md.
(bh) _spritepolyvert's colour as `unsigned long`, read as bytes through casts, is accepted (the aggregate initialisers
     are evidence). It stays in pc-hazards.md.
(bi) CFrustum.h with camera.cpp's user-declared ~CFrustum() is fine; (bb) is unchanged.
(bj) hB10's conventions are adopted for both lines: an inline used by only one fragment is declared inline in the
     header and defined there (z3); no anonymous unions in headers (one name per slot, the others reached by casts).

hB11 done 12-07 (4bced7c5, 0c9d26c7, a9d3d04e, e3926454, feb78e32, c13ec49f, d494b8f6, 7b9be654:
research/tools/commit_paths.sh with a test (land fix); new CAIFilterPlayerObject.h, CWorldVolume.h, CCompartment.h,
IVisitor.h (Visit returns bool), CTextureSwapCache.h, CHierObject.h (10 units), CPublisher.h, CLight.h (8 units)).
(bg) answered no: an inline empty ctor still emits __sinit; the 8 units are bsbifunc.cpp fragments and wait for
that merge. Relaunched as hB12.
Coordinator decisions on hB11's questions (reversible):
(bk) dwi_prime_list: the original decides. If the image has ONE copy, it becomes extern in DwiHashMap.h and is defined
     in the fragment whose span holds it. If each publisher file has its own file-static copy, the table moves to a
     small header that only those units include. Either way it's verified over all 23 includers before landing.
(bl) Decision (y) does NOT override in-class inline bodies that other includers inline. Those bodies stay in the
     header; a fragment where the original places that weak copy (compartment_bins, compartment_renderbin) keeps its
     own view until its file is merged, as in (bc).

hB12 done 12-07 (293377b3, d5938b07, 15ea3853, 08be8da1, c352cc41: CTankObject.h (0x1000) and CAITankDoodad.h with 8
units; CThrownObject.h (0x300, BSGO_Dummy at +0x2d0) with 5 units; (bk): 25 file-local dwi_prime_list copies in the
original, so the table stays static and fragments pool theirs at the file copy; PlacementNew.h with GAME_HOST_LIBC
guard (removes 11 PC redefinitions of placement new); staticobjfactory and objcreate_swap moved). Relaunched as hB13.
Coordinator decisions on hB12's questions (reversible):
(bm) CRenderBin: the original's weak Init/IsUsed symbols and its type-name order are evidence for declared-only
     virtuals defined weak in one file, so (y) applies here. (bl) protects only bodies that includers actually inline:
     check that none does, then Init/IsUsed become declared-only, with fixweak for decal's 6 units.
(bn) fast_vec::begin()/end() become non-const, following the original's mangled names (as in (an)), checked over all 188
     includers.
(bo) Pooling a fragment's compiled dwi_prime_list at its file's copy is file-duplicate bookkeeping, like (ab)/(p).
     Accepted.

hB13 done 12-07 (2c97cbf9, d7f2ad9d, 6e6a564e, d5b83e1f, 67198084, 9ee57b9a, 75bcc06d, 0f40f2b5, 08d3c4e7: about 45 units
moved; CRenderBin's IsUsed declared-only (key function, so no more weak tables in includers); fast_vec non-const
begin/end plus a const pair; font, particlesystem, dmesh, AISplinePathTraversal, CDeviceManager, CVolFiber, CScreen
users). The top remaining classes (CVector3 33, CLine3 23, CAIFilterRealPosition 14, CMatrix 13) and most no_compile
units wait on question 17. Relaunched as hB14 for the non-gated leftovers.
(bp) Coordinator decision (reversible): hB13's partial (bm) is accepted. Init keeps its in-class body under (bl),
     because staticmesh inlines it. IsUsed is declared-only and defined inline in compartment_shadowbins, the original's
     file for that weak copy. Switching strip_unused on to take a weak duplicate is bookkeeping under (ab).

Run 3 (12-07 morning, maintainer awake, Q17 = (B)): hB14 (non-gated header leftovers), hC6 (lands (B)), mF
(compartment.cpp whole-file merge), mG (bsbifunc.cpp whole-file merge). mF and mG work in their own worktrees and land
only after hC6's (B) landing, rebased onto it. When hC6 ends, its slot goes to mH (player.cpp merge); when hB14 ends, its
slot goes to hA15 (the hA line's question-17-gated units).

hC6 landed question 17 (B) in a590eb3c (U4, 121 files), then 7037e322 and af0f4351 (the 6 unblocked units incl.
player_begincrouch).
mG done 12-07 (no landing): bsbifunc.cpp is 86 units in 3 contiguous runs, split by row 90 DoTargetCheck and row 89
BIFunc_PlayerScreenFlash. The staged merge of run C (20 units incl. __sinit, 17,744 B) is verified in its worktree
(scratch/loop11/mG/merge.patch, land.sh). It couldn't land because test_data_tables needs research/data/bif_crc_array.cpp
line 8 pointed at bsbifunc_death.json (an edit the agent was denied). That waits for the maintainer.
Coordinator decisions on mG's questions (reversible):
(bq) The block header's strings as unreferenced static const arrays (instead of the discarded BsbifuncBlockStrings
     function) are accepted, the same family as dwi_prime_list/s_record. docs/Remaining.md gets updated at landing.
(br) The +166 B of unowned .rodata from pooling the merged unit's .rodata is accepted for now. data_strip/port_unit
     learning to place the tail of a pooled section is a tools backlog item, to be done before the run B stage.
Slot passed to mH (player.cpp merge), since (B) has landed.

mF done 12-07: ROW 50 LANDED (7acaae25, CPartBin::Link +1,492 B, 95.79% -> 95.89%); bookkeeping 2cc8e2d9.
compartment_intersect now shares IntersectNode's body (455055f7). The full compartment.cpp merge is gated on row 60
DrawNode (still 34). The sinit (row 4) reaches the whole .data block through one base, so only a tail unit that owns
the whole block can hold it.
Coordinator decisions on mF's questions (reversible):
(bs) Extends (au): a tail unit may compile a key function whose original copy another unit of the same file places
     (CCPTMatBin's), as a stripped file duplicate, so that it can emit and own the file's .data block and the sinit.
(bt) Row 50's landed spelling (GetLightPos returning const CVector3&; lightPos assigned, then `CVector3 t = lightPos;
     position = t;`) is the same named-temp-chain family Q16 allowed for this row. M5's exact spelling stopped
     matching once U4 landed, so it is covered by Q16.
Relaunched as mF2 (row 4 via the tail unit).

mH done 12-07 (no landing): the player.cpp merge (30 fragments + InitMultiplayer) compiles with every function's code,
the .text order, .data and nearly all of .rodata exact. Left: three RTTI names come out in the order CPlayerObject,
CFadeOut, CFaderControl instead of CFadeOut, CFaderControl, CPlayerObject; then port_unit/one_unit, .bss, and
header_change on CPlayerObject.h. Relaunched as mH2.
Coordinator decisions on mH's questions (reversible):
(bu) Per-file inlining flags follow the file's evidence (ruling 13): player.cpp may use `-inline on,deferred` plus the
     (ap) budget, because MathFunClamp is called out of line 11 times in the original.
(bv) Declaration order of overrides in a shared header is free when the vtable layout is unchanged. CPlayerObject.h
     may declare SetCollisionId first and define it inline after the class (in the header, so other units keep
     inlining it; verify all includers). The merged player.cpp may define BSGO_Basic::Destroy/GetScriptData inline
     where the original's emission shows them; (y) is about placing weak copies, and the merge is the placement.
(bw) The GelziabarStone stub falls under the 10-29 approval of linker-stripped stub subclasses; the minimal
     `return true;` body is accepted, with a comment that the body is unknown and the code is stripped.
(bx) The merged unit owns the file's statics: mH2 may edit research/data/bss/player.cpp and research/data/init/player.cpp
     (as mF2 may for compartment). If the permission check blocks that, it reports and doesn't work around it.

hC6 done 12-07 (a590eb3c Q17 (B), 7037e322, af0f4351, 1171a1b2: 354 CVector3.h includers exact; 14 more units off their
own vector-family views; research/tools/cvector3_respell.py; try_header writes the union spelling). hB14 done 12-07
(7003911a, 5b54b840, db6376c2, 4a61d412, 5e828733, 3043a1b7, 7fcdb2c7, 8f304ad6: about 50 units; CParticleSystemTextureBin.h,
SubjectEvent.h; ISubject::NotifyObservers and IObserver::SetSubject on ISceneNode.h). Both header lines are merged
into ONE agent, hA15, for the leftovers. The freed slot goes to mG2 (rows 90 and 89, which split bsbifunc.cpp).
Coordinator decisions (reversible):
(by) Agents whose paths exclude research/log/autopilot.md report a log line and the coordinator adds it (done for
     hC6).
(bz) player_begincrouch's weak copy swap (TransformedCopy -> GetWorldBoundingVolume at 0x8001aed4) stays as landed.
     hA15 checks under (ab) whether it is a stripped weak duplicate or a placed copy, and fixes it if placement is wrong.

mF2 done 12-07 (no landing; 79502e95 research/drafts/compartment_tail.cpp): the tail TU compiles exact and the sinit
is exact except its .data offsets. The original .data order needs table requests from head code. Evidence: IVolume's
table was emitted in compartment.cpp, and the original linker zero-filled two duplicate tables in place (0x128 zero
bytes at 0x80183b04 = ISceneNode's 0xdc + IVolume's 0x4c). Row 4 waits for the whole-file merge, which waits on row 60.
Coordinator decisions (reversible):
(ca) data_strip may learn "zero-filled weak duplicates" (kept in place as zeros, as the original linker did), as a
     tools/ change with a test, like (au)/(ag). Agent tA does it, together with the (br) pooled-section tail and the (bf)
     alignment backlog items.
(cb) Key functions follow the evidence (x)/(aj): since compartment.cpp emitted IVolume's table, IVolume.h's inference
     may change (e.g. Create defined inline), provided every includer stays byte-exact or is relabelled under (p).
(cc) The probe function (an invented function only there to order .data) is NOT accepted: it's the "invented dead
     function" device the maintainer declined on 10-29.

mG2 done 12-07 (no landing): row 90 stays at 2 on U4 (the original keeps a temporary's stores while reading
otherPosition, and no natural form does both); row 89 is 42 on the real headers (MWCC builds by-value arguments right to
left); the 39-line local-view draft stays. Both remain gates for bsbifunc.cpp's runs A/B.
(cd) Coordinator decision (reversible): drafts that stopped compiling after Q17 (B) get re-spelled with
     research/tools/cvector3_respell.py (logic unchanged), re-scored, and re-proved where they carried a proof mark.
     A mark is tied to the file's SHA-1, so it is re-run, not carried over. Agent dR does it for all of research/drafts/.

mH2 12-07: the player.cpp whole-file merge is verified (image identical, 95.981%, InitMultiplayer +1,220 B) with
CPlayerObject.h unchanged (the RTTI order follows from weak tables being emitted in reverse order of first reference,
so (bv) wasn't needed). It's blocked only by tests/test_data_strip.py, which reads the removed player_death unit.
(ce) Coordinator decision (reversible): mH2's tests.patch is allowed in the landing (the test then checks the
     rejection half on the merged player unit). Three test checks lose their only live unit and now skip: the
     byte-only .sbss acceptance, LeadingFiller and PoolReferences. Agent tA adds synthetic fixtures so they run again.

mH2 LANDED 12-07 d78e63a7: player.cpp merged whole (30 units -> one), InitMultiplayer +1,220 B, 95.89% -> 95.981%.
Left: a port_unit gap (dropped weak tables' RTTI records between kept .sdata objects; worked around with
scratch/loop11/mH2/fixcfg.py), which goes to tA. The (ap) global-budget step is now unblocked. The slot goes to mI:
(1) the global inline budget as a project flag/prefix with gbud.py, (2) a survey ranking the remaining unmatched
functions by what blocks them, and which whole-file merges would change their code the way player.cpp did.

Usage limit 12-07 ~13:00; agents wrapped up, and the maintainer resumed the run.
tA landed a11e377a ((ca) zero_fills.json, (br) placed pool runs, so bsbifunc now owns 540 B of .rodata; (bf) alignment;
(ce) fixtures). Its port_unit foreign-type-records change is ready, not landed (scratch/loop11/tA/foreign_rtti.patch).
hA15 landed c56e8a8c, 44fda40f, 289e88df, 25f4cfd4 ((bz) checked: begincrouch's copy is correctly a weak duplicate);
batch 5 (9 units) is verified, not landed. mI: the global budget is ready, not landed (C++ window [6217, 6503];
UISStack.c, a C unit, needs >= 6634); research/notes/merge-candidates.md written. dR: 11 drafts re-spelled with scores
unchanged and 13 marks re-proved, not landed; 3 runs left.
Coordinator decisions (reversible):
(cf) bsbifunc placing the 340 B of strings its own source emits (0x8016eaa8-0x8016ebfc) is ownership, not a device.
     Accepted.
(cg) The global budget `-pragma "inline_max_total_size(6300)"` applies to the GC 1.3.2 game C++ units only. The C units
     evidently weren't compiled under it (UISStack.c).
(ch) A unit may compile a real function it does not place (its draft body, stripped like a file duplicate under
     (au)/(bs)) when that is needed to reproduce the file's table/.data order. The original bytes stay unmatched and
     unclaimed: progress counts only placed, verified code. First use: compartment.cpp row 4 without row 60.
     FLAGGED for the maintainer.
(ci) Proof marks follow the marking rule as written (no-hash comparison), so DoTargetCheck keeps route_1_2. The
     player-hash difference from update 3870 goes into the draft's notes for a later bisect.
(cj) particlesystem_texturebin_dtor's vtable/RTTI (0x801849f0) is particlesystem.cpp's data; the unit keeps its own
     view until the particlesystem.cpp merge places it (as (bl)/(bc)).
Run 4: hA16 (land hA15's batch 5, layout tables, header_moves, parked units), tA2 (land foreign_rtti), mI2 (land the
budget and the survey, then compartment.cpp row 4 under (ch)), dR2 (finish the proof runs and land the drafts).

tA2 done 12-07 (628fe7bd foreign type records in port_unit; f1b64742 (ch) tested: no tool change needed). The slot goes
to mJ: particlesystem.cpp rows 86 and 27 (7,480 B), merge candidate #2 in research/notes/merge-candidates.md.

mI2 done 12-07: GLOBAL INLINE BUDGET LANDED fe3e9f18 ((cg): 605 game C++ configs; player.cpp's pragma dropped;
merge-candidates.md committed). Row 4 under (ch) did not land (98ea36b3, notes): real head code orders every
compartment.cpp table except CUcodeRenderBin's, which the original evidently requested when compiling the bins' key
functions. Its weak ~CUcodeRenderBin follows CCptShadowBin::Render; our builds request it only where an inlined
constructor needs it.
(ck) Coordinator decision (reversible): row 4 is PARKED, option (c). (cc) stands: no invented construction. The slot goes
     to mK, which researches when CW 1.3.2 generates base classes' weak tables/destructors while compiling a derived
     class's key function. If a real-code form follows from that rule, row 4 is retried.
Note: the session scratchpad is shared between agents; agents write probes under their own scratch/<loop>/<name>/.

mJ LANDED 12-07 630ce7b2: row 27 CParticleSystem::UpdateBoundingBox (2,948 B) 47 -> 0, as a fragment;
95.981% -> 96.189%. New rule: a struct copy's lfd/stfd temps are numbered at the copy statement, so placing the copy
before a later value's computation makes that value's temps rank higher (coloured first). particlesystem.cpp is reverse
image order with RTTI on; the merge can't change the rows' code, and row 86 (543) is unworked.
(cl) Coordinator decision (reversible): splitting a single-purpose inline helper in two (Kin -> Kin + End) so that a
     named copy sits between them is covered by Q3 (Sec/Kin/MulV inline forms), since it adds no storage, slots or code.
Relaunched as mJ2: apply the copy-temp index rule across the near rows.

mK LANDED 12-07 649d6cca: row 4 __sinit_compartment_cpp (1,128 B), 96.189% -> 96.269%. Rule found: a base's weak
destructor placed right after a derived class's member comes from that class's out-of-line, linker-stripped
constructor (its exception clean-up references the base destructors). Defining the two bins' constructors out of line,
where the original had them, orders the tables with real code. (cc) holds: no invented code.
Coordinator decisions on mK's questions (reversible):
(cm) Renaming the old 192-byte `compartment` unit to `compartment_shadows`, so the sinit's TU can be called
     compartment.cpp, is accepted (bsbifunc precedent).
(cn) port_unit gets the fix: statics and static functions used only by file-duplicate code are drafted as externals +
     local_externals (sda_externals for SDA) at the file record's addresses, not undefined_in_discarded_code. Agent tA3,
     with a test; compartment.json is re-ported with it.
(co) research/data/bss/compartment.cpp is trimmed of the statics the new unit owns (tidy; tA3).

tA3 done 12-07 742aed94 ((cn) port_unit resolve_externals with test; (co) bss trimmed; tools take work dirs under
$SCRATCH_WORK, documented in research/notes/parallel-protocol.md).
Coordinator decisions (reversible):
(cp) Agent briefs from now on set SCRATCH_WORK=scratch/<loop>/<name> so the tools' work dirs don't collide.
(cq) port_unit should not write `adapted_from` when --like points at a scratch manifest (agents remove it by hand);
     queued for the next tools agent.
The slot goes to mL: the other colouring/temp-order rows not claimed by mJ2 (18, 76, 22, 29, 73, 44, 5, 67, 26, 92 ...),
applying mJ's copy-temp index rule.

dR2 done 12-07 85182652 (10 drafts re-spelled with scores unchanged; 15 proof marks renewed; 33 of 35 drafts proven).
Coordinator decisions (reversible):
(cr) land.sh must stage only the agent's own paths plus the files the landing regenerates, never `git add -A` over
     shared trees. Until tA4 fixes it, commit_paths.sh plus the regenerated docs is the accepted route for
     research-only landings.
(cs) Notes about a draft live outside the draft file (a notes column or research/drafts/notes/), so a comment edit
     doesn't change the SHA-1 and force a new proof run. tA4 sets up the place; existing in-file comments stay.
The slot goes to tA4: (cr), (cq), (cs).

mJ2 done 12-07 (723ecb12 notes only): the near rows are not copy-order cases (aim_cb and death_cb: preheader IV
order; 90: frame slots; 18: GPR degree; 23 Rotate: a multi-node index order, flat after 2 climbs; 60 DrawNode: STUCK).
The near rows are dry again, so the slot stays free. Its respelled drafts in scratch/loop11/mJ2/ go into research/drafts
with the next drafts landing.

hA16 done 12-07 (05a979b6, b026595a, 8c585f45, f042d9b3, d8fe6af1, fd424259, ee4ac086, 8f22c114, 70bf0432, 0380c69e:
hA15's batch 5; layout tables 64 -> 52 conflicts; header_moves refreshed (165 own views left in 98 classes); about 35
units moved, including the defining files weapon.cpp and fiber.cpp onto their own headers). Relaunched as hA17.
Coordinator decisions on hA16's questions (reversible):
(ct) CAIFilterRealPosition is 16 bytes: AITankObject's __construct_array with element size 16 and Position's own weak
     ctor is direct allocation evidence (as in (am)). Views that put a member at +0xc after a "position" are checked:
     that position is probably a CVector3 or the view is wrong. Land with header_change over every includer.
(cu) Writing a header's inline copy out at the call site where the inline swaps registers is decision (k), so it is in
     scope.
(cv) Renaming CDBTriTexIndex::m_other to m_surface (every reader uses it as the surface type, no byte change) follows
     (c)/(l). Do it.

tA4 done 12-07 a5cd0e8f: research/tools/land.sh --agent NAME [--patch] [--log] stages only the caller's paths plus the
regenerated files (tests/test_land.py); port_unit no longer writes adapted_from for in-repo templates; draft notes go in
research/drafts/notes/<draft>.md (pointer added to research/README.md by the coordinator).
Coordinator decisions (reversible):
(cw) land.sh should also refuse when src/, config/ or include/ hold modified files outside the caller's paths, because
     the reconstruct builds the whole tree. That enforces the existing rule (edit in your worktree, or in the main
     checkout only while holding the lock). Queued for the next tools agent.
(cx) Agents use the shared research/tools/land.sh from now on; per-agent copies under scratch/ are retired. Extra notes
     go in as PATH arguments.

mL done 12-07 (7bc57180 notes only): row 22 goes from 20 to 8 with a single-use out-reference inline; rows 29 (param
rank) and 74 are unchanged; the others aren't this lever. The matching rows are dry for the lever-based approaches.
(cy) Coordinator decision (reversible): a single-use inline helper that writes its result through a reference
     out-parameter (row 22's GetDistanceSquared(distance, a, b)) is in the Q3 inline-helper family: it adds no storage,
     slots or code. Row 22's draft may move to the 8-line form (re-prove it) when someone next works the row.
Only hA17 (headers) keeps running; matching slots are left free until a new lead appears.

hA17 done 12-07 (dc1c33d7 (ct) CAIFilterRealPosition 16 bytes with all 32 includers verified; 6db14893, 7e17a396,
b9a516c3 about 10 units; 7b859a86 layout tables). Relaunched as hA18.
Coordinator decisions on hA17's questions (reversible):
(cz) `float z = p.z; float y = p.y; T t(p.x, y, z);` (the header's own constructor, arguments read in the original's
     load order) is covered by (cu)/(k).
(da) A shared CPathNode.h with a three-float position (m_searchNode at +0xc) is the next step; the views that type it as
     CAIFilterRealPosition move to it if byte-exact.

Run 5 (12-07 afternoon, the maintainer approved): the big rows, loop12. mM row 86 RenderSystem (4,532 B); mN rows 32
cdbgeom (3,856) and 45 box (2,308); mO rows 85 bsfile (3,768) and 30 PATHI_eventstart (2,296). hA18 finishes the header
line. pD2 (port hand-off docs refresh) takes the first free slot (max 4 agents).

mN done 12-07 (414789d0): row 45 draft 86 -> 84, plus a new tool, research/tools/alloc/preorder.py (pre-RA scheduler
replay). Row 32 was not worked. Leads are in research/notes/testcollision-capsule-row45.md.
Coordinator decisions (reversible):
(db) Row 45's Evaluate (a single-use inline taking the direction by value and writing products through out-references
     before the adds) is in the Q3/(cy) inline-helper family.
(dc) A changed draft loses its proof mark by design. It is re-proved before landing (or by the next drafts agent).
The slot goes to pD2 (port docs refresh); mN2 (row 45's q1 lead, then row 32) takes the next free slot.

mO done 12-07 (3f57ba96): row 85 BSFileReadClass draft 187 -> 110. Row 30 not worked. Relaunched as mO2 (row 85 has
big momentum); mN2 (row 45's q1 lead, row 32) takes the next free slot.
18. (mO, row 85) The best form reads the count through `inline const int& Swapped(int v) { SwapInPlace(v); return v; }`:
   a reference to the inline's own by-value parameter. That is a DANGLING REFERENCE in standard C++ (CW warns), though
   it adds no code or storage and is the only form found that gives the original's memory read. It is undefined
   behaviour, so a modern PC compiler could miscompile the port. Coordinator's suggestion: allow it only behind a
   port-safe spelling (e.g. a GAME_* macro that returns by value when the port builds), with a pc-hazards.md entry.
   Waiting for the maintainer; it only matters if row 85 reaches 0.
   MOOT 12-07: mO2 found a defined-behaviour form (6f8c5581).

mM done 12-07 (2d6a5a69): row 86 RenderSystem draft 543 -> 455; left: setup block 2 order, the inner loop
(block-split constraints), quad emission (corners computed before emitting). Notes research/drafts/notes/particlesystem_render.md.
Coordinator decisions on mM's questions (reversible):
(dd) CParticleSystem.h: GetRenderType returns int and RenderSystem returns bool, as the original's code shows (no zero
     extension; li r3,1 on both returns). Change the header (and particlesystem_create.cpp's override) if header_change
     verifies every includer; otherwise the draft keeps its local copy.
(de) CVector3::operator[] stays d.v[i] project-wide (changing it would move matched units). A draft may spell
     `((float*)&v)[i]` where the original keeps the vector in memory (ruling 5 cast family); add a pc-hazards.md note
     when it lands.
(df) CColor's default constructor changes to (0, 0, 0, 0x80) only if header_change verifies every includer;
     otherwise drafts use the four-argument constructor.
The slot goes to mN2 (row 45's q1 lead, then row 32).

pD2 done 12-07 (b711d8a0): port hand-off "Afternoon update", PortReadiness.md and pc-hazards.md refreshed. The slot goes
to tA5: decision (cw), land.sh refuses when src/, config/ or include/ hold modified files outside the caller's paths.

tA5 done 12-07 (53629a23): land.sh stops when src/, config/ or include/ hold other edits (cw).
(dg) Paths with spaces: none exist in the repo; not fixed.
(dh) The strictness is intended: in-place edits to src/config/include outside the lock block everyone's landings, so
     agents work in their worktrees and apply only while holding the lock. No exemption.
The slot is left free (re-proving changed drafts waits until a row is close to landing).

hA18 done 12-07 (2831370d, 453253ba, b8b7dc2b, 133a6e00, 00188c7a, ccb0bc1d, 969c2367): CPathNode.h, about 14 units moved,
tables at 53 conflicts. Verified but not landed: player onto CThrownBullet.h (branch hA18-player, 192dff12).
Coordinator decisions on hA18's questions (reversible):
(di) The player landing may change tests/test_data_strip.py, as in (ce), but make the test look up CFadeOut's RTTI label
     instead of hard-coding '@5448'/'@5466', so relabels don't break it again.
(dj) Invented names `CFontTexture : CTexture` (font_driver) and `CPathNodePosition` (CPathNode.h) are accepted under
     (aq)/(bd), commented as not attested.
(dk) bsbifunc_makenoise's casts between CVector3 and CAIFilterRealPosition are accepted under ruling 5 (same layout on
     both targets; pc-hazards.md row kept).
hA19 lands only the player move. After that the dedicated header line ends, as agreed with the maintainer; the rest
waits for file merges (shared-headers.md lists it).

mO2 done 12-07 (6f8c5581, 6e90ad63, 79408a85): row 85 BSFileReadClass draft 110 -> 19 with defined behaviour only.
Question 18 is MOOT: the dangling `Swapped` form is gone. Row 30 stays STUCK (160).
Coordinator decisions (reversible):
(dl) The CHANGE_ENDIAN_SHORT macro (writes out ChangeEndian(short&)'s body to keep the swap at inline depth 1) is
     accepted like the getnode #define: no storage, slots or code are added.
(dm) User locals v1/v2/count and the top-of-function declarations of parent/lists are in the Q3 / 10-30 named-copy family.
mO3 works row 85's last 19 lines (InheritLists j/base index tie; lead V1.cpp at 23).

hA19 done 12-07 (16906eb4): player onto CThrownBullet.h; test_data_strip looks the RTTI label up (di). The dedicated
header line has ENDED. What is left is in research/notes/shared-headers.md and waits for file merges.

mO3 done 12-07: row 85 BSFileReadClass LANDED (7ca063ea, +3,768 B, 96.54%). The closing form passes the function's reused
loop counter into the inline as an out-reference ((cy) family).
Coordinator decisions (reversible):
(dn) A byte-exact landing (one_unit VERIFIED plus an identical full reconstruct) needs no Dolphin route run. Proof marks
     are for drafts, whose bytes are not yet exact. (dc) applies only to drafts.
(do) When a row lands, its draft notes move to research/notes/ (as mO3 did) or are deleted; test_draft_notes stays strict.
The slot goes to mP: try today's new rules (out-reference loop counter, copy-temp index, (cy), preorder.py) on the near
rows 59 aim_cb, 6 and 18, then rows 92 and 79.

mN2 done 12-07 (59186b85, b019f53a, dcc8c1b4): row 45 84 -> 46, row 32 445 -> 438 (proof mark dropped).
Coordinator decisions (reversible):
(dp) BoxPoint's two sets of out-references (corner and point) are in the (cy)/(db) out-reference inline family.
(dq) mN2's "open" dead-initialiser question is already settled by the maintainer's Q4 (row 71 DrawNode): a dead
     initialiser is accepted when it emits no code and no pool constant. Row 45's q1 lead may use one as the separation's
     carrier on those terms.
mN3 takes row 45 (the dead-initialiser carrier for the q1 form), then row 66 FindIntersection (2,092 B, 194).

mP done 12-07 (309aa0f0 notes only): today's levers don't move rows 59, 6, 18 or 92; row 79 not an index case.
(dr) Row 92's second `vp = &g_viewport` definition adds 5 instructions, so it is declined (no added code). Row 92 stays
     parked until a form that keeps &g_viewport in an unpropagated user local without extra code is found.
The near rows are dry again; the slot is left free.

mM2 done 12-07 (0305b9c8 (dd) header landed, all includers verified; 876e96a8 row 86 draft 455 -> 417; notes 81135f24).
Coordinator decisions (reversible):
(ds) The inferred inline helpers Vert and Quad are accepted (10-29 inline-helper ruling; no code or storage once inlined).
(dt) Mixing `.d.v[i]` and `((float*)&v)[i]` per site to place a block boundary is accepted like declaration-order climbs
     ((de) cast family; no storage or code). Flagged to the maintainer because the choice comes from search, not meaning.
Row 86 has ~417 lines left (quad adds' operand order, setup block 2, inner loop); the slot is left free for now.

mN3 done 12-07 (276220a4): row 66 FindIntersection draft 194 -> 137 (proof mark dropped); row 45 stays 46.
Coordinator decisions (reversible):
(du) `sep = radius; sep = sqrtf(sq) - sep;` (reusing the out-reference as a first web, same operations) is in the
     (cy)/(db) family, provided it adds no instructions.
(dv) Row 66's dead kP.z constructor argument (all later reads use the named fPz) is accepted like Q4: it emits no code.
Tool follow-up for the next tools agent: move scratch/loop12/mN3/fitFg.py's RI=<record> option and guarded check into
research/tools/alloc/fitF_greedy.py.
Run 5 ended 12-07 afternoon: row 85 landed (96.54%); drafts improved: 86 543 -> 417, 45 86 -> 46, 32 445 -> 438,
66 194 -> 137. Near rows dry. No agents running; next run waits for the maintainer.

Run 6 (12-07 evening, the maintainer: "continue the plan, get agents going", away for a while): loop13, the rows that
moved in run 5. mQ row 86 RenderSystem (417); mR row 45 box TestCollision (46); mS row 66 FindIntersection (137), plus
the fitFg.py RI=<record> follow-up into research/tools/alloc/fitF_greedy.py; mT row 32 cdbgeom TestCollision (438).
A lane that finishes with progress is relaunched fresh from its notes; a dry lane's slot goes to the next-closest row
with a new lead. (dt) is still flagged to the maintainer.

mQ done 12-07 (908059f3): row 86 RenderSystem draft 417 -> 379. New tool research/tools/alloc/gcforce.py forces a block
split to price it before searching for a spelling.
(dw) Coordinator decision (reversible): RandomFloat's redundant `(short)((unsigned short)Random() & 0x7fff)` chain (no
     code or storage; extra generation-time pcodes move the block splits) is in the (de)/(dt) cast family. Flagged to
     the maintainer with (dt): both come from search, not meaning.
mQ2 continues row 86 (loop blocks 1-2 seed order, setup block 2, quad).

mR done 12-07 (4926fc48): row 45 stays 46; new tool research/tools/alloc/postreplay.py (replays the after-allocation
scheduling pass on one block). The original's first block was rescheduled after allocation and ours is not; no carrier
found in ~40 forms. Row 45 parks. mR2 takes the near rows with postreplay.py as the new lead: 37 death_cb (5; MR/LI
pre-RA tie-break), then 44 YUV_WriteRow (6) and 51 DisplayHint (6).

mT done 12-07 (28199837, 22066265): row 32 438 -> 437; new tool research/tools/alloc/psim.py (exact FPR colouring replay,
declaration orders searched in simulation). Rules: `(float)ifabs(x)` splits fabs/frsp into two vregs; a local set from a
value-returning inline keeps the inline temp's index (an out-reference inline makes it follow declaration order).
(dx) Coordinator decision (reversible): leaving b2e1 unsplit (splitting it drops the frame to 17 callee FPRs although the
     original splits it too) is an interim, score-driven draft choice like (dt); revisit when the frame is explained.
mT2 continues row 32: what puts the axis-6 temps in an earlier allocator pass than dx..gz.

mS done 12-07 (ca61acc0 tool follow-up done; 089cb2c5 row 66 FindIntersection draft 137 -> 63, blind 0).
(dy) Coordinator decision (reversible): writing a repeated subexpression at each use instead of a named local (row 66's
     `kD.x*kD.x + kD.y*kD.y`, CSE'd into one late temp) is an ordinary source spelling: no code or storage. Flagged to the
     maintainer with (dt)/(dw)/(dx) as search-driven.
mS2 continues row 66: the kW.z reload (node 218) and fUx node-index bands (rules in its notes).

mR2 done 12-07: row 44 YUV_WriteRow LANDED (2db43553, +620 B, 96.58%); rows 37 (5) and 51 (6) park (677d5d94).
(dz) Coordinator decision (reversible): hoisting row 44's a, b, c, d to function level and binding `a` as Put's
     out-reference is the (cy) family plus declaration placement (mO3's row 85 lever); no code or storage.
(ea) Row 51 DisplayHint stays parked until a natural source keeps `texts = hint` through IR copy propagation.
docs/PortReadiness.md and docs/Dolphin.md updated for the landing. mU takes the slot: row 74
DMClusterSkelTraverseHeirarchy (6), then rows 6 and 18 with today's new tools (postreplay.py, psim.py, gcforce.py).

mT2 done 12-07 (ed90350b notes): row 32 stays 437 and parks. The original's late interference graph is denser than ours
(best must go in a blocked pass); lead: why the axis-7 p1 <- na0n copy coalesces without the b2e1 split but not with it
(~410 reachable if it does).
(eb) Coordinator decision (reversible): `float na0n = -a0n;` fed to two calls is in the 10-30 named-copy family, provided
     the landed form adds no copy (961, not 965).
mV takes the slot: rows 29 GetClosestWaypointByType (16) and 22 ChooseCoverPointByType (20; (cy) 8-line form to re-prove).

mU done 12-07 (0facf6a4 queue notes): rows 74 (6), 6 (1, really 5 instructions: score.py masks registers on relocated
lis/addi) and 18 (2) park. Row 18 lead: box as a user web in the direct `box = new (...) CVolBox` form.
(ec) A placement new without its own null check would need a nonstandard operator new / no-check spelling; not looked
     for further unless it is an existing header form. Row 18 stays parked.
mW takes the slot: a score.py option that reports the masked lis/addi register differences (default unchanged), a
rescore of the open rows with it, then rows 73 ResetShell (16), 23 Rotate (21), 41 CQuaternion::Multiply (26).

mW done 12-07: 9da868f8 score.py --regs (opt-in); 1cda7c77 row 23 Rotate 21 -> 15; rows 73 (16) and 41 (26) park.
(ed) Coordinator decision (reversible): row 23's free inline `RotBuild(CMatrix*, CVector3, float)` in place of the member
     BuildRot is within the 12-05 Rotate-rewrite ruling (docs/Remaining.md), provided matrix_translate stays exact.
(ee) Queue scores keep the default scorer (history stays comparable); research/notes/score-regs-rescore.md is the honest
     distance for picking near rows (rows 6 and 18 are 5 and 6 instructions, not 1 and 2).
mX takes the slot: rows 26 ARAM_alloc_node (25), 76 CreateDumpObject (30), 60 DrawNode (34) with today's levers.

mQ2 done 12-07 (06d6c414, 5ba30b2e): row 86 RenderSystem 379 -> 191.
(ef) Coordinator decision (reversible): statement orders found by a climb (row 86's matrix m10-first) are accepted like
     declaration-order climbs, provided data flow is unchanged (side-effecting calls such as Random keep the original's
     order, checked against the original's data flow, as mQ2 did). Search-driven: flagged with (dt).
(eg) Moving a local's declaration earlier with only its assignment left in place (`float youth;`, `float h;`) is
     declaration placement: no code or storage.
mQ3 continues row 86: setup block 2 (now/life, a0 colours), rotate block colours, quad fadds order.

mS2 landed row 66 FindIntersection (0bf5d39e, +2,092 B; report pending).
mV done 12-07: row 22 ChooseCoverPointByType draft 20 -> 0 code_exact (956ef14e, a2a64206); row 29 stays 16 (03fda7b8).
(eh) Coordinator decision (reversible, flagged to the maintainer): a no-op self-assignment of an inline's by-value
     parameter (`b = b;`, commented) is accepted. It emits no code, storage, slots or pool constants, and landed files
     already use commented no-op self-assignments (MemoryCardGC.cpp, particlesystem_beginupdate.cpp, path_createtrack.c;
     the 10-23 dead self-assignment approval). Row 22 lands on it.
mV2: land row 22, then try the kept-parameter lever on row 23 Rotate (15; RotBuild's by-value parameters) and row 41 (26).

mS2 done 12-07: row 66 FindIntersection LANDED (0bf5d39e, 51147001; +2,092 B). Row 65 probed, stays 154.
(ei) Coordinator decision (reversible): row 66's file-local inline helpers (Sqrt, NormalizeLength, LengthSqXY, SquareTo,
     BasisU with a float& out-parameter, FAbs returning double) are in the Q3/(cy) inline-helper family: no code or
     storage once inlined. FAbs returning double is an ordinary signature (fabs itself returns double).
(ej) The Wild Magic line-capsule attribution in capsule_plane.cpp stays only as a marked inference ("appears to follow").
mY takes mS2's slot: rows 75 SNDVOICEI_alloc (44), 79 CPathNodeList ctor (52), 28 PATHI_seeknextnode (73; 63 by the
scorer today) with today's levers.

mV2 done 12-07: row 22 ChooseCoverPointByType LANDED (4657d0d5, +1,632 B, 96.84%); rows 23 (15) and 41 (26) park
(7efd9a4e). Row 23 lead: sx after tyz is schedule-exact; needs s/ty numbered as compiler temps above the 1.0f.
mZ takes the slot: row 45 box TestCollision (46) with row 66's capsule rules (Sqrt wrapper, FAbs double, out-reference
helpers, accumulating inlines), then row 77 PROFILE_UPDATE (80).

mY done 12-07 (e0bd6b2e): row 28 73 -> 64; rows 75 (44) and 79 (52) park.
(ek) Row 28's draft keeps the static getnode inline the landed units use (64); the Q1 `#define getnode` form (62) is
     used only if it is what reaches 0.
mAA takes the slot: rows 46 _matrix_rot_yzx (109) and 82 CScene::SweepAllExtents (185).

mQ3 done 12-07 (a4a5ef89 notes/rules): row 86 stays 191 and parks (run 6 took it 417 -> 191).
mAB takes the slot: row 92 DrawFragCount (25; (dr) needs &g_viewport kept in an unpropagated user local: try (eh) kept
inline parameters and out-reference webs), then row 31 _AnimTranDoTransition (185).

mX done 12-07 (6989c387): row 60 DrawNode 34 -> 6; row 76 stays 30; row 26 not reached.
(el) Coordinator decision (reversible): a named double between fabs and frsp (`double fy = fabs(ay); dy = (float)fy;`,
     IsOutside's `double f2, f1, f0`) is in the (eb)/10-30 named-copy family; the ifabs helper is in (ei). No added code.
mX2 continues row 60 (6 IsOutside colours), then row 26.

mZ done 12-07 (7e0695b3): row 45 46 -> 45; row 77 stays 80 (structural lead pu_L1.cpp, not committed).
(em) Coordinator decision (reversible): a chained assignment that re-assigns a named copy on one path
     (`result = collision.m_result = code;`) is ordinary C and in the named-copy family; no code.
mAC takes the slot: row 77 from mZ's pu_L1.cpp form (colours only), then row 30 PATHI_eventstart (160).

mAB done 12-07 (bfdf2f08): row 31 185 -> 146; row 92 parks at 25 (needs a no-code value use of vp).
(en) Coordinator decision (reversible): row 31's out-reference copy of a parameter at entry (`SetInfo(userInfo, info)`)
     is in the (cy)/(dz) out-reference and (eb) named-copy families; no code.
Note: the IR-dump recipe patches a COPY of the compiler; build/compiler/GC/1.3.2/mwcceppc.exe was checked unpatched.
mAB2 continues row 31 (r21-r24 permutation).

mAC done 12-07: row 77 PROFILE_UPDATE LANDED (85d93124, +980 B, 96.91%; 9e5bdb65, 9ebdbbed rule: locals expanded from
an inline number above the '@' band). Row 30 not started.
mAC2: move gmove.py (exact GPR replay) into research/tools/alloc/, try the inline-locals rule on row 23 Rotate (s/ty must
number above the 1.0f temp) and row 92, then row 30 PATHI_eventstart (160).

mAA done 12-07 (694e1277): row 46 109 -> 68 (blind 0); row 82 parks at 185.
(eo) Coordinator decision (reversible): the hand-inlined component-wise compound form (`t4.x = front.x; t4.x *= sx;`,
     the shared header's own operator*= shape) is ordinary source; no added code.
mAA2 continues row 46 (sx-first product order within the pcode budget, FPR colours).

mX2 done 12-07: row 60 DrawNode LANDED (c1142825, 466f2c2b; +1,704 B, 97.03%); row 26 stays 56 (bbf90cc9).
(ep) Coordinator decision (reversible): naming runtime words of disc structs in shared headers with the GAME_PTR32 macro
     (CPTNode::m_lights, CPTChunk/CPTTexSwap::m_next) is the established port-safe spelling (item 3 conversions).
(eq) compartment.cpp's file-duplicate DrawNode switches to the matched body as part of the compartment.cpp whole-file
     merge (merge-candidates rank 1), not separately.
mX3 takes the slot: the compartment.cpp whole-file merge (research/notes/merge-candidates.md rank 1).

mAC2 done 12-07 (4ae4cf50 gmove.py in research/tools/alloc; d3aed209 notes): rows 23, 92, 30 unchanged and park.
mAD takes the slot: row 84 DMMorphBlendDisplayLists (222), then row 65 _unpack_skel_frame (154).

mAB2 done 12-07 (c0c0ba88): row 31 146 -> 30 in plain source. (en) is SUPERSEDED for row 31 (the userInfo copy is gone).
(er) Coordinator decision (reversible): a named nextAnim local is in the named-copy family only if it adds no `mr`.
mAB3 continues row 31 (r17-r20: StrongestChannel temps, nextAnim r19).

mX3 done 12-07 (69119fab): compartment.cpp merge not landable yet (fast_vec<CLight*> out-of-line vs inlined destructors;
end-of-TU instance order); it adds 0 code bytes, so it stays a low-priority consolidation goal (question for the
maintainer). (es) No file-local fast_vec view: that would undo the shared-header consistency work.
mAE takes the slot: the closest rows with today's replay tools: row 59 aim_cb (2; addi IV pair), row 37 death_cb (5).

mAA2 done 12-07 (826c4fcd): row 46 68 -> 62 (FPR colours only, nmap STUCK); parks.
(et) Coordinator decision (reversible): row 46's single-use `((float*)&newUp)[2]` spelling is in the (de)/(dt) cast family
     (search-driven, flagged), and c as named floats is in the named-copy family.
The slot is left free: the remaining open rows have no fresh lead.

mAD done 12-07 (9dffc08e): row 65 154 -> 149; row 84 parks at 222 (CTR-conversion conditions now documented).
(eu) Coordinator decision (reversible): a construct whose only job is to steer an earlier pass and that later passes fold
     back is acceptable only when the final code is identical and nothing is stored (the Q4/(dq) principle). Row 84's
     two-path `one` adds an if, so it is not; the lead stays open for a form with no added code.
mAD's slot is left free too.

mAE done 12-07: row 59 aim_cb LANDED (3fc8f261, +2,264 B, new unit anim_callback_aim, 97.19%); row 37 parks at 5
(1c648ab1).
(ev) Coordinator decision (reversible): walking a loop with a named pointer (`for (i = 0, w = weights; ...; i++, w++)`)
     is ordinary source.
(ew) anim_callback_aim keeps its own CMatrix/ISceneNode/AI views for now (the shared CMatrix.h's by-value
     GetRight/GetFront/GetUp give 489). Not against (es): it is a header-tail item for research/notes/shared-headers.md
     (by-reference accessors or a merge), like the other views that wait for file merges.

mAB3 done 12-07 (05777bb2): row 31 reached 23 with one StrongestChannel call written out in the caller and the other
through the inline.
(ex) Coordinator decision (reversible): that is the declined "two bodies of one inline" family (row 26, Remaining.md),
     so the draft goes back to mAB2's 30 form (c0c0ba88) and the 23 form is kept at
     research/drafts/pending/_AnimTranDoTransition.two_bodies.cpp as a question for the maintainer.
Run 6 status: all lanes are dry or parked; no agents running.

Run 6 ENDED 12-07 night: rows 44, 66, 22, 77, 60, 59 landed (96.54% -> 97.19%).
Maintainer rulings 12-07 ("go with your suggestions"): (eh) self-assigned inline parameters ACCEPTED; the search-driven
spellings (dt), (dw), (dx), (dy), (ef), (et) ACCEPTED; (ex) row 31's two-bodies form stays DECLINED (draft at 30); the
compartment.cpp merge stays a low-priority consolidation goal (0 code bytes). All other coordinator decisions (dw)-(ex)
stand. Next run waits for the maintainer.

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

Run 7 (12-12, the maintainer chose "matching, closest rows"): loop14, four lanes on the nearest parked rows, each
with fresh eyes and run 6's tools; a lane that finds no new lead parks quickly and is not relaunched.
mAF rows 6 TestCDBBranchNodeCollision<CLine3> (1), 18 CreateDestructable (2); mAG rows 5 SFILTER_unpackxalf (1),
37 death_cb (5), 51 DisplayHint (6); mAH rows 74 DMClusterSkelTraverseHeirarchy (6), 23 CMatrix::Rotate (15),
41 CQuaternion::Multiply (26); mAI rows 92 DrawFragCount (25, open), 29 GetClosestWaypointByType (16),
73 ResetShell (16), 26 ARAM_alloc_node (25). Same brief, lock and landing rules as run 6.

mAG done 12-12 (cf5ac036): rows 5, 37, 51 parked, no new lead (row 51: 17 spellings, best stays 6). Dry lane, not
relaunched.

mAF done 12-12 (no commits): rows 6 (1) and 18 (2) parked, no source lever found (row 6 needs the ctor argument
lowered without its MR; row 18 needs the new-expression result temp numbered like a user local). Its queue-note
prefixes wait for the run's wrap-up (the queue held another lane's edits). Dry lane, not relaunched.

mAI done 12-12: row 29 GetClosestWaypointByType LANDED (c02960ba, 784 B, into AIFilter_visit) -> 97.25%; rows 92,
73, 26 parked (0a8610d8). docs/Dolphin.md:689 still lists it in a historical re-proof list (left as history).
mAF's queue-note prefixes applied; loop14 rules into research/notes/matching-rules.md. mAI landed, so the slot goes
to mAI2: mAI's lead (copy a landed sibling's inline structure) across the parked rows that have a landed sibling.

mAI2 done 12-12: row 90 DoTargetCheck LANDED (1a9df060, 540 B into bsbifunc_targetsearch) -> 97.29%; rows 79, 30 no
gain; its step-1 list is used up, so the lane is not relaunched.
(ey) QUESTION for the maintainer: row 90's landed form keeps the original's dead CAIFilterRealPosition copy with a
     single-use out-reference inline `ToFilterPosition(out, v)` that writes `((float*)&out)[i]`; the local is never
     read (the original never reads it either; its stores are in the original). docs/Remaining.md declines "an
     identity Copy() to keep dead stack copies (DoTargetCheck)". Difference: this inline does the conversion the
     original does (CVector3 -> filter position), not an identity, and adds no storage or code. Coordinator leaning:
     accept as (cy)+(de). If declined, revert 1a9df060 alone. Remaining.md lines 229-230, 239-241, 258, Game.md:431
     and Dolphin.md:553 are updated once ruled.

mAH done (landed 12-13, its session ended mid-landing on 12-12): row 41 CQuaternion::Multiply LANDED (e1bf34ee, 164 B,
into quaternion) -> 97.30%; rows 74 (6) and 23 (15) parked. All four run 7 lanes are finished. Its lead (a single-use
local's temps are numbered at its use; CSE-web loads as ordered locals) goes to the FPR-colour-only rows 23 and 46.

mAH2 done 12-13 (no landing): row 23 stays 15 after about 67,000 climb steps; row 46 not tried. Run 7 is ended.
Open for the maintainer: (ey), and the push.

Rulings (maintainer, 2026-12-13): (ey) ACCEPTED, row 90 stays landed (docs/Remaining.md). Push approved. Plan to be
reshaped and agents started: run 8 below.

## Run 8 (loop15, 2026-12-13)

**Why the shape changes.** Runs 6 and 7 landed nine rows. Run 7's nearest-row passes (6, 18, 5, 37, 51, 74, 23) were
all dry: a low score there means one unexplained compiler step, not nearly done. The gains came from (a) rows whose
structure was still moving, (b) copying a landed sibling's source shape, (c) removing invented named locals (row 31:
146 -> 30), and (d) replaying the allocator to learn the required order, then finding the spelling (rows 41, 77, 59).
So run 8 picks rows by bytes and untried lever, not by score.

| Agent | Rows (bytes, score) | Lever |
| --- | --- | --- |
| mAJ | 30 PATHI_eventstart (2,296, 160), 28 PATHI_seeknextnode (908, 64) | (b)+(c): path.c's landed functions as the style model for both; rewrite from the siblings instead of patching the drafts |
| mAK | 65 _unpack_skel_frame (1,820, 149), 31 _AnimTranDoTransition (1,740, 30), 84 DMMorphBlendDisplayLists (1,260, 222) | (c): mAB2's removal of named locals, never tried on 65 and 84 |
| mAL | tool first, then 45 box TestCollision (2,308, 45), 75 SNDVOICEI_alloc (1,700, 44), 46 _matrix_rot_yzx (1,016, 62) | (d): generalise scratch/loop14/mAH2/gclimb.py into a form climber guided by allocator colour hits, not line count |
| mAM | 86 RenderSystem (4,532, 191) | (d): row 41's temp-numbering rule on setup block 2, the rotate block and the quad |

Queue for freed slots: mAN rows 18, 76, 79 (CreateDestructable, CreateDumpObject, CPathNodeList ctor: 5,584 B, all
object construction through placement new, so one finding may serve several); mAO row 32 triangle TestCollision (3,856,
437). Not in this run: 5, 6, 23, 37, 51, 74, 26, 73, 82, 89, 92, 67, unless a new rule explains their known blocker.

**Agent brief.** Launch line: "Read the Run 8 section of research/plans/port-first.md and follow it as agent NAME."
1. Read AGENTS.md, this section, docs/Remaining.md (accepted and declined forms), research/notes/matching-rules.md,
   research/notes/parallel-protocol.md (the "Current" paragraphs), research/tools/alloc/README.md, then your rows'
   queue notes, draft notes and the newest scratch notes they cite. Don't repeat what those list as tried.
2. Work only in scratch/loop15/NAME/ (SCRATCH_WORK=scratch/loop15/NAME). Outside the lock write nothing in src/,
   config/, include/, docs/, progress/, research/ or build/. Keep notes.md there current as you go.
3. Four agents share 8 cores and about 10 GB: at most 2 busy processes each, scripts under `(ulimit -v 3000000;
   timeout ...)`, `ninja -j4` at most. Stop only processes you started, by pid; never pkill.
4. Keep the arithmetic and behaviour of the original. A climb's result must be read and checked by hand. Use no
   declined form; if a row needs a new kind of form, write it up as a question and don't land it.
5. Land at score 0 with one_unit VERIFIED, under landlock.sh, through land.sh --agent NAME with explicit paths, as in
   parallel-protocol.md. A better draft goes back the same way with its queue note. One lock holder at a time; always
   release. Tag commits [loop15 NAME]. Agents must not push, amend, rebase or reset, and must not edit this file.
6. Stop after about 3 hours, or one hour with no landing, no better draft and no new mechanism. Final report: commits
   and bytes, scores before and after, what was ruled out, new rules, questions.

The coordinator pushes, fills freed slots from the queue, and relaunches a lane once, only if it made progress.

mAJ done 12-13: rows 28 (0df20968, 908 B) and 30 (0a785ce0, 2,296 B) LANDED into path_restore -> 97.52%; path.c has no
unmatched function left. Re-verified by the coordinator (one_unit on the five path_* units touched). Its method goes to
every lane: on an nmap dump, replay the allocator with +1/-1 degree on groups of variables that share a live range; the
smallest change that gives the original's registers shows where a compiler copy is missing or extra. Find the source form
for that copy first (a small helper call, an int/short/unsigned type), then treat the rest as declaration order. A right
step may raise the line score, so judge it by the replay. Tools: scratch/loop15/mAJ/sim.py, nb.py; rules in
matching-rules.md "Loop15 rules". mAN takes the slot: rows 18, 76, 79.

mAM done 12-13: row 86 RenderSystem (4,532 B) LANDED (49d8fc39, new unit particlesystem_render), and mAK landed row 65
_unpack_skel_frame (1,820 B, b5591f6f, into skelblend) and continues with 31 and 84 -> 97.97%. Both re-verified by the
coordinator. New tool research/tools/alloc/blockreplay.py: for a block that is scheduled again after allocation, climb
on the replay of that pass with the original's registers, not on lines.
(ez) Coordinator decision (reversible): row 86's `Random` (short result from an unsigned short expression) and
     `RandomFloat` (held in an unsigned short) replace the draft's redundant mask; no code or storage. Same family as
     (dw), accepted 12-07. The inline_max_size pragma is on the accepted list.
mAO takes the slot: row 32 triangle TestCollision. Queue after it, now that the replay tools exist (they were left out
of run 8 for want of a lever): mAP rows 92 DrawFragCount (2,212, 25), 26 ARAM_alloc_node (712, 25), 73 ResetShell (860,
16); mAQ rows 74 (604, 6), 23 Rotate (376, 15), 82 SweepAllExtents (800, 185), 89 PlayerScreenFlash (388, 39).

12-13, later: LANDED row 75 SNDVOICEI_alloc (mAL, 6985d786, 1,700 B, into salloc), row 76 CreateDumpObject (mAN, 6e94b464,
1,640 B, into objcreate_dump) and row 32 triangle TestCollision (mAO, dab28f8f, 3,856 B, into cdbgeom_volbox_line)
-> 98.48%. Re-verified by the coordinator. mAO done; its scoring (mAL's ctrace.py/objective.py: `order` and `mix` on the
allocator graph, about 0.02 s a compile) is the guide for rows that are blind 0; mAL lands both in research/tools/alloc.
Process: mAN once edited src/ and config/ without the lock after its acquire timed out, which failed mAO's landing (no bad
commit). Rule: if landlock.sh acquire does not print that you hold it, stop; chain with `&&`, never `;`.
mAP takes the slot: rows 92, 26, 73. Next mAQ: 74, 23, 82, 89.

mAN done 12-13: row 18 CreateDestructable (2,028 B) LANDED (9bc6d6ab, into objcreate_createplayer), after row 76;
objcreate.cpp has no open queue row left. Row 79 CPathNodeList ctor draft 52 -> 7 (dcccbe2d), one web left: insert's
m_data load (r22, original r23).
(fa) Coordinator decision (reversible): row 79 may spell its first neighbour `MakeKey(GetX(key) - 1, GetY(key) - 1)` while
     the other eight use x and y: same value, ordinary source, same in both tables; (dy) family.
(fb) Coordinator decision (reversible): DwiHashMap.h takes `Next()` in its four probe loops in the landing that needs it
     (row 79), with every user passing header_change.py/one_unit; not as a separate change.
mAQ takes the slot: row 79's last web (box 45 minutes), then 74, 23, 82, 89. The queue is then empty.

Landed 12-13 evening: row 46 _matrix_rot_yzx (mAL, 7b0d0b41, 1,016 B), row 26 ARAM_alloc_node (mAP, e7bad92f, 712 B,
aramalloc.cpp whole) -> 98.75%. mAK done: row 65 landed; row 84 DMMorphBlendDisplayLists draft 222 -> 2 (d0b0443c; all
registers exact, only the weight loop's `j < count` test left, which CW turns into a CTR loop); row 31 stays 30.
The run's first exclusion list is lifted, since its methods close such rows. mAR takes the slot: rows 6, 37, 51, 5.
Next mAS: row 84's loop test, row 31, row 67 DrawTextCentered.
Open chore: row 84's play mark is from the old draft text; if the row doesn't land, prove it again in Dolphin.

mAP done 12-13: row 26 landed; row 92 DrawFragCount draft 25 -> 23 (f52a22a5; two backend temps need a user-local number;
not relaunched without a new idea; its play mark is from the old draft). mAL's form climber and tracer are in
research/tools/alloc (d90b95ca).
(fc) QUESTION for the maintainer: row 73 ResetShell (860 B) is code-exact with `switch (m_language = language++)` in the
     shared inline SetLanguage (dead increment of a by-value parameter: no code, no storage; every user takes the same
     body and was one_unit VERIFIED). The value of a postfix ++ escapes constant propagation, which numbers the 1 first.
     For: same effect as the accepted self-assigned inline parameters (eh). Against: no programmer would have had a
     reason to write it. Pending source research/drafts/pending/ResetShell.postfix.cpp; landing steps in
     research/notes/resetshell-row73.md. Until ruled, no other row lands on a postfix form.
(fd) Coordinator decision (reversible): row 26's AramAddSentinelLast/First pair is the accepted "two inline copies when
     the original's copies compile differently" (Remaining.md).
mAS takes the slot: rows 84, 31, 67.

mAR: row 37 death_cb (1,064 B) LANDED (f0573dc4, into anim_callback_init); it continues with its other rows.
mAL done: rows 75, 46 landed, climber tool in (row 41 calibration 26 -> 8, not 0: it needs hand-found forms too), row 45
box TestCollision draft 45 -> 12 (8cb05b99; all registers exact, only the first block's reschedule left; not relaunched
without a new idea for the copy or dead instruction in that block).
(fe) Coordinator decision (reversible): row 46's `((float*)&up)[0]` reads are the accepted mixed spellings ((de)/(dt)).
(ff) Coordinator decision (reversible, flagged to the maintainer): row 46 reuses five named floats for a second,
     unrelated value. No storage or code; precedent row 60's reused r/d (12-07). It costs readability: the names only fit
     the first use. If declined, revert 7b0d0b41 alone. Wrap-up chore: a comment on those reuses in dmcluster_init.cpp.
The queue is empty: mAQ, mAR and mAS finish, then wrap-up.

mAQ: row 79 CPathNodeList ctor (1,916 B) LANDED (341e0381). mAS: row 67 DrawTextCentered (416 B) LANDED (733e7a5b).
mAR done: row 37 landed, rows 6 and 51 code-exact but waiting (988d99fb), row 5 stays 1.
(fg) QUESTION for the maintainer, dead array timers: row 6 TestCDBBranchNodeCollision<CLine3> (2,696 B, one_unit VERIFIED on
     a trial unit) is exact with `int t[1]; for (int k = 0; k < 1; k++) t[k] = -OSGetTick(); ... t[0] += OSGetTick();`. The
     coordinator then tried it on row 45 CVolBox::TestCollision(CVolCapsule) (2,308 B), whose first block also needed one
     dead instruction next to an unused OSGetTick(): 12 -> 0 (research/drafts/pending/TestCollision.800c290c.timer.cpp;
     score only, not one_unit). There the second step is a guess (`t[0] = -t[0];`), as the original has a single call; zeroed
     timers with `-=` stay at 12. For: two functions agree, both call OSGetTick and drop the result, and row 6's frame has
     the unused slot, so the original had timer arithmetic there. Against: Remaining.md declines one-element arrays that only
     steer registers, and the exact wording is ours. Leaning: accept, limited to functions whose original calls OSGetTick
     with the result unused. Row 82 may follow from it.
(fh) QUESTION for the maintainer, row 51 DisplayHint (400 B, one_unit VERIFIED on a trial unit): a countdown loop
     `for (skip = 2; skip > 0; skip--) data++;` steps past two texts. No code or storage added, but nothing in the original
     points to a loop. Leaning: accept is optional; weakest of the open three ((fc), (fg), (fh)).

mAS done 12-13: rows 67 and 31 _AnimTranDoTransition (1,740 B, 6e847f73) LANDED -> 99.11%.
(fi) Coordinator decision (reversible): row 31 is not decision (ex)'s declined form. Both channel scans are written out in the
     caller with the same text, so no inline has two bodies, and FindTransition now has one body for both callers (it had two).
(fj) QUESTION for the maintainer, row 84 DMMorphBlendDisplayLists (1,260 B, one_unit VERIFIED on a trial): exact with the loop
     test `(unsigned long)(unsigned long long)j < count`. No code, storage or change in behaviour, but it only steers the
     compiler and about 130 plainer spellings failed. Leaning: decline for now, keep the 2-line draft.
mAT takes the slot: row 92 DrawFragCount again, with row 79's finding as the new idea (a getter's pointer put in a named local and
passed by value to an inline is numbered with the inline's locals), then row 5.

mAT done 12-13: row 92 DrawFragCount (2,212 B) LANDED (50dca2ae, into UserInterface_score) -> 99.27%; row 5 stays 1, parked.
mAQ: row 74 DMClusterSkelTraverseHeirarchy at 0 in the scratch harness, held for a ruling (71309318).
(fk) QUESTION for the maintainer, row 74 (604 B): exact when one float bound is set in a two-pass loop the compiler fully
     unrolls (research/notes/dmcluster-hier-row74.md; pending/DMClusterSkelTraverseHeirarchy.unrolled.cpp).
Only mAQ is still running (rows 23, 82, 89); the run wraps up after it.

mAQ done 12-13: rows 79, 23 CMatrix::Rotate (376 B, 4703e9d0), 89 PlayerScreenFlash (388 B, a5c21b0a) LANDED; rows 74 and
82 at 0 in the scratch harness, held for rulings (71309318, 0d884f42).
(fg) now also covers row 82 SweepAllExtents (800 B, pending/SweepAllExtents.onepass.cpp): one-pass loops on three timer
     starts (`for (int k = 0; k < 1; k++) t0 -= OSGetTick();`) give the original's three dead `neg`s and its frame, and the
     draft's invented `volatile long pad[4]` goes. Three functions (5,804 B) now point to the same explanation.
(fl) Coordinator decision (reversible, flagged): row 23's `one = (float)one;` is the approved no-op self-assignment (10-23,
     (eh) 12-07) on a float local.

**Run 8 ENDED 12-13: 17 rows landed, 28,620 B, 97.30% -> 99.32% (1,404,964 / 1,414,572).** Final tree: complete image
identical, unit tests OK. Eight functions are left (9,436 B): seven have an exact form held for a ruling ((fc) 73, (fg)
6/45/82, (fh) 51, (fj) 84, (fk) 74; 45, 74 and 82 not yet built as units), and row 5 SFILTER_unpackxalf (508 B) has none.
Also open: (ff) row 46's reused floats. Coordinator leanings: accept (fg) and (fc), keep (ff); leave out (fh) and (fj);
decline (fk) (undefined behaviour, a hazard for the port). Chore: row 84's and other changed drafts' play marks are from
older text; re-prove in Dolphin whatever stays a draft.

## Rulings and landings of 2026-12-14

The maintainer answered run 8's questions with the coordinator's leanings (docs/Remaining.md, "Rulings (maintainer, 2026-12-14)"):
(fg) and (fc) accepted, (ff) and (fl) kept, (fh), (fj) and (fk) declined. Landed by the coordinator: row 73 ResetShell (860 B,
bcbe2216), row 6 TestCDBBranchNodeCollision<CLine3> (2,696 B, e3eccd4b), row 45 capsule TestCollision (2,308 B, c51d9798), row 82
SweepAllExtents (800 B, a561170c). **99.32% -> 99.79% (1,411,628 / 1,414,572).** Four drafts are left, 2,772 B: row 84
DMMorphBlendDisplayLists (1,260, 2 lines), 74 DMClusterSkelTraverseHeirarchy (604, 6), 5 SFILTER_unpackxalf (508, 1), 51
DisplayHint (400, 6). Rows 51, 74 and 84 have declined exact forms in research/drafts/pending/: they need a different form.
Row 84's draft was proven again on `m1_opening` the same day, so all four drafts are proven in play as they stand.

## Run 9 (loop16, 2026-12-14): the last four functions

The maintainer asked for agents on the last four rows. Each is one unexplained compiler step from exact, so the aim is a form a
programmer could have written that has the same effect as the declined one. Every registers-only search has been done: look for a
mechanism, not for more spellings. The leads below are the coordinator's guesses, not findings; test them early and drop them if
they fail.

| Agent | Row (bytes, score) | What is missing | Leads |
| --- | --- | --- | --- |
| nA | 84 DMMorphBlendDisplayLists (1,260, 2) | the weight loop compiled as `cmplw j,count; blt` without a CTR | What in the ORIGINAL's loop could stop the conversion: a body statement, second exit, inlined call or changed bound that is deleted after the loop pass (run 8 showed such dead steps exist: rows 6, 45). Trace the pass that refuses, condition by condition, and list which source constructs reach each refusal |
| nB | 74 DMClusterSkelTraverseHeirarchy (604, 6) | one virtual register for both bounds constants | A two-pass loop that the compiler unrolls gives it. Find a DEFINED one with the original's frame: the bounds as one object of a real type (a box or extents struct or class with min/max members, perhaps from a shared header), `pos` declared elsewhere or inside an inline, or an inline that initialises bounds |
| nC | 51 DisplayHint (400, 6) | the advance of `data` hidden from the IR while `texts` stays a copy | An unrolled loop hides it. Find a loop with a purpose: one that reads, picks or skips the two texts while walking to the next-hint index; or the record's real type and the original's own accessor, from the file's landed hint functions and the data |
| nD | 5 SFILTER_unpackxalf (508, 1) | a dead 8-byte stack object between `saved` and `discard` | Rows 6 and 45: an array written in a loop that is unrolled late outlives the IR, and its code is deleted after allocation. Which 8 bytes of real work here would be written so (the two-float state copied by a loop, a two-element pointer or count array)? Also GetState's return temporary |

**Brief.** As run 8's agent brief (above) with these changes: work in `scratch/loop16/NAME/`, tag commits `[loop16 NAME]`, stop after
about 2 hours or 45 minutes without a new mechanism. Read docs/Remaining.md "Rulings (maintainer, 2026-12-14)" first. A declined
form (countdown loop for a pointer step, 64-bit round-trip cast, pointer stepped from one local into another) and any respelling
whose only purpose is the same trick is not a solution. The accepted dead timers apply only where the original calls OSGetTick.
The code must stay defined C++ and behave as the original. A 0 form that needs a new kind of form goes into
`research/drafts/pending/` with its question in the row's note, not into `src/`. A clear proof of why a family of forms can't
work is a useful result: write it in the row's note.

Run 9, first results (12-14). The maintainer's hint to every agent, that the draft's own values and assumptions may be wrong rather
than the differing line, closed two rows within ten minutes:
- nC: row 51 DisplayHint (400 B, 863ede10) LANDED, unit bsbifunc_displayhint. The table is `const char* [20][3]`, as its neighbours
  declare it, and the code walks the row; no countdown loop. Re-verified by the coordinator.
- nD: row 5 SFILTER_unpackxalf (508 B, af342935) LANDED into supxalf. `discard` has room for the decoder's two history samples in
  front; accepted by the maintainer the same day (docs/Remaining.md).
(fm) Coordinator decision (reversible, flagged): row 51's `texts = slot++; if (texts[next = *(int*)++slot])` is an ordinary pointer walk
     inside one row, defined, and not the declined loop. If declined, revert 863ede10.
-> 99.86% (1,412,536 / 1,414,572). nA (row 84) and nB (row 74) are still running.

Run 9, later on 12-14. nA: row 84 DMMorphBlendDisplayLists (1,260 B, c3e5ea4d) LANDED into dmmorph_buffers: `count` includes the base shape.
nB: row 74 stays 6 (61bf872d); constants and types are right. It continues for an hour on the missing inline calls that label gaps show
in DMClusterSynthesizeMatrices (21 labels, original 43). The maintainer chose to leave the 172 non-code bytes out of the progress
total (docs/Progress.md): **99.96% (1,413,796 / 1,414,400)**, row 74's 604 bytes left.

nB done 12-14: row 74 has a defined form at 0 (3a98617a, pending/DMClusterSkelTraverseHeirarchy.deadtest.cpp), one_unit VERIFIED on its trial.
(fn) QUESTION for the maintainer, row 74 (604 B, the last function): is an always-false test with a placeholder body
     (`if (depth--) depth = 0;`, depth being 0) acceptable? For: defined, exact, same behaviour, the original's 59 labels, and some
     invisible block boundary must have stood there. Against: what it tested is invented, no trace names it, and Remaining.md
     declines invented dead logic. No natural form was found (coordinator: 3,292 more fill loops, none below 6). Run 9 has ended.

(fn) ACCEPTED by the maintainer, 2026-12-14: row 74 LANDED into dmcluster_init with the one guessed line, marked in the source.
**Every function is exact: 1,414,400 / 1,414,400 code bytes (100%).** The matching queue is empty.
