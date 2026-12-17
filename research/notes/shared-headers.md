# Shared class headers: what each move kept and lost (PortReadiness step 3.3)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

The record of how each class got its shared header: which of the original's symbols and units a member follows, and why some files
kept their own version of a type. To find what is known about a class, search for its name; later sections correct earlier ones.

The moves were made with `try_header.py CLASS`, which put every unit with its own view of CLASS onto `include/game/CLASS.h`
in a copy and verified it as `one_unit.py` does. Its result tables were `research/layout/header_moves/CLASS.tsv`. Both are in the tag.

## CMatrix (2026-11-12, agent hdr1)

`include/game/CMatrix.h`. Evidence used:

- Original out-of-line members (`nm`, matrix.cpp 0x8008ebf0..0x80090bb0): EndianSwap,
  GetGAMECUBEMatrix34, TibToMOHFL, ToEulerXZY/XYZ, Ident, Orthonormalize, Transpose,
  Inverse(const CMatrix&), FastInverse, TransformToLocal, TransformVector, TransformPoint,
  Transform(CVector4&, CVector3), Orthographic, Perspective, Multiply, Scale (float and
  CVector3), RotateX/Y/Z (long and float), Rotate, Translate, PreTranslate, SetPos/Up/Front/
  Right, BuildTrans, BuildRotZ/X, BuildRot, BuildScale (vector and float), `__as__`,
  InitClass; statics s_TempMat (.bss, 16-aligned) and s_ClassInit (.sbss).
- Original weak copies: only `__defctor__7CMatrixFv` (0x80095b40: `if (!s_ClassInit)
  InitClass();`, so the default constructor takes a defaulted argument) and
  `PostMultiply(const CMatrix&)` (0x8009b91c: `Multiply(*this, m)`).
- Rows named after SetRight/SetFront/SetUp/SetPos at +0/+0x10/+0x20/+0x30, the offsets every
  naming view agrees on (`research/layout/classes.tsv`). The views spell the storage
  `float m[4][4]` (74), rows right/forward/up/position (34), right/front/up/pos (17),
  `float m[16]` (5), m_right.. (5), and five odd ones. Moving a file rewrites `m[i][j]` with
  constant indices to `row.x..w`, `m[i]` to `&row.x`, any other `m` to `((float(*)[4])&right)`
  (`float*` for `m[16]` views), and forward/position/m_* to the header's names.
- Inferred, marked in the header: the constructor argument (int, Ident() when non-zero), the
  copy constructor through operator=, the GetRight/GetFront/GetUp/GetPos/GetRow getters
  (by value, the most common form; no weak copies) and the in-place `Inverse()`.

Result: 148 units with their own view. **53 kept** (moved in the landing commit), 4 lost,
90 didn't compile, 1 control failure.

- 87 didn't compile because the unit still has its own CVector3 view (or its own sqrtf):
  CMatrix.h includes game/CVector3.h, and those units lost their match on the CVector3 move.
  They keep both views until their CVector3 view is reconciled.
- `AISoldierDoodad` (GetTranslation) and `Soldier_object_cleanup` (SetAxes, SetTranslation):
  invented inline helpers the header doesn't have; the code would have to change.
- `hierobject_tree`: has its own CVector3 view.
- `animmorph`, `animskinned`, `dmesh` (lost, "Stripped object is not one compiler object"):
  the header's inline functions shift the compiler's anonymous label numbers (@18 -> @38),
  and the unit config names its stripped extab objects by number. **Moved 2026-11-12 (hdr2):**
  their `stripped_objects` renamed to the header compile's labels (animmorph and animskinned
  @18/@19 -> @38/@39, dmesh @281/@282 -> @291/@292), each confirmed the same object by its
  relocations (the extabindex entry points at the same discarded destructor, __dt__9CAnimatedFv
  or __dt__10CRenderBinFv, and at the renamed extab entry); `include` added to include_dirs.
- `player_ctor` (lost, .text differs): its CPlayerObject view places matrices at 8-aligned
  offsets (m_matrix518 ...); with the 16-aligned header they move by 8. Without the
  alignment player_ctor keeps its match but 13 others lose theirs (the original realigns
  the stack for local CMatrix variables and 16-aligns them in sections), so the alignment
  stays and CPlayerObject's layout is the open question.
- `attachobject_ctor`: control failure (doesn't verify unchanged in this harness).

**Re-run 2026-11-12 (hdr3, after the CVector3 base form d8cf803c):** 92 units still had their own
view. 31 kept and moved (no config change: all had `include` already). 54 still have their own
CVector3 view; 5 other no_compile: AISoldierDoodad and Soldier_object_cleanup (invented helpers),
quaternion_matrix (its own sqrtf clashes with msl_sqrtf.h), CoverPoint_modified (defines a CVector3
member out of line through a pair cast), matrix_ps (`CVector3 forward = Row(1)`: an own `Row`
getter); player_ctor lost (alignment, above), attachobject_ctor control_fail.

Variants tried: no alignment (40 kept of the 61 compilable), `bool` vs `int` constructor
argument (same result on the units it touches).

## ISceneNode (2026-11-12, agent hdr1)

`include/game/ISceneNode.h`, with its bases. Evidence:

- `__RTTI__10ISceneNode` lists IDestructible, ISubject and IObserver, all at offset 0, so the
  chain is ISceneNode : IObserver : ISubject : IDestructible. The vtables of the bases
  (5 words each) give their three virtuals: MarkForDestruction(int) (IDestructible's and
  ISubject's override, both out of line), the destructor (~IDestructible weak, ~ISubject
  and ~IObserver out of line) and Destroy (weak, empty). The bases' destructors store only
  the vtable pointer: no data. ISceneNode is 0x24 bytes, so +4..+0x20 are its own.
- `__vt__10ISceneNode` (0x80181c78): after the three base slots, 52 slots in the order the
  header declares them (AsMovingNode right after HandleBulletCollision, each As* non-const
  before const). Every ISceneNode virtual and the destructor are weak in the original
  (0x8001ada0..0x8001b064), so they are inline in the header, with the bodies of
  src/game/Moh2.cpp, the matched unit that emits those weak copies.
- Inferred: the pointer return types (Moh2.cpp's; the real `CAIDoodad` and `BSObject`
  names are in other mangled names), `bool` for IsVisible/IsDrawEnabled (the derived views
  override with bool), and the member names data04..data20 (the matched constructor views'
  names; which of them are the scene's list links is not resolved).

Result: 179 units with their own view. 54 weren't tried: they still have their own CVector3
or CMatrix view, which the header's include of game/CMatrix.h redefines. Of the 125 tried,
**12 kept** (moved in the landing commit), 74 lost, 39 didn't compile.

- 63 lost with "unexpected compiler function set": MWCC 1.3.2 emits a weak out-of-line copy
  of an inline virtual in every unit that calls it (AIFilter_queries gets
  GetForward/GetPosition just for calling them through an ISceneNode*). The original's
  objects had those copies too and the linker kept one (Moh2.cpp's), so the units list them.
  **Follow-up (2026-11-12, agent hdr2, maintainer's ruling: list them):** each unit's config
  names the copies in `weak_duplicates` (externals -> the original's retained weak copy),
  which turns on `strip_unused` where it was off, as port_unit does for any dropped function;
  sections/stripped_sections come from port_unit's own draft (`--weak-duplicate`), every other
  field stays as it was (objcreate_collvol/nonvis keep their hand-resolved local RTTI
  externals). 30 units also gained `include` in include_dirs. Tool:
  scratch/loop3/hdr2/redraft.py. **53 of the 63 kept; 52 moved**; the rest:
  - collisionvolume_ctor verifies but is held back: tests/test_data_strip.py uses it as the
    weak-vtable fixture and pins its stripped_sections to [.data]; the copies add .sdata2.
    Moving it needs that assertion updated (a test change, left to the maintainer).
    Moved 2026-11-12 (q17 accepted, agent unlockA): the assertion now requires `.data` and allows
    `.sdata2` beside it.
  - 8 .text differs (real code differences, not the weak copies): AIFilter_queries,
    Tank_object_update, compartment_render, explosion_dtor, objcreate_german, player_bullet,
    player_draw, thrown_obj_cleanup.
  - 2 emit a non-weak `__dt__18CPropertyAnimLightFv` with the header (light_animmanager,
    light_propertyanim_update): the derived destructor is no longer implicit; not resolved.
- 2 lost to label renumbering of stripped objects (as for CMatrix); 9 others lost with
  bytes or sections differing (mainloop_game: .text). **Follow-up (hdr2):** compartment_ctor
  moved with `stripped_objects` @69/@70 -> @83/@84 (the extabindex entry still points at
  __dt__10ISceneNodeFv and its extab entry) plus @87/@88, the extab pair of the new
  ~IDestructible weak copy, and its 54 weak copies listed (it constructs an ISceneNode, so
  it emits every inline virtual). decal_dtor, with the same treatment, differs in .data.
- **Re-run 2026-11-12 (hdr3, after the CVector3 base form and the CMatrix re-run):** 114 units
  still had their own view. 4 kept and moved (animplayer, animplayer_draw, decal_reset,
  objcreate_swap); 4 more with their weak copies listed (redraft.py: anim_obj_bullet,
  hearingvolume_rows, hierobject_constrain, particlesystem_visible). 37 still have their own
  CVector3 view, 1 its own CMatrix view, 43 other no_compile (the groups below). Still lost:
  the 8 .text differs above plus bsbifunc_attach and light_propertyanim_dtor (.text, after the
  weak copies), hierobject_draw, mainloop_game, objcreate_destroy, particlesystem_beginupdate,
  thrown_obj_ctor/dtor/init (.text), anim_obj (compiler dependencies), bsbifunc_explosion and
  particlesystem (.sdata2 pool), decal_dtor, the two CPropertyAnimLight destructors and
  collisionvolume_ctor (held, test; moved later, see above).
- 39 didn't compile: 15 use `AIDoodadView` members through GetAIDoodad() (the real class is
  CAIDoodad; renaming the view would change code), 7 BSObject/BSObjectView the same way,
  4 the scene's `SExtent` nested in their own ISceneNode view, 5 name the data members
  (m_link8, m_prev/m_next, m_sceneNext), 2 their own sqrtf, the rest single cases.

## CVector3 re-run (2026-11-12, agent hdr3)

try_header.py CVector3 over the 110 units still on their own view after the base form (d8cf803c):
none kept as is. 4 kept after renaming their stripped extab/extabindex labels (the header's
inlines renumber them): hierobject, skybox, static_obj_dtor, staticobjfactory_lookup, each label
matched to the moved compile's object with the same section, size, bytes and relocation targets
(scratch/loop3/hdr3/relabel.py), then verified; moved. The other 3 with renumbered labels
(AIFilter_linechecks, hierobject_tree, sound) still differ after the rename. The 9 "unexpected
function set" units define or call the original's weak copies (default constructor, Normalize,
...) in a way the inline header changes (port_unit's draft: the calling functions differ; 
particlesystem_active gains a non-weak __sinit), so listing weak copies doesn't help. The other
lost units differ in .text or sections (code-level differences), 33 don't compile (own methods
or spellings). Table: research/layout/header_moves/CVector3.tsv.
Follow-up: hierobject, skybox and static_obj_dtor (their CVector3 view now shared) also move onto
CMatrix.h, again after renaming their stripped labels (same matching); staticobjfactory_lookup
has no CMatrix view. On ISceneNode.h: staticobjfactory_lookup moves after renaming its stripped labels;
static_obj_dtor (it constructs an ISceneNode, as compartment_ctor) with its weak copies listed and its
labels from port_unit's draft (redraft.py), including the new ~IDestructible extab pair; skybox
loses (.rodata pool item size differs).

## CScreen (2026-11-13, agent hdr5)

`include/game/CScreen.h` (with CScreenFieldMode), plus `include/game/CColor.h` and
`include/game/CRect.h`, which it needs by value. Evidence:

- `__vt__7CScreen`: 22 slots in the header's order; slots 17 and 20 are 0 (pure), and
  `__vt__16CScreenFieldMode` names them Rebuild and SetDraw. Real names from the symbols:
  GetHeight (+0x24) and GetWidthScale (+0x30), which some views called GetY and GetScale.
- Every CScreen function is out of line in Screen.cpp except GetHeightScale/GetWidthScale,
  which are weak (inline in the header). No CScreen constructor symbol: it is inline.
- `g_screen` (0x110 bytes, Moh2.cpp) is a CScreenFieldMode: moved views' `extern CScreen
  g_screen;` become `extern CScreenFieldMode g_screen;` (CScreen is abstract). Calls on the
  object stay direct, as in the original.
- GetVSyncs returns `int` (mainloop.cpp converts it to float signed; Screen.cpp had
  `unsigned long`, which the moved definition now spells `int`, same code).
- Inferred, marked: return types, field names (Screen.cpp's), SetRect, CColor's and CRect's
  constructors (Screen.cpp's), the render mode record (the SDK's, used when the file doesn't
  include the SDK).

Tool changes (try_header.py): PROVIDES may now carry types the file uses before the class
view; with `EARLY_INCLUDE` the include goes where the first of them was. View rewrites:
fields m_scaleX/m_scaleY/m_scale/m_frontBuffer to the header's names, virtual calls renamed
by slot from `research/layout/vtables.tsv` (`_virtual_names`).

Result: 38 units with their own view. **29 kept** (26 as is, 3 with the weak
`GetWidthScale` copy listed in weak_duplicates: UserInterface_score, UserInterface_weaponname,
font_centeredf), all moved. Not moved:

- 5 still have their own CVector3 view (Moh2, TibText, camera_frustum, player_respawn, sound).
- UserInterface_init calls `CScreen::GetDepthBufferMax()` as a static (a member in Screen.cpp):
  code change.
- rcmp_main_delete (its own `_GXRenderModeObj` with other field names) and viewport (its
  `m_mode` is a CScreenMode view): their code names fields the header spells differently.
- sprite_draw: its CColor is a plain struct without constructors; with CColor.h's
  constructors `CSprite::Link` compiles differently.
Table: `research/layout/header_moves/CScreen.tsv`.

## CCamera (2026-11-13, agent hdr5)

`include/game/CCamera.h`, with `IMovingSceneNode.h` (its base) and `CPlane.h` (it holds ten).
Evidence:

- `__vt__7CCamera`: IMovingSceneNode's 71 slots and no new ones. `__vt__16IMovingSceneNode`:
  ISceneNode's 53 (AsMovingNode overridden) plus 18 new ones; every IMovingSceneNode virtual and
  its destructor are weak in the original (Moh2.cpp's copies), so they are inline with Moh2.cpp's
  bodies. IMovingSceneNode has no data (0x24 bytes).
- CCamera's overrides, UpdateWorldToCamera, SetPerspective, IsPointVisible and ASPECT_4x3 are
  out of line (camera_dtor, camera_rows, camera_frustum). The constructor is inline (no symbol).
  The header declares the destructor first, so the table is emitted with it.
- CPlane: CPlane(CVector3, float), Transform and GetIntersection out of line; the default
  constructor and destructor weak (inline, empty); 0x20 bytes, 16-aligned.
- Fields: +0x140 m_perspective (SetPerspective sets it), +0x141 cleared by every move and set by
  UpdateWorldToCamera, +0x142 m_projectionValid (cleared by SetPerspective), +0x150 the planes,
  +0x290 the script object (camera_dtor destroys it). Moh2.cpp named +0x141 m_perspective; the
  moved files are rewritten by offset (try_header.py `_offset_names`, from the layout lint's
  build/layout/views.json).

Result: 14 units with their own view. **2 kept and moved**: player_weapon_draw (as is) and
player_dtor (its 18 weak IMovingSceneNode copies listed in weak_duplicates). Not moved:

- camera_dtor: **table kept off on purpose** (defines ~CCamera but declares Draw first so the
  table, outside its fragment, isn't emitted; with the header it would be). Kept on its view.
- 5 still have their own CVector3 view (camera_frustum, player_beginupdate, player_commit,
  player_weapon_object_init; Moh2) and 4 their own ISceneNode view (anim_obj, bsbifunc_ai,
  mainloop_game, player_ctor), which the header's includes redefine.
- camera_rows: invented inline row getters (UpRow ...) and the ISceneNode words +0xc..+0x18
  used as `CameraFollowerView*`; box_visibility: its planes as `FrustumPlane`: code changes.
Table: `research/layout/header_moves/CCamera.tsv`.

## CInputManager (2026-11-13, agent hdr5)

`include/game/CInputManager.h` and `include/game/CDeviceManager.h` (CDeviceManager, CGCDevice,
the actuator record; devicemgr.cpp's view). No virtuals. Evidence:

- Out of line: Init (input_init), Update (a draft), Reset, VerifyAnalog, IsReady, SetFeedback,
  ResetActuatorState, GetValueAnyPlayer, GetValue, SetKeymap, Shutdown (input_manager); the
  destructor is weak (input.cpp, with g_inputMgr, 0x2450 bytes).
- **The device manager is a member, not a base.** input_init.cpp and input_manager.cpp view
  it as a base, input.cpp as a member at +0. The weak destructor destroys it with `li r4,-1`;
  as a base MWCC passes 0 (tried: input.cpp loses its match with the base form). The header
  keeps the destructor implicit: an explicit `~CInputManager() {}` renumbers impact_dtor's
  stripped labels.
- VerifyAnalog returns bool: Moh2.cpp, the only caller, tests it as a bool (Moh2 loses its
  match with int); input_manager.cpp's definition said int (same code for `return 1`).
- +0x244a m_inverted and +0x244b m_zooming[4] (one byte per player) are player_beginupdate.cpp's;
  bsbifunc_vibration.cpp's m_blockVibrations is m_feedbackOff (+0x2446), renamed by offset.

Result: 23 units with their own view, **20 kept and moved** (Moh2, input and mainloop_game among
them). Not moved, all code changes:
- Pause: calls `g_inputMgr.IsReady(controller)`, CDeviceManager's IsReady(int) through the
  manager (as a base); with the member it is `g_inputMgr.m_deviceMgr.IsReady(...)`, same code.
- input_init and input_manager: call CDeviceManager's members as a base's
  (`CDeviceManager::IsReady(i)`, `CDeviceManager::Shutdown()`), and input_manager reaches the
  key table through its own InputDeviceView/GetKeyTable helper; input_init clears
  +0x244a..+0x244e as one 5-byte array.
Table: `research/layout/header_moves/CInputManager.tsv`.

## CScene (2026-11-13, agent hdr5)

`include/game/CScene.h`. Evidence:

- No virtuals; g_scene (Moh2.cpp) is 0x148 bytes. Every member function is out of line (scene*
  units and two drafts); names and parameters from the symbols (the `*_now` functions take
  ISceneNode*; DetectSlowCollisions takes `float, float&`).
- Fields at the offsets every matched view and the layout lint agree on: the node list
  head/tail, four players, world, camera, the static/anim/light lists and their counts, the
  updating flag (+0x48), the player count (+0x4c), then the containers. Moved files are rewritten
  by offset (m_firstNode/m_node0 -> m_head, m_worldObject -> m_world, ...).
- The containers' types are in mangled names (dwi::list<ISceneNode::SExtent>,
  dwi::fast_vec<CScene::UNodePair/SExclusionEntry/SModCommand>), but no shared dwi header
  exists yet: they are byte ranges in the header, commented with their types (inferred
  layout only). UNodePair is defined (scene_fast.cpp's union); SExclusionEntry and SModCommand
  are declared only.
- GetPlayer returns CPlayerObject* (41 views; 9 others said ISceneNode* or IMovingSceneNode*).
  VisitAllNodesInVolume takes ISceneNode's nested EVolumeType, so the header declares it only
  when game/ISceneNode.h was included first (`#ifdef GAME_ISCENENODE_H`): the header doesn't
  include ISceneNode.h, so the 42 CScene units still on their own ISceneNode view can move.

Result: 94 units with their own view (1 control failure, attachobject_ctor). **74 kept and
moved**: 70 as is, 4 after renaming their stripped extab labels (AIFilter_linechecks,
impact_dtor, projectilebullet, sound: each label +1, matched by relabel.py). Not moved:

- 10 scene units (scene, scene_cmppairs, scene_dtor, scene_fast, scene_now, scene_query,
  scene_reset, scene_rmextents, scene_update, scene_visit) use the containers (or nested
  command/exclusion types) by member: they wait for a dwi container header. scene_reset's
  view also indexes +0x18 as an array (`m_world[i]`).
- bsbifunc_explosion, explosion_dtor: call VisitAllNodesInVolume with their own ISceneNode view.
- 6 use GetPlayer's result as an ISceneNode (bsbifunc_grenade, bsbifunc_setobjinfo,
  objcreate_collvol, objcreate_german, objcreate_nonvis, propdat_restart): the header's
  CPlayerObject* would need CPlayerObject's definition there.
- proxtrig_messages: an invented inline helper (`Acquire`).
Table: `research/layout/header_moves/CScene.tsv`.

## CPlayerObject (2026-11-13, agent hdr5)

`include/game/CPlayerObject.h` (includes CCamera.h: the player holds its camera at +0x7d0).
Evidence:

- `__vt__13CPlayerObject`: IMovingSceneNode's 71 slots plus SetScript (+0x124). Real names for
  the views' renames: GetScriptObject (+0x60, "GetInventory" in two views), SetScript
  ("SetScriptObject" in three); moved files' calls are renamed.
- Weak in the original, so inline with the matched bodies: Destroy, both AsPlayerObject,
  GetWorldLinearVelocity, both GetAIDoodad, SetCollisionId, GetScriptObject. Every other member
  (the 49 non-virtual ones in the symbols) is out of line; constness from the mangled names
  (CanPlayerSwitchWeapon is not const).
- 0x12d0 bytes (mainloop.cpp's `new CPlayerObject`). Fields at the offsets the matched views
  agree on, named by the most common view; the five flag bytes +0x394..+0x398 as one-bit
  bitfields (most significant first, the views' semantic names). Moved files are rewritten by
  offset and by bit (`_offset_names`, OFFSET_BITS).
- Layout only (byte ranges, commented): the AI doodad (+0x24), the two boxes and two capsules,
  the contact list (dwi::fast_vec<CPlayerObject::CClsnInfo>), the hearing volume, the script
  object (a BSGO_Player) and the user interface (+0xa70..+0x1234).

Result: 103 units with their own view (1 control failure, attachobject_ctor). **41 kept and
moved**: 37 as is, bsbifunc_mgflag and proxtrig_messages with their weak IMovingSceneNode
copies listed, bsbifunc_playerammo with ISceneNode::TriggerScriptEvent dropped from its
weak_duplicates (CPlayerObject overrides it, so the unit no longer emits it), and
player_switchweapon. Not moved:

- 40 still have their own CVector3, CMatrix or ISceneNode view, which CCamera.h's includes
  redefine (Moh2, mainloop_game, player_ctor, most player_* and bsbifunc_* units ...).
- player_dtor: **table kept off on purpose** (it defines ~CPlayerObject; on the header its
  destructor compiles differently and the table would be emitted). Kept on its view.
- player and objcreate_playerscript define the weak copies themselves (`__declspec(weak)`
  out of line); with the header's inline bodies they lose (extab, .text). bsbifunc_random:
  compiler dependencies differ.
- 17 need code changes: fields used as other types (player_crouch and player_setweaponenable
  read m_weapons as CWeapon*/WeaponView*, player_constrain and player_fastvec use the contact
  list's members, player_init the doodad's, objcreate_collvol the script object's address as a
  BSGO view, player_lightvolume calls through m_weapons), GetScriptObject's result as a
  CInventory* (UserInterface_drawcompass, UserInterface_update), an int stored into
  m_collisionId (player_death), the flag byte +0x396 read whole (Pause), invented helpers
  (player_move PositionRow, player_rows UpRow, ShellMenu_levels GetTeam), a field the header
  doesn't have (pumhandler_loop m_hideMessages), m_soldier's members (bsbifunc_mpplayer), and
  GetCurrentWeapon's result as a CWeaponFlagsView* (player_weapon_object_head).
Table: `research/layout/header_moves/CPlayerObject.tsv`.

## dwi containers (2026-11-13, agent hdr6)

`include/game/DwiContainers.h` (list_node, list_iter, list, vec_iter, vec_const_iter, vector,
fast_vec, min/max) and `include/game/DwiHashMap.h` (hash_map and the prime table). There was no
container header in this repo before (Rising Sun has one for list_iter; its member names differ).
Evidence:

- Names from the original's weak copies and local template symbols: list/vector `reserve(int,
  char*)`, the list range constructor `list(int, list_iter, list_iter, char*)` (local 't', like
  dwi::copy), fast_vec `reserve(T*, int)` (0x800770a4, the views' SetStorage/UseBuffer),
  `fast_vec(int)`, `push_back(T)` by value, vector `erase(vec_iter)`, `vec_iter::operator+(int)
  const`, hash_map `erase(hash_map::iterator)`.
- dwi_prime_list is a local 27-word table with 25 copies in the original, many in files that never
  use a hash map, so it is a `static const` in the hash map's header, not in DwiContainers.h (every
  file including that would emit it). The 18 files that only carried the table now include
  DwiHashMap.h for it.
- Member names: the matched views agree almost everywhere (m_count/m_capacity/m_pool/m_free/m_head/
  m_owned for list; m_data/m_unknown4/m_size/m_capacity/m_owned/m_growth for fast_vec). Where views
  had different bodies for one member the header takes the most common (fast_vec::erase, list
  push_back, list clear); list::erase returns the next node (pumhandler_subtitles uses it; the other
  callers ignore it, same code). min/max take and return references (AISplinePath_segment's dwi::min);
  the invented Min/Max of cdbgeom_triangle_line, cdbgeom_volbox_ctor and scene_update are now
  dwi::min/dwi::max (same inline body).
- vector::reserve/erase are declared only: their bodies call dwi::copy, a local template the
  original emits in its own fragment (scene_copy, buddy_copy_*), so the placing units keep them.

Tool: research/tools/try_dwi.py (removes the covered templates, their out-of-class members the
header defines, the unit's placement new, min/max and the prime table from `namespace dwi` blocks,
includes the header where the first block was; verifies like try_header.py). Table:
`research/layout/header_moves/DwiContainers.tsv`.

Result: 114 units with a dwi view, the prime table or Min/Max. **54 moved**: 41 as is, 3 after
renaming stripped labels (cdbobject_csg/leaf/trigroups, relabel.py), 10 with weak copies listed or
labels from port_unit's draft (redraft.py: scene_cmppairs, scene_dtor, scene_fast, scene_query,
scene_reset, scene_update, pumhandler, pumhandler_subtitles, toilet,
PathNodeList_disable). The scene units among them are on the header's containers but still on
their own CScene view. Not moved:

- The weak-copy placing fragments (about 40: *_list, *_list_reserve, *_list_ctor, *_vec_*,
  *_fastvec*, compartment_weak, scene_veciter_*, publisher_erase, PathNodeList_erase/hashmap,
  toilet_hashmap, world_object_node_dtor): they emit their copies with `template class X<T>;`,
  which instantiates every member of the header (find needs ==, the list constructor needs T(),
  hash_map::erase a default V), or their declared-only members are inlined from the header
  (.text, weak duplicates no longer emitted). Moving them means changing how they instantiate.
- Code-level: alarm_register (AlarmInfo has no default constructor; the inline reserve needs one),
  scene_rmextents (push_back returning T*), world_volume_remove (a two-argument push_back),
  player_ctor (invented Allocate), buddy_destroy and alarm (a new __sinit), pumhandler_umt_dtor
  (emits the local range constructor), AIFilter (fast_vec(T*, int) with growth 0),
  world_volume_ctor (.text), world_object_dtor (the inline list reserve copies add .bss beyond its
  range), PathNodeList_closest and publisher_setsubject (their file's prime
  table is in another fragment; the header adds it).

### CScene re-run on the containers (2026-11-13, hdr6)

CScene.h now types its containers (dwi::fast_vec<CLight*>/<CCharacterShadow*>/<UNodePair>/
<SExclusionEntry>/<SModCommand>, dwi::vector<CCollision>, dwi::list<ISceneNode::SExtent> x2) and
defines SExclusionEntry and SModCommand; ISceneNode.h gained the nested SExtent (16 bytes, with
an empty default constructor, as the matched list views have it). CScene.h does not include
DwiContainers.h itself: the typed members are under `#ifdef GAME_DWICONTAINERS_H` (byte ranges
otherwise), because scene_fastvec_pairs and scene_fastvec_commands include CScene.h for the element
types and place the fast_vec destructor with their own fast_vec view (`template class`, see the dwi
section; MWCC 1.3.2 rejects an explicit instantiation of the destructor alone). The extent lists
also need GAME_ISCENENODE_H. All 74 units already on CScene.h and the 68 other ISceneNode.h users
verify unchanged with the new headers.

try_header.py: the trial header directory now goes before the unit's own include dirs (units that
already had `include` were compiled against the committed header, not the draft); CScene's offset
names extend to the containers (+0x50..+0x130).

Result: 19 units still with their own CScene view (1 control failure). **2 moved**: scene and
objcreate_nonvis. Not moved (code changes): scene_cmppairs (SExclusionEntry::Matches), scene_visit
(FindExclusion), scene_update (ProcessCommands), scene_fast and scene_query (InvolvesBullet),
scene_now (m_players as ISceneNode*, inline Link/Unlink/IsNodeInScene), scene_reset (m_world[i]),
scene_dtor (its constructor names 20 fields the header doesn't have), scene_rmextents (push_back
returning T*, m_extentNodes); the 5 GetPlayer-as-ISceneNode units, bsbifunc_explosion/explosion_dtor
(VisitAllNodesInVolume with their own ISceneNode view) and proxtrig_messages (Acquire), as before.
The ISceneNode guard stays: 48 of the 74 CScene.h files (and those two) do not include ISceneNode.h, most because they have their own view of it.

## Drafts (2026-11-13, agent hdrdraft)

Every unlanded, non-multiplayer draft in research/drafts with its own view of a shared class was
moved with try_header.py's `moved()` (and try_dwi's for dwi), one class at a time in include order
(CVector3, CMatrix, CPlane, ISceneNode, IMovingSceneNode, CCamera, CPlayerObject, dwi, CScene,
CColor, CRect, CScreen, CInputManager), keeping a class when the draft compiled and its score did
not rise. Driver and per-draft table: scratch/loop3/hdrdraft/drive.py, results.tsv.
research/tools/fast.py now appends `include` to a draft's include dirs (most drafts' units don't
list it), so score_draft/check_draft compile the moved drafts.

Result over 61 drafts: **36 moved, all at the same score** (check_draft consistent, brchk branch
targets unchanged); no draft improved. Hand fixes needed by some (all view spellings, no logic):
the AIDoodadView view renamed CAIDoodad (the header's GetAIDoodad type), CInputManager::Update
calls the device manager as the member `m_deviceMgr` (GetKeyTable a static inline over it),
ISceneNode slots 27/29 called by their real names AsStaticObject/AsHierObject (proxtrig's
"GetTriggerUserA/B"), `GetWorldBoundingVolume((ISceneNode::EVolumeType)0)`, g_screen.m_mode,
pointer casts on GetPlayer/GetScriptObject results that the drafts read through their own views.

Worse with a header (kept on their views): CVector3 in the two CVolBox::TestCollision drafts
(13 -> 295, 102 -> 203: FPR colouring of the fabs blocks), FindIntersection (320 -> 510),
BIFunc_GetObjInfo (16 -> 789; its own operator= copies x/y/z), aim_cb (59 -> 525),
_matrix_rot_yzx (109 -> 255), DMClusterSkelTraverseHeirarchy (31 -> 131); CColor in EndDraw
(11 -> 12), BIFunc_PlayerScreenFlash (39 -> 42) and particlesystem_render (835 -> 987); dwi in
AddBuddy (6 -> 22). These drafts were tuned against their own views' bodies (implicit copy
constructors, member-wise copies), so the header's base-class copy constructor and pair-copy
operator= move the registers; they need re-tuning on the header, not a reverted header.
Not moved (code changes): GetFront(CAIFilterRealVector3&) in the two CCoverPoint drafts,
CVector3 operator[] (GetExtents, UpdateBoundingBox), own CDBVector/CDBPlane constructors
(TestCDBBranchNodeCollision), SaveAmmo, hash_map iterator/find_next/Resize, list(int), SExtent
operator<, CScene container members (SweepAllExtents, CScene::Draw's CPlane/CCamera/CScreen).

## IVolume (2026-11-17, overnight)

`include/game/IVolume.h`: the destructor and 16 virtuals in __vt__7IVolume's order, all inline as in the
original (weak copies 0x8001c078..0x8001c138, placed by volume_query_test.cpp, whose bodies the header
follows): the tests report no collision, Create returns 0, TransformedCopy and GetExtents do nothing.
Result types are inferred (bool, IVolume*).

try_header.py IVolume (research/layout/header_moves/IVolume.tsv): 78 units with their own view.
- 4 kept, moved: AIFilter_mechchecker_dtor, cdbgeom_fiber, cdbobject_init, static_obj_type.
- 34 lost: the header's inline virtuals make a unit that emits a derived table compile weak copies
  of all 17. Those units need them listed as weak duplicates, or keep a view with out-of-line
  declarations, the pattern most fragments use to keep a table out.
- 40 don't compile: derived views declare `int TestCollision(...)` overrides, which conflict with the
  header's bool. Their result type has to be settled first (EClsnState in Rising Sun, an enum).
Next for this class: settle the result type across the derived volume views (CVolBox, CVolSphere,
CVolCapsule, CCDBObject, CCDBVolBox, CWorldVolume, CAnimatedVolume, CVolFiber), then move the lost
units with weak-duplicate entries.

Later on 11-17: the header no longer includes game/CVector3.h. The includer provides CVector3, the
shared one or its own view, which halves the compile failures (40 to 15). Re-measured: 4 kept,
55 lost, 15 no_compile. `scratch/s1116/move_header.py` (archived to research/tools/move_header.py)
applies try_header's moved source and, when the only change is new weak IVolume copies, lists them
as weak duplicates with their original addresses. Moved and verified: box_linedist, box_pointdist,
cdbgeom_triangle_line, cdbobject_intersect, compartment_volbox, plus the first 4, so 10 units are
on the header. Still on their own views:
- 18 units: "Weak duplicate lacks one retained original copy" (Create, TransformedCopy, the CVector3
  TestCollision): project_build's rule for a weak duplicate. It needs a look at why those originals
  count as not retained.
- 15 units: other new weak functions besides IVolume's (derived classes' inline members that now
  get emitted).
- box_ivolume, objcreate_german: data layout.
- With `strip_unused` on (project_build requires it for weak duplicates; move_header.py now tries
  it), 4 more moved: Soldier_object_bounds, player_updateai, player_vec_sub, static_obj_bounds, so
  14 units are on IVolume.h.

## CQuaternion (2026-11-17, overnight)

`include/game/CQuaternion.h`: w, x, y, z (16 bytes), the default and four-float constructors
(arguments x, y, z, w), and the out-of-line members of quaternion.cpp (Set, Normalize, Multiply,
Slerp, two Rotate, SetFromMatrix, GetMatrix, EndianSwap). The original has no weak copies.
try_header: 35 kept, 3 lost. **35 units moved** (research/tools/move_header.py, all verified).
Lost: anim_obj (a stripped literal's number moves), bsbifunc_dump and bsbifunc_movewalk (code bytes
differ: their views copy the quaternion as doubles).

## CRenderBin (2026-11-17, overnight)

`include/game/CRenderBin.h`: CRenderBinData (7 words, named as compartment_renderbin.cpp names them)
and CRenderBin with its 5 virtuals inline, as the original's weak copies (Init clears +0x0c/+0x10 and
re-inits the children; IsUsed tests +0x10; Render returns 0; Link and the destructor are empty).
try_header: 18 kept, 20 lost (19 by new weak copies, which weak-duplicate entries alone don't fix:
ConfigGC changes its data layout, and compartment_bins/_bindtors still fail the function-set
check), 32 no_compile (other member spellings: m_prev/m_head/m_tail, unknown00[28]).
**18 units moved** (verified). Next: rename the other spellings in the no_compile units
(mechanical), then the weak-copy units.

## CColor and CAIFilterRealPosition (2026-11-17, overnight)

- CColor (include/game/CColor.h, existing): try_header 14 kept, 2 lost. **14 more units moved.**
- `include/game/CAIFilterRealPosition.h`: x, y, z, the inline empty default constructor (the
  original's weak copy) and the four out-of-line distance members. try_header: 20 kept, 16
  no_compile (views with their own inline helpers: constructors from three floats, operator=, or
  deriving from CVector3), 7 lost. **20 units moved.**
- Re-measured on 11-17: CPlane 1 of 11 kept (moved), CMatrix 0 of 46 (all no_compile: their own
  spellings), ISceneNode 2 of 81 kept (moved) and 17 lost (8 of those fail with weak-duplicate
  entries too). Units still with their own views: CVector3 84, CMatrix 46, ISceneNode 79,
  CPlayerObject 60, CScene 17, CCamera 10, CScreen 8. The no_compile ones need spelling rewrites,
  file by file.

## BSGO_Basic (2026-11-17, overnight)

`include/game/BSGO_Basic.h`: 12 bytes of data, then the table pointer (+0xc), with the five virtuals of
__vt__10BSGO_Basic inline, as the original's weak copies (Destroy empty, the rest return 0).
try_header: 3 kept, 18 lost (17 by new weak copies), 32 no_compile. **10 units moved** (verified,
with weak-duplicate entries). The no_compile views use typed results
(`GetProximityData()->leaf`), so the real result types of GetScriptData, GetProximityData and
GetEmbeddedHitReactionInfo have to be recovered (from their users) before the rest can move.

## CVolSphere (2026-11-17, overnight)

`include/game/CVolSphere.h` (on IVolume.h): every member out of line as in the original (sphere.cpp),
the 17 table slots in __vt__10CVolSphere's order, the radius at +0xc and the centre at +0x10.
try_header: 4 kept, **4 moved**. 24 no_compile, all of them because the unit also keeps its own
IVolume view (a second definition), so those wait for their IVolume moves.
- IVolume, later: move_header.py accepts any extra weak copy that is one of the original's weak
  copies (derived views' implicit destructors and the like). 4 more moved (Soldier_object_ctor,
  animplayer, player_ctor, thrown_obj), so 18 units are on IVolume.h. The other lost units also change
  their extab/.text size (new weak copies with exception records), which weak-duplicate entries alone
  don't cover.
- BSGO_Basic, later: 7 more moved with the widened weak-copy rule, 17 units in all.
- CRenderBin, later: units with their own `struct CRenderBinData` conflicted with the header's. Dropping
  it from the moved source moved 3 more (21 in all). The other no_compile units name the data
  differently or declare it inside CRenderBin.

## CLine3 (2026-11-17, overnight)

`include/game/CLine3.h`: start, end, direction (CVector3s), the cached length and squared length with
their valid flags, 0x40 bytes aligned 16. The constructor, SetSE, SetSD and the destructor are inline
(the original's weak copies), the three cdbgeom.cpp members are out of line, and the getters are
inline-only. try_header: 7 kept, **7 moved** (AIFilter_visit, anim_obj, capsule_plane,
cdbgeom_volbox_line, cdbobject_fastvec_frame, impact_dtor, weapon). 27 no_compile: their own CVector3
views (d.v[i]) or other member spellings (m_value30, m_flag38).

## CVolCapsule and CVolFiber (2026-11-17, overnight)

`include/game/CVolCapsule.h` and `include/game/CVolFiber.h`: IVolume subclasses with every member out
of line (capsule.cpp, fiber.cpp), the destructor plus the 17 slots in __vt__ order (IVolume's 16, then
TestCollision(const CCSGVolume&)). Members: capsule radius at +0xc and axis CLine3 at +0x10; fiber
CLine3 at +0x10. 2 units moved each; 18 no_compile each (own IVolume/CVector3 views, other spellings).

## Member renames: CRenderBin (2026-11-17, afternoon; research/tools/rename_members.py)

Decision 2026-11-17: one spelling per data member, one class at a time, data members only.
`rename_members.py CLASS` reads every unit view's layout from DWARF (bases flattened), maps each
member to the header's by offset and size, and renames token by token (comments and strings left
alone), then verifies each changed unit with one_unit.py and reverts any that fail. A header name
that is a placeholder (dataXX) yields to the most common real name among the views.
- Header first: CRenderBin.h's placeholders took renderlist.cpp's names and types (the owner of the
  tag chain): `CRenderBin* m_prev` (+0x00), `CDmaTag* m_lastTag` (+0x0c), `CDmaTag* m_firstTag`
  (+0x10). IsUsed compiles the same for a pointer (neg/or/srwi). All 21 units on the header still
  verify. At +0x0c the views were split one each between m_tail, m_lastTag and m_count0c; the
  renderlist pair was chosen by hand.
- Renames: 23 units, 132 lines, all verified. Skipped: a name another class in the same file also
  has as a member (a token rename would rename it too; ISceneNode's data0c/data10 in decal_dtor,
  skybox, decal_reset, compartment_shadowbins), and compartment_init's m_head (shared likewise).
- try_header.py now lists CRenderBinData in PROVIDES for CRenderBin (the overnight run dropped it by
  hand). Re-measured: 2 kept, 43 lost, 4 no_compile; move_header.py moved **3 more**
  (decal_link, decal_reset, particlesystem_link): **24 units on CRenderBin.h**.
- What blocks the other 42 is no longer spelling: "Compiler data layout differs from manifest"
  (about 20), "Unexpected compiler function set" or "allocated compiler output" (about 15), pooled
  literals ("Stripped object is not one compiler object", 3), file duplicates (2). The header's
  inline virtuals make each unit emit CRenderBin's weak table and copies, which those units'
  manifests don't have. That is a manifest/stripping problem for move_header, not a naming one.
- CMatrix (report only, not applied): 8 of 46 views would change (forward/position, m_front/m_pos
  spellings). Most views lay float arrays over the rows, which a rename can't fix. So for both
  classes measured, names are a small part of what blocks header moves; weak-copy manifests and
  array views are the larger part.

## CRenderBin: weak copies moved with their data (2026-11-17, evening)

- The header lacked CRenderBinData's inline constructor (`m_prev(0) ... m_priority(3)`, data18
  untouched), which 17 views had and every bin constructor inlines; try_header drops the view's
  struct, so a moved unit's `__sinit` lost those stores (fader: 112 bytes against 140). Added; the
  24 units on the header still verify.
- move_header.py now also parks the data that weak duplicates bring: the weak table
  (`__vt__10CRenderBin`, compiled between the unit's own tables) and the exception records of
  the weak copies (extab/extabindex `@N`, found through extabindex's relocations) are listed as
  `stripped_objects`, and each grown section takes its compiled size as `linked_size`
  (strip_unused on). That was the "Compiler data layout differs" blocker.
- Result: **17 more units moved** (fader, ConfigGC, renderlist, particlesystem, compartment_bindtors,
  particlesystem_manager_init/_dtor, and the bin destructors), **41 units on CRenderBin.h**, all
  verified. 25 keep their views: function set 7 (among them compartment_renderbin and
  compartment_bins, which place the original's weak copies themselves, so for them the copies are
  not duplicates), allocated compiler output 6, stripped object not one compiler object 5 (pooled
  literals), code bytes 3 (particlesystem_active/_create, decal extab), file duplicates 2,
  pool size 1 (skybox), data layout 1 (motionblur).

## ISceneNode: view result types take the real names (2026-12-05, agent hA, port-first item 1)

Re-measured at dc697d6a: 81 units with their own ISceneNode view, 0 kept, 17 lost, 64 no_compile. 18 of the
no_compile were "incomplete class" or "illegal implicit conversion": the view declared a virtual with a result of
the file's own view type (`AIDoodadView* GetAIDoodad()`, `BSObjectView* GetScriptObject()`, a volume view for
GetWorldBoundingVolume, static/hier object views for AsStaticObject/AsHierObject), where the header returns the real
class (CAIDoodad, BSObject, IVolume, CStaticObject, CHierObject).

try_header.py now has a view converter for ISceneNode (`_result_types`): for each pointer-returning virtual of the
view whose result type differs from the header's, the view type takes the real name in the whole file (its
definition becomes the file's own view of the real class), when the file doesn't define the real name already;
forward declarations the rename doubles are dropped. No code changes; a rename that reaches a mangled name fails
verification. With it: 0 kept, 40 lost, 41 no_compile; move_header.py (weak copies listed as weak duplicates,
strip_unused on) moved **18 units**: bsbifunc_ai, _astar, _choosetarget, _corpse, _corpsesearch, _cover,
_coverleave, _coverpoint, _coverstart, _floatingbone, _grenade, _hiermap, _level, _mmg, _mountedmg, _movewalk,
_mpweapons, _particle. Units with their own ISceneNode view: 81 -> 63.

Still on their views (research/layout/header_moves/ISceneNode.tsv, 22 lost, 41 no_compile):
- .text differs after the weak copies are listed (AIFilter_queries .sdata2, bsbifunc_attach, _collision, _death,
  _obstacle, _playercoll, compartment_render, explosion_dtor, mainloop_game, objcreate_destroy, objcreate_german,
  particlesystem_beginupdate, player_bullet, player_draw); pools (bsbifunc_explosion, particlesystem, skybox);
  bsbifunc_distance (compiler dependencies); scene_cmppairs and scene_list_reserve (file duplicate lacks an
  original copy outside the unit); scene_dtor and staticobjfactory (stripped object not one compiler object).
- 25 no_compile: their own CVector3 view (CVector3.h through CMatrix.h), 2 their own sqrtf; 6 scene units name
  the data members (m_link8, m_prev, m_nextVisible, m_node, m_sceneNext; the header still has data04..data20,
  the list links are not resolved); thrown_obj/thrownbullet use ISceneNode in CScene.h before the include.

### Derived padding and stripped labels (2026-12-05, hA, second pass)

- try_header.py `_derived_pads`: a view of ISceneNode without data members is 4 bytes, so a class the file derives
  from it pads from +4 with its first data member, a byte array (`unsigned char unknown0004[N]`); on the header the
  base is 0x24 bytes, so that array shrinks by 0x20 (a name spelling offset 4 takes 0x24). Linked .text had
  differed by exactly +0x20 in every field offset of those units.
- move_header.py relabels: when a move fails with "Stripped object is not one compiler object: @N" (the header's
  inline members add @N labels before the unit's own), the manifest's stripped @N labels are renamed from the control
  compile (scratch/try/UNIT/control) to the moved compile, matching objects by section, size, relocations and
  bytes (the archived hdr6 relabel.py, folded in), then weak_layout is retried.
- Moved, all verified: ISceneNode 9 more (bsbifunc_collision, compartment_render, bsbifunc_attach, bsbifunc_death,
  bsbifunc_obstacle, bsbifunc_playercoll, explosion_dtor, player_bullet, objcreate_german); then, on the units now on
  ISceneNode.h, IMovingSceneNode 5 (bsbifunc_corpse, bsbifunc_mpweapons, explosion_dtor, propdat, static_obj_dtor),
  CPlayerObject 3 (bsbifunc_attach, bsbifunc_mountedmg, bsbifunc_mpweapons) and IVolume 3 (capsule_dtor,
  cdbobject_dtor, compartment_ctor).
- Units with their own view (count_views, before this session -> now): ISceneNode 81 -> 54, IMovingSceneNode 20 -> 15,
  CPlayerObject 61 -> 58, IVolume 63 -> 61.
- Left (tables in research/layout/header_moves/): ISceneNode 13 lost (player_draw, mainloop_game, objcreate_destroy,
  particlesystem_beginupdate, staticobjfactory: views with data members or mislabelled slots, fields still +0x20 or
  other slots; pools in bsbifunc_explosion, particlesystem, skybox; AIFilter_queries .sdata2; bsbifunc_distance
  dependencies; scene_cmppairs/scene_list_reserve file duplicates; scene_dtor trimmed data). IMovingSceneNode:
  bsbifunc_hierfire/hiermap/level/translate call a different slot (their derived views' virtual lists differ from
  the original table; needs renaming by slot). IVolume 44 lost: function set 14, allocated compiler output 7, linked
  sections 6, data layout 5, dependencies 3, code bytes 6 (real codegen), pools 2. BSGO_Basic and CRenderBin: no
  new moves (BSGO_Basic's 34 no_compile still need the typed results of GetScriptData/GetProximityData).

## CAIFilterObject (2026-12-05, agent hA)

`include/game/CAIFilterObject.h`: the original's table order (__vt__15CAIFilterObject: destructor, ChooseTarget,
SetTargetMode, ResetTargetMatchList, SetupTargetMatchList, SetMoveTarget, GetLookDirection), SetMoveTarget and
GetLookDirection inline (weak empty copies in the original), every other member out of line (AIFilter.cpp), the
aifilter_target_mode enum, and four data members after the table pointer: void* m_gameObject (+4, LinkGameObject's
store), CAIObject* m_aiObject (+8), BSObject* m_script (+0xc), BSGO_Basic* m_user (+0x10). Result types are the
defining fragments' (void* ChooseTarget, void* GetTargetScript, int ShouldILeaveMMG, void* ChooseMMGPoint).

try_header.py `_member_view` (CAIFilterObject; usable for any simple class): reads each view's data members and
offsets (pointers, scalars, byte arrays; the table pointer when the view declares a virtual), renames them to the
header's by offset (skipped when another class of the file has a member of that name), renames a member's
pointee view type to the header's real class as `_result_types` does, and shrinks the first byte array of classes
derived from a smaller view (the soldier/tank/player filters' `unknown0c[8]` goes). The header goes where the enum
was (EARLY_INCLUDE).

Result: 41 units with their own view; try_header 21 kept, 7 lost, 13 no_compile; **23 moved** (the 21 kept, AIObject_threat
with its weak copies listed, AIObject_visionseek with stripped labels renamed): AIFilter_collisiondist,
_linechecks, _player_ctor, _runaway, _soldier_ctor, _tank_ctor, _visit, AIObject_globallist, _mmgpoint, _spline,
_threat, _visionseek, AISplinePath_astar, _finalpoint, _prepare, ObstacleAvoidance, anim_callback_init,
bsbifunc_ai, _distance, _getobjinfo, _mpplayer, _obstacle, _targetsearch. 41 -> 18 units with their own view.
Not moved:
- AIFilter_caifilterobject_dtor (defines the destructor: on the header it is the key function, so the unit
  compiles the table; its view declares ChooseTarget first to keep it off) and AIFilter_soldier_dtor
  (dependencies).
- AIPlayerDoodad, AISoldierDoodad, AITankDoodad: their views of CAIFilterObject declare only LinkGameObject and
  derive filter views from it with other layouts (`new` sizes and +8 reads move by 0x10).
- Code changes (fields or results used as other types): m_gameObject read as a doodad view type
  (AIFilter_player, _player_update, _soldier_update, _tank_dtor, _tank_update), ChooseTarget/ChooseMMGPoint results
  as typed pointers (bsbifunc_choosetarget, bsbifunc_mmg), an int passed as aifilter_target_mode (bsbifunc_corpse),
  AIFilter_queries (GetLookVectors on m_gameObject); renames another class's same-named member would also catch
  (bsbifunc_makenoise, _makenoise_bi, bsbifunc_movewalk) or a field on the derived view (AIFilter_soldier_movetarget's
  m_owner at +4).

## CFont and CUcodeRenderBin (2026-12-05, agent hA)

- `include/game/CFont.h` (on CRenderBin.h): __vt__5CFont's order (destructor, Render, Link over CRenderBin's
  slots), every member out of line as in font.cpp (no weak copies), the ERenderPriority enum, FONT* m_font (+0x20,
  the constructor's FONT_create result) and CTexture* m_texture (+0x24; 0x28 bytes). try_header.py: CFont uses
  `_member_view` with the CRenderBin base (views derived from a CRenderBin view count from +0x20, flat views from
  0); PROVIDES CRenderBin/CRenderBinData/ERenderPriority; the header goes where the first of them was.
  Result: 23 units with their own view, 15 kept and **15 moved** (ConfigGC, Moh2, Pause, ShellMenu_autoload,
  _bootcheck, _corrupt, _portcheck, _shellinit, _update, UserInterface, _init, _timestamp, _xfilestime,
  font_draw, pumhandler): 23 -> 8. Not moved: font (stripped labels don't pair up), font_centeredf
  (dependencies), and code-level: TibText and UserInterface_bulletstats/_score/_weaponname declare
  FONT_getrecta over their own m_font type (int/long), font_driver and font_render use their own FONT view
  members (m_data, GetColor).
- `include/game/CUcodeRenderBin.h` (on CRenderBin.h): no data; the destructor and Link (an empty body) inline, as
  the original's weak copies. 15 units with their own view: **6 moved** (compartment_bindtors, decal_link,
  decal_reset, dmesh_cdmrenderbin_dtor, staticmesh_cmshsimplebin_dtor, particlesystem_link), 15 -> 10 (by
  count_views; one moved unit had two views). Not moved: dmesh_bins, particlesystem, particlesystem_manager_dtor
  (function set / stripped labels after relabelling), staticmesh (allocated compiler output); no_compile:
  compartment_bins (places CRenderBin's weak copies itself), compartment_init (CRenderBin(int) constructor in its
  view), compartment_shadowbins/decal (their CRenderBin views come after), dmesh (an int priority).
- move_header.py relabel: only `@N` labels are paired (a unit's `@N@name` local statics are left alone); a relabel
  error now reverts the unit instead of stopping the run.

## CStaticMesh (2026-12-05, agent hA)

`include/game/CStaticMesh.h`: __vt__11CStaticMesh's order (destructor, Draw, EnableLighting, IsLightingEnabled,
EnableFogging, IsFoggingEnabled); the four flag accessors and the default constructor inline (weak copies in the
original, bodies as the placing fragments have them), DrawNode declared only (weak, 800 bytes, placed by
staticmesh_draw), the rest out of line; StaticMesh* m_mesh (+4) and the lighting/fogging bits at the top of +8
(bool bitfields), 0xc bytes; SetLightVolume static as every view has it.
try_header.py: `_view_layout` now reads one-byte bitfields (keyed by byte and bit) and skips inline member bodies,
so `_member_view` renames m_flag80/flag0/m_lit -> m_lighting, m_flag40/fogging -> m_fogging and the +4 pointer.
Result: 23 units with their own view, 13 kept; 15 verified on the header in a worktree, **13 moved**
(AnimObjFactory, Moh2, Soldier_object_draw, static_obj_commit, static_obj_type, staticmesh_animdraw,
staticmesh_ctor, staticmesh_init, staticmesh_initclass, staticmesh_mshnode_copy, staticobjfactory,
staticobjfactory_helmet, weaponfactory): 23 -> 10. Soldier_object_attach and staticmesh_draw verified too but
were left out of the landing: agent dA moved their StaticMesh views onto StaticMeshFile.h meanwhile, and the two
edits overlap (redo them on the new sources). Not moved: Soldier_object_lit and staticmesh_head, which
place IsLightingEnabled/IsFoggingEnabled themselves (staticmesh_head: function set; Soldier_object_lit: move_header
stops on a KeyError '.text', not investigated),
staticmesh_cstaticanimmesh_dtor (dependencies); no_compile: attachobject, hierobject, thrown_obj (their +4 is
`data`, a name other classes of the file also use), staticmesh_initdata (void* data used as its own type),
thrownbullet (a UsesLightVolume slot the original's table doesn't have).

## CSprite (2026-12-05, agent hA)

`include/game/CSprite.h` (on CRenderBin.h): __vt__7CSprite's order (destructor, Render, Init, Link), Init inline
(the original's weak copy, CRenderBin::Init's body), the rest out of line as in sprite.cpp, the views' inline
operator new (DWI_alloc flags 1024; the original has no operator new symbol), the nested ESpriteLoadType and
EPolyPrimType, `void* m_file` (+0x20) and the CTexture at +0x24 as a 0x40-byte range (no CTexture header yet).
ERenderPriority is defined under GAME_ERENDERPRIORITY in CSprite.h and CFont.h (both are included by Moh2, Pause,
pumhandler, UserInterface ...). try_header.py: `_member_view` with the CRenderBin base; the view parser no longer
reads an indented `enum X {};` as a data member (whitespace backtracking past the exclusions).
Result: 26 units with their own view, 20 kept; **20 moved** (Moh2, Pause, ShellMenu_audio, _briefing, _credits,
_shellinit, TibPolygon_process, UserInterface, _bulletstats, _draw, _drawcompass, _hitstatus, _init, _radar,
_score, bulletfactory, player_draw, player_weapon_draw, pumhandler, weaponfactory): 26 -> 6. bulletfactory and
weaponfactory called +0x20 m_texture (their check that the sprite loaded); the header keeps sprite.cpp's m_file.
Not moved: player_init (dependencies); no_compile: sprite and ShellMenu_update (use m_texture as a CTexture),
AnimObjFactory and player_respawn (placement new on the sprite, which the views declare and the header doesn't:
adding it would be an invented member), ConfigGC (sprite members m_width/m_height of its own view).

## CTexture, and CSprite's texture typed (2026-12-05, agent hA)

`include/game/CTexture.h`: no table; Load, both Set out of line (texture.cpp), the weak empty default
constructor inline; texture_load.cpp's members: m_shape (+0), GXTexObj m_texObj (+8), GXTlutObj m_tlutObj
(+0x28), m_value34 (the palette flag), and the int bitfields of +0x3c (width 10, height 10, mips 4, flags 8).
The GX objects are the SDK's types when the including file already has dolphin/gx (`_DOLPHIN_GX_GXSTRUCT_H_`),
else word arrays of the same size: most users have no dolphin-sdk include dir. try_header.py's view parser now
reads bitfields of any scalar width, the two GX object sizes, and only the first branch of a header's #ifdef.
Result: 16 units with their own view, 13 kept; **14 moved** (ShellMenu_update, decal, decal_link, decal_reset,
font_draw, font_render, particlesystem_link, particlesystem_register, particlesystem_texturebin_dtor,
projectilebullet, shadow, sprite, texpack, texture_load): 16 -> 2. Not moved: skybox (linked functions differ),
font_driver (its view is 0x48 bytes with m_font/m_owner after the
texture and a zeroing constructor it allocates with `new CTexture`; the original's constructor is the empty weak
copy, so what font_driver allocates is not resolved).
CSprite.h then holds `CTexture m_texture` (it includes CTexture.h); the 20 units already on CSprite.h verify
unchanged, and ShellMenu_update moved onto CSprite.h too (21 in all; 6 -> 5 with their own view).

### Boot-path classes on fresh layouts (2026-12-05, hA)

try_header's offset renames (`_offset_names`, CPlayerObject/CScene/CCamera/CInputManager) read
build/layout/views.json, which dated from 2026-11-12. Regenerated in a worktree (`layout_lint.py --jobs 4`, 858
files, about a minute; the lint's research/layout tables were left as they were), then: **6 more units moved**:
CPlayerObject pumhandler, CCamera anim_obj and bsbifunc_ai, CInputManager and CScreen ShellMenu_shellinit, CScene
attachobject. Run layout_lint before try_header on these classes. Units with their own view now: CPlayerObject
57, CScene 18, CScreen 9, CCamera 9, CInputManager 2. CPlayerObject's 52 no_compile: 19 still have their own
CVector3 view, 6 their own ISceneNode, 3 their own sqrtf, the rest name fields the header has under another name
or doesn't have (see the 11-13 section).

### Re-run of the other headers (2026-12-05, hA)

After the moves above (and with the relabel step), try_header + move_header over the other headers moved **9 more
units**: CVolSphere Soldier_object_cleanup; CLine3 explosion_obstruct; CVolCapsule capsule_dtor, player_ctor;
CQuaternion CoverPoint_collision, CoverPoint_peek, anim_obj, objcreate_swap; CAIFilterRealPosition
CoverPoint_collision. Units with their own view: CVolSphere 25 -> 24, CLine3 29 -> 28, CVolCapsule 19 -> 17,
CQuaternion 6 -> 2, CAIFilterRealPosition 26 -> 25. No change: CVolFiber (18 no_compile), CColor (2 lost), CPlane
(11 no_compile), CMatrix (47 no_compile, 1 lost), BSGO_Basic, CRenderBin. The no_compile units of the volume
classes still keep their own IVolume or CVector3 view.
- IMovingSceneNode's four .text losses (bsbifunc_hierfire, _hiermap, _level, _translate): their derived
  CStaticObject/CHierObject views were laid out against the file's own shorter IMovingSceneNode view, so on the
  header (71 slots, the original's) their calls land two slots later (+0x148 -> +0x150). They need a CStaticObject
  header, not a converter.
- CStaticMesh, later on 12-05: Soldier_object_attach and staticmesh_draw redone on dA's StaticMeshFile.h sources and
  **moved** (15 units in all; 23 -> 8 with their own view).

### BSGO_Basic: members and GetProximityData typed (2026-12-05, agent hA)

- BSGO_Basic.h's data members were placeholders (int m_field0/4/8, used by no unit). They are now what the views
  agree on: `BSObject* m_object` (+0), `BSGO_Basic* m_next` (+4), `BSGO_Basic* m_prev` (+8); GetProximityData returns
  `_ProximityData*` (the struct CheckLeafsTriggers takes in the original's mangled names; one matched view has it).
  All 19 units already on the header verify unchanged.
- try_header.py: BSGO_Basic uses `_result_types` (ProximityDataView -> _ProximityData, and a view's result type is
  never renamed to void/int/char) and `_member_view` with the table pointer after the data (`vptr_first=False`).
- Result: 38 units with their own view: 20 lost, 18 no_compile; move_header moved **9** (bsbifunc_floatingbone,
  _getpropbyid, _mountedmg, _mpweapons, _soundbank, objcreate_nonvis, proxtrig_leafs, _messages, _point): 38 -> 29.
  Not moved: 12 no_compile use GetScriptData's result as their own type (int or a data view: the original's
  result type is not known, the header says void*; these need a cast or a typed result per subclass), 6 other
  spellings (Unlink, ResetFields, own ISceneNode view); 11 lost (function set, allocated output, data layout,
  a weak table entry: the weak BSGO_Basic table and copies these units emit, which move_header doesn't place).

### BSGO_Basic: Q5 pointer-cast rule (2026-12-06, agent hA)

12 of the 18 no_compile units (and 2 more "lost" that also called GetScriptData in a chain) were blocked because
the header declares `virtual void* GetScriptData()` while the views declared typed pointer returns and used the
result as that type. The Q5 ruling (2026-12-06) allows these moves with pointer casts at the use sites.

try_header.py `_void_ptr_casts(out, view, cls)`: for each virtual that returns void* in the header but TYPE* in
the view, adds casts at every use pattern in the already-converted source:
- Pattern 1: `TYPE* var = ...->Method()` → `TYPE* var = (TYPE*)...->Method()`
- Pattern 1b: bare `var = ...->Method()` (no type annotation on the assignment line) → `var = (TYPE*)...->Method()`
- Pattern 2: `...->Method()->field` chain access → `((TYPE*)...->Method())->field`
- Pattern 3: `*...->Method() op val` dereference → `*(TYPE*)...->Method() op val`
Applied after `_member_view` and `_result_types` for BSGO_Basic.

Result: no_compile 18 → 4; 25 lost total. move_header (weak copies listed as weak_duplicates) moved **14 more**:
bsbifunc_aistatus, _anim, _death, _getobjinfo, _hiermap, _makenoise, _makenoise_bi, _movewalk, _obstacle,
_setobjinfo, player_bullet, player_health, player_respawn, player_weapon. Units: 29 → 15. Remaining no_compile:
bsbifunc_random (`int GetScriptData()`, not a pointer), bsbifunc_grenade (ISceneNode conflict + multiple code
changes), player_ctor (ResetFields), objcreate_destroy (Unlink).

### CStaticObject header (2026-12-06, agent hA)

`include/game/CStaticObject.h` (on IMovingSceneNode.h + CQuaternion.h): the 87-slot table, 14 inline weak copies
(as the placing fragments have them: bsbifunc_mmg, _distance, objcreate_setscript_static, static_obj_type,
bsbifunc_particle, _asweapon, soundschedule), all other members out of line. Data members (from static_obj_attempt's
view): `int data24`, prev/next CStaticObject* pointers (+0x28/+0x2c), CStaticMesh* m_mesh (+0x30), CMatrix m_matrix
(+0x40), path traversal pair at +0x88/+0xb0, motion float block from +0xd8, four IVolume* at +0x108..+0x114, the
script BSObject* (+0x118), CVector3/CQuaternion block from +0x120 to +0x248, flag bitfields at +0x1e0, CLight*
m_attachedLight (+0x24c), CVector3 m_attachOffset (+0x250), CLightVolumeManager m_lightVolumes (+0x260), 0x280
bytes total.

Also created: `include/game/CAISplinePathTraversal.h` (the two traversal members; no virtuals, all out of line in
splinepath.cpp) and `include/game/CLightVolumeManager.h` (the light volume list; no virtuals, all out of line).

try_header.py: `_cstaticobject_view` applies `_offset_names` (renaming scalar/pointer fields by offset) and
`_virtual_names` (renaming virtual calls by vtable slot) for files that don't derive from CStaticObject.
`OFFSET_BITS` for the flag bytes at +0x1e0/+0x1e1; `OFFSET_NAMES` for all named fields.
Result (from previous try run in scratch/try_cso): 43 units; 7 kept (see CStaticObject.tsv), 24 no_compile (many
still on their own CVector3/ISceneNode view), 12 lost.

### Where the rest stands (2026-12-06, hA, after Q5 and CStaticObject header)

- CStaticObject: 7 "kept" from prior try run → land now
- BSGO_Basic: 15 remaining (function set, allocated output, data layout, non-Q5 code changes)
- CAIFilterObject: 18 remaining; Q5 may apply to ChooseTarget/ChooseMMGPoint result-as-typed-pointer units
- IMovingSceneNode 4 "lost": bsbifunc_hierfire/_hiermap/_level/_translate (need CStaticObject header)
- CPlayerObject 57: 19 still on CVector3 view, 6 ISceneNode, others field/method mismatches

### CAIFilterObject: Q5 casts and derived members (2026-12-06, agent hA3, run 2)

The 7 "kept" CStaticObject units of the previous section were already in 46a9196e (8 moved there); nothing left
to land for them.

try_header.py, for CAIFilterObject:
- `_derived_members`: a class the file derives from a view shorter than the header (0x14) declares its own
  members inside the header's storage (`unsigned char unknown04[4]; CAISoldierObject* m_soldierObject;
  BSObject* m_script; unsigned char unknown10[4];`). Members at a header member's offset and size take its name
  (m_soldierObject -> m_aiObject, m_record/m_scriptData -> m_user, accesses through -> and . and bare names in the
  class's and its bases' out-of-line members); padding inside the header's storage goes, padding that runs past
  it shrinks and takes the new offset in its name. When the pointer types differ, `_pointer_casts` (Q5) casts
  reads to the view type and stores to the header type.
- `_void_member_casts` (Q5): a member the header types void* (m_gameObject) that the view typed TYPE* is read
  as `((TYPE*)m_gameObject)`; stores, address-of and declarations are left alone.
- `_member_view`: the bare-name rename covers out-of-line members of classes derived from the view too; when
  another class of the file has a member of the same name, accesses are still renamed through identifiers the
  file declares as `CLS*` (bsbifunc_makenoise's `filter->m_object` -> `filter->m_script`).

Result: 18 units with their own view, **8 moved** (AIFilter_player_update, AIFilter_soldier_update,
AIFilter_tank_update, AIPlayerDoodad, AISoldierDoodad, AITankDoodad, bsbifunc_makenoise, bsbifunc_makenoise_bi):
18 -> 10. Left:
- AIFilter_player, AIFilter_tank_dtor, AIFilter_soldier_dtor, AIFilter_caifilterobject_dtor: fragments of
  AIFilter.cpp. The original's ~CAIFilterObject is out of line (global, 0x8005be5c) yet inlined into the derived
  destructors, i.e. defined earlier in the same file; on the header these units call it instead. Needs the
  destructor's definition in each fragment (with its symbol discarded), not a converter.
- AIFilter_queries, AIFilter_soldier_movetarget: their views have no virtuals; on the header the derived
  classes become polymorphic and the units emit their implicit destructors and SetMoveTarget (function set).
- bsbifunc_choosetarget, bsbifunc_mmg: the views return int from ChooseTarget/ChooseMMGPoint (the header: void*,
  itself inferred) and store it in an int: a pointer-to-int cast, not covered by Q5 (question queued).
- bsbifunc_corpse: `SetTargetMode(0)` with an int; the header's parameter is the mangled enum
  aifilter_target_mode: an int-to-enum cast (question queued).
- bsbifunc_movewalk: a second view of the filter (CAIFilterView) in the same file.

### Chains onto CVector3 -> CMatrix -> ISceneNode -> CPlayerObject, and a Q5 compile-fix loop (2026-12-06, hA3)

CPlayerObject's no_compile units mostly stop on their own CVector3/CMatrix/ISceneNode view (CPlayerObject.h
includes those headers). Re-trying the base headers on them first, now that earlier moves have landed:
- CVector3: **6 moved** (collision, player_health, player_mmg, player_respawn, player_weapon_object_init,
  soundschedule). Still lost on CVector3: player_begincrouch, sound (.text), player_vec_sub (function set).
- CMatrix: **2 moved** (player_mmg, player_weapon_object_init).
- ISceneNode: **3 moved** (player_respawn, soundschedule, player_weapon_object_init); collision and
  player_health stop on code-level differences (GetWorldBoundingVolume result as int; SetCollisionId).
- CPlayerObject: **5 moved** (soundschedule, player_setweaponenable, player_weapon_object_head,
  UserInterface_drawcompass, UserInterface_update).

try_header.py `_q5_fix` (in attempt()): while the moved source stops on "illegal implicit conversion from
'X *' to 'Y *'" (two class pointer types) at a line `T* v = EXPR;` or `v = EXPR;` of the unit itself, EXPR
becomes `(Y*)(EXPR)` and the unit is compiled again (up to 12 times); the verification decides as always.
Conversions from int, arrays or into a header line are left alone.
Worktree runs need scratch/game linked in (22 units list it as an include directory).

## CWeapon (2026-12-06, agent hB, port-first item 1)

`include/game/CWeapon.h` (on CStaticObject.h + BSGO_Dummy.h): __vt__7CWeapon is CStaticObject's 87 slots with the
destructor, BeginUpdate, Draw, GetPosition, Init and AsWeaponObject overridden; GetPosition/Init/AsWeaponObject
inline (weapon.cpp's weak copies), the rest out of line (weapon.cpp). Data from +0x280 as weapon.cpp names it,
except two that hid CStaticObject's members: +0x2b0 `m_weaponPosition` (CStaticObject has m_position at +0x120)
and +0x2d0 `m_weaponSpeedScale` (CStaticObject's m_speedScale is +0x80). `m_properties` is a
`WeaponProperties_struct*` (Init's parameter type; files keep their own view of that struct). The script object at
+0x2d8 is a BSGO_Dummy; 0x2fc bytes.
`include/game/BSGO_Dummy.h` (new, on BSGO_Basic.h): GetSceneNode/GetProximityData overridden inline (objcreate's
weak copies), `ISceneNode* m_sceneNode` (+0x10, CWeapon::Init points it at the weapon) and `unsigned char
m_proximity[4]` (+0x14; Init zeroes four words from there, so the record may be longer: CWeapon keeps
m_unknown2f0..2f8 after it).
`EWeaponTypes` is defined under `GAME_EWEAPONTYPES` in CWeapon.h and CPlayerObject.h (units include both).

try_header.py `_cweapon_view`: `_offset_names` with CStaticObject's names below +0x280 and CWeapon's above (incl.
the +0x2c0 one-bit flags), `_virtual_names` for views without a base, and the header's pointer members
(`CWEAPON_PTRS`: m_properties, m_muzzleFlash, m_owner): a view type the file defines takes the real name
(WeaponPropertiesView -> WeaponProperties_struct, as `_result_types`), else reads are cast (Q5).
Result (23 of the 41 units with their own view tried: those without their own CStaticObject/IMovingSceneNode/
ISceneNode/CVector3/CMatrix/CSoldierObject-chain conflicts): 16 kept, 1 lost (relabelled by move_header), 6
no_compile; **17 moved**: AIFilter_soldier_dtor, ShellMenu_levels, ShellMenu_stats, Soldier_object,
Soldier_object_bone, UserInterface_bulletstats, bsbifunc_ammo, _death, _events, _givegrenade, _melee, _playerammo,
player_respawn, player_weapon_donereload, player_weapon_draw, player_weapon_object_init, player_weapon_selectable.

### Full re-runs of the base headers with the Q5 loop (2026-12-06, hA3)

Full try_header + move_header passes, in include order, on the tree after the moves above:
- CVector3: 10 kept, **10 moved** (AIFilter_tank_update, AIObject, cdbobject_fastvec_push, cdbobject_line, line,
  particlesystem_property, static_obj_pathbegin, static_obj_scale, static_obj_setlight, static_obj_setpos);
  37 no_compile, 31 lost remain.
- CMatrix: **3 moved** (particlesystem_property, static_obj_scale, static_obj_setlight); 42 no_compile.
- ISceneNode: **2 moved** (bsbifunc_aistatus, static_obj_setlight); 36 no_compile, 15 lost.
- IMovingSceneNode (10 no_compile, 3 lost), CStaticObject (28/7), CPlayerObject (47/5): nothing new.

## CAnimObject and CSoldierObject (2026-12-06, agent hB)

`include/game/CAnimObject.h` (on IMovingSceneNode.h, CQuaternion.h, CLightVolumeManager.h, DwiContainers.h):
__vt__11CAnimObject is IMovingSceneNode's 71 slots and 9 more (Init .. DetachFloatingBone), declared in
anim_obj.cpp's order. Inline as the original's weak copies: the empty overrides, both AsAnimObject, the
attach/detach defaults (anim_obj.cpp), GetScriptObject (bsbifunc_anim), SetCollisionId (bsbifunc_attach),
SetScript (objcreate_setscript_anim), GetWorldLinearVelocity (AIFilter_animobj_velocity). Data members are
anim_obj.cpp's (one name per offset where it has a union), 0x30e0 bytes (Soldier_object_ctor's view; anim_obj.cpp
pads its own view to 0x3fc0, which overlaps CSoldierObject's members). The CAnimSkinned at +0x30 is kept as its
byte range up to +0xf40 (`m_skinned[3856]`, no CAnimSkinned header; only anim_obj.cpp calls into it).
`include/game/CSoldierObject.h` (on CAnimObject.h + CVolSphere.h): __vt__14CSoldierObject (CAnimObject's 80 slots +
InitAI); AsSoldierObject and GetAIDoodad inline (weak in the original), SetMood declared only (weak, 0xc94 bytes,
placed by its fragment). Data from +0x30e0 to 0x44b0 as the matched views most often name it; the member objects
without a header are byte ranges: CAISoldierDoodad (+0x30e0, 0x54), CAnimMorph m_head (+0x3170, to the aim matrix
at +0x3f60), CCharacterShadow (+0x43d0, 0x64: m_self at +0x4434 is named by two views, so the shadow ends there;
Soldier_object_ctor's view gives it 0x70), CJawController (+0x4440, 0x40).
try_header.py: `_canim_view(cls)` (`_offset_names` over OFFSET_NAMES generated from the two headers, plus
`_virtual_names` for views without a base); PROVIDES CSoldierObject: its CAnimObject view and EMoodType.

Result: CAnimObject 29 units with their own view: 5 kept, 7 lost, 17 no_compile; **5 moved** (AIFilter_soldier_movetarget,
Soldier_object_ctor, animated, bsbifunc_ai, bsbifunc_ground). CSoldierObject 40: 10 kept, 4 lost, 26 no_compile;
**10 moved** (AIFilter_soldier_movetarget, bsbifunc_floatingbone, _ground, _melee, _playercoll, _random, _soundbank,
_vibration, player_fov, soundschedule).
Not moved: objcreate_setscript_anim and AIFilter_animobj_velocity (they exist to place a weak copy that is now
inline: the moved unit emits nothing; same as the CStaticMesh/CSprite placing fragments); animintf, bsbifunc_attach,
bsbifunc_collision (weak duplicates move_header can't pair), player_weapon_object_head and Soldier_object_ctor on
CSoldierObject (dependencies), bsbifunc_mood (pool), bsbifunc_obstacle (function set), Soldier_object_draw (.text).
no_compile mostly: their own CVector3/CMatrix/ISceneNode/IVolume/CPlayerObject views, members inside the opaque
member objects (m_aiFilter in the doodad, m_headMaterial in the head, the jaw's mouth fields), anim_obj.cpp's view
names (m_drawer/m_drawData unions).

### CJawController, result types, vector components (2026-12-06, hB)

- `include/game/CJawController.h` (new): no table; constructor, SetMotionType(EJawType), Update(int) out of line
  (jaw_controller.cpp); jaw_controller.cpp's sixteen words (0x40 bytes). CSoldierObject.h now holds
  `CJawController m_jaw` (+0x4440) instead of the byte range. 6 units with their own view: **5 moved**
  (jaw_controller, Soldier_object_ctor, Soldier_object_cleanup, bsbifunc_jaw, bsbifunc_mood); animplayer lost (.text).
  bsbifunc_jaw then moved onto CSoldierObject.h too (m_jaw.SetMotionType).
- Result types from the defining fragments: CSoldierObject's AttachObject, GetAttachPointMatrix, AddWeapon,
  AttachMesh, AttachObjectToFloatingBone, EjectHelmet, FireMMG, FireWeapon return bool, DetachObject
  CStaticMesh*, SetFaceAnimationState int; CAnimObject's three attach defaults follow (an override can't change
  them; their weak bodies return 0 either way). The 13 units already on the two headers re-verified.
- try_header.py `_vector_parts` (CAnimObject, CSoldierObject, CWeapon): a view's float/int scalars at +0/+4/+8 of a
  header CVector3 member are renamed to its components (`m_impulseX` -> `m_velocity.x`). No new moves from it yet
  (Soldier_object and Soldier_object_bone then stop on a view-only GetEmitterTable accessor).
- Left on CWeapon (24 units with their own view): all no_compile: their own CVector3/CMatrix/ISceneNode/
  IMovingSceneNode/CStaticObject/BSGO_Basic/IVolume views (conflict with the headers CWeapon.h includes), view-only
  inline accessors (bsbifunc_reload ClearReloading, player_weapon_drawenabled CanAddAmo/GetType: policy question),
  weaponfactory (+0x24 used as a CWeapon* free-list link; CStaticObject.h has `int data24`), player_crouch (a
  m_dumpInfo at +0x30e4: a soldier field read through a CWeapon view).

## CMSHMatBin and the staticmesh.cpp merge (2026-12-06, agent hC, port-first item 1/4)

The fragments disagreed on the bin bases; the original settles them: `__dt__10CMSHMatBin` calls
`__dt__11MSHMaterial` (which calls `__dt__10CRenderBin`) and `__dt__13CMshSimpleBin` reaches
`__dt__15CUcodeRenderBin`, so CMSHMatBin : MSHMaterial : CRenderBin and CMshSimpleBin : CUcodeRenderBin
(the CRenderBin-derived views of staticmesh_draw/_render/_simplebin were reduced views).
A header-only move of the bin units can't verify: on a shared header the unit defining the key
function (Render/Link, Init/IsUsed/Link) compiles the class's global table, which no fragment owns.
So the file was merged whole instead (see research/notes/unowned-data.md), and the classes got
`include/game/CMSHMatBin.h` (MSHMaterial, CMSHMatBin; 0x70 bytes; GX objects typed when the SDK's
GXStruct.h is in, else word arrays; shape and chunk queue as GAME_PTR32 since the record lives in the
mesh file). CMshSimpleBin stays in staticmesh.cpp (only that file uses it). `StaticMeshFile.h`:
MSHChunk gets `next` (+0x10, the material's draw queue), MSHNode `chunkCount` (+4) and, where
CVector3.h is included, the box (axis0-2, center), flags and the declared weak copy constructor.
The 15 staticmesh units' own CStaticMesh/CStaticAnimMesh/CRenderBin/CMatrix/CVector3 views are gone
with them (CStaticMesh views: 8 -> 5 units; the merged unit uses CStaticMesh.h, CRenderBin.h,
CUcodeRenderBin.h, CVector3.h, CMatrix.h, CPlane.h, StaticMeshFile.h, ShapeFile.h). Still local
views in it: the camera (slot 0x40 GetPosition, near/far, frustum at +0x150), CDrawContext, the
DMA tag/packet, light volume, dynamic light, fog, g_config.

### CVector3: views with their own member spellings (2026-12-06, agent hA4, run 2)

try_header.py `_cvector3_view` (CVector3 views that reach the fields through their own members) and three
general fixes:
- PROVIDES gains `CVector3Base` (7 views defined their own; for every class whose header includes CVector3.h),
  and CVector3 is an EARLY_INCLUDE class (AIObject_visionseek uses CVector3Pair in a class above its vector view).
- An anonymous `union { double pair[2]; float v[4]; }`: `a.v[i]` -> `a.x`..`a.w`, `a.v[k]` -> `(&a.x)[k]`,
  `a.pair[i]` -> `((double*)&a.x)[i]` (Q5 pointer cast). A `VECTOR3VIEW v` member: `a.v.x` -> `a.x`.
- A `CVector3Data d` used as a value: `a.d` -> `a` where the view converted it back with a
  `CVector3(const CVector3Data&)` constructor (now the copy constructor), else `*(CVector3Data*)&a.x`.
- `#define GAME_CVECTOR3_H` (7 views guarded the header out) is dropped; a view `Negate(v)` with
  SetNegative's body calls SetNegative; the file's `operator*(float, const CVector3&)` is dropped where it has
  the header's body; forward declarations of CVector3Pair/Data/Base are dropped; `std::sqrtf` -> `sqrtf` once
  the file's `namespace std` sqrtf is removed.
**11 moved** (move_header, relabelled where needed): AIObject_visionseek, animplayer, box_setters,
capsule_create, hierobject, player_commit, player_updateai, shadow, static_obj_type, weapon, world_volume.
Then CMatrix: **3 moved** (capsule_create, player_commit, player_updateai). player_commit stops on ISceneNode
(its view puts IMovingSceneNode's SetPosition/SetTMLocalToWorld in ISceneNode's slots), player_updateai on
CPlayerObject (needs CSoldierObject complete for m_soldier->SetPosition, and CLine3).

## CPlayerWeaponObject (2026-12-06, agent hB)

`include/game/CPlayerWeaponObject.h` (on CAnimObject.h): __vt__19CPlayerWeaponObject is CAnimObject's 80 slots (no new
ones) with the destructor, Destroy, BeginUpdate, AttemptUpdate, CommitUpdate, Draw, IsVisible, IsDrawEnabled,
GetScriptObject, both AsPlayerWeaponObject and Init() overridden; GetScriptObject (returns 0), AsPlayerWeaponObject
and Init() (`CAnimObject::Init()`) inline as player_weapon_object_head's weak copies; the rest out of line, result
types from the player_weapon*.cpp fragments. IsVisible is declared first, as player_weapon_object.cpp's view does.
Data from +0x30e0 (player, weapon, three sprites, offset/rotation/scale/flash vectors, the fire matrix, zoom and
flash values, the weapon name, the flag bits at +0x31d2, the sleeve texture), named as most views name them; 0x31e0
bytes. EWeaponShootType is now guarded (`GAME_EWEAPONSHOOTTYPE`) in CWeapon.h too.
try_header.py: `_canim_view("CPlayerWeaponObject")` with its OFFSET_NAMES/OFFSET_BITS/VECTOR_MEMBERS; PROVIDES its
CAnimObject view and the two weapon enums.
Result: 27 units with their own view: 11 kept, 2 lost, 14 no_compile; **11 moved** (UserInterface_draw, bsbifunc_ammo,
_cheats, _playerammo, player_death, player_dtor, player_mmg, player_switchweapon, player_weapon_donereload,
player_weapon_drawenabled, player_weapon_object_update): 27 -> 16. Not moved: animintf (weak duplicates),
player_weapon_selectable (linked sections); no_compile: own CVector3/CMatrix/ISceneNode/CAnimObject-chain views
(Moh2, AnimObjFactory, player_weapon, player_init, player_ctor, player_health, player_respawn, player_commit,
player_beginupdate, player_draw, player_weapon_draw, player_weapon_object_init), player_weapon_object_head (places the
weak copies), player_weapon_object (its view's members by other names inside CAnimObject).

## CBullet (2026-12-06, agent hB)

`include/game/CBullet.h` (on IMovingSceneNode.h): __vt__7CBullet is IMovingSceneNode's 71 slots and 11 more (Init,
Shutdown, GetUp, GetDamage, GetScriptBulletType, GetFiredBy, AsThrown, AsProjectile, GetVelocity, SetExclusionPair,
Penetrate) in bullet.cpp's order. 18 members are weak copies in the original and inline here, bodies as their
placing fragments have them (bullet.cpp, bsbifunc_debug, anim_obj.cpp, Soldier_object_attach, hearingvolume); the
destructor, Draw, Init, Shutdown and the constructor are out of line (bullet.cpp). Data: bullet.cpp's data24/data28/
data90/data94 (the constructor sets -1, 0, 0.0, FLT_MAX), m_position (+0x30) and m_prevPosition (+0x40) as other
views name them, the CMatrix m_tm (+0x50). 0x98 bytes of members, 0xa0 with the matrix's 16-byte alignment
(thrownbullet's view names +0x90/+0x94 as its own members: they are CBullet's, set by its constructor).
Alignment note for the other headers: CStaticObject has CMatrix members, so sizeof(CWeapon) is 0x300 (0x2fc of
members); CAnimObject 0x30e0, CSoldierObject 0x44b0 and CPlayerWeaponObject 0x31e0 are already multiples of 16.
Result: 19 units with their own view: 10 lost, 9 no_compile; move_header (weak duplicates listed) **6 moved**:
Tank_object, anim_obj, animplayer, collisionvolume, explosion_dtor, thrown_obj (19 -> 13). Not moved: bullet
(linked functions), bsbifunc_debug (function set), hearingvolume (stripped labels), static_obj_setlight (.text);
no_compile: own CVector3/CMatrix/ISceneNode views (world_object, sound, Soldier_object_attach, player_bullet,
scene_fast, scene_update), weapon (its own CStaticObject/IVolume chain), projectilebullet and thrownbullet (derived
views laid out on their own shorter CBullet).
Second pass (hA4): a view `void Normalize()` with Unitize's body (`x *= 1.0f / length` three times after
`sqrtf(LengthSq())` or `Length()`) calls the header's Unitize. **3 more moved** onto CVector3.h: player_weapon,
sound (both by the Unitize rule), bsbifunc_setobjinfo (its 12-byte vector view sat in an AI-object view at +0x150;
on the 16-byte header the pad after it is 4 bytes shorter, unknown15c[1493] -> unknown160[1489], with `w` added
to the own view first so the unit still verified before the move); then player_weapon and sound onto CMatrix.h.
What is left on CVector3 (57 -> 54 own views): the no_compile need methods or constructors the header lacks
(Lerp, LengthSq2, Zero, Add(fff), Dot(fff), IsZero, operator[]; conversions from TriggerPositionView, float[3],
CDBVector, CVector3Pair), the lost are code-level: views without any constructor (variant A group of
cvector3-header-variants.md: capsule_dispatch/_dispatch2 save one FPR fewer on the header), TibText's (fff)
constructor stores z, y, x, and own copy forms.

## CVolBox (2026-12-06, agent hB)

`include/game/CVolBox.h` (on IVolume.h, as CVolSphere.h): __vt__7CVolBox (destructor, Create, TransformedCopy, the
13 IVolume TestCollision overrides, TestVisibility, GetExtents, the CCSGVolume TestCollision); those and the
size/basis/centre setters, GetWidth/GetDepth and operator= out of line (box_*.cpp); the empty constructor inline
(compartment_volbox's weak copy); EndianSwap declared only (weak, placed by AnimObjFactory with its file-private
swap helpers); the views' inline operator new (DWI_alloc flags 1024, as CSprite.h). Data as most of the 43 views
name it: m_halfWidth/m_halfDepth/m_halfHeight (+4/+8/+0xc), CVector3 m_basis[3] (+0x10), m_center (+0x40);
0x50 bytes.
try_header.py: `_canim_view("CVolBox")`; PROVIDES the file's IVolume view (most box files keep their own; IVolume.h
comes with CVolBox.h).
Result: 43 units with their own view; first pass 9 kept, 3 lost, 31 no_compile (own IVolume views); with IVolume
provided 11 kept, 13 lost, 19 no_compile; **11 moved** (Soldier_object_bounds, Soldier_object_cleanup, animplayer,
box_pointdist, box_setters, cdbgeom, cdbgeom_fiber, player_dtor, player_respawn, static_obj_type, thrown_obj; 43 ->
32; those that had their own IVolume view are on IVolume.h now too). Not moved: lost on function set / allocated output / pools (the IVolume weak copies these files place: box_dtor,
cdbgeom_volbox_ctor, cdbobject_leaf, compartment_intersect, compartment_nodeshadows, fiber, hierobject,
particlesystem_visible, player_ctor, shadow, sphere), .text (AnimObjFactory, cdbobject_intersect); no_compile: views
spelling the half extents as an array (`m_half[3]`, `m_values[3]`), own CVector3/CMatrix views, box_create and
box_dispatch* (members the header names differently inside their own IVolume view).

### ISceneNode list links typed; incomplete-class includes (2026-12-06, hA4)

- ISceneNode.h: `int data04, data08` become `ISceneNode* m_scenePrev, m_sceneNext` (the scene's list of every node,
  CScene m_head/m_tail; the views call them m_link4/m_link8, m_prev/m_next or m_scenePrev/m_sceneNext; CStaticObject
  already has m_prev/m_next at +0x28 for its own list, hence the scene prefix). Three units on the header that
  cleared them by name follow (bullet, decal_reset, hearingvolume: `m_sceneNext = 0; m_scenePrev = 0;`).
  try_header: ISceneNode views go through `_offset_names` (OFFSET_NAMES["ISceneNode"]). **1 moved**: scene_query.
  The other scene files now compile but lose: scene_cmppairs/scene_update ("file duplicate lacks one original
  copy": weak copies), scene_visit (pool item size), particlesystem_reset/_beginupdate (derived members 0x18 later:
  their ISceneNode view is shorter and the derived view has no pad), scene_rmextents (m_node/m_max: extents record),
  scene_now/scene_draw (CStaticObject/CScene list fields m_animTail->m_sceneNext, m_nextVisible).
- try_header `_incomplete_fix` (with `_q5_fix` in attempt()): when the moved source stops on "illegal use of
  incomplete struct/union/class 'X'" and include/game/X.h exists, X.h is included after the class's header and
  the unit compiled again. **1 moved** onto CPlayerObject.h: player_lightvolume (with CPlayerWeaponObject.h).

## CCDBObject, and move_header repeating its fixes (2026-12-06, agent hB)

`include/game/CCDBObject.h` (on IVolume.h + DwiContainers.h): __vt__10CCDBObject (IVolume's table with the destructor,
the 13 IVolume tests, GetExtents and the CCSGVolume test overridden; Create, TransformedCopy, TestVisibility stay
IVolume's). The CCDBObject/CWorldVolume/CVector3/CPlane/CTriangle tests are weak copies returning false (inline, as
cdbobject.cpp places them); the rest out of line (cdbobject*.cpp); the two node-test member templates declared only
(their instances are weak, defined in cdbobject_trigroups/cdbobject_leaf; result int). Data: `CDB* m_db` (+4),
`CVector3 m_min` (+8), `m_max` (+0x18); 0x28 bytes. try_header: `_canim_view("CCDBObject")`, PROVIDES the file's
IVolume view; CCDBObject and CVolBox now use EARLY_INCLUDE (classes the file derives from its IVolume view before
the class's own view need IVolume.h there: 11 more CCDBObject and 4 more CVolBox units then compile).
Result: 27 units with their own view: 2 kept, 14 lost, 11 no_compile; **3 moved** (cdbobject_init, compartment_ctor,
compartment_reset; 27 -> 24). Most of the lost units emit IVolume.h's inline weak copies (Create, GetExtents, the
TestCollision defaults) with the table of their own volume class; the original placed those copies elsewhere.
move_header.py now repeats its fix steps (weak duplicates, strip_unused, weak_layout, relabel) up to three rounds,
since one fix exposes the next failure (stripped @N labels first, then the base class's weak copies as a function-set
difference). With it fiber/sphere/animated_volume get past the function set and stop on "Trimmed data cuts through a
compiler object" (the weak copies' data among the unit's own; not investigated further). CVolBox's 4 newly
compiling units (animated_volume, box_dispatch2, capsule_dispatch2, cdbgeom_volbox) stay lost the same ways.
- try_header: CMatrix is an EARLY_INCLUDE class (CoverPoint files use the vector pair cast above their matrix
  view); a file's `#define GAME_<CLASS>_H` guard is dropped for any class being moved (camera, thrownbullet,
  weapon had GAME_CMATRIX_H). **weapon moved onto CMatrix.h**; camera loses on dependencies (its views emitted
  __vt__10ISceneNode/__vt__16IMovingSceneNode; the header's CMatrix constructor calls InitClass), thrownbullet on
  .text.
- `_q5_fix` also casts a header's opaque byte-array member taken by address (`unsigned char (*)[N]`, e.g.
  `script = &player->m_scriptObject` into the file's BSGO_PlayerView*): same rule, a pointer cast that compiles
  away. **2 moved** onto CPlayerObject.h: objcreate_collvol, objcreate_german.
- particlesystem_reset, particlesystem_beginupdate **moved onto ISceneNode.h**: CParticleSystemManager : CRenderBin,
  ISceneNode, and the file's 0xc-byte ISceneNode view left the derived pad 0x18 too long (_derived_pads only handles
  a single base): the own view first gained `unknown0c[24]` and the pad shrank (unknown2c[36] -> unknown44[12];
  unknown2c[24] dropped), so the unit verified before the move.

### Rulings 9-11 applied (2026-12-06, hA4)

- Ruling 10: try_header `_enum_fix` (in attempt()'s fix loop): an int literal assigned to, or a lone literal/int
  variable passed where the header has an enum gets a cast to the enum (`m_collisionId = (EClsnId)25;`).
- Ruling 11: CPlayerObject.h gains GetTeam (m_team; name inferred from ShellMenu_levels), GetEyeHeight (the float
  at +0x1bc, the local capsule's radius inside the opaque m_localCapsule; name inferred from explosion_obstruct),
  IsNoExplosionPush (the m_noExplosionPush bit; name inferred from explosion_dtor), all inline.
- Ruling 9: bsbifunc_choosetarget stores ChooseTarget's void* in a `void* p` member of its BSValueView union,
  bsbifunc_mmg into `void* point` (it already copied it out as `*(int*)&point`); both own views first returned
  void* so the units verified before the move. No `(int)` cast was needed (no PC truncation hazard added).
Moved: CPlayerObject.h ShellMenu_levels, player_death, explosion_obstruct; CAIFilterObject.h bsbifunc_corpse,
bsbifunc_choosetarget, bsbifunc_mmg; ISceneNode.h player_health (weak copies listed by move_header).
Not yet: player_respawn (writes the +0x1bc float as m_value1bc; needs m_localCapsule typed as a CVolCapsule or a
setter), explosion_dtor (m_ui.AddHitDirection: m_ui is opaque), player_health on CPlayerObject.h (collision record
m_collisions), objcreate_thrown on CStaticObject.h (.text differs), collision (view-only GetAnimController).

## CCollision (2026-12-06, agent hB)

`include/game/CCollision.h`: no table; the constructors, destructor, operator=, ClearContacts, Test(float&),
SwapOrder and AddContact out of line (collision.cpp). Data as collision.cpp (the class's own file) names it, which
its Test supports: the two nodes (m_first/m_second), the bisected time at +8 (`m_time`; ten views call +0xc the
time, but Test bisects +8 and multiplies it by +0xc), `m_scale` (+0xc), the flags at +0x10 (bit 0 `m_scaleTime`,
26 views' `m_line`; bit 1 `m_single`; two bits `m_volume`), `m_result` (+0x14, as 16 views name it; collision.cpp's
data14), `SClsnContact* m_contacts` and `m_numContacts`. 0x20 bytes. SClsnContact stays collision.cpp's (forward
declared).
try_header.py `_ccollision_view`: `_offset_names` (incl. the two one-bit flags) and `_ptr_members` (generic form of
the CWeapon pointer step, table PTR_TYPES: a view's own pointee type takes the header's name, ContactView ->
SClsnContact, else reads are cast).
Result: 71 units with their own view: 61 kept, 1 lost, 9 no_compile; **61 moved** (71 -> 10). Not moved:
projectilebullet (function set); no_compile: collision (the definer: data14 and the friend layout), anim_obj,
animated_volume, fiber (renaming `m_line` also reaches CVolFiber's own m_line), Soldier_object_attach, scene_fast,
scene_query, static_obj_commit, static_obj_pathbegin (view-only GetOther/GetContact accessors, m_order spellings,
their own base views).

## CWeapon accessors (2026-12-06, agent hB, ruling 11)

CWeapon.h gains two view-only inlines (no symbol), commented "name inferred from <unit>": `GetType()` (returns
m_type; player_weapon_drawenabled) and `ClearReloading()` (clears the reloading bit; bsbifunc_reload).
bsbifunc_reload moved (CWeapon 24 -> 23). player_weapon_drawenabled still fails: it also needs CanAddAmo (a
view-only accessor whose body reads members through its own CStaticObject view).
- Ruling 11 applied to CVector3.h too (view-only inlines, each commented with the unit it is inferred from): Zero
  (player_transform), Dot(float, float, float) (proxtrig_point), IsZero (particlesystem_emit), Lerp (animmot),
  operator[] (box_pointdist, box_linedist). **6 moved** onto CVector3.h; then player_transform, particlesystem_emit,
  proxtrig_point onto CMatrix.h. Tried and left out (their units still lose): Add/Sub(float, float, float)
  (impact_dtor: a user default constructor alone breaks Visit, see cvector3-header-variants.md), LengthSq2
  (cdbgeom). box_pointdist/_linedist lose on CMatrix.h (dependencies); player_transform stops on CPlayerObject.h at
  its IVolume view's slot name (unknown010).
- CStaticObject.h: +0x24 `int data24` becomes `CStaticObject* m_link` (coordinator decision (a) from hB's report:
  weaponfactory chains its CWeapon pool through it, an int holding a pointer is a PC truncation hazard); no unit on
  the header named it; weaponfactory casts at its use when it moves onto CWeapon.h (hB).

## IVolume tests return int; the volume headers' lost units (2026-12-06, agent hB2, port-first item 1)

The "Trimmed data cuts through a compiler object" stops (fiber, sphere, animated_volume, shadow, player_ctor) were
not a weak_layout gap: the moved units' derived views declared `int TestCollision(...)` over IVolume.h's `bool`
ones, so CW made them new virtuals (fiber's __vt__9CVolFiber grew 80 -> 128 bytes) and the data then cut through.
The result type is int: PathNodeList_disable compares `sphere.TestCollision(*volume, ...) != 1` and does not verify
with a bool declaration (the full-width compare). 489 view declarations said int, 159 bool.
- IVolume.h, CVolBox.h, CVolSphere.h, CVolCapsule.h, CVolFiber.h, CCDBObject.h: every TestCollision returns int
  (weak copies `return 0`). TestVisibility stays bool (all 20 views). Rising Sun calls the type EClsnState;
  Frontline attests no enumerator names (ruling 10), so int.
- The 13 units with bool views (box_create, box_dispatch, box_dispatch2, box_dtor, box_testtriangle, capsule_create,
  cdbgeom, cdbgeom_fiber, cdbobject, cdbobject_ctor, cdbobject_dtor, light, volume_query_test) now say int; all
  60 units on or near the volume headers re-verified unchanged.
Then try_header + move_header per class, in include order:
- IVolume: 59 -> 35 own views; **24 moved** (AIFilter_collisiondist, AIFilter_linechecks, AIFilter_visit, anim_obj,
  animated_volume, box_ivolume, capsule_dispatch, capsule_dispatch2, cdbgeom_volbox, cdbobject_line,
  cdbobject_trigroups, collision, csg_volume, explosion_obstruct, fiber, impact_dtor, player_begincrouch,
  player_beginupdate, player_commit, scene_visit, sphere, weapon, world_object, world_volume).
- Then **24 more moves** of the derived classes: CVolBox (AnimObjFactory, capsule_dispatch2, sphere), CCDBObject
  21 -> 14 (animated_volume, capsule_dispatch, capsule_dispatch2, cdbobject_trigroups, fiber, player_begincrouch,
  player_beginupdate, player_commit, sphere), CVolSphere 23 -> 16 (anim_obj, capsule_dispatch, capsule_dispatch2,
  cdbgeom_volbox, cdbobject_trigroups, explosion_obstruct, fiber, impact_dtor), CVolCapsule (cdbgeom_volbox),
  CVolFiber 18 -> 15 (AIFilter_visit, animated_volume, cdbobject_line).
IVolume's 35 left stop on: "Unexpected allocated compiler output" (12: the weak copies' data in sections the unit
doesn't list), function set (6), data layout (5), dependencies (3), pools (2).

### Weak tables in a section of their own; unreferenced weak duplicates (2026-12-06, hB2)

- move_header.py `weak_layout`: a compiled data section the manifest doesn't list that holds only weak duplicates
  (IVolume's weak table in a unit with no .data of its own) goes into `stripped_sections`; the step also runs on
  "Unexpected allocated compiler output". A new step on "Unexpected compiler dependencies": the discarded weak
  copies' own calls (the IVolume destructor's `__dl__FPv`) are listed as externals at their original address.
- tools/project_build.py `validate_object`: a weak duplicate listed in externals (project_build's rule) may be
  unreferenced, since the table that referred to it is dead-stripped whole; any other unreferenced external still
  fails.
**9 moved** onto IVolume.h (PathNodeList_disable, box_create, box_dispatch2, bsbifunc_explosion, capsule_create,
capsule_plane, cdbobject_leaf, compartment_intersect, particlesystem_visible): 35 -> 26 own views; then CVolBox
(box_dispatch2, cdbobject_leaf; 29 -> 27), CCDBObject (capsule_plane, cdbobject_leaf; 14 -> 12), CVolFiber
(capsule_plane; 15 -> 14).
Left on IVolume (26): views with an inline derived destructor the original has out of line (box_line, box_sphere,
box_testtriangle, box_visibility, capsule_capsule, hierobject: function set; they need the derived header in the
same move), data layout (Tank_object's .sdata, explosion_dtor, hearingvolume, shadow, thrownbullet), pools (box_dtor,
projectilebullet), dependencies other than weak copies (compartment_nodeshadows, objcreate_collvol/_german/_swap),
cdbgeom_volbox_ctor/_line, light (stripped label), 6 no_compile.

## UserInterface, and CPlayerObject's m_ui typed (2026-12-06, agent hA5, port-first item 1)

- Decision (f) applied: objcreate_createplayer's trigger position is a plain three-float record converted with
  `CVector3(p.x, p.y, p.z)` (hA4's held patch): **moved onto CVector3.h, CMatrix.h and CPlayerObject.h**. The
  other six named units don't stay byte-identical with that call-site form: their own conversions are
  member-initialiser constructors (`x(v.x), y(v.y), z(v.z)`, or stores from a reference) that load x, y, z in order,
  while the header's float constructor evaluates its arguments first and loads them in another order
  (bsbifunc_dump, bsbifunc_mpprompt, cdbgeom_volbox_ctor, cdbobject_intersect, cdbobject_trigroups: register
  order of the loads). cdbobject_leaf verifies with the call-site form but loses on CVector3.h for another reason
  (its view is 16-aligned and its frames realign the stack; the header's CVector3 is 8-aligned). Still own views.
- `include/game/UserInterface.h`: the player's heads-up display, 0x824 bytes, not polymorphic; the 14 out-of-line
  members from their symbols (plus DrawFragCount, a draft) and the 13 statics. UserInterface.cpp, the defining file,
  had only placeholders, so field names are the other views' majority (renamed in UserInterface.cpp and
  UserInterface_init to the header's names first, each verified). +0x7a4 is a flag byte (the constructor's
  bitfields) and the hit timers are `float m_hits[4]` at +0x7a8 (hitstatus, update, init); AddHitDirection's view
  indexed a 5-float array from +0x7a4 and now writes `m_hits[direction - 1]` (same code). Ties: +0x7d0 m_nameFade
  (update called it m_weaponFade), +0x820 m_timeFade (update: m_messageTime); hitstatus's m_fade at +0x7c8 is
  m_healthFade. **17 moved** (try_header/move_header UserInterface): UserInterface, _bulletstats, _compass, _draw,
  _drawcompass, _hitdirection, _hitstatus, _init, _radar, _score, _update, _weaponname, bsbifunc_death,
  explosion_dtor, player_ctor, player_draw, player_dtor. Lost: impact_dtor, player_beginupdate, player_bullet,
  player_respawn, Moh2 (their own CPlayerObject views size m_ui as an empty class and pad after it; they go
  directly onto CPlayerObject.h instead).
- CPlayerObject.h: `UserInterface m_ui` (+0xa70..+0x1294) replaces the opaque m_ui[0x7c4] and five fields that
  were the interface's own: m_unknown1234 = m_ui.m_fadeIn (bsbifunc_attach), m_showUI = m_ui.m_letterBox
  (bsbifunc_soundbank, player_weapon_draw, pumhandler; UserInterface_draw's name), m_viewport1288 = m_ui.m_player,
  m_timeRemaining/m_timeFlash = m_ui.m_timeLeft/m_timeFade (no header user). try_header PROVIDES UserInterface for
  CPlayerObject. All 69 units that include either header verify.
- Not yet on CPlayerObject.h: bsbifunc_death and explosion_dtor emit CPlayerObject's inline GetScriptObject /
  GetRightward where the original has ISceneNode's weak copy at that place (their views derive CPlayerObject from
  ISceneNode without the override): the call's static type in the original is open (CScene::GetPlayer's result
  type is inferred). m_collisions typed as `dwi::fast_vec<CClsnInfo>` needs DwiContainers.h in CPlayerObject.h:
  every user verifies (three own placement-new definitions dropped, hierobject relabelled) except pumhandler, whose
  own dwi::list view compiles push_back differently from the header's (parked: scratch/port1/hA5/park/).

### CCollision: accessors (ruling 11), the definer and the last views (2026-12-06, hB2)

- CCollision.h gains two view-only inlines: `GetOther(const void* node)` (the node that isn't `node`; name inferred
  from static_obj_commit and static_obj_pathbegin) and `GetContact()` (m_contacts; name inferred from
  Soldier_object_attach). GetOther is written as a conditional expression: the views' `if` form numbers one more
  compiler label in every unit that includes the header (18 users then failed on their stripped @N labels); the
  conditional verifies in its users and shifts nothing.
- try_header `_lint_bits` renames bitfields of any width by start bit (was one-bit only); OFFSET_BITS["CCollision"]
  gains (0x10, 2) `m_volume` (scene_fast/scene_query call the two bits m_order).
- Hand-fixed try copies (the offset rename also reached other classes' members of the same name): scene_fast
  (`bullet->m_hitTime`), fiber (CVolFiber's own `m_line`), anim_obj (CClsnInfo's `m_object`). collision.cpp, the
  class's own file, now uses the header (its `data14` is the header's `m_result`).
**8 moved** (10 -> 2): Soldier_object_attach, static_obj_commit, static_obj_pathbegin, scene_query, scene_fast,
fiber, anim_obj, collision. Left: animated_volume (a view-only `AddContact(const SClsnContact&, int)` that needs
SClsnContact's members: collision.cpp's m_point/m_normal/m_depth/data24/data28 vs its m_separation/m_vector0/
m_vector1/m_index; SClsnContact has no shared header yet) and projectilebullet (function set).

### CPlayerObject row accessors; ISceneNode's extent entries named (2026-12-06, hA5)

- Ruling 11: CPlayerObject.h gains UpRow/ForwardRow/RightRow/PositionRow (m_tm's rows; names inferred from
  player_rows). **2 moved**: player_rows, player_move. CycleWeapon's result is bool (player_weapon.cpp, the defining
  file; the header had void). CurrentWeapon/CurrentPlayerWeapon are not added yet: CurrentWeapon reads
  CPlayerWeaponObject::m_weapon, so it needs a two-header inline (drafted, scratch/port1/hA5/park/), and its only
  users (player_weapon, player_draw) still stop on their own CWeapon/CPlayerWeaponObject/ISceneNode views.
- ISceneNode +0xc..+0x18: `void* m_extentMinX, m_extentMaxX, m_extentMinY, m_extentMaxY` (were int data0c..data18):
  the node's entries in CScene's two sorted extent lists. hA4's note of a clash at +0xc was a misread: scene_draw's
  m_nextVisible is at +0x28, a derived class's field after a 0x24-byte ISceneNode; the only real name at +0xc is
  scene_rmextents' `m_extentNodes[4]`, and the bound each holds is fixed by the units that write them (anim_obj,
  animplayer, collisionvolume, hierobject, world_object: min x, max x, min y, max y; hearingvolume's MinX..MaxY).
  Separate members rather than the array keep the inline constructor's member-initialiser form. Users renamed: those
  seven plus camera and static_obj_type (collisionvolume's Extent helper takes void*); scene_rmextents' own view
  takes the header's names (fields and SExtent's node/start) but stays: on the header its SExtent copies go through
  __copy (the header's SExtent has a user constructor). **1 moved** onto ISceneNode.h: bsbifunc_setobjinfo. All 150
  ISceneNode.h users verify.

### CVector3: a record-position constructor (2026-12-06, dB3, decision (i))

`CVector3(const float (&v)[3]) { x = v[0]; y = v[1]; z = v[2]; }` (view-only, inferred from bsbifunc_dump and
bsbifunc_mpprompt: they build vectors from a BPD record's `position`, and decision (f)'s `CVector3(p[0], p[1], p[2])`
reorders their loads). **2 moved**: bsbifunc_dump (its `Normalize` is the header's `Unitize`), bsbifunc_mpprompt.
All 288 CVector3.h users verify.

## CParticleSystem (2026-12-06, agent hB2, port-first item 1)

`include/game/CParticleSystem.h` (new, on CRenderBin.h; CVector3 complete before it): __vt__15CParticleSystem is
CRenderBin's five slots (destructor overridden) and 48 more in the table's order, DeActivate .. ValidateBoundingBox;
the 18 slots GetRenderType .. SetSeed are empty in the original (pure; names, parameters and result types from
CPropertyParticleSystem's definitions: unsigned char GetRenderType, int GetSeed, short GetEmmisionRate/Delay, float
lifetimes, bool GetFogEnable). Out of line: destructor, DeActivate, Terminate, GetTexture, UpdateSystem,
RenderSystem, UpdateBoundingBox, IsVisible and the statics (Create x2, Register x2, Reset, InitClass). The weak
copies (IsActive, IsEmitting, IsBoundingBoxValid, IsMoving, HasRotation, the empty setters, SetLocalToWorld,
SetSystemInitialVelocity, ValidateBoundingBox) are declared only: their placing fragments define them
`__declspec(weak)` (SetMood/EndianSwap precedent), so no includer emits copies. No constructor (inline in the
original, no symbol). Data from +0x20: m_boundsMin/m_boundsMax/m_localMin/m_localMax/m_center (CVector3),
m_cameraDistSq, `CParticleSystemTextureBin* m_textureBin` (+0x74; class named by its RTTI, forward declared),
m_activationTicks/m_deactivationTicks/m_emitTicks/m_ticks, the five flag bits and m_flags:3 (+0x88).
GetTexture's result: ShapeFile* (it returns the bin's word at +0x60, which particlesystem_register's bin view has
as `ShapeFile* m_shape` after its CTexture; SetTexture takes a ShapeFile*); particlesystem_texture still declares
CTexture* and doesn't move yet (with the type changed by hand it fails on linked sections).
try_header.py: `_cparticle_view` (`_canim_view` + `_ptr_members`), OFFSET_NAMES/OFFSET_BITS/VECTOR_MEMBERS/PTR_TYPES,
PROVIDES CRenderBin(+Data), EARLY_INCLUDE; new NEEDS_CVECTOR3: a file with no CVector3 of its own gets
`#include "game/CVector3.h"` before the header.
Result: 30 units with their own view -> **20 moved** (Moh2, Soldier_object_attach, Tank_object, animplayer,
bsbifunc_hier, hearingvolume, mainloop_game, objcreate_create, particlesystem, particlesystem_beginupdate,
particlesystem_moving, particlesystem_registerfn, particlesystem_reset, particlesystem_rotation,
particlesystem_visible, player_commit, player_weapon_object_init, propdat, thrownbullet, world_object); 11 left:
particlesystem_cparticlesystem_dtor (defines the key function: on the header it compiles the global table, which
no fragment owns; hC's CMSHMatBin finding), particlesystem_active (its own CVector3 view comes after the
include), bsbifunc_particle (view slot names unknown54..), particlesystem_create/_link/_register (CPropertyParticleSystem
and the texture-bin views), particlesystem_cpropertyparticlesystem_dtor/_cinstancedparticlesystem_dtor (file/weak
duplicates of the inline destructor), particlesystem_emit (function set), particlesystem_texture, projectilebullet.

## CAIDoodad and CAISoldierDoodad (2026-12-06, agent hB2)

`include/game/CAIDoodad.h` (new): __vt__9CAIDoodad (destructor, GetSceneNode, FireAtCurrentTarget,
FireMMGAtCurrentTarget); constructor, destructor and Init out of line (AIDoodad.cpp); the weak GetSceneNode and empty
Fire defaults declared only (AIDoodad.cpp and bsbifunc_obstacle.cpp place them `__declspec(weak)`). Data:
`CAIFilterObject* m_filter` (+4; most views' `filter`), `int unknown08, unknown0c` (AISoldierDoodad tests their
low bits; no name attested), AIDoodad.cpp's data10..data1c (the constructor points them at the four 12-byte stores
m_storage0..3 after them); 0x50 bytes.
`include/game/CAISoldierDoodad.h` (new, on CAIDoodad.h): its table's four overrides, Update/PreUpdate/CleanUp/
Init(CSoldierObject*) out of line (AISoldierDoodad.cpp), GetSceneNode declared only (weak); `CSoldierObject*
m_soldier` (+0x50), 0x54 bytes. AISoldierDoodad reads the filter as its CAIFilterSoldierObject through casts (Q5),
including the two `delete`s (`delete (CAIFilterSoldierObject*)m_filter`: same bytes, and the PC deletes the
complete type).
CSoldierObject.h: `CAISoldierDoodad m_doodad` (+0x30e0) replaces the 84-byte range; GetAIDoodad returns
&m_doodad. All 84 units on CSoldierObject/CPlayerObject/the doodad headers re-verified.
try_header.py: `_doodad_view` (`_canim_view` + `_ptr_members`), OFFSET_NAMES/PTR_TYPES for both (a real class such
as CAIFilterSoldierObject must not be in PTR_TYPES: `_ptr_members` renames the view's pointee type to it).
Result: CAIDoodad 23 units with their own view -> **18 moved** (AIDoodad, the definer, with `data04` -> m_filter by
hand; bsbifunc_ai, _aistatus, _astar, _choosetarget, _collision, _corpse, _corpsesearch, _cover, _coverleave,
_coverpoint, _coverstart, _dump, _mmg, _mpprompt, _obstacle, _waypointinfo; thrownbullet). CAISoldierDoodad 4 ->
**2 moved** (AISoldierDoodad, Soldier_object_cleanup); then CSoldierObject **1 more** (explosion_obstruct).
Left: AIPlayerDoodad, AITankDoodad (.text differs: their own CAIDoodad-derived views), bsbifunc_level (.text),
bsbifunc_movewalk (reads a view member through m_filter), Soldier_object_ctor and Soldier_object_bounds (.text).

## CCharacterShadow (2026-12-06, agent hB2)

`include/game/CCharacterShadow.h` (new, on CVolBox.h): __vt__16CCharacterShadow (destructor, Draw, IsDrawEnabled);
constructor, destructor, Draw, InitClass out of line (shadow.cpp); IsDrawEnabled declared only (shadow.cpp places it
weak); GetBox inline (compartment_nodeshadows places its weak copy). Data as shadow.cpp names it: `CVolBox m_box`
(+0x10), `bool m_drawEnabled` (+0x60), `ISceneNode* m_owner` (+0x64; shadow.cpp calls ISceneNode's
GetWorldBoundingVolume slot through its own owner view), m_value68, m_value6C; 0x70 bytes.
CSoldierObject.h: `CCharacterShadow m_shadow` (+0x43d0) replaces the 100-byte range and the three words after it
(m_self at +0x4434 was the shadow's owner; m_alpha its m_value68); 89 units on the soldier/player headers
re-verified. 7 units with their own view: **2 moved** (Soldier_object_ctor, anim_obj); left: shadow (its owner view
as a separate class: needs the cast form), compartment_intersect/compartment_nodeshadows (trimmed data cuts through
an object: the inline GetBox's data), Soldier_object_cleanup (.text), compartment_volbox (no_compile).

### ISceneNode: placeholder slots mapped, view result types (2026-12-06, hA5)

**6 moved** onto ISceneNode.h:
- objcreate_destroy: its derived views had placeholder slots counted from a one-slot ISceneNode. The destructable's
  view now only declares ISceneNode's GetLocalBoundingVolume/GetWorldBoundingVolume overrides (called with
  `(ISceneNode::EVolumeType)3`, ruling 10; declaring them keeps the base's inline copies out); the tank's view
  (a CTankObject: CleanUp is slot +0x164 of __vt__11CTankObject) has placeholders from +0xdc (__vt__10ISceneNode is
  0xdc bytes) to CleanUp.
- mainloop_game: CSkyBox's view put the base's list links in its own m_node04/m_node08 over an empty ISceneNode;
  ClearNodes clears m_sceneNext/m_scenePrev.
- bsbifunc_aim (ruling 9: GetScriptObject's BSObject* into a `void* p` member of its value union, no int cast),
  bsbifunc_asweapon (BSObject* result, Q5 cast to its script-object view for `user`), bsbifunc_targetsearch (its
  sqrtf, identical to msl_sqrtf.h, now included from there).
- scene_draw: the visible-light list is CScene's `CLight* m_lightHead` linked through +0x28 (light.cpp's data28,
  past the 0x24-byte base), not an ISceneNode field: the unit gets a layout-only CLight view with m_nextVisible.

### CAIPlayerDoodad, and CPlayerObject's m_doodad typed (2026-12-06, hA5)

`include/game/CAIPlayerDoodad.h` on hB2's CAIDoodad.h (as CAISoldierDoodad.h): __vt__15CAIPlayerDoodad has
CAIDoodad's slots with the destructor and GetSceneNode overridden; `CPlayerObject* m_player` at +0x50 (0x54 bytes).
The base's m_filter is the player's CAIFilterPlayerObject: AIPlayerDoodad.cpp casts at its uses (Q5).
try_header: OFFSET_NAMES/PTR_TYPES/PROVIDES/_doodad_view for CAIPlayerDoodad; CPlayerObject PROVIDES CAIDoodad and
CAIPlayerDoodad. CPlayerObject.h: `CAIPlayerDoodad m_doodad` (+0x24; was unsigned char[0x54]), GetAIDoodad returns
`&m_doodad` (same code); all 64 users verify. **Moved**: AIPlayerDoodad, player_beginupdate (CAIPlayerDoodad.h),
player_init, Pause (CPlayerObject.h; Pause tests the +0x396 low bit as `m_flag396_01`, same code). bsbifunc_level
still emits no CPlayerObject::GetAIDoodad copy where the original placed it (its call goes through ISceneNode*).

### CVolBox: half-extent arrays, accessors, placement new (2026-12-06, hB2)

- try_header `_volbox_half`: a CVolBox view whose first member is `float NAME[3]` (m_half, m_values, m_halfSize)
  has `NAME[0..2]` rewritten to m_halfWidth/m_halfDepth/m_halfHeight, other indices to `(&m_halfWidth)[i]` and the
  bare array to `&m_halfWidth` (Q5 pointer forms).
- CVolBox.h gains view-only inlines (ruling 11): `CVector3 GetAxis(int i) const` (m_basis[i]; box_line, box_sphere,
  box_testtriangle, box_visibility) and `CVector3 GetCenter() const` (m_center; cdbgeom_triangle_line,
  box_linedist), and the inline placement `operator new(unsigned long, void*)` (decision (b), CSprite.h precedent;
  the class operator new hid the global placement form objcreate_collvol/_german/_swap use). All 80 units on the
  volume/soldier/player headers re-verified.
**5 moved** (box_line, box_sphere, box_testtriangle, box_visibility, cdbgeom_triangle_line): CVolBox 27 -> 22,
IVolume 26 -> 22. Left on CVolBox: box_create (`m_vectors[4]`: basis and centre as one array), box_ivolume (the
basis as a CMatrix), box_linedist (Extent(i) accessor; two views disagree on its form), cdbobject_trigroups
(`m_basis.m_row[i]`), objcreate_* (function set: the file's own global placement new), the lost ones as before.
- Hand-fixed try copies: box_create (`m_vectors[0..2]` -> m_basis[i], `[3]` -> m_center) and cdbobject_trigroups
  (`box.m_basis.m_row[i]` -> `box.m_basis[i]`, row 3 -> m_center): **2 moved** onto CVolBox.h (22 -> 20).
- Sweep of the volume, bullet, anim, weapon and player-weapon headers after today's moves: **4 more moves**
  (box_sphere onto CVolSphere.h, scene_fast onto CBullet.h, player_weapon onto CAnimObject.h and CPlayerWeaponObject.h;
  player_health also moved onto CWeapon.h/CPlayerWeaponObject.h but conflicted with dB2's WeaponProperties.h move and was dropped: retry it).

## SClsnContact (2026-12-06, agent hB2)

`include/game/SClsnContact.h` (new; CVector3 complete before it): the empty constructor inline (its weak copy
__ct__12SClsnContactFv is placed near collision.cpp) and collision.cpp's inline operator= (every member but the
link). Members: `CVector3 m_normal` (+0), `CVector3 m_position` (+0x10), `float m_depth` (+0x20),
`union { const CDBTri* m_tri; int m_part; }` (+0x24), `const IVolume* m_object` (+0x28), `SClsnContact* m_next`
(+0x2c); 0x30 bytes, 16-byte aligned (15 views had `__attribute__((aligned(16)))`: without it the tests that
build a contact on the stack lose their stack-realignment code, 16 bytes). Names: collision.cpp calls +0 m_point and +0x10 m_normal but only copies them; hearingvolume
reflects about +0 and places a matrix at +0x10, so the usage names win there (exception to decision (c), the
definer's names being evidently swapped). +0x24 holds the CDB triangle for world hits (its info word's 11-bit
surface fields are what decal_reset/thrown_obj/world_object/player_health read through their SurfaceView casts),
the part index for animated volumes (hierobject, anim_obj: m_part), 0 for the other tests: hence the union.
try_header: OFFSET_NAMES values may be a tuple (a header union): a view name in the tuple is kept, any other takes
the first.
Result: 33 own views -> **23 moved** (animated_volume, with its part-index store as m_part by hand; collision, Soldier_object_attach, animplayer, capsule_plane,
cdbgeom_volbox_line, cdbobject_line, hearingvolume, player_health, static_obj_setlight, static_obj_type; then with the
alignment box_ivolume, box_line, box_sphere, box_testtriangle, capsule_capsule, capsule_dispatch, capsule_dispatch2,
cdbgeom, cdbgeom_sphere, cdbgeom_triangle_line, fiber, sphere); left: surface readers (decal_reset, thrown_obj,
world_object, impact_dtor: casts to their SurfaceView not automated), csg_volume (an int stored into
m_tri: their int-named views map to m_tri, should map to m_part), thrownbullet/static_obj_commit/anim_obj (own
spellings), player_bullet (m_tri read into an int event field).

### After decision (i): the rest of the record-position units (2026-12-06, hA5)

dB3 landed CVector3.h's `CVector3(const float (&)[3])` and moved bsbifunc_dump/bsbifunc_mpprompt onto it (e7621bd6).
With it: **cdbgeom_volbox_ctor** onto CVector3.h (its box record's basis rows and centre are float[3]);
**cdbobject_intersect, cdbobject_trigroups** onto CVector3.h, reading CDBFile.h's CDBVector (a plain three-float struct)
through a reference cast to `const float (&)[3]` at the use site (ruling 5's cast rule; same code; their views had a
CDBVector constructor). bsbifunc_dump and bsbifunc_mpprompt then **onto CMatrix.h**, bsbifunc_mpprompt **onto
ISceneNode.h** (bsbifunc_dump stops there on a dependency). cdbobject_leaf keeps its view (16-aligned; its frames
realign the stack). Decision (f)'s call-site form (`CVector3(p.x, p.y, p.z)`) fails for these units because the
float constructor schedules its argument loads differently from the views' member-by-member copies.
- SClsnContact surface readers (hB2): decal_reset, thrown_obj, impact_dtor read the triangle's surface fields through
  their own short/int bitfield views: `((SurfaceView*)contact->m_tri)->m_sound` (Q5 casts; the short-bitfield views
  load a halfword, so CDBFile.h's int-bitfield CDBTriTexIndex can't replace them byte-exactly). **3 moved** (10 -> 7).
  world_object: the offset rename also reaches its SurfaceView's own m_surface (fixed by hand) and then stops on
  `contact->m_object == node->m_data.GetCDBObject()` (const IVolume* vs its CCDBObject view).

### Where hB2 stopped (2026-12-06)

Own views left on hB/hB2's headers (counted by `^(class|struct) X` definitions in src): IVolume 22, CVolBox 20,
CCDBObject 12, CVolSphere 15, CVolCapsule 12, CVolFiber 14, CCollision 2, CParticleSystem 11, CAIDoodad 6,
SClsnContact 7, CCharacterShadow 5. Next, by expected yield: CAnimated (~0xcc4 bytes with the DM sub-objects; base of
CAnimSkinned and CAnimMorph, which CAnimObject.h/CSoldierObject.h still hold as byte ranges; Soldier_object and
Soldier_object_bone's "GetEmitterTable" is CAnimated's m_skeleton at CSoldierObject+0xce4), then CAnimSkinned/
CAnimMorph; CCollision's animated_volume (an inline AddContact(const SClsnContact&, int) once CCollision.h can include
SClsnContact.h); the try_header offset rename reaching other classes' members of the same name (hand-fixed in
scene_fast, fiber, anim_obj, world_object): a type-aware rename would save those hand fixes.

### player_transform onto CPlayerObject.h (2026-12-06, hA5)

Its placeholder volume view (`unknown010(void*, const CMatrix&)` at +0x10) is IVolume's TransformedCopy: the unit now
calls `m_worldVolume3->TransformedCopy(*m_localVolume3, m_tm)` on IVolume.h (same code) and the dead view is gone.
**1 moved.** Still not on CPlayerObject.h, by cause: m_collisions untyped (player_constrain, player_health:
DwiContainers.h in CPlayerObject.h breaks only pumhandler, whose own dwi::list push_back body differs from the
header's); m_localCapsule untyped (player_respawn, player_updateai: CVolCapsule.h/IVolume.h in CPlayerObject.h would
break the users that keep their own IVolume/CVolBox views: hierobject, objcreate_collvol, objcreate_german,
objcreate_volumes, player_bounds, explosion_obstruct, player_beginupdate's CLine3); the original's weak copy of an
ISceneNode inline where the header routes the call to CPlayerObject's override (bsbifunc_death, explosion_dtor,
player_bullet, player_weapon_object_init, bsbifunc_level); CurrentWeapon (player_weapon, player_draw: needs
CPlayerWeaponObject complete; a two-header inline is drafted in scratch/port1/hA5/park/); own CVector3/ISceneNode
views that lose at code level (Moh2, impact_dtor, player_begincrouch, player_commit, player_ctor, player_vec_sub,
scene_*, sound); attachobject (code differs once its flag setters write m_noExplosionPush/m_flag396_01).

### CAIFilterSoldierObject.h, SwitchWeapon, player_health (2026-12-06, hB3)

- Counts above corrected (hB2's wrap-up was off by one): CVolSphere 15, CAIDoodad 6.
- **player_health onto CWeapon.h and CPlayerWeaponObject.h** (the retry hB2 dropped on dB2's WeaponProperties.h
  conflict): its m_ammo/m_picked are the header's m_reserve/m_selectable. **1 unit, 2 views.**
- **New include/game/CAIFilterSoldierObject.h** (CAIFilterObject subclass, its vtable's seven slots; SetMoveTarget and
  GetLookDirection weak but declared only, their copies placed by AIFilter_soldier_movetarget). It adds **no data**:
  CAISoldierDoodad::Init's placement new passes sizeof 0x14, so AIFilter_soldier_ctor's 0x7d8-byte `m_storage` view
  was not the class's: the constructor now builds the AI object at `(char*)(this + 1)` (same code), the memory the
  owner reserves after the filter. **9 moved:** AIFilter_soldier_ctor, AIFilter_soldier_update,
  AIFilter_soldier_movetarget (its CAIFilterObject view gone: the owner is `(AIFilterOwnerView*)m_gameObject`; its
  CAIFilterTankObject view declares its destructor first so the tank's table isn't emitted), AISoldierDoodad,
  bsbifunc_givegrenade, bsbifunc_setobjinfo, objcreate_collvol, objcreate_german, player_weapon. Left:
  AIFilter_soldier_dtor (its own CAIFilterObject view with the inline base destructor: code-level).
- **CSoldierObject::SwitchWeapon** (decision (k)): the two views' `slot >> 7` and `slot / 128` turned out not to
  matter for bsbifunc_givegrenade (constant slots 3 and 0x83 fold either way), so one body (`/ 128`, as
  bsbifunc_setobjinfo needs) serves both. It needs CWeapon complete, so it is declared in the class and defined by a
  guarded block at the end of both CSoldierObject.h and CWeapon.h (whichever is included second; hA5's parked
  CurrentWeapon pattern). CSoldierObject.h now includes CAIFilterSoldierObject.h and WeaponProperties.h (the call to
  `((CAIFilterSoldierObject*)m_doodad.m_filter)->UpdateManualUpdateVars()` is the views' m_aiFilter at +0x30e4).
  **bsbifunc_givegrenade and bsbifunc_setobjinfo onto CSoldierObject.h** (setobjinfo also onto CWeapon.h; its
  CAIDoodad/holder views are CAIDoodad.h's m_filter and m_aiObject). objcreate_collvol/objcreate_german's
  SelectFirstWeapon is SwitchWeapon(0) folded, but they stay on their own CSoldierObject views (DwiContainers.h);
  player_weapon's SelectWeapon(index) stores the index unmasked and tests `hand & 1`: a different inline.

## Decision (n): weak copies through ISceneNode* (2026-12-06, agent hA6, port-first item 1)

Where the original emitted ISceneNode's inline virtual as a weak copy, the call's static type was ISceneNode: the
unit now calls through an upcast `((ISceneNode*)p)->F()` on CPlayerObject.h (same virtual call, same code; a
qualified `p->ISceneNode::F()` would be a direct call). **5 moved** onto CPlayerObject.h:
- bsbifunc_death (GetScriptObject on g_scene.GetPlayer(0)), explosion_dtor (the player's GetForward/GetRightward),
  player_bullet (HandleBulletCollision's own GetForward/GetRightward, through `(ISceneNode*)this`; m_interface ->
  m_ui, m_ignoreBullets is the header's m_dead), player_weapon_object_init (m_player's GetTMLocalToWorld and the
  camera's GetForward/GetPosition; its CCamera view's m_matrix80 is CCamera.h's m_worldToCamera; stripped labels
  relabelled).
- bsbifunc_level is the other way round: the image places a weak CPlayerObject::GetAIDoodad after
  BIFunc_ChangePlayersTeam, so that call's static type was CPlayerObject. The unit now calls
  `AsPlayerObject()->GetAIDoodad()` directly (the header's inline is emitted in place; the explicit
  `__declspec(weak)` definition is gone) and reads `m_filter` through its CAIFilterView (Q5 cast). Its old
  ISceneNode-cast call emitted a stripped ISceneNode::GetAIDoodad copy that nothing in the image attests; that
  weak_duplicates/externals entry is dropped.

### CPlayerObject m_collisions typed; dwi::list::insert (2026-12-06, hA6)

- CPlayerObject.h: `dwi::fast_vec<CClsnInfo> m_collisions` (+0x2a8; was a 0x18-byte range) with the nested
  `CClsnInfo { CVector3 m_normal; float m_depth; CAnimObject* m_object; }` (hA5's draft); the header now includes
  DwiContainers.h, so objcreate_collvol/_german/_volumes drop their own placement `operator new`, and hierobject,
  player_weapon_object_init and scene_dtor take relabelled stripped literals.
- pumhandler (hA5's blocker) is on DwiContainers.h now. Two differences, both settled on the header: (1) its
  weak list<QueuedSubtitle> range constructor links with all three iterators by value; buddy's list<BuddyInfo>
  instance verifies that way too, so `link_range`'s `last` is by value (was a const reference). (2) its appends
  compile as push_front's body at end(), not as push_back's: the header gains `insert(iterator, const T&)` (push_front's
  body; push_front is now `insert(begin(), value)`, buddy unchanged) and pumhandler calls
  `g_subtitle_queue.insert(g_subtitle_queue.end(), line)`.
- **2 moved** onto CPlayerObject.h: player_constrain (the contact's object is a CAnimObject: its vf20 is
  ConstrainVelocity; `m_onGround` is a `bool` bitfield, as this defining fragment's `&=` needs; no other header user
  reads it), player_health (OnCollision fills `CClsnInfo`; +0x390 takes this defining file's name m_highestContact
  over the placeholder m_value390, also in player_transform; `TriggerScriptEvent(162, (void*)sound, false)` as the
  other int-argument callers; it emits the header's weak CPlayerObject::GetScriptObject, listed in its
  weak_duplicates with objcreate_playerscript's address). All 119 users of CPlayerObject.h/DwiContainers.h verify.
- player_fastvec stays: it is only the weak `fast_vec<CClsnInfo>` destructor, and CW accepts neither an explicit
  instantiation of a destructor nor of the whole class (fast_vec::find needs CClsnInfo's operator==), so the
  header's inline destructor can't be emitted alone. Its view is an incomplete CPlayerObject plus fast_vec's layout.

### CCollision last views (2026-12-06, hB3)

- **CCollision: last 2 own views moved (0 left).** animated_volume: its view-only `AddContact(const SClsnContact&,
  int)` (copy of depth/normal/position with the part index) is a CCollision inline (ruling 11) defined by a guarded
  block at the end of both CCollision.h and SClsnContact.h (CCollision.h can't include SClsnContact.h: 32 of its 69
  users keep their own CVector3 views). projectilebullet: by hand (try_header's pointee rename turned its CVector3
  view into SClsnContact): m_nodeA/m_nodeB are m_first/m_second, and its `CVector3* m_normal` at +0x18 is the first
  contact's m_normal, read as `*(const CVector3*)collision.m_contacts` (Q5 cast; it keeps its own CVector3 view).

### CAnimated.h, DMRender.h, CAnimSkinned.h, CVector4.h (2026-12-06, hB3)

- **New include/game/CAnimated.h and DMRender.h.** CAnimated as animated.cpp (its own file) lays it out, with the
  anim library's AnimChannel_t (weak empty constructor: inline) and the DM records of the new DMRender.h, as their own files
  lay them out: DMRenderObject_T (dmrender.cpp, 0x260 bytes, the geometry state at +0x14: animated.cpp's separate
  m_render (20 bytes) + m_geometry views were its two halves, so `m_geometry.unknown13c` is `m_render.parts`),
  DMGeometryState_T (dmgeom.cpp), DMClusterObject_T (dmcluster.cpp: `matrices[2]`). The render record's CMatrix
  members make CAnimated 16-aligned, 0xcd0 bytes: consistent with CAnimSkinned's first own member at +0xcd0 and the
  holders' 16-aligned byte ranges (CAnimObject +0x30, 0xf10; CSoldierObject +0x3170, 0xdf0). +0xcb4 is m_skeleton
  (Soldier_object's "GetEmitterTable"). The six weak members are header inlines; animated.cpp's explicit weak
  definitions are gone (CW emits them with the table, same order). **2 moved:** animated, anim_callback_finish.
  Left (11): units whose CAnimSkinned/CAnimMorph or holder views pad an empty CAnimated base (Soldier_object_draw,
  player_weapon_draw: offsets shift), anim_obj (a stripped literal), animplayer (function set), and the field
  readers (animintf, anim_callback_init/_weapon: AnimObjHdr_t/AnimStInfo_t views; animskinned, animmorph; their
  CVector3/CMatrix views: AnimObjFactory, Soldier_object_cleanup).
- **New include/game/CAnimSkinned.h and CVector4.h; CAnimObject::m_skinned typed.** CAnimSkinned as animskinned.cpp
  (its own file) lays it out from +0xcd0 (its frame, whose first word the constructor sets to 80 and at which it points
  CAnimated's m_root; bone offsets, extraction flags/rotation/translation), 0xf10 bytes. Its constructor proves the
  DM render record's types: after the 16 AnimChannel_t it builds two matrices and two arrays of 3 and 4 with
  __ct__8CVector4Fv at +0xb18/+0xb48 (render +0xd8/+0x108), so DMRender.h has `CVector4 lights[3], colors[4]` (the
  colours then the ambient) and CVector4.h (four floats, weak empty constructor: inline) is new. AnimChannel_t's
  constructor is weak too (inline). CAnimated's +0xcc0/+0xcc1 are unsigned char (a bool adds a normalisation where
  CAnimSkinned copies the animation data's flag bit). CAnimSkinned::AsAnimSkinned is declared only (animskinned.cpp
  places its weak copy first). ExtractRotation/ExtractTranslation return int (CAnimated's; same code as
  animskinned's bool). **animskinned moved** (its weak duplicates now also AsAnimMorph, the CVector4 and AnimChannel_t
  constructors). CAnimObject.h's m_skinned byte range is now `CAnimSkinned m_skinned` (all 31 CAnimObject.h users
  verified; animated.cpp's CAnimSkinned view dropped). Soldier_object/Soldier_object_bone's "GetEmitterTable" is
  `m_skinned.m_skeleton`; they keep their own CSoldierObject views for now.
- **New include/game/CAnimMorph.h; CSoldierObject::m_head typed.** CAnimMorph has no members of its own in
  animmorph.cpp's view: its CAnimated view carries them past CAnimated's end, so they are the class's: the DM morph
  record at +0xcd0 (DMRender.h's DMMorphObject_T, as dmmorph.cpp lays it out: 64 weights, count, most active; 0x108
  bytes) and the weights-set flag at +0xde0; 0xdf0 bytes. **animmorph moved** (its frame list at +0xa34 is CAnimated's
  m_weightList, read as `(AnimMotFrameList_t*)m_weightList`; the frame source is m_root). CSoldierObject.h's m_head
  byte range is now `CAnimMorph m_head` (its 15 users verified). move_header.py fix: an extra weak copy the unit
  already lists as a file duplicate (animmorph's AsAnimMorph__10CAnimMorphFv) is no longer added as a weak duplicate.
- **animintf onto CAnimated.h** (its view had no table pointer: its fields renamed to the header's m_stateMachine,
  m_animObject, m_lipSyncLock, m_stateFlag). try_header PROVIDES: CAnimSkinned/CAnimMorph provide CAnimated and its
  records. Left on CAnimated/CAnimSkinned/CAnimMorph (10 views): anim_obj, animplayer, Soldier_object_draw,
  player_weapon_draw, Soldier_object_ctor, Soldier_object_cleanup (their own holder views: CAnimObject/CSoldierObject/
  CPlayerWeaponObject laid out over an empty CAnimated, so the typed base shifts them by 0xcd0 or 0xee0: they move
  with their holder class), anim_callback_init/_weapon (AnimObjHdr_t/AnimStInfo_t views, the skinned owner view),
  AnimObjFactory (own CVector3), animmorph_as (its weak AsAnimMorph copy).
### CPlayerObject's capsules typed; five units onto IVolume.h/CVolSphere.h (2026-12-06, hA6)

- CPlayerObject.h includes CVolCapsule.h: `CVolCapsule m_localCapsule` (+0x1b0) and `m_worldCapsule` (+0x200) (were
  0x50-byte ranges); GetEyeHeight returns `m_localCapsule.m_radius`. m_boxA/m_boxB stay byte ranges: with CVolBox.h's
  `CVector3 m_basis[3]` a `new (p) CVolBox` compiles an array construction (weak CVector3 ctor, extab cleanup) that the
  original's 76-byte AllocateBoxVolume doesn't have; three separate basis members (or box_ivolume's CMatrix) verify
  objcreate_volumes (left to hB3, who owns CVolBox.h; scratch/port1/hB3/notes.md).
- The units that include CPlayerObject.h and kept their own IVolume views, now on IVolume.h (with move_header's
  weak-duplicate steps; IVolume's RTTI record parked in .sdata and its name string's .sdata2 as a stripped section):
  objcreate_volumes (also CVolSphere.h), objcreate_collvol and objcreate_german (CVolSphere.h; `__dl__FPv`, the weak
  IVolume destructor's call, listed as an external), explosion_dtor (CVolSphere.h, which gains two view-only inline
  constructors, `CVolSphere()` and `CVolSphere(CVector3 center, float radius)`, from its CExplosion::m_sphere), and
  hierobject. hierobject's "CHierObjectBuffer" is `dwi::fast_vec<ISceneNode*>` plus 32 slots of storage: the original
  has the weak `__dt__Q23dwi23fast_vec<P10ISceneNode>Fv` (0x800da110), which the old config listed as a discarded
  `__dt__17CHierObjectBufferFv`; its setup is fast_vec::reserve(m_inline, 32), its ISceneNodeView is ISceneNode (the
  ConstrainVelocity call emits ISceneNode's weak copy, listed). The three keep their own CVolBox views.
  player_weapon_object_init relabelled. All 141 users of CPlayerObject.h/CVolSphere.h/IVolume.h/CVolCapsule.h verify.

### CPlayerObject::CurrentWeapon/CurrentPlayerWeapon (2026-12-06, hA6)

hA5's parked two-header inline: CPlayerObject.h declares `CurrentPlayerWeapon()` and `CurrentWeapon()` (names
inferred from player_weapon, ruling 11; their bodies are GetCurrentPlayerWeapon's/GetCurrentWeapon's), and both
bodies sit in a block guarded by GAME_CPLAYEROBJECT_CURRENTWEAPON at the end of CPlayerObject.h and of
CPlayerWeaponObject.h, so whichever of the two is included second defines them (CurrentWeapon reads
CPlayerWeaponObject::m_weapon). In-class bodies would renumber the stripped `@` labels of six units that include only
CPlayerObject.h (an inline body takes label numbers even when unused); outside the class, only units that include both
see them. **1 moved**: player_weapon. All 76 users of the two headers verify. player_draw stops on its own ISceneNode
view first.

### impact_dtor onto CVector3.h, ISceneNode.h and CPlayerObject.h (2026-12-06, hA6)

Its CVector3 view's `Add(float, float, float)`/`Sub(float, float, float)` go into CVector3.h as view-only inlines
(ruling 11; "not in the original's weak copies; impact_dtor's form"): written out at the call sites
(`origin.z += 0.75f`) the compiler folds the `+= 0.0f` components and the .sdata2 pool loses the original's order
(0.0f first), while as inline arguments they stay. All 293 CVector3.h users verify. Then ISceneNode.h and CPlayerObject.h
via move_header (relabelled; the camera through a Q5 cast to its CCameraView): **1 moved** through the whole chain.
Moh2 stays: its CVector3 view is 16-aligned without w (data layout), as cdbobject_leaf's.

### CSoldierObject and CVolBox moves, try_header fixes (2026-12-06, hB3)

- **With m_skinned/m_head typed, 3 more units onto CSoldierObject.h:** bsbifunc_asweapon, objcreate_destroy,
  player_transform. Still failing on CSoldierObject.h: Soldier_object/Soldier_object_bone (their GetEmitterTable is
  `m_skinned.m_skeleton`: the table's count/names are CharSkel_t's bonecount/bones, a bone's name its 16 leading
  bytes), bsbifunc_mood (pooled .sdata2), bsbifunc_obstacle (the original emits CSoldierObject::GetAIDoodad's weak
  copy here), animintf (weak TriggerScriptEvent).
- try_header.py: the pointee-type rename (a view member typed as its own view where the header has another type)
  no longer renames a type that is a shared class (it turned projectilebullet's whole CVector3 view into
  SClsnContact); such a member is read through a cast instead (tested: the pre-move projectilebullet now moves
  automatically with `*((CVector3*)collision.m_contacts)`).
- **CVolBox's basis is three members** (`m_basisX/Y/Z` at +0x10/+0x20/+0x30; GetAxis reads `(&m_basisX)[i]`): hA6
  found that the `CVector3 m_basis[3]` array makes `new (p) CVolBox` construct an array (a weak CVector3 constructor
  copy and its cleanup record) the original doesn't have. Every CVolBox.h user's `m_basis[k]` renamed (42 users
  verified); try_header renames a view's constant `m_basis[k]` the same way. **2 more moved:** animated_volume,
  player_ctor. objcreate_collvol/_german/_swap still differ: with the header, `new (p) CVolBox` (the class's
  placement new) gets a cleanup that calls the global operator delete (`__dl__FPv`) and stops referencing
  `__vt__7IVolume` (their views: `IVolume() {}` and a non-inline `virtual ~IVolume()`, global placement new); an
  explicit `IVolume() {}` in IVolume.h alone doesn't change that. Left for the next agent.

### More IVolume-family moves, CVolBox Extent, AITankDoodad (2026-12-06, hB3)

- **2 more onto CVolBox.h:** particlesystem_visible (its basis copies through casts are now plain member copies),
  box_ivolume (its view had the basis and centre as one CMatrix at +0x10: read as `*(const CMatrix*)&m_basisX`, a
  Q5 reference cast). try_header: a basis array renamed by offset to m_basisX has its elements renamed too.
  **box_linedist onto CVolBox.h** with its two view-only `Extent(i)` switch inlines added to the header (ruling 11,
  names from box_linedist). They renumber the compiler labels (@N) of 9 other CVolBox.h users, whose stripped
  objects were relabelled (configs only; image identical). Workflow for such header additions: verify every user
  first and keep its scratch/one/UNIT/compiled.o as the control, change the header, compile, then
  `relabel.py UNIT CONTROL.o` (move_header's relabel; scratch/port1/hB3/relabel.py) on each "Stripped object" failure.
  This would also land hA6's CLine3 operator= (13 users to relabel).
  hierobject (function set: inline derived destructors) stays.
- Re-tried the IVolume family and the others: **3 more moved** (each its last stub view of the class):
  cdbobject_intersect onto CVolCapsule.h, scene_fast onto CCDBObject.h, static_obj_commit onto SClsnContact.h (its
  +0x10 m_point is the header's m_position).
- **AITankDoodad onto CAIDoodad.h** by hand: its view laid its filter (+4) and tank (+0x50) over an empty CAIDoodad;
  the filter is the base's m_filter, read as `(CAIFilterTankObject*)m_filter` where a tank-filter member is called or
  deleted (Q5 casts, as AISoldierDoodad); m_tank stays at +0x50.

### Where hB3 stopped (2026-12-06)

Own views left (counted by `^(class|struct) X` definitions in src, one-line stubs not counted): IVolume 22, CVolBox 15,
CCDBObject 11, CVolSphere 15, CVolCapsule 12, CVolFiber 14, CCollision 0, CParticleSystem 11, SClsnContact 6,
CAIDoodad 3, CCharacterShadow 5, CAnimated 8, CAnimSkinned 4, CAnimMorph 4, CAIFilterSoldierObject 1; CAnimObject 21,
CSoldierObject 24, CPlayerWeaponObject 13, CWeapon 22, CBullet 12. Next, by expected yield: the CAnimated family's
holder views (anim_obj, animplayer, Soldier_object_ctor/_draw/_cleanup, player_weapon_draw) moved together with
their holder class; objcreate_collvol/_german/_swap onto CVolBox.h (the placement-new cleanup difference above);
Soldier_object/_bone (a GetSkeleton accessor alone leaves a two-register swap); the anim library records
(AnimObjHdr_t, AnimStInfo_t: animst.cpp) for anim_callback_init/_weapon.
### CStaticObject re-run (2026-12-06, hA6)

try_header CStaticObject over its 35 own views (23 no_compile, 12 lost), then move_header on the lost: **5 moved**
onto CStaticObject.h: objcreate_dump, static_obj_anim, weapon (weak copies of the header's inlines listed), and with
decision (n) bsbifunc_asweapon (the detached object's GetScriptObject through `(ISceneNode*)`) and bsbifunc_hierfire
(its sub-object local is an `ISceneNode*`: the original emitted ISceneNode's GetPosition/GetRightward/GetForward
copies). Not moved: bsbifunc_mmg (the image places a weak CStaticObject::GetScriptObject at the start of this
fragment, but its caller is in the unreconstructed part of bsbifunc.cpp, so the header's inline is never emitted
here; same shape as player_fastvec), bsbifunc_particle/static_obj_type (linked functions differ), hearingvolume
(trimmed data), objcreate_thrown (code), objcreate_setscript_static (move_header KeyError '.text', not looked at),
staticobjfactory (code, also on ISceneNode).

### Re-runs of the owned headers after today's landings (2026-12-06, hA6)

try_header + move_header per class (counts: own views tried -> moved):
- CAIFilterObject 18 -> **10 moved** (the "kept" ones: bsbifunc_aistatus, _astar, _collision, _corpsesearch, _cover,
  _coverleave, _coverpoint, _coverstart, _mpprompt, _waypointinfo; their partial views only reached m_aiObject;
  bsbifunc_dump was kept too but not landed, redo it with move_header CAIFilterObject bsbifunc_dump). Lost: AIFilter_caifilterobject_dtor (allocated output), AIFilter_player/_soldier_dtor/_tank_dtor
  (dependencies), AIFilter_queries (function set, then .sdata2).
- BSGO_Basic 15 -> **2 moved** (AIFilter_linechecks, AIObject_visionseek: ProximityDataView is the header's
  _ProximityData). Lost: objcreate_* and thrown units (sections/data layout), bsbifunc_fog (function set), weapon.
- ISceneNode 38 -> **1 moved** (static_obj_commit; Q5 cast of AsPlayerObject's result). bsbifunc_dump stops on its
  own "CPlayerObject" view, which it uses for both the player and the soldier (the Q5 loop casts to CSoldierObject*
  and the call goes to CSoldierObject::GetCurrentWeapon): it needs a hand rewrite with the two real classes.
- CMatrix (5 lost, 25 no_compile) and CVector3 (33 lost, 7 no_compile): nothing kept.

### Where hA6 stopped (2026-12-06)
Landed: decision (n) 5 units; m_collisions as fast_vec<CClsnInfo> (+pumhandler, player_constrain, player_health);
capsules as CVolCapsule (+5 units off their own IVolume/CVolBox views); CurrentWeapon/CurrentPlayerWeapon (+player_weapon,
impact_dtor); 5 units on CStaticObject.h, 10 on CAIFilterObject.h, 2 on BSGO_Basic.h, 1 on ISceneNode.h. Left (details in
scratch/port1/hA6/notes.md): player_updateai is a finished draft in scratch/port1/hA6/park/ that verifies only with an
explicit self-checking CLine3::operator= (hB3's header; 13 users need relabels); player_respawn needs that plus m_boxA as
CVolBox; player_fastvec, bsbifunc_mmg (weak copy whose caller is unreconstructed); bsbifunc_dump (CAIFilterObject move
ready, ISceneNode needs a hand rewrite); player_dtor, player_draw, Moh2 and the ISceneNode/CVector3 losses listed above.

### hB4 (2026-12-06): header_change.py, CLine3 operator=, Soldier_object_ctor

- research/tools/header_change.py: checks an in-place edit of shared headers. For every unit including them
  (transitively) it compiles a control with BASE's headers (default HEAD), puts the edit back, runs one_unit, and
  relabels the stripped @N labels (move_header's relabel, configs only, decision (p)) of the units that fail, then
  re-runs them. `python3 research/tools/header_change.py [--base REV] [--jobs 3] [--revert] include/game/X.h ...`.
  Makes inline additions to widely included headers cheap (hB3's label-renumbering finding).
- CLine3.h: the explicit self-checking `operator=` (inferred from player_updateai/player_respawn: with the implicit
  assignment their copies take another float register). 89 users: 76 unchanged, 13 relabelled.
- Soldier_object_ctor onto CSoldierObject.h (decision (s): its CAISoldierDoodad/CAnimMorph/CSoldierObject views gone).
- hB4 batch 2 (decision (s), holder moves): Soldier_object_draw, Soldier_object_cleanup onto CSoldierObject.h,
  player_weapon_draw onto CPlayerWeaponObject.h (+CVector4.h). Header changes (header_change.py: all users verify):
  CAnimSkinned +0xce8 m_headOffset and +0xcfc m_headAngleX/Y/Z (the floating bone's offset/rotation, from
  Soldier_object_draw); CSoldierObject +0x43c0 m_fadeFlag -> m_weaponsRemoved (the draw fragment's use);
  CCharacterShadow +0x68 m_value68 -> m_alpha (the owner's fade, set by Soldier_object_cleanup/_draw);
  CSoldierObject declares Destroy before the destructor (both override base slots, layout unchanged), so its table
  and the weak copies it brings belong to the Soldier_object fragment (Destroy's; AsSoldierObject's weak copy lies
  there at 0x800a9b38), not the destructor's (Soldier_object_cleanup). Soldier_object_cleanup now strip_unused with
  CAnimObject::SetCollisionId as a weak duplicate. Skeleton views in both soldier units became CharSkel_t reads
  (bones[i].field10, joints[i].offset through GAME_FROM_ADDR32). try_header: CSoldierObject/CPlayerWeaponObject/
  CAnimObject PROVIDES gain the CAnimated family and member classes (decision (s)).

### hA7 batch 1 (2026-12-06): CPlayerObject boxes and hearing volume typed; player_dtor, bsbifunc_dump on the headers
- New CHearingVolume.h (hearingvolume.cpp's class: ISceneNode base, the overrides in its order, owner +0x24 typed
  IMovingSceneNode*, matrix, last position, two CVolSpheres, collision id, bullet handler; 0xd0 bytes as compiled).
  hearingvolume.cpp itself still has its own view (merged file, RTTI on, deferred: not tried yet).
- CPlayerObject.h: m_boxA/m_boxB are CVolBox, m_hearing a CHearingVolume (were byte ranges). 75 users: 72 unchanged,
  3 relabelled (explosion_dtor, impact_dtor, player_weapon_object_init). Needed first: hierobject, objcreate_collvol,
  objcreate_german, objcreate_volumes onto CVolBox.h (move_header CVolBox), animplayer onto CVolSphere.h (its
  "CVolSphere" view was the animated volume it allocates: the owner word at +1968 is now an AnimatedVolumeView cast).
- player_dtor onto CPlayerObject.h: the destructor is the key function, so the fragment emits __vt__13CPlayerObject;
  it is listed as a file duplicate (the original's copy is in player.cpp's record) and the 36 overrides the table names
  are externals. Same treatment works for any other class whose key function sits in a fragment.
- bsbifunc_dump: CAIFilterObject (move_header) and, by hand, ISceneNode/CPlayerObject/CSoldierObject/CWeapon/
  CStaticObject/CStaticMesh: SetWeaponDraw's object is a CSoldierObject (AsSoldierObject), its flag is CStaticObject's
  m_drawEnabled; the script object is the unit's own `struct BSObject` view (as 42 other units); 8 ISceneNode weak
  copies listed as weak duplicates.
- hB4 batch 3 (decision (s)): anim_obj (CAnimObject's own file) onto CAnimObject.h, dropping its CAnimObject,
  CAnimated, CAnimSkinned and CLightVolumeManager views. Header changes, all users verified with header_change.py:
  CLightVolumeManager.h declares its out-of-line constructor, destructor and Reset (original symbols; CAnimObject's
  constructor/destructor call them); CAnimObject.h only declares the 14 weak members anim_obj.cpp places
  (empty overrides, attach defaults, both AsAnimObject: their order in the original is anim_obj's
  __declspec(weak) definition order, which the class's inline order did not give); CAnimated/CAnimSkinned
  ExtractRotation/ExtractTranslation return bool (anim_obj tests the result as a byte; animskinned.cpp's bodies
  are the same). anim_obj's drawer view was IVolume (m_worldVolume3->TransformedCopy/TestVisibility).
- player_updateai onto CPlayerObject.h/CSoldierObject.h (hA6's park draft; on hB4's CLine3 operator=; its stripped
  extab labels are the weak CLine3 destructor's records).
- player_respawn onto CPlayerObject.h, CLine3.h, CSprite.h, CScreen.h, CPlayerWeaponObject.h (own CLine3, CSprite,
  CScreen, CAnimObject/CPlayerWeaponObject, CHearingVolume, UserInterface and CPlayerObject views gone). CSprite.h gets
  the inline placement `operator new` (decision (b); 21 users unchanged). Its capsule radius/line are
  m_localCapsule.m_radius/m_line; `(EClsnId)1` and `(EWeaponTypes)GetWeaponInfoByCRC(...)` casts (ruling 10; the
  defining player_weapon returns int). Note: CPlayerObject.h calls +0x454 m_fireDelay (float) and +0x12b8 m_jumpTimer
  (int), but Respawn stores RESPAWN_FIRE_DELAY at +0x12b8; the names may be swapped (not renamed yet).
- try_header.py hazard: its by-name field rewrite mapped player_respawn's m_shellIndex/m_controller (+0x764/+0x768)
  and m_value454 onto the header names of other offsets (m_viewport, m_jumpTimer). one_unit caught it; hand-fixed.
- hB4 batch 4: animplayer (CAnimatedPlayer's whole file; decision (s)) onto CSoldierObject.h: its face-blend arrays
  are the header's m_expression/m_weight... pairs ((&m_weight)[i], as Soldier_object_cleanup), its attachment
  memsets name m_attachments/m_attachTypes (was &m_weapons[9]/[17], a PC layout hazard). objcreate_swap onto
  CVolBox.h (IVolume's weak table and inline members as weak duplicates, operator delete external;
  objcreate_collvol/_german were landed by hA7 meanwhile). projectilebullet onto CParticleSystem.h (CRenderBin's
  inline members as weak duplicates, their extab records stripped). Soldier_object_bone onto CSoldierObject.h with
  a view-only GetSkeleton() accessor (ruling 11; the emitter table is CharSkel_t, no register swap left);
  Soldier_object_draw uses it too. bsbifunc_mpprompt, explosion_dtor (relabel), bsbifunc_obstacle onto
  CSoldierObject.h: the non-const GetAIDoodad is only declared in the header, bsbifunc_obstacle places its weak
  copy (as the original, 0x80032b00); animplayer links to it.
- hB4 batch 5: bsbifunc_explosion onto CVolSphere.h (move_header).

### Where hB4 stopped (2026-12-06)

Own views left (files with a `class|struct X` definition that has a body, hB4's count; hB3's method may differ by a
few): IVolume 16, CVolBox 10, CCDBObject 12, CVolSphere 9, CVolCapsule 15, CVolFiber 14, CParticleSystem 10,
SClsnContact 6, CAIDoodad 3, CCharacterShadow 4, CAnimated 3, CAnimSkinned 1, CAnimMorph 1,
CAIFilterSoldierObject 1, CAnimObject 19, CSoldierObject 16, CPlayerWeaponObject 13, CWeapon 21, CBullet 12,
CLightVolumeManager 10. Header changes are cheap now: research/tools/header_change.py. Next, by expected yield:
an anim-library header (AnimObjHdr_t, AnimChannel_t, AnimStInfo_t from animst/animchan/animwgt and the
anim_callback views) plus CAnimatedPlayer.h from animplayer.cpp, which unblock anim_callback_init/_weapon; the
key-function choice for CParticleSystem (particlesystem_cparticlesystem_dtor emits the unowned
__vt__15CParticleSystem on the header); the CVolBox/CVolSphere "Linked source sections differ" units
(compartment_intersect, fiber, cdbgeom_volbox_ctor, PathNodeList_disable, box_dispatch2, capsule_plane), which
pass every move_header step but one; CSoldierObject's no_compile views (Soldier_object, _attach, _bounds, ...).
Conventions used: a header declares an override first to choose the fragment that emits the class's table
(CSoldierObject: Destroy, where its weak copies lie); members whose weak copy one fragment places in the
original are declared only and defined __declspec(weak) there (CAnimObject's 14 by anim_obj, CSoldierObject's
non-const GetAIDoodad by bsbifunc_obstacle, SetMood).

## hB5 (2026-12-06, port-first item 1, run 2)

- hB5 batch 1: CParticleSystem's table (decision (x)): the header already declares the destructor first, so
  particlesystem_cparticlesystem_dtor (key function) emits __vt__15CParticleSystem. The original's copy lies in
  particlesystem.cpp's .data, which no unit places, so the compiled table is a file duplicate and the 28 slot
  targets are externals at their original addresses (player_dtor/__vt__13CPlayerObject precedent).
  particlesystem_cinstancedparticlesystem_dtor defines `CParticleSystem::~CParticleSystem() {}` itself (the original
  file had it before the derived destructors, which inline it): the destructor and the table are file duplicates,
  their exception records stripped objects. particlesystem_emit: derived views declare their destructors (no derived
  tables or implicit destructors here) and their members start at +0x90 (sizeof(CParticleSystem) is 0x90 with
  CVector3's 8-byte alignment; the views' +0x8c padding word was that). Left: particlesystem_cpropertyparticlesystem_dtor
  needs the inline CParticleSystem constructor (initialisers + CParticleSystemManager ticks) and its bit fields are
  `unsigned int` (word read-modify-write) where the header has `unsigned char`.
- player_commit onto CPlayerObject.h, CLine3.h, CVolFiber.h, CWeapon.h, CPlayerWeaponObject.h, CSoldierObject.h. CVolFiber.h
  declares its CLine3 and two-vector constructors (fiber.cpp; 6 users unchanged). The casing ejection is a
  single-purpose inline: CPlayerObject.h declares `inline void EjectCasing();`, player_commit (a player.cpp fragment)
  defines the body. m_soldier's floco calls cast to its own CAnimatedPlayer view (no header; Q5 pointer cast); its
  CThrownObject view now derives from IMovingSceneNode.
- player_mmg onto CPlayerObject.h, CStaticObject.h, CStaticMesh.h, CWeapon.h. CPlayerObject::m_weaponNode is now
  CStaticObject* (the mounted gun: player_mmg reads its mesh and AsHierObject; 80 users unchanged). The camera's
  "SetBlend" slot (+0x24) is CCamera's AttemptUpdate; contacts are iterated over m_collisions.m_data/m_size; the
  weapon's +0x288 is CWeapon::m_fireTimer. CHierObject stays a local view on CStaticObject (no header yet).
- scene_cmppairs onto ISceneNode.h (move_header; GetCollisionId weak copy as a weak duplicate).
- hB5 batch 2: CVolBox.h `m_basisX` and CVolSphere.h `m_center` are `__attribute__((aligned(16)))` (offsets and
  sizes unchanged; the classes become 16-aligned): the "Linked source sections differ" units had a stack box/sphere
  whose frame the original realigns to 16, as their own views said. header_change: all 118 CVolBox.h and 105
  CVolSphere.h users verify unchanged. Moved: fiber, compartment_intersect (CVolBox), PathNodeList_disable,
  box_dispatch2, capsule_plane (CVolSphere). Left: cdbgeom_volbox_ctor: on the header the inline IVolume copies need
  weak duplicates, so strip_unused, which then drops the file-local `separate(float, float, float, ...)` (no caller in
  the fragment; retain_function_symbols does not keep it). Needs a build-tool way to root a local function.
- bsbifunc_distance, staticobjfactory onto IMovingSceneNode.h/CStaticObject.h (their views assumed a 4-byte ISceneNode
  base: CStaticObject padded to 0x280 by hand; the thrown object in bsbifunc_distance is a CStaticObject, whose inline
  SetCollisionId the call emits in place of the hand-written `__declspec(weak)` copy). sound onto ISceneNode.h,
  CBullet.h and CPlayerObject.h (CalcDistanceAndAzimuth calls GetTMLocalToWorld through `const ISceneNode*`: the
  original emits ISceneNode's weak copy, decision (n)). scene_update onto ISceneNode.h (its exclusion entries are
  `const ISceneNode*` as in CScene.h, so AsPlayerObject is the const slot +0xa0; the result is cast to CPlayerObject*
  for the flag write). bsbifunc_playercoll, bsbifunc_mpplayer onto CPlayerObject.h (playercoll calls SetCollisionId on
  the player, which emits CPlayerObject's inline copy the original placed there; mpplayer's +0x7c8 floco call casts to
  its CAnimatedPlayer view, and stores the pointer in an int: existing PC truncation hazard).
- CPlayerObject +0x12b8 renamed m_jumpTimer -> m_respawnFireDelay (Respawn/Init store RESPAWN_FIRE_DELAY there;
  player_beginupdate counts it down in multiplayer).
- move_header.py: a unit's own discarded functions no longer block the weak-duplicate step (staticobjfactory).
- Re-run (fresh try_header, 12-06 20:00): CPlayerObject 23 own views left, CStaticObject 26, BSGO_Basic 13,
  IMovingSceneNode 11, ISceneNode 30; no "kept" left. bsbifunc_fog/bsbifunc_mmg place a weak inline copy
  (BSGO_Basic::GetScriptData, CStaticObject::GetScriptObject) whose caller is not reconstructed: CW emits no copy on the
  header, so they keep their views.
- box_linedist, box_pointdist onto CMatrix.h (their local matrix asks for the identity: `CMatrix kMat(1)`, as the
  shared constructor's argument does); box_create onto CVector3.h (move_header).
- Not moved, for the record: camera (its local matrix has no constructor call in the original; the shared default
  constructor runs the class-init check), thrownbullet (CMatrix: CommitUpdate's frame grows by 16), box_ivolume /
  compartment_volbox / player_vec_sub (CVector3: the original places weak Abs/Cross, copy-ctor, Sub/operator= copies in
  the fragment that the header's inlines don't emit), hearingvolume onto CHearingVolume.h (ISceneNode's and IVolume's
  weak tables come along; after parking them the linked .text is 88 bytes short: not finished).

### Where hA7 stopped (2026-12-06 ~20:30)
Agent notes: scratch/port1/hA7/notes.md (helpers, incident, full left-over list). Short version:
- CPlayerObject: player_draw and bsbifunc_grenade wait on hB headers (a shared cheats header for GetZoomType; a
  CSoldierObject GetSlotWeapon inline); mainloop_game needs CCamera SetNear/SetFar/ClearNodes inlines; player_crouch's
  views are opaque (try_header renamed unknown010 to Destroy, wrong: check one_unit after any try_header rename).
- ISceneNode: pool losses (scene_visit, skybox, bsbifunc_explosion, particlesystem); scene_list_reserve and
  scene_rmextents gain a __copy from SExtent's char array (typing SExtent with a float key at +8 is the lead).
- hearingvolume onto CHearingVolume.h: ISceneNode and IVolume weak tables come along; parked, .text still 88 bytes
  short. Unfinished.
- CStaticObject/BSGO_Basic: bsbifunc_fog, bsbifunc_mmg place a weak copy whose caller is not reconstructed.
- CVector3/CMatrix: box_ivolume, compartment_volbox, player_vec_sub (fragment places weak CVector3 copies the header
  inlines do not emit); camera (local matrix has no constructor call); thrownbullet (CommitUpdate frame +16).
- Landing patches must be `git diff BASE HEAD` from the exact commit the work was rebased onto, never against a
  moving main: a stale-base patch reverted another agent's port-first.md edit once (fixed in cbbc45e4).
- hB5 batch 3: new `include/game/CDrawContext.h` (0x120 bytes, 16-aligned, no virtuals; the constructor is out of
  line in draw_context). Names: the source matrices are staticmesh's/compartment_draw's (m_worldToCamera,
  m_cameraToClip, m_clipToNDC, m_NDCToScreen; `const CMatrix*`, the constructor stores the addresses of its const
  references), the three products m_worldToClip/m_clipToScreen/m_worldToScreen from what the constructor builds, the
  rest by the views' majority (m_localToWorld, m_camera CCamera*, m_fog CFog*, m_scale, m_lights/m_shadows as CScene's
  dwi::fast_vec<CLight*>/<CCharacterShadow*>, m_lightVolume, m_light, m_clipFlags, m_screenMin/Max, m_viewport).
  draw_context plus 13 units moved (anim_obj, animplayer, box_visibility, camera, compartment_draw, player_draw,
  player_transform, static_obj_attempt, static_obj_commit, animmorph, particlesystem_visible, skybox, thrownbullet);
  compartment_draw/skybox keep their CameraView and cast m_camera at the reads (ruling 5). try_header knows
  CDrawContext; _ptr_members no longer renames a file's view type to a class that has a shared header or to a
  template (that made new CCamera own views).
- hB5 batch 4: CDrawContext.h forward-declares dwi::fast_vec instead of including DwiContainers.h (its inlines
  changed static_obj_anim's exception table; the files that walk the lists include DwiContainers.h themselves;
  particlesystem_visible, skybox, thrownbullet relabelled). Moved: animated, compartment, shadow (their light/shadow
  list views replaced by the header's dwi::fast_vec<CLight*>/<CCharacterShadow*>), scene_draw (its own CScene view
  keeps fast_vec<ISceneNode*>; the two stores cast, ruling 5), player_weapon_draw (its view derived from CMatrix: the
  base is m_worldToClip), dmesh, staticmesh (CameraView/FogView/DynamicLightListView kept, cast at the reads),
  static_obj_anim. header_change.py reports a unit that no longer compiles instead of crashing. CDrawContext own
  views left: Moh2, Soldier_object_bounds, particlesystem_active, projectilebullet, sphere (each defines its own
  CVector3, which conflicts with CMatrix.h: they wait for CVector3, hA's class), Soldier_object_draw ("Linked source
  sections differ").
- hB5 batch 5: new `include/game/CAnimatedPlayer.h` (on CSoldierObject.h), animplayer.cpp's class as it was, plus a
  view-only inline GetPlayer (ruling 11, from anim_callback_weapon). animplayer (whole file, emits the table and the
  weak UpdateAI/AsAnimatedPlayerObject copies), bsbifunc_mpplayer and player_commit moved. Decision (z1)
  (CPlayerObject +0x7c8 as `CAnimatedPlayer* m_soldier`) is now possible for CPlayerObject's owner. Left:
  AnimObjFactory (own CVector3), animintf (own CAnimObject), anim_callback_weapon (own CAnimated and the anim-library
  records).

### hA8 (2026-12-06, from ~20:30)
- mainloop_game onto CPlayerObject.h/CCamera.h/ISceneNode.h (its CCamera, CPlayerObject and PlayerMemberView views
  gone). Header additions, all inlines without a symbol (ruling 11, names inferred from mainloop_game):
  CCamera::SetNear/SetFar, ISceneNode::ClearNodes (the sky box's own copy dropped), CPlayerObject::SetViewports.
  CCamera +0x294 data294 -> m_viewport (SetViewports stores the viewport there). Its view's slots: vfe8 =
  SetTMLocalToWorld, vf110 = Orthonormalize, m_matrix = m_cameraTM, m_player = m_playerIndex.
- New include/game/BSGO_Player.h (BSGO_Basic + Destroy/GetScriptData/GetSceneNode/GetProximityData declared, +0x2c
  CPlayerObject* m_player, 0x40 bytes). CPlayerObject +0x770 stays 0x40 opaque bytes for now: typing it breaks
  objcreate_collvol/_german/_nonvis/_volumes and bsbifunc_random, which include CPlayerObject.h and still define their
  own BSGO_Basic/BSGO_Player views (BSGO_Basic's weak-table leftovers). mainloop_game reaches it through
  `(BSGO_Player*)player->m_scriptObject` (ruling 5), as createplayer/collvol/german already do.
- Decision (z1): CPlayerObject +0x7c8 is `CAnimatedPlayer* m_soldier` (forward-declared; hB5's CAnimatedPlayer.h).
  player_commit and bsbifunc_mpplayer call Get/SetFlocoParams without casts; player_fov, player_transform,
  player_updateai include CAnimatedPlayer.h in place of CSoldierObject.h (they call CSoldierObject members on it);
  player_weapon, which keeps its own CSoldierObject view (SelectWeapon inline, hB line), casts
  `(CSoldierObject*)m_soldier` at its one use until it moves.
- Decision (z2): bsbifunc_mpplayer's BIFunc_MPGetPlayerBody keeps `value.i = (int)player->m_soldier`: the value goes
  into a 32-bit script stack slot (BSValueView), so a pointer-typed variable cannot hold it on the stack.
  PC TRUNCATION HAZARD for the port: the script stack stores a CAnimatedPlayer* in 32 bits (needs a handle table or
  Ptr32-style mapping, like the BIF function side table).
- hB5 batch 6: new `include/game/AnimRuntime.h`, the anim library's run-time records (decision (c)/(l) names; the
  disc records stay in dB4's AnimFile.h): AnimWgtInfo_t (24 bytes: the state slot's stride 0x68 less the weight's
  +0x50; its parameter blocks AnimWgtLinearParams_t/AnimWgtLinearInAndOutParams_t are 8 and 16 bytes, as
  _AnimWgt_TypeStructSize says, so the in-and-out block runs 4 bytes past the record into a word nothing else uses:
  the next slot's first word, the channel's +0x4c), AnimSeqFrameList_t/AnimSeqAnimInfo_t (animseq), AnimChannel_t
  (0x88; animchan's names, animmot's for angle/rot/rotScale/pos/scale; the weak empty constructor), AnimObjHdr_t (12
  bytes: kind, set (the database's object type), count, angle (copied into each started channel; CAnimated's
  "m_rotation" at +0xc)), AnimStState_t/AnimStInfo_t (4 x 104 + 4 = 420). Moved: animwgt, animseq, animchan, animst,
  animmot (its object/header views are AnimObjHdr_t), animtran_quickscan. Next: CAnimated.h's m_header..m_rotation as
  one AnimObjHdr_t, m_stateMachine as AnimStInfo_t and the anim API prototypes in the header (every CAnimated.h user
  that declares them with its own view types changes with it); then anim_callback_init/_weapon.
- player_crouch onto CPlayerObject.h (+ CPlayerWeaponObject.h, CWeapon.h, WeaponProperties.h, BSGO_Basic.h): its
  CPlayerObject, CWeapon, weapon-dump and shot views gone. The shooter/counter chains are the script object's game
  object (`BSObject +0xc`, bsbifunc_death's/mpplayer's local BSObject view): `info->source->user->GetSceneNode()->
  AsPlayerObject()` and `*(int*)m_script->user->GetScriptData()` (ruling 5 cast); the three inline virtuals' weak
  copies are weak duplicates. The dump object's type/flag are the weapon's m_properties->crc and m_reserve + m_loaded
  (player weapon +0x30e4 is its CWeapon). Renames from the view: m_flag394 = m_climbing, m_flag395 = m_onPath, m_flag396
  = m_usingMountedWeapon, m_flag397 = m_flag397_10, m_flag397b = m_canCrouch, m_height = m_crouchHeight, m_inputPort =
  m_controller. (hA7's try_header rename of unknown010 to Destroy was the BSGO_Basic slot +0x10, GetSceneNode.)
- CPlayerObject.h: m_weaponHidden is `bool : 1` (SetHideWeapon stores a bool); IsPlayerJumping returns `unsigned
  char` (the flag byte unconverted; with a bool result or a bool m_jumping either player_crouch or
  anim_callback_weapon's `m_jumping = offset = 0` changes).
- hB5 batch 7: CAnimated.h on AnimRuntime.h: m_header (+4) is one AnimObjHdr_t (its set replaces m_animSet, its angle
  at +0xc replaces m_rotation), m_stateMachine (+0x890) an AnimStInfo_t; animskinned/animmorph declare
  AnimInitHeader/AnimMotCalc* with AnimObjHdr_t*. header_change: 50 users verified, 8 relabelled (anim_obj,
  bsbifunc_dump, bsbifunc_mpprompt, explosion_dtor, player_commit, player_dtor, player_respawn, player_updateai);
  animmorph/animskinned relabelled by hand. anim_callback_weapon moved onto AnimRuntime.h and CAnimatedPlayer.h (its
  header view's `type` at +0 is AnimObjHdr_t::kind, passed to GetStateInfo as the object type).

### Where hB5 stopped (2026-12-06)

Landed (all image identical): CParticleSystem's table on its destructor (dtor units, _emit); CVolBox/CVolSphere
aligned(16) members (5 units); new CDrawContext.h (22 of 28 views); new CAnimatedPlayer.h; new AnimRuntime.h (anim
library run-time records; 6 library units, CAnimated.h, anim_callback_weapon). Left:
- anim_callback_init: own ISceneNode, CSoldierObject, CAIObject, CAnimSkinned (channels as 136-byte views),
  CAnimated views; needs ISceneNode.h/CSoldierObject.h/CAnimated.h together (try_header: no_compile in ISceneNode.h).
- CSoldierObject views (try_header 2026-12-06: 14 no_compile, 2 lost). Renames that fix the compile:
  Soldier_object m_fadeFlag -> m_weaponsRemoved, GetEmitterTable() -> the skeleton (cast), then "Unexpected
  allocated compiler output" (26 weak ISceneNode/CAnimObject copies now emitted; needs weak_duplicates); sound
  m_unknown24d0 -> m_surfaceSound, then a weak-duplicate mismatch (GetScriptObject: CAnimObject's override vs
  ISceneNode's). player_weapon needs SelectWeapon, objcreate_collvol/_german SelectFirstWeapon (inferred inlines, not
  in the header); bsbifunc_attach redefines the inline SetCollisionId; alarm, Soldier_object_attach, AISoldierDoodad,
  _bounds, AnimObjFactory, thrownbullet keep own DwiContainers/CVector3/CMatrix copies (hA's classes).
- Parked: particlesystem_cpropertyparticlesystem_dtor (needs the inline CParticleSystem ctor with
  CParticleSystemManager ticks; bit fields unsigned int vs the header's unsigned char); cdbgeom_volbox_ctor (needs
  strip_unused for the weak IVolume copies, which drops the file-local separate(); a build-tool way to root a local
  function is needed).
- CDrawContext views left: Moh2, Soldier_object_bounds, particlesystem_active, projectilebullet, sphere (own CVector3),
  Soldier_object_draw (linked sections differ).
- Naming conflict noted: AnimObjHdr_t +2 is `set` (quickscan) and animst used it as the database id; kept `set`.
- camera onto CMatrix.h: UpdateWorldToCamera's local matrix is copy-constructed (`CMatrix m(m_tm);`, the header's
  copy constructor is `*this = other`), which has no class-init check, so the file-private CMatrix view (whose only
  difference was a do-nothing default constructor) is gone.
- Parked: bsbifunc_explosion (and likely particlesystem, scene_visit): on ISceneNode.h the virtual GetPosition call
  emits ISceneNode's inline GetPosition as a weak copy, and its 0.0f enters the unit's .sdata2 pool ahead of the
  original's 1000.0f; the original fragment emitted no such copy, so its call went through a class whose GetPosition
  is out of line (which one is not evidenced). scene_list_reserve/scene_rmextents (SExtent): AddNodeExtents' original
  copies an extent as four words (no user constructor: a ctor-less SExtent with `float key` at +8 makes rmextents
  exact), while reserve's sentinel copies an uninitialised temporary (`T()` with a user constructor; without one CW
  copies a zeroed .bss object). One SExtent can't give both in the current forms; the +8 float key is right
  (anim_obj/animplayer's ExtentNodeView writes it).
- attachobject onto CPlayerObject.h (its CPlayerObject view gone): its placeholder flags are +0x396's m_noExplosionPush
  (0x02) and m_flag396_01 (0x01), m_position is m_scriptPosition (+0x740). DetachObject keeps the original's
  register use only through setters, so CPlayerObject.h gets SetNoExplosionPush/SetFlag396_01 (ruling 11, inferred
  from attachobject; named after the fields since the view's names were placeholders); m_flag396_01 is `bool : 1`
  (AttachObject stores !hideWeapon). AttachObject(CPlayerObject*) reads the script object through the base
  (`((ISceneNode*)player)->GetScriptObject()`, decision (n)): the original placed ISceneNode's weak copy, not
  CPlayerObject's.
- Parked: bsbifunc_makenoise on CVector3.h (its view's copy constructor loads z, y, x; an explicit ordered copy fixes
  the out-of-line MakeNoise but the inlined instance in MakeNoise(ISceneNode*, ...) then swaps f1/f2); box_ivolume
  (CW's inline budget: on CVector3.h TestCollision inlines Cross/Abs and leaves Normalize out of line, the original the
  other way round); player_vec_sub (its fragment is the one that emits the by-value __as__, which the header's
  operator= deliberately doesn't); compartment_volbox (weak-copy-only fragment whose callers aren't reconstructed,
  decision (z5)).

### hB6 (2026-12-06, from ~21:00)
- hB6 batch 1: Soldier_object onto CSoldierObject.h. CSoldierObject's table, RTTI records and base lists lie in the
  data of Soldier_object_attach (0x80188230, its .data/.sdata/.rodata), not in the Soldier_object fragment, so the
  header now declares AttachObject first (an override: layout unchanged; decision (x)) instead of Destroy. The const
  GetAIDoodad and both AsSoldierObject are declared only; Soldier_object defines them __declspec(weak) ahead of
  Destroy, where the original has them (decision (y)); animplayer drops their three weak duplicates (it no longer
  emits copies). With Destroy as the key the unit had emitted the table and 26 weak ISceneNode/CAnimObject copies; it
  now emits neither, so no weak duplicates were needed. SetBulletEmitter reads the skeleton through GetSkeleton
  (CharSkel_t bonecount/bones: the old view's "emitter table"); FadeOut's three zeroed floats are m_velocity; the
  fade flag is m_weaponsRemoved.
- hB6 batch 2: the weapon-switch inlines moved to one file, `include/game/CSoldierObjectWeapons.h`, included at the
  end of CSoldierObject.h and CWeapon.h (it was the same block copied in both); it gains SelectWeapon (decision (ac),
  name from player_weapon: SwitchWeapon without the hand bit). CWeapon::GetBulletSprite returns CSprite* (the player's
  accessor returns it as one) and GetWeaponSoundType short (both callers, player_weapon and bsbifunc_grenade,
  sign-extend; weapon.cpp's body reads the short soundType). Moved: player_weapon (its CSoldierObject and CWeapon views;
  m_soldier->SelectWeapon without the cast), sound (m_unknown24d0 = m_surfaceSound; one GetPosition and the
  GetScriptObject test through ISceneNode for their weak copies, decision (n)), objcreate_collvol (its
  SelectFirstWeapon, aim and weapon views were never used), bsbifunc_attach (the header's inline SetCollisionId is
  emitted where the original has its copy, after DetachFromWaypoint; the first GetCollisionId test goes through
  ISceneNode). header_change: 51 users verified, bsbifunc_dump and player_commit relabelled.
- objcreate_german (not moved): SelectFirstWeapon is SwitchWeapon(0) and its "aim" is m_doodad.m_soldier's
  m_aimOffset (+0x3fa0) and the 16 bytes after it (pitch low/high, yaw low/high; candidates SetAimDirection/
  SetAimPitchLimits/SetAimYawLimits under ruling 11), but SwitchWeapon needs CWeapon.h, whose BSGO_Dummy.h brings
  BSGO_Basic.h, and german still has its own BSGO_Basic/BSGO_Player views (hA8's classes).
- scene_update: its IMovingSceneNode (placeholder slots), CBullet and CPlayerObject views gone (IMovingSceneNode.h,
  CBullet.h, CPlayerObject.h). Slot +0xe0 is IMovingSceneNode::Halt (its inline's weak copy listed as a weak
  duplicate); the pair flag at +0x394 bit 0x10 is m_collided.
- bsbifunc_particle onto IMovingSceneNode.h and CStaticObject.h (its two views gone; their placeholder virtuals had
  kept CStaticObject's slot numbers). CStaticObject::AsThrownObject's one weak copy in the image is the one this
  fragment places (after CParticleSystem::SetLocalToWorld), so CStaticObject.h now declares it and bsbifunc_particle
  defines it __declspec(weak) (decision (y)); every other CStaticObject.h user had it only as a weak duplicate. The
  inline weak copies the calls now emit (IMovingSceneNode::SetTMLocalToWorld, CStaticObject::AsHierTankObject) are
  weak duplicates.
- Parked: player_fastvec (the weak ~fast_vec<CClsnInfo>: CW rejects an explicit instantiation of the destructor
  alone, and instantiating the whole DwiContainers.h fast_vec needs CClsnInfo::operator== for find()); player_begincrouch
  on CVector3.h (code moves to CLine3/CVolCapsule copies: its own CLine3 view's copy forms; needs CLine3.h/CVolCapsule.h
  together); bsbifunc_hiermap (its CHierObject view derives IMovingSceneNode with placeholder slots: needs a
  CHierObject header first).
- hB6 batch 3: anim_callback_init onto CSoldierObject.h/AnimRuntime.h (the combined move): the owner view is
  CAnimSkinned's m_animObject (a CAnimObject: position m_tm.pos, m_moveTarget, m_yaw, m_lastPosition, m_animDelta,
  m_animScale, m_turn, m_noRotation, m_hasMoveTarget), the channel views are AnimChannel_t (angle, seq), the state
  machine m_stateMachine. CAnimObject +0x2458 is `bool m_movePending` (turn_cb starts the pending move toward
  m_moveTarget and clears it). The turn step indexes the channel twice instead of through a pointer local (the local
  folded the +0x10 channel base differently). ISceneNode's AsSoldierObject (called on the owner) is a weak duplicate
  (copy in Moh2). Its CAIObject view stays (no shared header). header_change on CAnimObject.h: 55 users verified.
- hB6 batch 3: Soldier_object_draw onto CDrawContext.h. Its implicit copy of the context shows two layout facts:
  +0xdc is padding (m_scale, an 8-aligned CVector3, starts at +0xe0; the copy skips +0xdc), so the header's
  m_fieldDC is gone; the screen extent is four floats (m_screenMinX/Y, m_screenMaxX/Y: the copy moves them with
  lfs/stfs, an array would be copied as words). sphere's own view still has the arrays. header_change: 22 users
  verified.
- objcreate_bsgoplayer onto BSGO_Player.h: BSGO_Player's GetScriptData/GetSceneNode/GetProximityData are weak copies
  this fragment places, so the header declares them and the unit defines them __declspec(weak) (decision (y));
  GetSceneNode returns m_player (CPlayerObject.h included for the upcast; no code). BSGO_Player::Destroy is
  objcreate_volumes' (out of line).
- objcreate_nonvis onto BSGO_Player.h (its view gone): with the real overrides its BSGO_Player table no longer pulls
  BSGO_Basic's GetScriptData/GetProximityData copies, so those two leave its weak duplicates.
- Still own views of BSGO_Player: player_ctor (the CPlayerObject constructor: needs CPlayerObject +0x770 typed
  BSGO_Player, which waits on objcreate_collvol/_german/_volumes and bsbifunc_random moving off their BSGO_Basic
  views), objcreate_createplayer/_collvol/_german/_volumes.
- objcreate_volumes onto BSGO_Player.h/BSGO_Basic.h (its BSGO_Basic, BSGO_Player and BSObjectView views gone; the
  script object's queue identity at +16 is a local BSObject view, as other units define BSObject). BSGO_Basic::Destroy's
  one weak copy, and with it __vt__10BSGO_Basic, sit after this fragment's volume pools, so BSGO_Basic.h declares
  Destroy and objcreate_volumes defines it __declspec(weak) (decision (y)); every other BSGO_Basic.h user (64) is
  unchanged. Its table now pulls BSGO_Basic's other four inline copies, listed as weak duplicates.
- hB6 batch 4: CAnimObject::SetScript and GetWorldLinearVelocity are declared only (decision (y)): their weak copies
  lie in one-function fragments (objcreate_setscript_anim, AIFilter_animobj_velocity), which an inline can't place
  (nothing there uses it), so those fragments now include CAnimObject.h and define them __declspec(weak);
  anim_obj/animplayer/player_weapon drop the weak duplicates they no longer emit. header_change on CAnimObject.h: 53
  users verified, anim_obj relabelled.
- hB6 batch 4: CLine3.h gains GetLengthSq/GetLength (inferred inlines, ruling 11: capsule_capsule, fiber and
  plane_ctor all have the same caching bodies), so its cache members are mutable; sqrtf comes from msl_sqrtf.h
  through CVector3.h (including <math.h> in the header broke units without the libc include dir and player_weapon's
  own `extern "C" sin`). capsule_capsule onto CVolCapsule.h/CLine3.h (m_axis = m_line). header_change on CLine3.h:
  101 users verified, 19 relabelled (anim_obj, animated_volume, attachobject, bsbifunc_dump, capsule_dtor,
  capsule_plane, explosion_dtor, hierobject, impact_dtor, objcreate_collvol, objcreate_volumes, player_commit,
  player_ctor, player_dtor, player_respawn, player_updateai, player_weapon_object_init, sound, weapon). Next for
  CLine3: fiber, plane_ctor, cdbgeom, cdbgeom_vector still have their own CLine3 views.
- BSGO_Basic.h gets the inline constructor every constructing view has (`m_object(0), m_next(0), m_prev(0)`: 8 views);
  all 66 header users unchanged. With it (and Destroy declared, above) the remaining BSGO_Basic views go:
  bsbifunc_random (GetMyInstanceData stores GetScriptData's void* into the 32-bit script stack slot with an `(int)`
  cast: PC TRUNCATION HAZARD, ruling 9), objcreate_german and objcreate_collvol (their BSGO_Player views too; their
  BSGO_Soldier/BSGO_Destructable views now override with the header's result types), objcreate_swap,
  objcreate_thrown (m_script -> m_object), thrown_obj, weapon, thrownbullet. New weak duplicates where calls now emit
  BSGO_Basic's inline GetSceneNode/GetEmbeddedHitReactionInfo copies. BSGO_Basic own views left: player_ctor only.
- hB6 batch 5: CAnimObject +0x2452 is m_singleAnimEndsEvent (was m_finished): BIFunc_SetSingleAnimEndsEventDelivery
  sets it and FinishAnimationState delivers the event only while it is clear or none is pending (decision (l): the
  built-in's name says what it means; anim_obj's name was a guess). bsbifunc_animevent and anim_callback_finish
  (the position is m_tm.pos) onto CAnimObject.h; shadow and compartment_nodeshadows onto IVolume.h (IVolume's weak
  copies and table are weak duplicates; shadow, compiled with RTTI, also parks the weak table's __RTTI__7IVolume
  record as a stripped .sdata object). Both still have their own CVolBox views (VECTOR3VIEW members) and
  CCharacterShadow views. header_change on CAnimObject.h: 58 users verified.
- Not moved (questions/parks): bsbifunc_anim compares CAnimObject::SetAnimationState's result with 0xffff0000, but
  anim_obj's body returns nothing (void in the header); a `long` declaration would need a body without a return (UB
  on the PC). cdbgeom_volbox_ctor: with strip_unused (needed for IVolume's weak copies) the linker drops the
  file-local separate(float x4) overload; `#pragma force_active on` does not keep it, so it needs a project_build
  change (a root for local functions listed in the unit), which is outside hB6's paths.
- player_ctor onto BSGO_Player.h (its BSGO_Basic/BSGO_Player views gone; the view's Reset/ResetFields inlines become a
  file-local ResetScriptObject helper, ruling 11, same store order; its CPlayerObject view's pad after the script
  object shrinks to the header's 0x40 size, unknown7b0[32]). No own BSGO_Basic view includes CPlayerObject.h now
  (bsbifunc_grenade, bsbifunc_fog, objcreate_destroy keep views but do not include it), so CPlayerObject.h types
  +0x770 `BSGO_Player m_scriptObject` (includes BSGO_Player.h); mainloop_game drops its casts (Destroy called through
  a BSGO_Basic pointer to keep the virtual call). All 88 other CPlayerObject.h users unchanged.
- Parked: hearingvolume onto CHearingVolume.h. The source compiles and relabels, but CVolSphere.h's IVolume has every
  virtual inline, so the unit emits __vt__7IVolume, its RTTI (.sdata) and an 8-byte .sdata2 constant the original
  takes from elsewhere (IVolume's table is external there). Needs IVolume.h to declare one virtual out of line /
  placed per (y) (IVolume is not an hA class), then hearingvolume can move with view-only row/extent helpers.
- hB6 batch 6: shadow and compartment_nodeshadows onto CCharacterShadow.h (on CVolBox.h): their CVolBox views
  (VECTOR3VIEW basis/centre) and CCharacterShadow views are gone; shadow's owner view is ISceneNode (the world volume
  cast to const CVolBox*, ruling 5; ISceneNode's weak GetWorldBoundingVolume is a weak duplicate), its box's m_value0c
  is m_halfHeight, m_value68 is m_alpha. shadow keeps its camera view (CCamera is hA's). CVolSphere.h gains the inline
  operator new (DWI_alloc flags 1024) and the placement form, as CVolBox.h (animated_volume's and sphere's views
  have it; the objcreate_* units call the placement form); animated_volume onto CVolSphere.h. header_change on
  CVolSphere.h: 121 users verified.
- hB6 batch 6: player_weapon_object onto CPlayerWeaponObject.h (its constructor clears CAnimObject's data24..2c,
  m_localVolume3..m_worldVolume, m_script, m_collisionId = -1 and m_weapon, m_scopeSprite, m_crosshair,
  m_unknown30f4); AIFilter_soldier_update onto CSoldierObject.h (its CAnimObject view's +0x3f90 "upper location" is
  the soldier's m_aimMatrix.pos, +0x3fa0 m_aimOffset; cast at the two reads, ruling 5).
- objcreate_german (not moved): after hA8's BSGO_Basic landing it compiles against CWeapon.h, but CStaticObject.h
  declares `void BSObjectTriggerEvent(...)` while bsobject.cpp defines it `bool` and german tests the result (left to
  hA8, the header's owner). Its move is ready: SelectFirstWeapon = SwitchWeapon(0); the aim view = 
  m_doodad.m_soldier with SetAimDirection/SetAimPitchLimits/SetAimYawLimits over m_aimOffset and +0x3fb0 float[4].
- objcreate_destroy onto BSGO_Basic.h: its view's Unlink inline becomes a file-local helper (ruling 11). Putting
  Unlink in BSGO_Basic.h instead (an unused non-virtual inline) relabelled 21 of its 124 includers (CPlayerObject.h
  now brings BSGO_Basic.h into every player unit), so it stays local. Its BSGO_Tank/Soldier views override
  GetProximityData with the header's `_ProximityData*` result (with `void*` CW made a new slot, growing each table).
- BSGO_Basic own views left: bsbifunc_fog (it is the fragment that places BSGO_Basic::GetScriptData's weak copy,
  while the header keeps it inline for its many emitting users: (y) would need that inline turned into a declaration
  across ~10 weak-duplicate users; not attempted) and bsbifunc_grenade (hB line).
- objcreate_createplayer/_german/_collvol still cast &player->m_scriptObject to a BSGO_PlayerView with health
  (+0x10), the script data pointer (+0x1c) and four words from +0x30. Folding those into BSGO_Player.h means
  splitting its m_scriptData[28] (objcreate_bsgoplayer returns its address); left for a later pass.
- hB6 batch 7: bsbifunc_random onto CWeapon.h, compartment_intersect onto CCharacterShadow.h (both straight moves).

### Where hB6 stopped (2026-12-06 ~22:00)

Landed (all image identical): f236eee8 (CSoldierObject key function = AttachObject, its table being in
Soldier_object_attach's data; Soldier_object places weak GetAIDoodad const and both AsSoldierObject, decision (y);
CSoldierObjectWeapons.h with SwitchWeapon/SelectWeapon; sound, player_weapon, objcreate_collvol, bsbifunc_attach),
b551e56b (anim_callback_init combined move; CDrawContext tidy; Soldier_object_draw), f45f2ce9 (CAnimObject
SetScript/GetWorldLinearVelocity placed weak; CLine3 GetLength; capsule_capsule), dfac1bb3 (m_singleAnimEndsEvent;
bsbifunc_animevent, anim_callback_finish; shadow and compartment_nodeshadows onto IVolume.h), 822f6bdb (shadow,
compartment_nodeshadows onto CCharacterShadow.h; CVolSphere.h operator new pair; animated_volume;
player_weapon_object; AIFilter_soldier_update) and this batch.

Left (details and helpers in scratch/port1/hB6/notes.md):
- objcreate_german: move ready (SwitchWeapon(0); aim through m_doodad.m_soldier with SetAimDirection/
  SetAimPitchLimits/SetAimYawLimits over m_aimOffset and a float[4] at +0x3fb0) but CStaticObject.h (hA line)
  declares BSObjectTriggerEvent void; bsobject.cpp defines bool and german tests it.
- bsbifunc_debug: places CBullet::GetPosition weak, CBullet.h has it inline. Declaring it only verifies
  bsbifunc_debug and relabels anim_obj/collisionvolume/explosion_dtor, but sound (a weak dup of it) loses the
  copy's extab entries and its label-keyed pool references shift: unfinished.
- player_weapon_drawenabled needs CWeapon::CanAddAmo, i.e. WeaponProperties_struct complete in CWeapon.h.
- cdbobject_dtor onto CCDBObject.h: TestCollision overloads unreferenced plus a pool symbol; not examined.
- bsbifunc_anim (SetAnimationState result vs a body that returns nothing) and cdbgeom_volbox_ctor (needs the
  build to root a file-local function strip_unused drops) wait on policy/tools.
- The rest of item 6 (IVolume/CVolBox/CVolSphere/CAnimObject/CCDBObject/CBullet/CParticleSystem views) sits in
  units that also keep own CVector3/CMatrix/ISceneNode/... views: hA side first.
- hB7 batch 1 (decision (af)): CAnimObject::SetAnimationState is declared `long` in CAnimObject.h and anim_obj's body
  returns m_skinned's result (the first call's, or the second's when it queued): the original leaves exactly that in r3,
  so the `return` is byte-identical (anim_obj relabelled; header_change on CAnimObject.h: 61 users verified). No PC
  hazard left. bsbifunc_anim onto CAnimObject.h (its +0x2458/+0x2459 flags are m_movePending/m_useTranslation; the
  weak GetScriptObject comes from the header's inline).
- hB7 batch 2 (decision (ag)): unit manifests may list `rooted_locals`, file-local functions the unit places that
  nothing in it calls. SN's --strip-unused can only be rooted by global names, so data_strip.root_local_functions
  gives each a global size-0 label `<name>$root` in the link input (the function stays local, the bytes unchanged);
  the existing "global labels in kept code are roots" rule then keeps it. validate_units requires a stripping,
  file-scoped unit and a local function the unit places; port_unit takes `--rooted-local`, one_unit/try_header
  apply it; tests/test_rooted_locals.py. With it, cdbgeom_volbox_ctor onto CVolBox.h (IVolume's inline virtuals
  weak duplicates; its VECTOR3VIEW gone; the three-float `separate` overload rooted).

### Where hA8 stopped (2026-12-06, ~22:10)
Landed (all image identical): a16a766f mainloop_game + new BSGO_Player.h + CCamera SetNear/SetFar + ISceneNode
ClearNodes; a1719881 (z1) m_soldier typed CAnimatedPlayer*; acc28f6d player_crouch; 1938104d camera onto CMatrix.h;
b9fb9326 attachobject onto CPlayerObject.h; 883efb7f scene_update, bsbifunc_particle (AsThrownObject per (y));
3e7e06cc objcreate_bsgoplayer/_nonvis; f246a161 objcreate_volumes (BSGO_Basic::Destroy per (y)); 4d235971 BSGO_Basic
ctor + 8 units; 115cb123 player_ctor + CPlayerObject m_scriptObject typed BSGO_Player; 447f2004 objcreate_destroy.
Left for the next hA agent:
- BSGO: own BSGO_Basic views only in bsbifunc_fog (places GetScriptData's weak copy; the header keeps it inline) and
  bsbifunc_grenade (hB). BSGO_PlayerView casts in objcreate_createplayer/_german/_collvol (health +0x10, script data
  pointer +0x1c, four words from +0x30) wait on splitting BSGO_Player::m_scriptData.
- hearingvolume: parked on IVolume (CVolSphere.h's all-inline IVolume emits its table, RTTI and a .sdata2 constant
  the original does not have here); needs IVolume.h's table placed out of line (not an hA class).
- CStaticObject: try_header on its 24 own views: 17 no_compile (member spellings; the static_obj_* family are the
  class's own methods: a dedicated pass), the rest lost (bsbifunc_mmg function set, objcreate_setscript_static,
  objcreate_thrown text). Not attempted further.
- Parked with reasons in hA8's notes (scratch/port1/hA8/notes.md): SExtent float key (rmextents vs reserve), the
  GetPosition .sdata2 pool loss (bsbifunc_explosion, particlesystem, scene_visit), box_ivolume (inline budget),
  player_vec_sub (by-value __as__), compartment_volbox (z5), thrownbullet's CVector3, bsbifunc_makenoise (f1/f2),
  player_fastvec (explicit dtor instantiation), player_begincrouch (CLine3.h + CVolCapsule.h), bsbifunc_hiermap
  (CHierObject header).
- For hB5: player_draw (GetZoomType needs a shared cheats header) and bsbifunc_grenade (needs a GetSlotWeapon inline on
  CSoldierObject, plus its BSGO_Basic view) are the hB line's.
- PC hazards recorded: bsbifunc_mpplayer `(int)player->m_soldier` and bsbifunc_random `(int)GetScriptData()` store
  pointers in 32-bit script stack slots (ruling 9).
- hB7 batch 3: CWeapon.h includes game/WeaponProperties.h and gains the view-only inline CanAddAmo (ruling 11, name
  from player_weapon_drawenabled: maxReserve > m_reserve as unsigned); header_change: 25 users verified.
  player_weapon_drawenabled onto CWeapon.h (its CWeapon view gone; every WeaponProperties_struct user already used
  dB2's shared header). animplayer onto CWeapon.h (its view's +0x1e0 bit is m_drawEnabled, +0x288 m_fireTimer).

### hA9 (2026-12-06)
- Decision (ai): research/notes/pc-hazards.md is the one list of PC hazards (pointer in an int, index in a pointer
  slot, missing return values), collected from this file, disc-formats.md and ptr32.md with unit, line and reason.
  New hazards go there in the landing commit; this file only points to it.
- hB7 batch 4: CBullet::GetPosition is only declared in CBullet.h; bsbifunc_debug (whose span holds the original's
  weak copy) defines it `__declspec(weak)` (decision (y)) and moves onto CBullet.h/CPlayerObject.h. Users: anim_obj,
  collisionvolume, explosion_dtor relabelled; sound no longer compiles the copy, so its weak-duplicate entry, the
  copy's stripped extab/extabindex pair (@1155/@1156) and the now unreferenced external go, and its other stripped
  extab labels are renumbered by function (relabel.py's signature match pairs extab entries wrongly here:
  scratch/port1/hB7/exmap2.py maps each extabindex label to its function). Pool references are keyed by .sdata2
  offset and did not move. All 10 CBullet.h users verified.
- hB7 batch 4: cdbobject_dtor onto CCDBObject.h: CCDBObject's five inline TestCollision copies are weak duplicates
  (another cdbobject.cpp fragment places them at 0x8006fa2c..); the stripped extab pair is now IVolume's
  destructor's @29/@30.
- hA9, decision (ah): BSGO_Basic::Unlink(BSGO_Basic*& head) is an inline member in BSGO_Basic.h. Evidence: every inlined copy
  (objcreate_destroy: BSGO_Soldier/Tank/Destructable::Destroy) unlinks `this` through BSGO_Basic's own m_prev/m_next
  from a member function; bytes cannot tell a member from a free inline, the name is inferred. objcreate_destroy drops
  its file-local helper; 21 includers relabelled (decision (p)), 123 users verified.
- hA9: BSGO_Player.h splits m_scriptData[28]: +0x10 `int m_health` (first word of the script data; GetScriptData returns
  `&m_health`, the same addi as BSGO_Soldier's), +0x1c `void* m_handle` (CreateBSObject's `void** handle`, which it
  fills with the script object: bsobject.cpp's name), +0x30 `unsigned int m_proximityData[4]`. objcreate_createplayer,
  _german and _collvol drop their BSGO_PlayerView: CreatePlayer returns BSGO_Player* and works on
  &player->m_scriptObject with no casts. 86 BSGO_Player.h users unchanged; the 4 edited units verified.
- hB7 batch 5 (coordinator: IVolume's table out of line, decisions (x)/(y)): IVolume.h declares Create only (no
  inline body), which makes it IVolume's key function. Evidence: the original hearingvolume stores __vt__7IVolume
  (its CHearingVolume constructor builds two CVolSphere members) but does not emit the table, its RTTI or the weak
  copies, which an all-inline class would force; the weak copies (Create's included) are volume_query_test's.
  Which virtual was the key is not attested; Create is never called directly, so no caller's code changes.
  header_change on IVolume.h: 167 users, 140 unchanged; the 27 that compiled IVolume's table only for the all-inline
  class (PathNodeList_disable, Soldier_object_ctor, animated_volume, box_*, capsule_*, cdbgeom_volbox_ctor,
  cdbobject_dtor/_leaf, compartment_*, csg_volume, explosion_dtor, fiber, objcreate_*, particlesystem_visible,
  player_ctor, shadow, sphere, world_volume and others) drop those weak duplicates (table, 16 inline virtuals), the
  now unreferenced externals, the stripped table/extab objects and any stripped section left empty
  (scratch/port1/hB7/fixweak.py does it from the control object; remaining stripped @labels renumbered by
  function). All 167 verified. hearingvolume's IVolume obstacle is gone; see "Where hB7 stopped".

### Where hB7 stopped (2026-12-07)

Landed (all image identical): 674f2653 (SetAnimationState returns long with a byte-identical `return`, decision
(af), no PC hazard left; bsbifunc_anim), 2f1e3be5 (`rooted_locals` build support, decision (ag), with
tests/test_rooted_locals.py; cdbgeom_volbox_ctor onto CVolBox.h), 81cf08e6 (CWeapon::CanAddAmo on the shared
WeaponProperties.h; player_weapon_drawenabled, animplayer), 207bfe7a (CBullet::GetPosition placed weak in
bsbifunc_debug, sound cleaned; cdbobject_dtor onto CCDBObject.h), 02925830 (IVolume key function Create; 27 configs
drop IVolume's weak table copies).

Left (details in scratch/port1/hB7/notes.md):
- objcreate_german: waits on CStaticObject.h's BSObjectTriggerEvent result type (hA line; bsobject.cpp defines bool).
- hearingvolume: IVolume no longer blocks it; CBullet's SetExclusionPair/Penetrate need (y) placement there (CBullet.h
  declares only), m_owner cast to CStaticObject at its one use, file-local row/extent helpers.
- player_draw (shared cheats header for GetZoomType; hearingvolume's CheatsView is the same global) and
  bsbifunc_grenade (GetSlotWeapon inline on CSoldierObject), from hA8.
- The other CWeapon views (13 units) fail on their own hA-class views first.
- hA9: BSObjectTriggerEvent is declared `bool` (bsobject.cpp, the defining file, decision (c)) in CStaticObject.h and in
  every unit that declares it itself (was 38 void, 6 int, 6 bool); the 7 units that include CStaticObject.h and
  declared it void drop their copy. No caller tests the result through a void/int declaration, so the bytes are the
  same: 44 CStaticObject.h users + 37 other declarers verified.

### hB8 (2026-12-07)
- Tools: research/tools/fixweak.py (was scratch/port1/hB7/fixweak.py): after a header change stops a unit compiling
  weak copies (a class gets a key function, an inline becomes declared-only), it drops the weak/file duplicates the
  new compile no longer defines (and their unreferenced externals), the stripped objects it no longer has (named ones
  and the exception records of the dropped functions), renumbers the remaining stripped @N labels and resets
  linked_size. header_change.py runs it as a fallback after relabel (status FIXWEAK). move_header.py's relabel() now
  pairs exception records through the function each extabindex entry covers (extab_mapping) instead of in order
  among identical extab entries, which paired them wrongly when a function was added or dropped (hB7's sound case).
  Checked by replaying 207bfe7a's sound config change: fixweak reproduces it exactly.
- hA9, decision (y): BSGO_Basic::GetScriptData is only declared in BSGO_Basic.h (`void*`, returns 0); bsbifunc_fog, the
  fragment that places its one weak copy, defines it __declspec(weak) and drops its BSGO_Basic view. The 17 units
  that listed the copy as a weak duplicate stop compiling it (entries dropped with hB7's fixweak.py); 124 users
  verified. BSGO_Basic own views left: bsbifunc_grenade only (hB line).
- hB8 batch 2: include/game/Cheats.h, struct Cheats (g_cheats, 0x14 bytes, defined in Moh2.cpp; every name inferred).
  All 23 units with their own CheatsView moved onto it: Moh2 (defines it; its inline constructor is `Cheats() {
  Reset(); }`, Reset's store order +0x0d, +0x0e, +0x0c being the one Moh2's initialiser and mainloop both have, so
  mainloop's 14 stores became `g_cheats.Reset()`), ShellMenu_gallery (SetGlobalCheatStructure; config gains the
  include dir), AnimObjFactory, Pause, Soldier_object_attach/_draw, bsbifunc_cheats, explosion_dtor, hearingvolume,
  impact_dtor, player_beginupdate/_bullet/_draw/_weapon_draw, projectilebullet, scene_visit, static_obj_commit/
  _pathbegin, thrownbullet, weapon. ShellMenu_ctor and _cardquery declared a view they never used: dropped. Flags are
  bool (most views; Pause's `x = !x` toggles and thrownbullet's bool argument need it). Names by the readers
  (decision (c)): +0 m_invincible, +1 m_infiniteAmmo, +2 m_zoomCheat, +3 m_slowmoOnJump, +4 m_slowmo (Moh2's name),
  +8 m_bulletShield, +9 m_randomStaticMeshes, +0xa m_keepGrenadeSpeed, +0xb m_noMuzzleFlash (also big grenade
  explosions and undrawn projectile bullets), +0xc m_bigDamage (hits on soldiers), +0xd m_headShotsOnly, +0xe
  m_oneHitKills (hits on the player), +0xf m_invisibleSoldiers, +0x10 m_flag10 (only cleared). All 23 verified.
- hA9, item 5 start (static_obj_* family onto CStaticObject.h): static_obj_collisionid (IsVisible returns bool as the
  header; `include` added to its include dirs), static_obj_rows (the by-value row getters become file-local helpers
  over m_matrix, ruling 11), static_obj_bounds (its unknown58/5c virtuals are GetCollisionId/SetCollisionId; the
  header's placeholder +0x110 m_volume110 is the type-3 world volume, renamed m_worldVolume3 from this unit; it now
  compiles CStaticObject::SetCollisionId's inline copy, a weak duplicate of objcreate_dump's 0x8002ecd8). 46
  CStaticObject.h users verified.
- hB8 batch 3 (ruling 11): CSoldierObject::GetSlotWeapon(int), the weapon in a slot or the current one for a
  negative index, is a view-only inline in CSoldierObject.h (name inferred from bsbifunc_grenade). bsbifunc_grenade's
  mixed "CPlayerObject" view (m_weapons at +0x4010 is CSoldierObject's; GetCurrentWeapon/GetWeapon are the player's)
  is gone: the soldier cases (SetGrenadeSlot, GetWeaponInfo 2, GetWeaponType 2, GetSoundInfo 2) cast GetSceneNode()
  to CSoldierObject*, the player cases to CPlayerObject* (ruling 5); it is on CWeapon.h (+0x286 is m_loaded),
  CPlayerObject.h, CPlayerWeaponObject.h and BSGO_Basic.h (GetSceneNode's inline copy is a weak duplicate; the
  soldier script data at +0x80 keeps its ScriptDataView through a cast of GetScriptData's void*). header_change on
  CSoldierObject.h: 37 users, 7 relabelled (bsbifunc_dump, bsbifunc_mpprompt, explosion_dtor, objcreate_collvol,
  player_commit, player_updateai, sound), all verified.

### Where hA9 stopped (2026-12-07, ~01:15)
Landed (all image identical): 47f6bb5e research/notes/pc-hazards.md (decision (ai)); 3bd9613b BSGO_Basic::Unlink member
(ah); ed30b155 BSGO_Player script-data split (createplayer/german/collvol off BSGO_PlayerView); d85304da
BSObjectTriggerEvent bool everywhere (hB8 told); d8aad9a3 GetScriptData placed weak in bsbifunc_fog (y); 4a2cb74a
static_obj_collisionid/_rows/_bounds onto CStaticObject.h.
Left for the next hA agent (details: scratch/port1/hA9/notes.md):
- Item 5, the rest of the static_obj_* family: first give CStaticObject.h one `MotionKey` definition (setpos, anim,
  attempt and thrown_obj each define it; setpos's is CVector3 position + CQuaternion rotation), rename the placeholder
  m_flag1e0_02 to setpos's m_reverse, then setpos, scale, pathbegin, setlight (few member mismatches), then
  commit/attempt/dtor (10-14 each) and static_obj_type (lost: weak-copy placement).
- hearingvolume: IVolume is out of line now; waits on hB8's CBullet SetExclusionPair/Penetrate placement.
- BSGO own views: bsbifunc_grenade only (hB line). BSGO_Player is complete for the known users.
- hB8 batch 4 (decision (y)): CBullet.h only declares SetExclusionPair and Penetrate; hearingvolume (whose span holds
  the original's weak copies) keeps its `__declspec(weak)` definitions and drops its own CBullet view for CBullet.h.
  On the header, hearingvolume also compiles CBullet's inline GetForward and AsProjectile: weak duplicates (anim_obj
  places them), GetForward's exception record stripped (@188/@189), the stripped ISceneNode::GetTMLocalToWorld
  record renumbered @348/@349 -> @360/@361. header_change on CBullet.h: 10 users, animplayer FIXWEAK (it no longer
  compiles Penetrate: weak duplicate and external dropped), the rest unchanged. hearingvolume's own CStaticObject,
  IVolume, CVolSphere and CHearingVolume views are left for the hA line.
- hB8 batch 5: objcreate_german onto CSoldierObject.h/CWeapon.h (BSObjectTriggerEvent settled bool, d85304da). Its
  CWeapon/WeaponView/AnimDataView/SoldierAimView/CSoldierObject views are gone: SelectFirstWeapon is the header's
  SelectWeapon(0) (same body); the aim view was the soldier reached through m_doodad.m_soldier, so CSoldierObject.h
  gets `float m_aimLimits[4]` at +0x3fb0 (was unknown3fb0[16]) and view-only inlines SetAimDirection (m_aimOffset),
  SetAimPitchLimits, SetAimYawLimits (ruling 11, names inferred from objcreate_german). The SetCollisionId call goes
  through `(ISceneNode*)soldier` (decision (n): the original emitted ISceneNode's weak copy, not CAnimObject's).
  Stripped labels relabelled against a HEAD control.
- hB8 batch 5: AISoldierDoodad (CAISoldierDoodad's defining file) onto CMatrix.h (GetPos for its GetTranslation),
  CAIFilterRealPosition.h (passed to FireMMG as `(CVector3&)target`, ruling 5), CWeapon.h and CSoldierObject.h, which
  gets view-only GetCurrentWeapon/GetWeapon(int) and IsReloading/FinishReloading (in CSoldierObjectWeapons.h; names
  inferred from AISoldierDoodad). Its CAISoldierObject view stays (no header yet). header_change on CSoldierObject.h
  + CSoldierObjectWeapons.h: 56 users, bsbifunc_dump and player_commit relabelled, all verified.

### hA10 (2026-12-07)
- Item 5, MotionKey: the one definition is MotionData.h's (`CVector3 m_position; CQuaternion m_rotation;`, 32 bytes);
  setpos (StaticMotionKey position/rotation), anim, attempt and thrown_obj all agree on it. CStaticObject.h keeps the
  forward declaration (m_keys is a pointer) with a comment naming MotionData.h; users that index keys include it.
  static_obj_anim drops its own MotionKey. Placeholders renamed from the defining file (decision (c)): +0x1e0 bit 6
  m_flag1e0_02 -> m_reverse (PlayAnimation's negative-speed flag, setpos's name), +0x214 m_drawMode -> m_animFrame
  (the current frame: PlayAnimation starts it at m_animStart, static_obj_anim steps and wraps it; only anim used it).
- static_obj_setpos onto CStaticObject.h (Stop/StartMotionPlayback, PlayAnimation, the light-volume forwards, SetBasis,
  SetPosition, SetTMLocalToWorld): its +0x180 is m_animRotation, +0x150 m_rotation, +0x140 m_keyRotation, +0x130
  m_keyOffset; the by-value position row is a file-local helper over m_matrix (ruling 11, as static_obj_rows). The
  EBSEventEnum parameters go into the header's int members unchanged. 46 CStaticObject.h users verified.
- hB8 batch 6: include/game/CWeaponFactory.h (the declarations and data members of weaponfactory.cpp's view, 0x1c
  bytes; g_WeaponFactory and g_pWeaponFactory, both defined in mainloop.cpp). All 10 units with their own view moved:
  weaponfactory (defining file; its inline LoadMeshes/ReleaseMeshes helpers are file-local functions taking the
  factory, decision (ah): nothing shows they are members; same bytes), mainloop, Soldier_object_attach/_cleanup/
  _draw, Tank_object, player_respawn, player_weapon_object_init, bsbifunc_dump, bsbifunc_mpprompt. All verified.
- static_obj_scale onto CStaticObject.h (SetMovementPath, Scale/Rotate/TranslateFromScript): CalculateMovementTime is
  declared `inline` in the header and defined in static_obj_scale (decision (z3); name as in Rising Sun). +0xec is
  `CPlayerObject* m_pathLeader` (was `int`, a pointer-in-int: pc-hazards.md "Fixed"); scale's own names map to the
  header's (+0xf4..+0x100 m_yawRate/m_pitchRate/m_maxTurnRate/m_turnAccel, +0x160 m_velocity, +0x190
  m_scriptRotation, bit 2 m_scriptTurn).
- static_obj_pathbegin onto CStaticObject.h, CPlayerObject.h (the leader's GetPosition) and CAISplinePathTraversal.h
  (gains GetFinalPointForward/GetNextPointForward, out of line in AISplinePath_finalpoint): its own ISceneNode,
  CStaticObject, traversal, owner and script-object views are gone. The collision event's first word is the object's
  script object (`BSObject*`, the header's m_script); +0x70 is m_matrix.pos (a file-local row helper); +0x170
  m_pathPosition, +0x1e8 m_pathDest, +0x1f8 m_pathSpeed; bit 1 m_scriptMove. It now compiles the inline
  ISceneNode::AsPlayerObject/GetScriptObject and CStaticObject::TriggerScriptEvent: weak duplicates of Moh2's and
  attachobject's copies (strip_unused, move_header's weak_layout parks their exception records). It keeps its 16-byte
  CAIFilterRealPosition view (built from a CVector3; the shared header's is 12 bytes) and reads the leader's position
  through a `CVector3&` cast. 48 CStaticObject.h/CAISplinePathTraversal.h users verified.
- hB8 batch 7: include/game/CBulletFactory.h (bulletfactory.cpp's CBulletFactory and its CBulletFactoryHelper
  template, declarations only; g_BulletFactory and g_pBulletFactory from mainloop.cpp). Moved: bulletfactory (defining
  file; includes ISceneNode.h for EClsnId instead of its own empty enum; the bullet-type enums are guarded
  GAME_EBULLETTYPES as in the header), mainloop, weapon, bsbifunc_dump, bsbifunc_mpprompt. All verified.
  projectilebullet and thrownbullet keep their one-method CBulletFactory views: they have their own CVector3/
  ISceneNode views, which the header needs (hA classes first).
- hearingvolume onto CHearingVolume.h (with IVolume.h/CVolSphere.h through it; hB8 had placed CBullet's
  SetExclusionPair/Penetrate): its own CStaticObject, IVolume, CVolSphere and CHearingVolume views are gone. The owner
  stays the header's `IMovingSceneNode*` with no cast at all (GetWorldLinearVelocity is a virtual call either way; the
  unit now compiles IMovingSceneNode's inline copy, a weak duplicate of Moh2's 0x8001ae80). Row and sweep-extent
  accessors are file-local helpers (ruling 11); SortKeyView stays a file-local record view. Stripped @labels relabelled.
- hB8 batch 8: weaponfactory onto CWeapon.h (decision (a)): its CWeapon view's +0x24 m_next is CStaticObject's
  m_link; the free/active lists store CWeapon* into it (implicit upcast) and read it back as `(CWeapon*)w->m_link`, the
  DestroyWeapon walk takes `(CWeapon**)&current->m_link` (pointer casts, ruling 5; same bytes). Its own
  EWeaponTypes went with the view. Verified.
- static_obj_type onto CStaticObject.h (decision (y)/(ab)): GetObjectType is declared only in the header and
  static_obj_type, which places the original's weak copy, defines it __declspec(weak); AsThrownObject's weak duplicate
  entry is dropped (the header declares it only; bsbifunc_particle places it). Its script-owner/BSObject view stays
  (BSObject is not a CStaticObject.h class). The other CStaticObject.h users that compiled GetObjectType's inline copy
  drop it (fixweak via header_change).
- static_obj_dtor onto CStaticObject.h (both constructors and the destructor): its data24..data230/flag views map onto
  the header's names; the collision id is set with `(EClsnId)-1` (ruling 10); the constructor's
  `CStaticObject::MotionFrame*` argument goes into m_keys through a pointer cast (ruling 5). Note: the mangled
  constructor name suggests the original type of +0x248 was `CStaticObject::MotionFrame*` (so MotionData.h's MotionKey
  may be that nested type); not renamed (MotionData.h is a disc header; a policy call). Stripped @labels relabelled.
- hB8 batch 9 (item 3 record, done under item 1's view cleanup): include/game/BulletProperties.h holds
  ProjectileBulletProperties_struct (64 bytes) and ThrownBulletProperties_struct (76 bytes), the bullet parameter
  file's records (the struct names are CBulletFactoryHelper's template arguments), merged from bulletfactory (the
  loader: weight, spriteName, sprite, canCook), projectilebullet (damage, life, width) and thrownbullet (friction,
  bounce, damage, explosionRadius, fuse, bounces). +0 keeps bulletfactory's name `weight` (GetBulletWeight; the
  bullets scale their speed by it: decision (c)); the sprite slot is GAME_PTR32(CSprite) as in WeaponProperties.h.
  All three units off their own views, verified; disc-formats.md row updated.
- static_obj_commit onto CStaticObject.h (OnCollision, Draw, CommitUpdate, Commit*MotionUpdate, AttemptUpdate): its
  "matrix listener" view is the type-3 world volume (`m_worldVolume3->TransformedCopy(*m_localVolume, m_matrix)`, slot
  +0x10), the mesh's IsLit is CStaticMesh::IsLightingEnabled (same slot), the attached light gets its transform through
  `((IMovingSceneNode*)m_attachedLight)->SetTMLocalToWorld` (ruling 5; CLight has no shared header, a reinterpreting
  cast that assumes CLight's IMovingSceneNode base is at offset 0). Those three inline copies are weak duplicates of the
  original copies (0x800acfac, 0x8001ae54, 0x8001c0c8). AttemptCollisionDamage, which the original's OnCollision
  auto-inlines from the same file, is compiled here before its use as a file duplicate of static_obj_pathbegin's copy
  (was an in-class inline in the view).
- static_obj_attempt onto CStaticObject.h (Attempt*MotionUpdate, BeginUpdate, BeginAnimMotionUpdate): the matrix
  listener is the world volume (`m_worldVolume->TransformedCopy(*m_localVolume, m_matrix)`, GetExtents); extent nodes
  through file-local helpers over ISceneNode's m_extent* words; MotionKey from MotionData.h. BeginScriptMotionUpdate
  (no symbol; name inferred from its siblings) is declared `inline` in the header and defined here (z3);
  BeginPathMotionUpdate, out of line in static_obj_pathbegin and auto-inlined by the original's BeginUpdate, is
  compiled here as a file duplicate (as commit's AttemptCollisionDamage). IVolume's TransformedCopy/GetExtents and
  CStaticObject::TriggerScriptEvent copies are weak duplicates (strip_unused; weak_layout).
- static_obj_anim: its unused MeshView/MatrixListenerView/ExtentNodeView declarations dropped (tidying).
- static_obj_setlight onto CStaticObject.h (SetAttachedLight, HandleBulletCollision): the view's "GetOwnerNode" at
  slot +0x148 is AsHierTankObject (from __vt__13CStaticObject); its CTankObject result is read as a scene node through
  a pointer cast (CTankObject has no header). +0x1e4 is m_mechFlags; the light's transform goes through
  IMovingSceneNode's SetTMLocalToWorld slot (its CLight view is gone). AsHierTankObject's and SetTMLocalToWorld's
  inline copies are weak duplicates (0x800201ec, 0x8001ae54). Its CBullet/CThrownBullet views are the hB line's.
- hB8 batch 10: box_dtor (its IVolume and CVolBox views) and cdbobject_intersect (its CVolBox view) onto CVolBox.h
  (try_header "kept"; move_header). try_header on the other hB-class units without hA-class views: lost/no_compile
  (CSoldierObject: alarm, animintf, bsbifunc_mood, bsbifunc_soundinfo; CBullet: bullet, player_bullet, world_object;
  CAnimObject: bsbifunc_collision, player_weapon_object_head; CParticleSystem: its 5 particlesystem_*/bsbifunc
  units; CPlayerWeaponObject: player_init, player_weapon_object_init, player_weapon_selectable; CVolBox:
  box_dispatch, cdbgeom_volbox). Details in scratch/port1/hB8/notes.md.

### hC2 (2026-12-07): CVector3/CMatrix own views
- Baseline at b48ba0e3 (try_header): CVector3 39 own views (7 no_compile, 32 lost), CMatrix 24 (21 no_compile, most of
  them the unit's own CVector3 view, 3 lost). Ranked list: scratch/port1/hC2/notes.md.
- hC2 batch 1: CMatrix.h gets `void GetFront(CVector3& v) const { v = GetRow(1); }` (view-only, ruling 11; name and
  form inferred from AIObject_visionseek and the CCoverPoint units, whose views all had it with their
  CAIFilterRealVector3). AIObject_visionseek, CoverPoint_collision, CoverPoint_modified and CoverPoint_peek drop their
  CMatrix views and call `matrix.GetFront((CVector3&)v)` (ruling 5: CAIFilterRealVector3 has no shared header yet and
  its views copy 16 bytes as CVector3 does). `(CVector3&)v = matrix.GetFront()` keeps three of them but swaps
  visionseek's two stack temporaries: the inline's own GetRow temporary is what the original had. matrix_ps (matrix.cpp,
  CMatrix's own file) onto CMatrix.h: m[i][j] become the rows (right/front/up/pos .x..w), locals that shadowed the
  rows renamed (Orthonormalize rightRow/upRow, FastInverse r/u/f/p, Inverse's sums positive/negative), Transpose
  indexes a local `float (*m)[4] = (float (*)[4])&right` (CVector3::operator[] changes the loop's unrolling).
  header_change on CMatrix.h: 246 users, 45 relabelled (decision (u)/(p)), all verified.
- hB8 batch 11 (decision (n)): bsbifunc_collision onto CAnimObject.h and animintf onto CSoldierObject.h (their empty
  or one-method CAnimObject/CSoldierObject views gone). The originals emitted
  ISceneNode's weak SetCollisionId / TriggerScriptEvent copies, so those calls go through `(ISceneNode*)` (on the
  header CAnimObject's/CStaticObject's would be called and emitted instead).
- hC2 batch 2: quaternion_matrix onto CMatrix.h (its own sqrtf was msl_sqrtf.h's; constant-index elements become
  the rows, the variable-index ones in SetFromMatrix `(&mtx.right)[i][j]` through CVector3::operator[], same code);
  box_create onto CMatrix.h (stripped extab labels renumbered only). bsbifunc_getpropbyid and bsbifunc_getobjinfo onto
  CVector3.h: their views' member-wise operator= was the only difference; the header's copy is the original's
  block copy, so the member-wise stores are written as `Set` (getpropbyid: the trigger position, in place of
  `position = CVector3(...)`; getobjinfo case 24: `selfPos.Set(pos.x, pos.y, pos.z)`). Not moved: player_ctor (its
  own CPlayerObject view puts matrices at 8-aligned offsets; hA line's CPlayerObject question, not CMatrix's).
- hB8 batch 12 (decision (y)): bullet.cpp (CBullet's defining file) onto CBullet.h. The weak copies bullet.cpp places
  (IsDrawEnabled, GetRightward, GetUp, GetTMLocalToWorld, both AsBullet, in that order) are now only declared in
  CBullet.h and defined __declspec(weak) in bullet.cpp (inline in the header, the compiler emitted them in another
  order). On the header bullet.cpp also compiles the inline GetForward, GetDamage, GetScriptBulletType, GetFiredBy,
  AsThrown, AsProjectile and GetVelocity: weak duplicates (anim_obj / Soldier_object_attach place them), GetForward's
  exception record stripped (@75/@76). header_change on CBullet.h: 11 users, anim_obj, collisionvolume,
  explosion_dtor, hearingvolume and sound relabelled, all verified.
- objcreate_swap and objcreate_thrown onto CStaticObject.h (try_header moves): swap needed only a relabel; thrown
  compiles CStaticObject's inline SetCollisionId/GetScriptObject (weak duplicates of 0x8002ecd8, 0x8001f824) and keeps a CThrownObject view whose CleanUp is the first slot after CStaticObject's (+0x164; the
  view's eight placeholder slots overlaid the header's motion-update slots).
- CStaticObject::SetScript declared only in the header; objcreate_setscript_static, which places the original's weak
  copy, defines it __declspec(weak) on the header (decision (y); `include` added to its include dirs). static_obj_type,
  weapon and objcreate_thrown drop their copies (fixweak via header_change, 59 users verified).
- Tank_object onto CStaticObject.h (m_tm -> m_matrix, m_flag1E0 -> m_damageable; AsThrownObject/SetScript weak
  duplicates dropped by fixweak). Its own CHierObject view's first padding becomes unknown280[1216]: the view had
  placed CStaticObject's end at 0x250, the header's class is 0x280 (hierobject family). Open question for the header
  line: CStaticObject's real size (0x250 vs 0x280; the 0x30 may be CAttachableObject's members, which hierobject's
  view folds into CStaticObject). Absolute offsets in Tank are unchanged.
- Left on CStaticObject views: attachobject (moves but its placed weak copies' order changes: IsDrawEnabled gets
  emitted and placed first; needs (y)/(ab) placement work), bsbifunc_mmg (z5), hierobject, scene_now/visit (ISceneNode
  pools), soundschedule, bsbifunc_mpprompt, Soldier_object_attach (msl_sqrtf clash), thrown_obj (own CVector3; hC2).
- soundschedule onto CStaticObject.h: its view's GetSpeed is a file-local helper over m_velocity (ruling 11); +0x80
  m_speedScale, +0xdc m_pathMaxSpeed, +0x104 m_pathState; the header's IsFollowingPath compiles to the same weak copy.
  Its own `enum EBSEventEnum {}` gets the header's GAME_EBSEVENTENUM guard.
- CPlayerObject::GetScriptObject declared only in CPlayerObject.h; objcreate_playerscript, which places the original's
  weak copy, defines it __declspec(weak) on the header (decision (y); `include` added to its include dirs; its own
  CPlayerObject view is gone). UserInterface_drawcompass, UserInterface_update, player_dtor, player_health and
  player_respawn drop their copies (fixweak via header_change; 91 users verified).
- AIFilter_caifilterobject_dtor onto CAIFilterObject.h: the destructor is the header's key function, so the fragment
  compiles __vt__15CAIFilterObject: listed as a file duplicate of AIFilter.cpp's original table (0x80183800; data
  section stripped), its four out-of-line slots as externals, SetMoveTarget/GetLookDirection as weak duplicates. Its
  view's trick (declaring ChooseTarget first so no table is emitted) is gone.
- Parked: AIFilter_tank_dtor/_soldier_dtor/_player (their dtors auto-inline AIFilter.cpp's ~CAIFilterObject; tried
  the file-duplicate form on tank_dtor: verifies the function set but a 0x24-byte .data object appears; not chased);
  collision onto ISceneNode/IMovingSceneNode/CPlayerObject (its GetAnimController/GetPlayerObject view slots are
  AsMovingNode (+0x6c, then IMovingSceneNode::Reset) and AsPlayerObject (+0x9c); compiles with six weak duplicates but
  two registers swap; WIP at scratch/port1/hA10/coll_moved_wip.cpp/.json).
- hB8 batch 13: player_weapon_object_head's CAnimObject view and player_weapon_selectable's CPlayerWeaponObject view
  go. CPlayerWeaponObject.h's m_selectable (+0x31d2 bit 2) is `bool : 1` (IsSelectable returns it; as unsigned char
  the return normalised it, which the original doesn't): header_change 20 users unchanged. The head unit's
  CPlayerWeaponObject::Init calls the base as `((CAnimObject*)this)->CAnimObject::Init()` (its own
  CPlayerWeaponObject view isn't derived yet; on the header CAnimObject::Init is virtual and the original's call is
  direct). Both verified.
- hC2 batch 3: TibText onto CVector3.h and CMatrix.h: its view's (fff) constructor stored z, y, x; the two zeroed
  vectors are `CVector3 v; v.Zero();` (the header's inferred Zero, `x = y = z = 0.0f`, stores z first), same code.
  vector (vector.cpp, CVector3::Constrain, the class's own file) onto CVector3.h (config gains `include`): the
  target's share `*this += targetWeight * target` with its own member-wise operator* becomes the original's
  weak-copied members, `CVector3 t; t.Scale(target, targetWeight); Add(t);` (the header's operator* through the
  (fff) constructor swaps y/z loads).
- hB8 batch 14 (decision (c), placeholders): CBullet +0x90 data90 -> m_life (a countdown: projectilebullet's
  m_life, thrownbullet's m_detonationTime, bsbifunc_grenade's m_timer all read it at +0x90), +0x94 data94 ->
  m_closest (scene_fast keeps the nearest hit there; Shutdown sets FLT_MAX). bullet.cpp and scene_fast renamed,
  CBullet.h users unchanged. This also settles the apparent CThrownBullet layout clash: thrownbullet's view puts
  those two in the derived class, but they are CBullet's; CThrownBullet's own members start at +0xa0 (m_type +0xa4),
  as CProjectileBullet's do.
- hC2 batch 4: Soldier_object_bounds onto CVector3.h and CMatrix.h. Its view's pair-cast copy constructor made the
  aim matrix's three row copies keep their returned temporaries (frame 176 vs 128 on the header); with the header the
  same code comes from declaring the vectors and assigning the rows (`CVector3 right; right = m_aimMatrix.GetRight();`,
  the T1 assignment form of cvector3-header-variants.md). Its own MSHAttachNode goes too (StaticMeshFile.h's, defined
  once CMatrix.h is in; `m_nameCrc` -> the header's `m_crc`, same compare).

### Where hA10 stopped (2026-12-07)
Landed (all image identical; hashes in research/log/autopilot.md): MotionKey from MotionData.h with m_reverse/m_animFrame
and static_obj_setpos; static_obj_scale/_pathbegin (m_pathLeader typed); hearingvolume; static_obj_type/_dtor
(GetObjectType placed weak); static_obj_commit/_attempt/_setlight (file duplicates for same-file auto-inlining);
objcreate_swap/_thrown/_setscript_static, Tank_object, soundschedule (SetScript placed weak); CPlayerObject::
GetScriptObject placed weak in objcreate_playerscript; AIFilter_caifilterobject_dtor onto CAIFilterObject.h (2ac103ae); the
regenerated layout tables (decision (ak): 79 conflicts, 77 member + 2 width, down from 90 at ca8c627f).
Left for the next hA agent (details: scratch/port1/hA10/notes.md):
- CStaticObject own views: attachobject (moves, but its weak copies' order changes; (y)/(ab) placement), bsbifunc_mmg
  (z5), hierobject, scene_now/scene_visit (ISceneNode/CScene link views), bsbifunc_mpprompt and Soldier_object_attach
  and thrown_obj (CVector3: hC2's), and the question of CStaticObject's real size (0x250 vs 0x280; Tank_object).
- CAIFilterObject: tank_dtor/soldier_dtor/player need AIFilter.cpp's ~CAIFilterObject as a file duplicate (a .data
  object appears; not chased); AIFilter_queries (.sdata2).
- collision onto ISceneNode/IMovingSceneNode/CPlayerObject: two registers swap (WIP in scratch/port1/hA10).
- CCamera views need CPlane's API (box_visibility's FrustumPlane::GetDistance) and CVector3 (hC2).
- hB8 batch 15: include/game/CThrownBullet.h (CBullet subclass) from thrownbullet.cpp's class, on the shared
  BSGO_Dummy.h (0x18: thrownbullet's m_self at +0xc0 is the dummy's m_sceneNode) and CLightVolumeManager.h (4 bytes;
  thrownbullet's view gives it 0x1c, the other 24 bytes are unknown0d8). +0x90/+0x94 are CBullet's m_life/m_closest
  (batch 14); m_type (+0xa4) is int (sound, player_bullet compare it signed); +0x1fc m_impacts (sound's name).
  GetFiredBy is declared only, static_obj_firedby defines its weak copy (decision (y)); the other weak inlines keep
  thrownbullet's bodies. Moved (try_header kept): bsbifunc_animevent, explosion_dtor, sound (checks +0xa4, +0x1fc),
  static_obj_firedby (+0xac); bsbifunc_grenade (its m_timer is m_life). Left with own views: thrownbullet (own
  CVector3/ISceneNode/CBullet views), anim_obj, Soldier_object_attach, player_bullet, static_obj_setlight, weapon
  (their own CVolFiber/CBullet/ISceneNode views), bulletfactory (its pool view links bullets through +0xa0,
  named next; see scratch/port1/hB8/notes.md).
- hB8 batch 16: CThrownBullet +0xa0 is m_next, CBulletFactory's free/used list link; bulletfactory's CThrownBullet
  view goes (onto CThrownBullet.h). Its CBulletFactoryHelper::DestroyBullet called slot +0x128 as `unknown128`:
  that is Shutdown in both bullet tables, so the call is `bullet->Shutdown()` and bulletfactory's CProjectileBullet
  view names that slot Shutdown. All CThrownBullet.h users verified.
- hA11 batch 1 (decisions (am), (an)): CStaticObject's size is 0x280, settled: staticobjfactory's
  `new CStaticObject[n]` passes element size 640 to __construct_new_array (0x800b2ec0; CHierObject's is 1856,
  CTankObject's 4096), and CHierObject's own members start at +0x280 (Tank_object). Tank_object's old 0x250 end was
  a view. `CStaticObject::MotionFrame` is now a real nested struct (CVector3 m_position, CQuaternion m_rotation:
  MotionData.h's MotionKey layout) and m_keys is `MotionFrame*`; static_obj_dtor stores the constructor's frame
  pointer without a cast, static_obj_setpos/_attempt no longer include MotionData.h. header_change: 60 users
  unchanged, the 3 edited units verified.
- hA11 batch 2: collision onto ISceneNode.h/IMovingSceneNode.h/CPlayerObject.h (its ISceneNode, CAnimController and
  CPlayerObject views go). The view's GetAnimController/GetPlayerObject slots are AsMovingNode (+0x6c) and
  AsPlayerObject (+0x9c); the call on the result is slot +0xe0, IMovingSceneNode::Halt (0x8001ae4c), not Reset
  (+0xdc): hA10's "register swap" was that slot. The volume kind is `(ISceneNode::EVolumeType)volumes[m_volume]`
  (ruling 10). AsMovingNode, AsPlayerObject, AttemptUpdate, CommitUpdate, GetWorldBoundingVolume and Halt are weak
  duplicates. Verified.
- hA11 batch 3: attachobject onto CStaticObject.h. Its placed weak copies (TriggerScriptEvent, both AsStaticObject,
  IsDrawEnabled, GetAttachedLight, in that order at 0x80097260..0x800972a4) follow the inline definitions' order, so
  CStaticObject.h now declares IsDrawEnabled after the const AsStaticObject. It overrides ISceneNode's slot, so the
  table is unchanged (decision (x)). The other weak copies stay in the header: their originals lie in this span, and
  every other includer's copy is a stripped duplicate. fixweak dropped AsThrownObject/SetScript from attachobject's
  weak_duplicates (both are declared only now; decision (y)), and m_tm became the header's m_matrix. header_change:
  63 users unchanged, weapon relabelled (decision (p)).
- hB8 batch 17: include/game/CProjectileBullet.h from projectilebullet.cpp's class (+0xa0 m_next, the factory's list
  link as in CThrownBullet). bulletfactory's view moved. projectilebullet itself and Moh2 (a one-line InitClass view)
  keep their own: both have their own CVector3 view (hC2) first.
- hA11 batch 4: AIFilter_tank_dtor and AIFilter_player onto CAIFilterObject.h. Their derived destructors auto-inline
  AIFilter.cpp's ~CAIFilterObject, so each defines it before use as a file duplicate (hA10's fdmove.sh). The "0x24-byte
  .data object" hA10 saw is CAIFilterObject's table, which that definition emits (it is the key function); it is a
  file duplicate too (original 0x80183800, in AIFilter_caifilterobject_dtor), and the unit's .data goes into
  stripped_sections. strip_unused is on; GetLookDirection/SetMoveTarget are weak duplicates; weak layout via
  move_header. AIFilter_soldier_dtor is left: it has .data of its own, so the table copy would be a stripped_object,
  and project_build only lets a stripped object that is in the target be a weak duplicate, not a file duplicate
  (a tools/ change, outside this agent's paths).
- hA11 batch 5 (decision (ao)): base-at-offset-0 casts between scene-node classes, found with clang's AST
  (scratch/port1/hA11/casts.py: CStyleCastExpr <BitCast> between class pointers, every C++ unit). Where the class has a
  shared header, the unit now includes it, so the C-style cast is a static_cast (same bytes): scene (CPlayerObject.h,
  CCamera.h), propdat, AIPlayerDoodad, static_obj_commit (CPlayerObject.h; its cast is now the implicit upcast),
  particlesystem_visible (CCamera.h; relabelled), bsbifunc_attach, bsbifunc_floatingbone, bsbifunc_mountedmg,
  bsbifunc_obstacle (CStaticObject.h). The rest (CLight, CTankObject, CHierObject, CWorldObject, CAttachableObject
  without shared headers; hB-line units forward-declaring CWeapon/CAnimObject/CPlayerObject) are listed in
  research/notes/pc-hazards.md "Casts that assume a base class at offset 0".
- hC2, decision (al) (mD's player.cpp merge request): the shared headers now have the inline costs the original
  shows under `-inline auto,deferred` with an inline budget (inlined at cost <= 32; measured as
  `#pragma inline_max_size(N)` flip points on a synthetic probe): CVector3's (fff) constructor writes through Set
  (cost 28 -> 38), operator= returns by value as the original's one out-of-line __as__ (player.cpp) does (22 -> 36);
  CMatrix's rows are `CVector3Base` (the plain base) instead of CVector3, so CMatrix() costs 17 (was 47) and its copy
  10 (was 40). CVector3 gains `CVector3(const CVector3Base&)` and `operator=(const CVector3Base&)` (the same copies as
  the copy constructor/operator=) so rows read as vectors as before. CBullet.h's row accessors go through the CMatrix
  getters (thrown_obj, which keeps its own CVector3 view, includes CBullet.h); light and thrown_obj read rows with a
  `*(const CVector3*)&m.row` cast (ruling 5), quaternion_matrix indexes `(const float (*)[4])&mtx.right`.
  header_change on CMatrix.h + CVector3.h + CBullet.h: 325 users, 54 relabelled, 0 failed. The by-value operator=
  no longer leaves a dead copy anywhere (the earlier note against it predates the whole-union copy).

### Where hC2 stopped (2026-12-07)
Landed (all image identical): c77c2575 (CMatrix::GetFront(CVector3&); visionseek, 3 CoverPoint units, matrix_ps),
78ff4a0d (quaternion_matrix, box_create; bsbifunc_getpropbyid, bsbifunc_getobjinfo), 423848b2 (TibText, vector),
165c5a59 (Soldier_object_bounds), 8dca2ed6 (decision (al): inline costs). Own views: CVector3 39 -> 34, CMatrix 24 -> 15.
Left (details and tried forms: scratch/port1/hC2/notes.md), all code-level on their own views:
- CVector3: thrown_obj/thrownbullet (ConstrainVelocity FPR saves), CoverPoint_invalidate and capsule_dispatch/_2,
  AIFilter_collisiondist (constructor-less views: FPR saves), box_sphere, box_line, box_testtriangle, plane_ctor,
  particlesystem_cpropertyparticlesystem_dtor, AIFilter_linechecks (register colouring), bsbifunc_makenoise(_bi) (z,y,x
  copy order), projectilebullet (a free operator+ compiles, one function's scheduling differs), AnimObjFactory (needs
  a CVector3::EndianSwap inline), cdbgeom (own by-value operators), light (Normalize form), cdbobject_leaf (CPlane),
  weak-copy fragments under (z5) (cdbgeom_vector, compartment_volbox, player_vec_add/_sub, box_ivolume,
  cdbgeom_triangle_ctor/_line, particlesystem_active, AISplinePath_segment), Moh2/fiber/sphere/player_begincrouch/
  player_beginupdate (CLine3 copy inside an inline: stores through the inline's `this`), Soldier_object_attach (hB).
- CMatrix: the units above that also have a CMatrix view, and player_ctor (its own CPlayerObject view's 8-aligned
  matrices: hA line). CAIFilterRealVector3 (28 own views, sizes 0xc/0x10) has no header yet.

### Where hB8 stopped (2026-12-07 ~02:45)
Landed 18 batches (78c3213e .. this one; list and details in scratch/port1/hB8/notes.md): fixweak.py and extab pairing
in move_header.relabel; new shared headers Cheats.h, CWeaponFactory.h, CBulletFactory.h, BulletProperties.h,
CThrownBullet.h, CProjectileBullet.h; GetSlotWeapon and the aim/weapon inlines on CSoldierObject.h; CBullet's
weak copies declared only, placed by hearingvolume/bullet.cpp (decision (y)); CBullet +0x90 m_life, +0x94 m_closest.
Left, in order of value:
- player_weapon_object_head onto CPlayerWeaponObject.h: it defines IsVisible, the header's first virtual, so on the
  header it emits __vt__19CPlayerWeaponObject (0x80187ee8, global, in no unit's .data). Needs the table placed with
  that fragment or a different key-function reading under (x). Source edits that compile: scratch/port1/hB8/pwo/apply.py.
- CLightVolumeManager is 24 bytes in its defining file but 4 in the shared header (see its comment); a change for the
  owner of CStaticObject/CAnimObject.
- thrownbullet, projectilebullet, Moh2 and the CWeapon own-view units (player_begincrouch, player_draw, player_vec_sub,
  player_beginupdate, Soldier_object_bounds/_attach, Tank_object, bsbifunc_mpprompt, weapon) wait on their own
  CVector3/CMatrix (hC2) and ISceneNode/CStaticObject/CPlayerObject (hA10/hA11) views.
- Not pursued: CSoundTable (SSoundParms byte view vs bitfields, decision (g)); CShellMenu (75 own views, no header);
  bsbifunc_mood's inline helpers; cdbgeom_volbox (its CVolBox view sits 80 bytes lower: a different base object);
  GetSkeleton belongs on CAnimObject.h.
- hA11 batch 6 (player.cpp merge prerequisites, coordinator 12-07): player (the end of player.cpp) onto
  CPlayerObject.h. Its weak copies (Destroy, both AsPlayerObject, GetWorldLinearVelocity, GetAIDoodad const) are the
  original's, placed in this fragment, so CPlayerObject.h now only declares them and player.cpp defines them
  __declspec(weak) (decision (y), as GetScriptObject in objcreate_playerscript). header_change over 98 includers: all
  unchanged; 16 relabelled (decision (p)), player_dtor through fixweak (it no longer compiles those copies).
- hA11 batch 7: player_ctor (CPlayerObject's constructor, a player.cpp fragment) onto the shared headers: ISceneNode,
  IMovingSceneNode, CMatrix, CPlayerWeaponObject, CAIPlayerDoodad, CHearingVolume, CCamera, CPlayerObject (try_header's
  moved() chained over the classes: scratch/port1/hA11/chain2.py), and DwiContainers.h's fast_vec (the view's
  Allocate(128) is `reserve(128, 0)`). The view's data43c/data6f4 are the header's m_muzzleFlash (+0x43c) and
  m_crossHair (+0x6f4). The base classes' inline virtuals and tables are weak duplicates; their data (tables, the
  GetWorldLinearVelocity zero in .sdata2, exception records) is stripped. Unused CAnimObjectFactory view dropped.
- hA11 batch 8: player_draw (CPlayerObject::Draw) onto ISceneNode.h, CWeapon.h, CPlayerWeaponObject.h,
  CPlayerObject.h. View names -> header names: m_index -> m_viewport (+0x768), m_397_40 -> m_dead, m_397_80 ->
  m_weaponHidden, m_394_08 -> m_aiming, m_396_40 -> m_noShells (here the scope-zoom flag), CWeapon m_2c0_80 ->
  reloading, m_clipAmmo -> m_reserve (+0x284), m_scopeType -> m_type (+0x298). Its view-only inlines:
  CPlayerObject::IsDisabled (`m_dead`; ruling 11, added to CPlayerObject.h: writing `!m_dead` changes the code) and
  CPlayerWeaponObject::GetZoomType (declared inline in CPlayerWeaponObject.h, defined in player_draw, decision (z3);
  hB line's header, declaration only). ISceneNode::Draw is a weak duplicate (strip_unused on). header_change over the
  102 includers of both headers: unchanged.
- hA11 batch 9: scene_now onto CScene.h, ISceneNode.h, CPlayerObject.h, CStaticObject.h. CScene gains the node-list
  helpers Link/Unlink, declared inline in CScene.h and defined in scene_now (decision (z3); names inferred; header
  bodies would need ISceneNode's members, and thrown_obj/thrownbullet still define GAME_ISCENENODE_H over their own
  view). IsNodeInScene (scene.cpp's, placed by scene_query at 0x800d8214) is a file duplicate defined before use,
  since the original's *_now functions inline it. The exclusion pair's nodes are const in CScene.h; the original calls
  the const AsPlayerObject slot (+0xa0; the view had named it the non-const one), cast to non-const for m_collided.
  ISceneNode's As* inlines are weak duplicates. header_change: 75 CScene.h users unchanged.
- hB9 batch 1 (decision (ar)): __vt__19CPlayerWeaponObject (0x80187ee8) lies in player_weapon_object.cpp's .data
  (the file record's .data starts at 0x80187e28; player_weapon_object_init's starts at 0x80188030, right after the
  table), so IsVisible stays the key function and player_weapon_object_head, the file's first fragment, now owns the
  file's leading data: .rodata 0x80176dd8 (RTTI names), .data 0x80187e28 (the RTTI base lists and the table), .sdata
  0x8034df48 (g_fNearMultiplier, then the __RTTI__ records). It is compiled with RTTI on (the table points at
  __RTTI__19CPlayerWeaponObject), strip_unused on, the inline virtuals the table names as weak duplicates.
  g_fNearMultiplier (0.05f, read by player_weapon_draw) is defined here as the file static it is, so the .sdata span
  starts where the file's does. The unit is on CPlayerWeaponObject.h (hB8's recipe, scratch/port1/hB8/pwo/apply.py).
  GetSkeleton moves from CSoldierObject.h to CAnimObject.h (it reads CAnimObject's m_skinned): head's
  CreateEjectedShell needs it as an inline (reading m_skinned.m_skeleton directly colours r28-r31 differently).
  header_change over CAnimObject.h, CSoldierObject.h, CPlayerWeaponObject.h: 71 users unchanged.

### CAIFilterRealVector3 (hC3, 2026-12-07)
New include/game/CAIFilterRealVector3.h: 16 bytes, 8-byte aligned (CAIObject keeps three 16 bytes apart at +0x70/+0x80/
+0x90 and Get/SetCoordinateAxisDirection copy each as two doubles), derived from CAIFilterRealPosition (inferred: matched
code passes the vectors as const CAIFilterRealPosition&; 8 of 18 views derive). RotateAboutZ is the only symbol; the
copies through CVector3Pair and the operators are view-only inlines. The three 0xc views (AIFilter_queries,
AIFilter_soldier_movetarget, AISplinePath_astar) are not moved yet.
Batch 1: bsbifunc_coverpoint, AISplinePath_prepare, AIObject_grenadeshot, CoverPoint_collision (18 -> 14 own views).
- hB9 batch 2 (decision (as)): CLightVolumeManager is 24 bytes, as its defining file lightvolman_volumes.cpp uses it
  (m_volumes[4], m_previous, m_fade); that unit now uses CLightVolumeManager.h instead of its own view. The three
  containers' paddings shrink in the same change: CStaticObject unknown264[28] -> unknown278[8] (size stays 0x280,
  (am); coordinated with hA11 in scratch/port1/hA11/notes.md), CAnimObject unknown24bc[20] removed (m_surfaceSound
  stays +0x24d0), CThrownBullet unknown0d8[24] -> unknown0ec[4] (thrownbullet's own view gives the manager 0x1c; the
  last 4 bytes stay CThrownBullet padding). header_change over the 110 includers of the four headers: unchanged.
Batch 2 (hC3): CAIFilterRealPosition.h gets the view-only inlines its remaining views use (ruling 11): copy constructor
and operator= loading z, y, x then storing x, y, z (five views; the implicit copy schedules differently), Assign
(AIObject_setlocation), Set (CoverPoint_peek/_modified), the (x, y, z) constructor, and declarations of the CVector3
constructor, operator+=/operator+ with a CAIFilterRealVector3 and GetDistance, which CAIFilterRealVector3.h defines.
header_change over all 23 other includers: unchanged. AISplinePath_astar (the traversal's point at +0x18 is a
CAIFilterRealVector3: compared as a position and passed as a vector; CAISplinePathTraversal.h still says CVector3
m_point, no user reads it), CoverPoint_modified, CoverPoint_peek, PathNodeList_closest moved (Position and Vector3 views).
- hB9 batch 3: bsbifunc_mood onto CSoldierObject.h. Its inferred helpers become header inlines (ruling 11, "names
  inferred from bsbifunc_mood"): CSoldierObject::SetExpression (blend towards an expression morph) and SetBlink.
  SetMood stays declared only in the header; bsbifunc_mood defines it __declspec(weak) after BIFunc_SetMood, the
  original's order (decision (y)). header_change over CSoldierObject.h's 41 users: 8 relabelled (decision (p)),
  none changed.
- hB9 batch 4: new include/game/CSoundTable.h, from its defining file soundtable.cpp (decision (c)): SKey,
  SSoundParms (14 bytes: the event records' stride; SAnimEntry holds one after its 2-byte id), SAnimEntry, the two
  loaded headers, m_file/m_data (g_soundMapSingleton is 8 bytes). SSoundParms takes sound.cpp's field names; the
  byte at +2 is a named union (decision (g)): `m_mode.m_byte` for soundtable's byte copy, `m_mode.m_bits.m_kind` etc.
  for PlayScriptedSound's bit-fields (sound.cpp's view added 2 bytes, unknown0e, that the records don't have). The
  nested EndianSwap helpers are declared inline and defined in soundtable.cpp (decision (z3)). All 4 own views gone:
  soundtable, sound (relabelled), weapon (relabelled), bsbifunc_soundoffset.

### Where hA11 stopped (2026-12-07)
Landed (image identical; hashes in research/log/autopilot.md): (am) CStaticObject is 0x280 (allocation evidence) and
(an) the nested MotionFrame; collision (slot +0xe0 is Halt) and attachobject; AIFilter_tank_dtor/_player (the base
table is a file duplicate too); (ao) base-at-0 casts (9 units on the real header, the rest in
research/notes/pc-hazards.md); player, player_ctor, player_draw (player.cpp merge prerequisites); scene_now.
Left (details and WIP paths: scratch/port1/hA11/notes.md):
- player.cpp merge units: player_fastvec (CW can't explicitly instantiate only ~fast_vec; goes away with the merge),
  player_begincrouch (WIP; its CLine3/CVector3 assignment addressing is hC's side), player_beginupdate (WIP; on the
  headers it needs `#pragma inline_max_total_size(6300)`, which (ap) allows only in merged units, plus config
  bookkeeping), player_vec_sub/_add (weak CVector3/CLine3 copies, z5).
- scene_visit (CScene FindExclusion/SExclusionEntry::Matches as z3 inlines), AIFilter_soldier_dtor (needs
  project_build to accept a file duplicate as a stripped_object: a tools/ change), CCamera users (CPlane API),
  hierobject, bsbifunc_mmg (z5). thrown_obj/thrownbullet #define GAME_ISCENENODE_H over their own views, so shared
  headers can't put ISceneNode-member inline bodies behind `#ifdef GAME_ISCENENODE_H` until they move.
Batch 3 (hC3): CAIFilterRealVector3's copy constructor and operator= copy one CVector3Data (lfd, lfd, stfd, stfd, as
CAIObject::GetCoordinateAxisDirection; the CVector3Pair cast gave lfd/stfd pairs); CAIFilterRealPosition::operator= in
the y-declared-first form (the form AIObject and Assign share). header_change: 27 includers unchanged. AIObject (its
CVector3 `v` member view gone) and AIObject_threat (its 16-byte Position view's padding re-based: CAIObject +0x24)
moved. Left on these headers (WIP scratch/port1/hC3/wip/): AIObject_setlocation (Assign on a CAIFilterRealVector3
schedules x,y,z loads; its old view reinterpreted a plain struct), AIObject_visionseek, AIObject_updatetarget,
AIFilter_queries, ObstacleAvoidance, AIFilter_soldier_movetarget, AISplinePath_segment and CoverPoint_invalidate
(own CVector3 views).
- hB9 batch 5 (CShellMenu's member classes first): new include/game/IStudio.h (24 bytes, members as IStudio.cpp
  uses them) and include/game/CUserMessageTable.h (16 bytes, pumhandler.cpp's members; SUserMessage record). All own
  views gone: IStudio 8 (ShellMenu ctor/dtor/cardquery/shellinit/shelloff/update, Pause, IStudio), CUserMessageTable 15.
  Views that sized the member wrongly (an empty IStudio/CUserMessageTable, a 28-byte IStudio) get the padding after it
  corrected. Two inferred lookups (ruling 11), each the body its users compile: GetMessage(unsigned) with an if
  (pumhandler, ShellMenu_sku's direct read, and the card-prompt units autoload/corrupt/portcheck, whose `GetText` if-form
  compiles the same as it) and GetText(int) const as a conditional expression (bsbifunc_prompttext, _playerammo,
  _fragcount, _mphealth, ShellMenu_bootcheck). Units newly including a game header get "include" in include_dirs.
- hB9 batch 5 (cont.): new include/game/CMemoryCard.h (0x14160 bytes, MemoryCardGC.cpp's members and result types;
  m_fileInfo, the SDK's CARDFileInfo, as its 20 bytes because a game header doesn't include the SDK). OpenSlot returns
  bool: all nine callers test a bool, and MemoryCardGC's body (0/1 returns) compiles the same with bool, so its
  definition changes too. 8 views gone (ShellMenu savegame, bootcheck, shellinit, dtor, autoload, shelloff, corrupt,
  portcheck). Left on own views, by return type: ShellMenu_card (GetNextSaveGame and IsFormated as bool; they
  return 0/1/2 and a mount result), ShellMenu_cardsize (GetAvailableMemory as int, GetFilesFree as unsigned long),
  ShellMenu_cardquery (GetFilesFree, IsAnyDeviceInPort, IsEncodingCorrect, Is8KCard as int); MemoryCardGC itself
  (the SDK type).
Batch 4 (hC3): AIObject_visionseek onto CAIFilterRealPosition/Vector3.h (relabelled, decision (p)). CPlane.h: the
disc-plane constructor CPlane(const CDBPlane&) declared inline, defined by the units that build one (z3; the
`(const float(&)[3])` cast of decision (o)), and the view-only Dist(v) (m_normal first, as cdbobject_intersect/_leaf);
header_change over 103 includers unchanged. cdbobject_intersect, cdbobject_trigroups moved. Left on CPlane (try_header):
capsule_plane (Dist with v first) and scene_draw (float[4] normal view) lost; cdbobject_leaf, plane_ctor, Moh2, sphere,
fiber, box_testtriangle, cdbgeom_volbox need their own CVector3/CLine3/CVolBox views moved first.
- hA12 batch 2 (decision (au)): tools/project_build.py lets a file duplicate be a section's stripped_object, as a weak
  duplicate already could (the file-duplicate check above it still proves one original copy outside the unit); test
  tests/test_data_strip.py test_a_file_duplicate_may_be_stripped_from_inside_a_section (on AIFilter_soldier_dtor's
  config; fails on the old checker). AIFilter_soldier_dtor onto CAIFilterObject.h with hA11's AIFilter recipe
  (scratch/port1/hA12/aif.sh): ~CAIFilterObject and __vt__15CAIFilterObject file duplicates, the table a stripped object
  inside the unit's own .data; GetLookDirection/SetMoveTarget weak duplicates.
- hA12 batch 3: scene_visit onto ISceneNode.h, CStaticObject.h, CPlayerObject.h, CScene.h (its views gone except a
  member-less `CHierObject : CStaticObject`, since CHierObject has no header yet, and dwi::IVisitor). CScene.h declares
  SExclusionEntry::Matches and CScene::FindExclusion `inline`; scene_visit defines them (decision (z3); names
  inferred). CStaticObject.h gains IsMoving() (m_scriptMove || m_scriptTurn || m_animMove; ruling 11, inferred from
  scene_visit's ExcludeCollision; the state/flag view was CStaticObject's own +0x104/+0x1e0). ISceneNode's inline
  GetPosition now emits a weak copy whose 0.0f enters the .sdata2 pool first: pool reference re-based
  (scratch/port1/hA12/repool.py). header_change: 123 CStaticObject.h/CScene.h users unchanged.
- hB9 batch 6: new include/game/CShellMenu.h (6620 bytes = g_Shell; the 133 member functions from the mangled names,
  result types from their defining fragments; no virtuals). Layout from ShellMenu_ctor/_cardquery (the complete
  views) with the save data up to m_crc (+0x18dc); member names from the defining fragments or the majority of views
  (decision (c)), the accessors' names deciding m_currentMission/Stage/Difficulty/ControllerSetting and
  m_language/m_languageSuffix/m_languageSubtitleIndex (ctor's "SetGameType" sets the language suffix "", "s", "i").
  Nested record types: StarLevelsInBits and UnlockedLevelsInBits (mangled; ShellMenu_stars/_unlock's bit-fields),
  ShellSecretsInBits/ShellMedalsInBits (+0x14/+0x18), AudioOptionsView, ControllerOptionsView, ShellStatsView
  (m_totalStats +0x2c, m_levelStats +0x120), FinishedLevelView m_finished[6][4], MPPlayerView m_players[4],
  MPPlayerStatsView m_mpStats[4] (all "View" names inferred). 39 of 75 own views moved (scratchpad mover: view members
  renamed to header paths by offset/bit/size; 10 relabelled, decision (p)). DataCRC (the save data's CRC-32, no
  symbol) is declared inline in the header and defined with the same body by ShellMenu_load and _fade (as (z3)). The rest need header inlines (the
  card-slot helper IsSlotOpen/SelectCardPort, DataCRC, SetFlag, Store, DeleteGame, ShowFormatting, the ctor's
  InitButtons/ResetPlayer(s)/SetGameType), or have views of a nested record that group bits/types differently
  (StarLevelsInBits/UnlockedLevelsInBits as bytes, MPPlayerStatsView fields, m_controllers at +0x145f/+0x1460), or
  Moh2's static InitControllerFromOptions (the defining body uses this): list in scratch/port1/hB9/notes.md.

### Where hB9 stopped (2026-12-07)
Landed (details scratch/port1/hB9/notes.md): 2c2f100c (ar) player_weapon_object_head owns __vt__19CPlayerWeaponObject;
aa6616fa (as) CLightVolumeManager 24 bytes; c409a8d8 bsbifunc_mood, CSoundTable.h; IStudio.h, CUserMessageTable.h,
CMemoryCard.h; CShellMenu.h with 52 of 75 own views (batches 7 and 8 below). Left, in order of value:
- CShellMenu's other 23 views (list and reasons in scratch/port1/hB9/notes.md). The tool: scratch/port1/hB9/sm/mover.py
  UNIT (moves a view by offset/bit/size onto the header paths; sm/lay.txt is the 32-bit clang record layout). The
  largest group (ctor, cheatall, buttons, shellinit, unlock, specialmedals, levelstats) writes the star/unlock/flag
  records through byte-container bit-fields where the defining ShellMenu_stars/_unlock use unsigned-int records; a CW
  bit-field's container changes the loads and stores, so it needs a decision (policy question in hB9's reply).
  mainloop_game and Moh2 read +0x1410.. as one MPShellView record; player_draw/_beginupdate read controller bytes
  inside m_players with another stride; sku/cardquery inline an out-of-line member (wait for the ShellMenu.cpp merge).
- CMemoryCard: ShellMenu_card, _cardsize, _cardquery (callers' result types), MemoryCardGC (SDK CARDFileInfo).
- CWeapon's 7 own views and the thrownbullet/projectilebullet/Moh2 views still wait on their own CVector3/ISceneNode
  views (try_header CWeapon: no_compile in the other classes' headers).
- hA12 batch 1: player_beginupdate onto CVector3.h, CLine3.h, CMatrix.h, CPlayerObject.h, CPlayerWeaponObject.h and the
  other shared headers (all own class views gone except the script/hier views CHierObjectView, ScriptNodeView,
  PlayerScriptView). Carries `#pragma inline_max_total_size(6300)` under decision (at): without it BeginUpdate inlines
  the CVector3 Add/Sub/Scale/Length the original calls. Config: 14 more weak duplicates (CVector3/CLine3/ISceneNode/
  IMovingSceneNode/CStaticObject inlines, all weak elsewhere in the original), 4 more extab/extabindex stripped
  objects; the two extra .sdata2 doubles (0.5, 3.0) from the weak copies sit after the pooled items, so the
  pool references keep their offsets (scratch/port1/hA12/repool.py remaps them when they don't). hA11's WIP had
  renamed the zoom turn scale (+0x3188) to m_flashScale; it is m_zoomTurnScale.
- hA12 batch 4: CScene own views 17 -> 11. scene_query and scene_fast onto CScene.h, which gains the static inline
  InvolvesBullet (either node of a UNodePair is a bullet; ruling 11, name and body from both views; behind
  GAME_ISCENENODE_H like VisitAllNodesInVolume, since it calls ISceneNode::AsBullet); bsbifunc_grenade,
  objcreate_collvol, objcreate_german (@N relabelled, (p)) and bsbifunc_setobjinfo (CPlayerObject.h; its view's
  GetPlayer returned ISceneNode*, so the script object is read through `static_cast<ISceneNode*>(...)`, decision (n):
  the original made a virtual call) onto CScene.h. header_change: 79 CScene.h users unchanged.
- hA12 batch 10: bsbifunc_mpprompt onto CStaticObject.h and CStaticMesh.h (its 284-byte CStaticObject view and its
  MeshView gone: the attach nodes are read through CStaticMesh::m_mesh; @N relabelled (p)).
Batch 5 (hC3): capsule_plane onto CPlane.h (its plane distances take the point first, so they are written out at the
call site on the header's fields, as decision (k)); scene_draw onto CPlane.h (m_normal[i] -> m_normal.x/y/z,
relabelled (p)).
box_visibility's frustum planes onto CPlane.h with the view-only GetDistance(CVector3 p) (Dot on a copy, its form;
header_change: 107 includers unchanged); its 6-plane CCamera view stays (hA line's class).
CAIFilterRealVector3 gets a view-only by-value assignment from a CVector3 (`operator=(CVector3 v)`: a by-value copy,
then x, y, z, as the GetLookDirection weak copies do); AIFilter_queries and AIFilter_soldier_movetarget (the two 0xc
views) moved with `direction = forward;` instead of a converting constructor (the unused constructor dropped).
header_change: 11 includers unchanged. CAIFilterRealVector3 own views 18 -> 5.
Batch 6 (hC3): AIObject_setlocation (SetLocation through CAIFilterRealPosition::Set; PerformCollisionTest copies the
far point as `start = *static_cast<const CAIFilterRealPosition*>(&end)`, the old view's address-taken copy written
as the upcast (ao)) and ObstacleAvoidance (its 16-byte Position view re-based with explicit 4-byte paddings in CAIObject,
CObstacleGridEntry (kept 0x20, aligned 8) and CObstacleAvoidance; RunEnvironmentCollisionChecks' start is a
CAIFilterRealVector3 and end a CAIFilterRealPosition, the pair that gives the original's frame and copies) moved.
CAIFilterRealVector3 own views 18 -> 3 (AIObject_updatetarget: FP colouring in the tracking filter, not the copy forms;
AISplinePath_segment, CoverPoint_invalidate: own CVector3 views).
The unused Assign inline is dropped from CAIFilterRealPosition.h (operator= has its body); header_change: 33 includers unchanged.

### Where hC3 stopped (2026-12-07)
Landed (all image identical): 1ee72b3b (new CAIFilterRealVector3.h, 4 units), e4d81361 (CAIFilterRealPosition.h
view-only inlines; 4 units), 51411903 (copy forms; AIObject, AIObject_threat), the CPlane batch (CDBPlane ctor, Dist;
cdbobject_intersect/_trigroups; visionseek), capsule_plane/scene_draw/box_visibility (CPlane GetDistance) with
AIFilter_queries/_soldier_movetarget (operator=(CVector3)), and AIObject_setlocation/ObstacleAvoidance (dropped Assign).
CAIFilterRealVector3 own views 18 -> 3; CAIFilterRealPosition 19 -> 12 (the rest are hB's); CPlane 11 -> 7.
Finding (policy question for the maintainer): the original CVector3 stored its components in a union MEMBER
(`d = other.d` in player.cpp's weak __as__). Re-spelling plane_ctor's own view with plain floats and nothing else
changed breaks it (246 diff lines); the same root cause blocks player_begincrouch (CLine3::operator= stores through the
self-check's `this` register instead of r30+0x1c0), AnimObjFactory (Set), light (SetDefaultLight), cdbgeom and the
register-colouring parks (box_sphere, plane_ctor, particlesystem dtor). The shared CVector3 (x, y, z in a base; MWCC
has no anonymous structs) cannot express it, so these units keep their own views unless CVector3 changes storage
(and every includer its spelling) project-wide.
Left: AIObject_updatetarget (FP colouring in the tracking filter), CoverPoint_invalidate (FPR saves),
AISplinePath_segment (weak copies, z5); cdbobject_leaf (its CVector3 view is aligned(16): the original frame is
16-aligned); cdbgeom (by-value operators match, but the weak Normalize copy pools 4 more .sdata2 bytes: needs a
project_build feature); makenoise (a temp the original keeps in memory); player_vec_add/_sub/fastvec/sqrtf are weak
copies that only the player.cpp merge places. Details: scratch/port1/hC3/notes.md, WIP in scratch/port1/hC3/wip/.
- hB9 batch 7: CShellMenu.h gets the card screens' in-class helpers as inferred inlines (ruling 11): IsSlotOpen
  (ShellMenu_card's SelectCardPort is the same body; corrupt's compares in the other order and still matches),
  IsFormated, ArePrefsPresent, LoadPrefs, FreeMemory, FormatCard, DeleteGame, AudioOptionsView::Store; and declares
  inline, (z3)-like, LoadPrefsNow/SavePrefsFile (defined by ShellMenu_autoload/_savegame: they call strncmp/strncpy,
  which the SDK's string.h declares with size_t = unsigned int and many fragments with unsigned long, so the header
  cannot declare them) and ShowFormatting/ShowFormatFailed (ShellMenu_portcheck). CShellMenu.h now includes
  CMemoryCard.h. ShellMenu's +532 record is m_options (ControllerOptionsView::Set). 6 more own views moved (autoload,
  savegame, corrupt, portcheck, ShellMenu, audioset): 45 of 75. 10 includers relabelled (decision (p)).
- hB9 batch 8: CShellMenu.h's multiplayer records named from their users (decision (c)): MPPlayerView advanced[5]
  (+0x13) and controller (+0x18) (ShellMenu_mp, _sku), MPPlayerStatsView shotsFired, hitLocations[7] (indexed by
  EShotLocations in Add_MPShotLocation), lastShooter (+0xf8; ShellMenu_stats sets it, the ctor resets it to -1).
  7 more own views moved (52 of 75): ShellMenu_messages (the string lookup is CUserMessageTable::GetMessage),
  UserInterface_xfilestime (reads m_audio.m_settings[0] as unsigned char), ShellMenu_mp (its sound-mode read is
  AudioOptionsView::Get(2)), ShellMenu_stats, UserInterface_score, bsbifunc_soundoffset (m_players[i].character),
  player_respawn (relabelled, (p)). header_change: 50 includers unchanged.
- hA12 batch 6: hierobject (CHierObject's defining file) onto CStaticObject.h: its 640-byte CStaticObject view is gone
  (m_flag04 -> m_animMove, m_flag10 -> m_scriptValue, m_volume110 -> m_worldVolume3; SwapOut's keys cast to the nested
  CStaticObject::MotionFrame, listed in pc-hazards.md). Config: SetScript/AsThrownObject no longer compiled weak here
  (declared only in the header, (y)), dropped by fixweak (decision (ab)); @N relabelled (p). Its CAttachableObject and
  CHierObject classes stay in the unit (no headers yet: the next step for scene_visit's member-less CHierObject too).
- hA12 batch 7: scene_cmppairs onto CScene.h (its CScene/SExclusionEntry view gone); SExclusionEntry::Matches is now
  a header inline body (two users, scene_visit's form `bool match = ...; return match;` gives both), so scene_visit
  defines only FindExclusion (z3). header_change: 76 CScene.h users unchanged.
- hA12 batch 8: Soldier_object_bounds, bsbifunc_getpropbyid, AIObject_visionseek onto ISceneNode.h (their ISceneNode
  views gone; getpropbyid/visionseek weak copies and @N labels bookkept under (ab)/(p)). try_header ISceneNode on the 12
  remaining own-view units: skybox lost on its .rodata/.sdata2 pools (ISceneNode's GetPosition weak copy), the rest
  need per-unit work (no_compile: AIFilter_collisiondist/_linechecks, bsbifunc_makenoise/_bi, projectilebullet,
  Soldier_object_attach; lost: AIFilter_queries, particlesystem).
- hA12 batch 9: bsbifunc_movewalk onto CAIFilterObject.h (view member `object` -> m_aiObject); bsbifunc_hiermap off its
  IMovingSceneNode/CHierObject view: its CHierObject is a member-less `CHierObject : CStaticObject` (as scene_visit's),
  so AsHierTankObject is CStaticObject's slot +0x148; that inline's weak copy (0x800201ec, the previous fragment's
  span) is a weak duplicate (ab).
- hA12 batch 11: bsbifunc_explosion onto ISceneNode.h and CScene.h (parked by hA7 on the pool: ISceneNode's inline
  GetPosition, called virtually, emits a weak copy whose 0.0f enters the .sdata2 pool ahead of 1000.0f). The weak copy
  is a weak duplicate (ab) and repool.py re-bases the pool references by value, so every pooled item still links at its
  original address; the extra 0.0f is only referenced by the dropped weak copy (same as scene_visit, batch 3).
- hA12 batch 12: particlesystem onto ISceneNode.h (parked by hA7 on the pool): the ISceneNode inline weak copies are
  weak duplicates (ab), their 1.0f enters the .sdata2 pool, re-based by repool.py; extab/extabindex @N relabelled (p).
  skybox stays: on ISceneNode.h its RTTI name strings and records come out in another order (the .data trim cuts an
  object), not just extra pool items.
- hA12 batch 13: scene_update onto CScene.h. CScene::ProcessCommands is declared inline and defined by scene_update
  (z3). SModCommand loses its inferred constructor: with it, the inlined command copy loads in another order; scene.cpp
  now fills the command member by member (same bytes). DetectSlowCollisions returns bool (scene_update's caller tests
  the low byte; scene_query's result local becomes bool, same bytes), resolving the int/bool disagreement.
  header_change: 81 CScene.h users unchanged.
- hA12 batch 14: box_visibility onto CCamera.h (its 6-plane CCamera view gone; hC3 had moved it onto CPlane.h).

### Where hA12 stopped (2026-12-07)
Landed (image identical; hashes in research/log/autopilot.md): player_beginupdate under (at); (au) project_build file
duplicates as stripped objects (test) + AIFilter_soldier_dtor; scene_visit, scene_query, scene_fast, scene_cmppairs,
scene_update, bsbifunc_grenade/_setobjinfo/_explosion, objcreate_collvol/_german onto CScene.h (FindExclusion,
ProcessCommands z3; Matches, InvolvesBullet header inlines; SModCommand a plain struct; DetectSlowCollisions bool);
hierobject, bsbifunc_mpprompt, bsbifunc_hiermap onto CStaticObject.h (IsMoving inline); Soldier_object_bounds,
bsbifunc_getpropbyid, AIObject_visionseek, particlesystem onto ISceneNode.h; bsbifunc_movewalk onto CAIFilterObject.h;
box_visibility onto CCamera.h. Own views now: CScene 7, ISceneNode 17, CStaticObject 3, CPlayerObject 7,
CAIFilterObject 2, CCamera 3, IMovingSceneNode 6, UserInterface 1.
Left (details: scratch/port1/hA12/notes.md):
- Most remaining ISceneNode/IMovingSceneNode/CPlayerObject views sit in units with their own CVector3 view (Moh2,
  bsbifunc_makenoise/_bi, Soldier_object_attach, projectilebullet, AIFilter_collisiondist/_linechecks, thrown_obj,
  thrownbullet: item 5); listed for hC3. thrown_obj compiles with all three classes moved; only ConstrainVelocity's
  CVector3 code differs.
- player_begincrouch: SetAxis's inlined CLine3::operator= addresses the vectors through r31 instead of r30+0x1c0;
  needs a CLine3/CVector3 copy form (hC3). CVolCapsule GetAxis/SetAxis/GetRadius patch saved.
- CCamera/camera: CFrustum is a real class (Set/Transform symbols) and camera.cpp's view holds it as a member, but a
  CFrustum member in CCamera.h makes player_ctor emit a weak __dt__8CFrustumFv the original lacks; CCamera.h keeps
  CPlane m_planes[10]. scene_draw also waits on this.
- CScene: proxtrig_messages/explosion_dtor (m_world as CWorldObject*: no CWorldObject.h), scene_reset (12-word zero
  loop over +0x18..+0x48), scene_dtor/skybox (RTTI record order changes on ISceneNode.h), scene_rmextents/
  scene_list_reserve (SExtent), bsbifunc_getobjinfo (CAIDoodad view).
- bsbifunc_mmg (z5); player_fastvec, player_vec_sub/_add (player.cpp merge, z5).
- Layout tables (views.json, classes.tsv, conflicts.tsv) not regenerated this run.

### hB10 (2026-12-07): decision (aw), the star/unlock/medal bit-field users
- (aw) checked: the byte-container units read the same record as the defining ShellMenu_stars/_unlock (cheatall's
  clears are levels 24, 34, 44, 63, 64 at the same bits SetStarRatingStatus/SetUnlockedLevelStatus clear), and CW
  narrows an `unsigned int` bit-field store to a byte access, so the header's unsigned-int records give the same
  lbz/rlwimi/stb. hB9's "container changes the code" does not hold for these units. One record, no second model.
  Moved onto CShellMenu.h (8 units): ShellMenu_cheatall (`m_stars.level24 = 0` ...; m_movies[17] -> m_moviesUnlocked
  and m_extrasUnlocked), _buttons, _levelstats, _shellinit (`&m_stars` for the `(char*)this + 28` casts), _unlock
  (`&m_unlocked`), _specialmedals (the SUnlockFlags pairs are m_moviesUnlocked[2i], [2i+1]), _ctor (m_block01c.bits =
  level61, m_block024.flag08 = m_unlocked.level61, m_block018.flag04 = m_medal6; MPRecordView.id = lastShooter),
  _autoload.
- Header: SetStarRatingStatus/SetUnlockedLevelStatus declared after their records. AdvanceLevel (buttons), SetLanguage
  (the ctor's "SetGameType": it sets m_language and its suffix/subtitle index), InitButtons, ResetPlayers, ResetPlayer
  declared inline and defined by the fragment that has them (z3); as in-class bodies they renumbered @N labels in 11
  unrelated includers. Get_LanguageSuffix returns `const char*` (was int: the member is the string pointer; same bytes;
  Moh2 reads it as char*). MemoryCardAutoLoad returns bool (shellinit tests the low byte; autoload's bytes are the same
  with true/false). m_objectivesCompleted is `signed char` (levelstats sign-extends it). The level record's float is
  health (levelstats' view called it time; ShellMenu_levels defines Get/SetPlayersFinishedLevelHealth).
  header_change: every other CShellMenu.h user unchanged.
- hB10 batch 2: CShellMenu's multiplayer settings (+0x1410..+0x14cc) are one 188-byte record, `MPSettingsView m_mp`:
  Moh2 and mainloop_game take its address and read it through the pointer (mainloop_game passes &info->players[i] to
  CPlayerObject::InitMultiplayer). Field names are the header's (multiplayer, activeWindowCount, weaponSetID, mission,
  stage, timeLimit, scoreLimit, timeLimitOn, useScoreLimit, friendlyFire, musicTrack, handicaps, players);
  +0x14bc was `m_teams` (the ctor's view) and is `activePlayers` (SetActivePlayers stores player i's controller or
  -1; Moh2/mainloop called it controllers). MPPlayerView is renamed MPPlayerData, the name InitMultiplayer's mangled
  name gives (player_respawn's `(MPPlayerData*)` cast is gone). m_shellOn is bool (bIsShellOn returns it unconverted).
  Users respelled (one line each, image identical): ShellMenu_ctor/_levels/_mp/_shellinit, UserInterface_score,
  bsbifunc_soundbank/_soundoffset, impact_dtor, objcreate_collvol/_createplayer/_german, player_bullet, player_health,
  player_respawn, sound.
  Moved onto CShellMenu.h: Moh2 and mainloop_game (their MPShellView views gone; GetSoundModeValue stays int, the
  callers write `(ESoundMode)` (ruling 10); Moh2's `last` local is unsigned char, as the definer's result:
  ShellMenu_lastlevel's `rlwinm` truncation shows it returns unsigned char, not bool), ShellMenu_shelloff (its +0x28
  options view is m_audio; its owned objects with a virtual destructor are m_sprite/m_font, deleted through
  CSprite.h/CFont.h).
  (ay) answered: Moh2 calls InitControllerFromOptions through g_Shell (`g_Shell.InitControllerFromOptions()`): r3 is
  &g_Shell already (the preceding `m_complete = 0` store uses it), so the member call keeps the bytes; no mismatch.
- hB10 batch 3: the g_Shell views that were not named CShellMenu (layout_lint missed them: ShellView,
  ShellAudioView) onto CShellMenu.h: UserInterface_radar (radar = m_mp.players[i].advanced[4]), input_manager (rumble =
  advanced[3]), bsbifunc_random (grenade cooking = advanced[2], and the single-player switch +0x217 =
  m_options.m_settings[3], read `(unsigned char)` as xfilestime does: the header's options are signed char),
  bsbifunc_melee (declared g_Shell and never used it: view dropped), pumhandler (+0x19a6 is m_promptsOn; its view called
  it m_subtitles), bsbifunc_ambselect (+0x28 is m_audio.m_settings[0], the sound effects volume, read unsigned),
  static_obj_setlight (an empty 6620-byte view). The header's comments now say what AudioOptionsView's three bytes and
  MPPlayerData's advanced[2..4] are.

### Q17 measurement (hC4, 2026-12-07): option (B), CVector3 union storage
Measured in a worktree only; nothing landed. Details, tools and the full trial patch: scratch/port1/hC4/notes.md,
scratch/port1/hC4/unionB.patch.
- Design tried (U4, recommended): `struct CVector3Base { CVector3Data d; }` (aligned 8; CMatrix rows unchanged),
  CVector3Data = `union { double pair[2]; float v[4]; CVector3XYZW c; }`, operator= `d = other.d` by value (exactly
  player.cpp's weak __as__), copy constructor still `: CVector3Base(other)`, members spelled `d.v[i]` except Set
  (`d.c.x/y/z`). Spelling is not cosmetic: plane_ctor needs Dot in d.v, box_sphere needs Set in d.c; every other
  method was swept and changes nothing. A member copy constructor `{ d = other.d; }` breaks 61 includers (rejected);
  accessors, member references, macros and anonymous structs/unions were ruled out (inline costs, storage, MWCC).
- Rewrite: type-exact, from clang's AST (scratch/port1/hC4/extract.py + apply.py): 3012 sites in 121 files, seconds.
- CVector3.h includers (335): 332 still exact (331 unchanged + light, whose own views now go), 3 changed
  (anim_callback_init turn_cb 28 lines, AIFilter_soldier_update 90 lines/2 functions, animmorph UpdateAnimation 83
  lines: temporaries kept/elided or store order), 0 fail to compile.
- Blocked units (7): 6 newly match on the shared headers: player_begincrouch (hA11's WIP + capsule patch), plane_ctor
  (all four views gone), AnimObjFactory (EndianSwap z3), light, box_sphere, the particlesystem dtor. cdbgeom stays
  parked (inline Length/Normalize and the pooled-constant feature, not storage).
- player.cpp merge: the header's operator= is the original's __as__, begincrouch's r31 stores are gone and
  BeginUpdate's WIP differs only by a stale CPlayerObject offset: (B) unblocks the merge's CVector3 side; (A) doesn't.
- PC port: every member access changes spelling (v.x -> v.d.v[0]); layout and mangled names don't. The port pins
  the decomp and builds no game code yet.
- Effort: header + rewrite minutes; full one_unit pass ~1.5 min; the 3 changed units need re-matching before (B) can
  land under "every includer byte-exact" (unknown, ~0.5-2 h each); the 6 moves ~1 h with bookkeeping; one landing at
  a quiet moment (8 of the 121 files had other agents' uncommitted edits during this run).
- hB10 batch 4, CMemoryCard and the card wrappers (decision (ax)): the callers' "other types" were wrong inferences of
  CShellMenu's own wrapper types, not real disagreements. GameMessage's view settles them: it stores
  MemoryCardIsFormated/MemoryCardGetNextSaveGame unconverted (int: they pass CMemoryCard's int through, and
  ShellMenu_card's wrappers then need no normalisation), and zero-extends MemoryCardIsAnyObjectInSlot/
  IsEncodingCorrect/Is8KSectorSize and GetSKUMode (bool) and GetGalleryMoviesUnlocked (unsigned char: it returns 12).
  CMemoryCard::GetAvailableMemory is int and GetFilesFree unsigned long, as ShellMenu_cardsize compares them (the
  definer MemoryCardGC returns the same bytes either way; its view changed with the header). With those types
  ShellMenu_card, ShellMenu_cardsize, ShellMenu_cardquery and GameMessage move onto CShellMenu.h with no casts.
  CMemoryCard own views left: MemoryCardGC only (SDK CARDFileInfo, unchanged).
- Same-file auto-inlining of an out-of-line member (cardquery's ResetAudio, sku's Get_NumPlayers, briefing's and
  credits' FadeTheVolume): the fragment defines the member `inline` before its caller, as the already-landed
  ShellMenu_shelloff does with FadeTheVolume (the original file defined it earlier, so CW inlined it; the symbol stays in
  its own fragment). briefing/credits had it as a file-local static instead; now the member. cardquery also defines
  SetLanguage (z3, same body as the ctor's). ShellMenu_sku: MPStatsView targets[] is MPPlayerStatsView victims[].
  header_change: 67 other CShellMenu.h/CMemoryCard.h users unchanged.
- hB10 batch 5: MPPlayerData's five "advanced" bytes (+0x13..+0x17, which ShellMenu_mp passes and sets as one block)
  are named by their readers: invertLook (player_beginupdate), crosshair (player_draw), cookGrenades (bsbifunc_random),
  rumble (input_manager), radar (UserInterface_radar). player_draw, player_beginupdate (its m_controllers view was the
  same records read at +0x145f with a 28-byte stride) and player_begincrouch (m_levelFinished is m_complete) onto
  CShellMenu.h, their CPlayerObject side untouched (@N relabelled in beginupdate/begincrouch, (p)). header_change: 71
  CShellMenu.h users unchanged. CShellMenu own views left: none in src/game (the 75 views, the 9 g_Shell views under
  other names and ShellMenu_pass/_gallerymovie's method-only views are on the header); drafts keep theirs.

### CAIFilterGlobal.h (hB10, 2026-12-07)
New include/game/CAIFilterGlobal.h (24 bytes, the g_aigAIFilterGlobalObject symbol): every member function from the
mangled names; m_frame, m_time, m_splines (CAISplinePathManager*), m_pathNodes (CPathNodeList*), m_largestObjectSize
(+0x14: mainloop_game passes it to SetLargestObjectSize; AIFilter's static initialiser stores 0x44b0, 0x44d0, 0x4ca0
into it, kept as the header's inline constructor, ruling 11). The cover-point enums and DWI_OBJECT_CRC_ENUM are
declared behind guards (try_header.py PROVIDES/OFFSET_NAMES entries added). All 38 own views moved (34 by
try_header/move_header; 4 by hand): AIFilter_astar (its SplinePathManagerView/SplinePathEntryView are views of
CAISplinePathManager/CAISplinePath with the same inline lookup bsbifunc_mpprompt has; GetSplinePath returns
CAISplinePath*), bsbifunc_coverleave (the header's enums replace its own), bsbifunc_mpprompt (m_splinePaths ->
m_splines), bsbifunc_death (its CAIFilterGlobal inline FindSplinePath is the manager's GetPath, as in mpprompt).
CAISplinePathManager/CAISplinePath/CPathNodeList/CCoverPoint keep per-unit views (no headers yet).

### TriggerObject_struct.h (hB10, 2026-12-07)
New include/game/TriggerObject_struct.h: the 12-byte entry of g_pTriggerObjects (0x5dc0 bytes = 2000 entries), flags,
core (MOH_core_Struct*, the BPD core record), bsObject (BSObject*), names by majority (decision (c)); g_pNumTriggers and
g_pTriggerObjects declared there. Runtime memory, not a disc image (the PC's pointers are native). All 38 own views
moved (34 by move_header; bsbifunc_events, bsmessage (object -> bsObject), objcreate_create (m_core -> core, m_script
-> bsObject) and bsmachin by hand: bsmachin reads the core as its generic xyzProperty_Struct view
(`(xyzProperty_Struct*)...->core`), the same record LoadPropertyData already reinterprets per kind).

### BSObject.h (hB10, 2026-12-07)
New include/game/BSObject.h: the 24-byte behaviour-script object (bsobject.cpp's allocator size), names from bsobject.cpp,
which creates and destroys it (decision (c)): scriptClass (BSClass_struct*), threads, triggerObject
(TriggerObject_struct*), basic (BSGO_Basic*), uniqueID (-1 once destroyed), initialised; g_pBSObject declared there.
All 54 own views moved: 33 by try_header/move_header (try_header.py now renames BSObject members by offset: VIEW_PATH,
VIEW_REWRITES, OFFSET_NAMES), 21 by hand. Views that read the trigger entry's +4 as their own record view
(AIObject, buddy, impact_dtor, Soldier_object_attach, bsbifunc_movewalk, bsbifunc_mphealth) cast
`triggerObject->core` to that view (ruling 5); Soldier_object_attach and bsmachin cast scriptClass to their class
views. Soldier_object now calls `basic->Destroy()` through BSGO_Basic.h. collisionvolume, bsmachin, buddy and
static_obj_setlight keep their own view of BSGO_Basic's table, cast from `basic`: including BSGO_Basic.h changed their
label numbering (collisionvolume) or function set (bsmachin), so that move is left to BSGO_Basic's owner.
- hB10, BSObjectView: the 25 units whose view of the script object was named BSObjectView (not counted as BSObject
  views) are on BSObject.h too: the view and its `extern BSObjectView* g_pBSObject` go, members take the header's
  names (trigger -> triggerObject, user -> basic). bsbifunc_mgflag's TriggerFlagsView is TriggerObject_struct;
  objcreate_destroy reads the trigger's core type through BPDRecords.h (its two record views gone); bsbifunc_corpse
  keeps its view of BSGO_Basic's table (cast from `basic`: BSGO_Basic.h changed its function set).

### Where hA13 stopped (2026-12-07)
Landed (image identical; hashes in research/log/autopilot.md, tag [port hA13]):
- (az): MotionKey joins port-handoff-2026-12-07.md's load-time conversion list.
- (bb): a CFrustum member with NO user-declared destructor still makes player_ctor emit a weak __dt__8CFrustumFv (the
  implicit destructor is non-trivial because ~CPlane is user-declared), so CCamera.h keeps `CPlane m_planes[10]`, with
  a comment naming CFrustum. camera keeps its own view.
- scene_reset onto CScene.h: the "12-word zero loop" is not a loop in the original; the stores are m_world ..
  m_lightCount in member order (m_updating at +0x48 is left alone).
- New CWorldObject.h (member objects without headers as byte ranges, decision (b); the request list typed under
  GAME_DWICONTAINERS_H): proxtrig_messages, explosion_dtor (static_cast of g_scene.m_world, a real downcast), mainloop
  and scene_draw on it; scene's SetWorld casts became implicit upcasts. world_object keeps its own view (its own
  dwi::list inlines).
- New BSGO_Destructable.h, BSGO_Soldier.h, BSGO_Tank.h: objcreate, objcreate_destroy/_collvol/_german/_thrown/_swap
  have no BSGO_Destructable/Soldier/Tank views left. Destroy (objcreate_destroy) is each table's key function; the
  accessors are declared and defined __declspec(weak) by objcreate (y); operator new is declared inline and defined by
  the creating fragments (the pools are objcreate.cpp statics).
- bsbifunc_getobjinfo onto ISceneNode.h/CPlayerObject.h/CScene.h (7 ISceneNode weak copies -> weak_duplicates, (ab));
  its CAIFilterRealPosition view stays (frozen class).
- AIFilter_queries onto CAIFilterObject.h (its CAIFilterPlayerObject view declares the destructor first, so the weak
  GetLookDirection isn't the key function).
- scene_draw onto CScene.h/CWorldObject.h: SetupView/SetupFog are CScene inlines declared in CScene.h, defined there (z3).
- Layout tables regenerated (decision (ak)) by layout_lint.py --jobs 4 on a clean 739da137: 847 files, 64 conflicts (62
  member, 2 width), down from 79 at hA10.
- Tidy: 91 unused forward declarations dropped in 80 units (30 view structs, 61 of the hA classes); units whose lines
  research/docs cite were skipped.
Own views now: CScene 2 (scene_dtor, scene_rmextents), ISceneNode 16, IMovingSceneNode 6, CPlayerObject 7,
CStaticObject 3, CCamera 2 (Moh2, camera), CAIFilterObject 1 (thrownbullet), UserInterface 1 (Moh2), CWorldObject 1
(world_object), BSGO_Dummy 4 (objcreate, weapon, thrown_obj, thrownbullet).
Left, with the reason:
- SExtent (scene_rmextents, scene_list_reserve, scene_dtor): with a user constructor CW copies SExtent member by member
  (both the copy constructor and the implicit operator=: unknown5[11] goes through __copy, scalars are propagated),
  but AddNodeExtents' original stores the node then copies the other three words from the stack temporary; only a
  ctor-less SExtent gives that. reserve and scene_dtor copy an uninitialised sentinel (needs the user ctor). Still a
  conflict; a member layout with a word-sized union over `start` might satisfy both (untested; inventive).
- skybox (and weapon onto BSGO_Dummy.h): on the headers the all-inline ISceneNode/BSGO_Dummy tables are emitted in
  the unit, and weak tables go out in class-definition order, so ISceneNode's lands mid-.data before __vt__7CSkyBox
  where the trim can't drop it; ISceneNode's RTTI name also comes first in .rodata. The original fragments emitted no
  such table. Parked.
- AIFilter_queries' ISceneNode view: on ISceneNode.h the two virtual calls emit GetPosition/GetForward weak copies
  whose float constants change .sdata2 (not a pooled section there).
- objcreate's BSGO_Dummy view: BSGO_Dummy.h defines GetSceneNode/GetProximityData in-class (its table is weak, no key
  function), while objcreate places their weak copies; the header can't both keep the weak table and let objcreate
  define them. Needs a decision like (y) for a class with a weak table.
- camera, Moh2's CCamera: (bb). CFrustum stays a comment.
- Everything else is CVector3/CMatrix/CLine3/CAIFilterReal*-gated (question 17): Moh2, makenoise(_bi),
  Soldier_object_attach, projectilebullet, AIFilter_collisiondist/_linechecks, player_begincrouch, player_vec_sub,
  thrown_obj, thrownbullet; bsbifunc_mmg and player_fastvec are (z5).
- hB10 tidy: 39 units that include CAIFilterGlobal.h, BSObject.h or TriggerObject_struct.h lose their now-redundant
  extern declarations of g_aigAIFilterGlobalObject, g_pBSObject, g_pTriggerObjects and g_pNumTriggers.
  bsbifunc_level's LevelScriptObjectView/LevelTriggerView (the script object and trigger entry under other names) are
  BSObject/TriggerObject_struct. Left: propdat/player_mmg's MGTriggerObjectView is its own record (the 32-entry
  g_pMGTriggerObject table), not a trigger view.

### CAISplinePath.h, CAISplinePathManager.h (hB10, 2026-12-07)
New include/game/CAISplinePath.h (12 bytes: m_segments, m_lastIndex, m_id; names from GenerateTestSplinePath, which
sets them) and include/game/CAISplinePathManager.h (24 bytes: m_count, m_paths and the four generation buffers,
AISplinePath_generate's names). Their inferred inlines (CAISplinePath::Expand/ExpandDerivative,
CAISplinePathManager::GetPath) are declared `inline` in the headers and defined by the files that use them (z3);
bsbifunc_mpprompt's GetPoint is Expand. All 11 units with own views moved (AISplinePath, _ctor, _dtor, _finalpoint,
_generate, _prepare, AIFilter_astar, AIFilter_global, bsbifunc_death, bsbifunc_mpprompt, player_weapon). AISplinePath
casts DWI_alloc's void* to the buffers' types.

### CAIStatus.h (hB10, 2026-12-07)
New include/game/CAIStatus.h (56 bytes: m_values[14]; the statics s_paioAttacker/s_paioTarget; aistatus_var declared
behind a guard, aistatus_match forward-declared). AIStatus, AIObject_ctor, AIObject_visionseek, Soldier_object_attach
and thrownbullet moved (the last two had only a GetVarValue declaration; their AIObjectView's `CAIStatus m_status` now
has the real size).
- hA14, SExtent (2026-12-07): the union-over-`start` idea does not hold. With a user constructor and scalar members,
  CW scalarises dwi::list's uninitialised sentinel temporary (T()) in list<SExtent>::reserve: every scalar or
  4-byte union member becomes an uninitialised register (r28) instead of the original's four loads from the stack
  temporary; only members inside a larger aggregate stay in memory, and the node pointer at +0 can't be one.
  What works: ISceneNode::SExtent derives from a POD record, `struct SExtentData { ISceneNode* node; bool start;
  unsigned char unknown5[11]; }; struct SExtent : SExtentData { SExtent() {} };`. The implicit copy then copies the
  base as one 16-byte block (AddNodeExtents: node from the register, the other three words from the stack temporary),
  and the user constructor keeps T() uninitialised (reserve, CScene's constructor). SExtentData is this project's
  name (no symbol names the base). header_change: 215 ISceneNode.h users unchanged. scene_rmextents,
  scene_list_reserve and scene_dtor are on ISceneNode.h, and scene_dtor on CScene.h too (its view's m_node0/m_valueNN
  are m_head, m_world .. m_lightCount, m_playerCount; two @N labels renumbered, (p)). scene_rmextents keeps its CScene
  view: its list's push_back returns the new element and is not DwiContainers.h's push_back/insert.
- hA14, all-inline weak tables (skybox on ISceneNode.h, weapon on BSGO_Dummy.h): the tables can be placed. The unit
  emits the weak table (and, for BSGO_Dummy, its RTTI name strings, base list and the BSGO_Basic/BSGO_Dummy RTTI
  records) where CW puts it, and the config lists those objects in the section's `stripped_objects` (moved to the
  section end; the original linker dropped them as duplicates and the following objects close up). skybox: the
  ISceneNode table sat between the RTTI base list and __vt__7CSkyBox; stripping it leaves __vt__7CSkyBox at the
  original +0x60 and __vt__16CSkyBoxRenderBin (this unit's own weak copy, NOT a duplicate) at +0x15c; .rodata/.sdata2
  pool references re-based with repool.py ((ba)); 56 ISceneNode weak copies -> weak_duplicates. weapon: the tail
  objects of .rodata (2 strings), .data (base list + __vt__10BSGO_Dummy) and .sdata (__RTTI__10BSGO_Basic,
  __RTTI__10BSGO_Dummy) stripped; CWeapon's m_unknown2e8/m_unknown2ec were the member BSGO_Dummy's m_sceneNode
  (= this) and m_proximity (cleared as one word: `*(int*)m_scriptObject.m_proximity = 0`).
- hA14, AIFilter_queries' ISceneNode view: parked on a tool limit. On ISceneNode.h the weak GetForward copy's 1.0f
  (@52) fills the 4-byte alignment hole at .sdata2+4 before the 8-aligned 0.5 double; the original linker dropped it
  and left the hole. `stripped_objects` emulates the drop by moving the object to the section end and closing up,
  which puts the doubles at +4 (misaligned) instead of +8. data_strip.offset_map would have to keep each kept
  object's alignment; that's a tools/ change (outside the header agents' paths). Fixed by tA in
  a11e377a (decision (bf)).

### CLinkedList.h, CSearchNode.h (hB10, 2026-12-07)
New include/game/CLinkedList.h (CLinkedListElement: next; CLinkedList: head, tail, count, 12 bytes; LinkedList.cpp's
names) and include/game/CSearchNode.h (CSearchNode: m_next (the parent while searching, the pool's free link),
m_node, m_cost, m_estimate, m_total, m_open, SearchNode.cpp's names; CSearchNodeList, an empty CLinkedList;
CSearchNodeQueue: m_count and the heap m_nodes). LinkedList, SearchNode, SearchNodeList, AIFilter_astar,
AIObject_ctor/_globallist/_spline/_visionseek moved. CAIObject's views: m_searchNodes is a 12-byte CSearchNodeList
(their 8-byte pad after it folded in; the ctor's view gets the padding it had inside its 56-byte list view).
AIObject_visionseek's names were shuffled (its m_cost is m_total, m_unknown0c m_cost, m_closed m_open); its inlined
IsClosed getter is a file-local `IsOpen(node)` (the member form isn't in the header; same bytes, labels relabelled).
SearchNodeList keeps a node's heap position in the node's list link word: a file-local `HeapIndex(node)` reads it as
an int (`*(int*)&node->next`).
- hA14, AIFilter_queries (supersedes the park above): its game object is a CAIPlayerDoodad (AIFilter_player's
  CPlayerDoodadView has the same +0x50 player), so GetLookVectors calls m_player->GetForward/GetPosition through
  CPlayerObject.h, whose overrides are out of line: no ISceneNode inline copy is emitted and .sdata2 is unchanged.
  The unit's ISceneNode view is gone with no config change.
- hA14, camera views under other names are CCamera (CCamera.h through CDrawContext's CCamera* m_camera): skybox
  CameraView (GetForward), compartment_draw (m_fovX is m_width, m_frustum is m_planes), staticmesh, dmesh,
  player_weapon_draw (near/far), shadow (ShadowCameraView), impact_dtor (CCameraView: &player->m_camera, no cast).
  Labels renumbered in staticmesh, shadow, dmesh, skybox ((p)). particlesystem_active's CameraView stays (own CVector3,
  question 17). proxtrig_leafs' CPlayerView is CPlayerObject (+0x398 bit 7 is m_triggerChecks, +0x770 the BSGO_Player
  m_scriptObject, upcast to BSGO_Basic*). static_obj_type's unused StaticOwnerView dropped.

### CRenderList.h (hB10, 2026-12-07)
New include/game/CRenderList.h: 36 bytes (theRenderList), members from renderlist.cpp: m_buffer, m_end, m_current,
m_tag, m_count, m_maxUsed, m_bins. renderlist.cpp's anonymous unions (its second view of the buffer words as
16-byte entries) are not in the header: anonymous unions get @-numbered names and renumbered the labels of 9 other
includers; renderlist's constructor casts instead (relabelled). All 21 own views moved (20 by try_header/move_header).
- hA14, DwiContainers.h list (consistency with world_object, which had its own dwi::list template): three changes,
  165 DwiContainers.h users unchanged (header_change; pumhandler and scene_cmppairs fail if end() itself becomes the
  byte-offset form, so only the range constructor spells it): clear() destroys each node (`node->~list_node<T>()`,
  nothing for PODs; world_object's ~CWorldObject calls ~CCompartment there); the range constructor passes the
  sentinel as `iterator((list_node<T>*)((char*)this + 16))` (the original recomputes the address there:
  world_object's reserve<SRequest> keeps it in its own register); link_range takes the tail from the sentinel and
  binds `const T& value = *it`. world_object now uses the shared template (its own list template and placement new
  gone; @N relabelled, (p)); its CWorldObject view stays until CCompartment/CWorldVolume/CMemFactory have headers
  (CWorldObject.h holds them as byte ranges, decision (b)).
  Not done: scene_list_reserve/scene_list_extent (and alarm, world_volume) keep their own list views. Their weak
  reserve/~list are defined out of line and explicitly instantiated (`template class dwi::list<...>`); DwiContainers.h
  defines them in-class, and an explicit instantiation of in-class inline members emits nothing in CW (checked:
  scene_list_reserve compiles to an empty object). Moving them needs reserve/~list declared in the header and
  defined weak per fragment (decision (y)), which would change buddy/pumhandler/world_object's in-class copies.

### BSUtilObjectInstanceMemoryAllocator.h (hB10, 2026-12-07)
New include/game/BSUtilObjectInstanceMemoryAllocator.h: 28 bytes, bsutil.cpp's members (m_elementWords, m_strideWords,
m_maxCount, m_count, m_totalWords, m_base, m_free); the empty inline constructor as bsutil has it; the destructor
declared only: bsevents defines it `inline` out of class, which emits its one weak copy after __sinit as in the
original (a __declspec(weak) definition came before __sinit). bsutil's inferred inlines OwnsElement/LinkElements are
declared inline and defined by bsutil (z3). 9 units moved (bsutil, bsevents, bsobject, bstimer, objcreate,
objcreate_dump, objcreate_swap, objcreate_thrown, objcreate_volumes). Left with own views: objcreate_collvol,
objcreate_destroy, objcreate_german: they define the file's .bss block of allocators with byte-array views (pooled);
with the real class their statics change (a weak constructor copy, pool item sizes).
- hA14, scene_rmextents onto CScene.h/DwiContainers.h: DwiContainers.h's list::insert returns the new node's
  iterator (166 users unchanged), and AddNodeExtents is `node.m_extentMinX = &*m_extentsX.insert(m_extentsX.end(),
  extent);` (its own push_back view had the same code). RemoveExtent keeps erase()'s body written out (calling
  erase() changes the code). CScene own views: none left.

### CStaticObjectFactory.h (hB10, 2026-12-07)
New include/game/CStaticObjectFactory.h: the static-only factory (8 functions from the mangled names; result types
from staticobjfactory.cpp, _helmet and _patchmvd). 12 units moved by try_header/move_header. Left: objcreate_swap
(its view returns CHierObject* from AllocateStaticObject and calls AsHierObject on that view; with CStaticObject* the
function set changed).

### BSSchedule.h (hB10, 2026-12-07)
New include/game/BSSchedule.h: 28 bytes (the g_*Schedule symbols), bsschedule.cpp's members and its callback typedef
BSScheduleCallback (the mangled Init/Reset parameter); Register returns the registration record (bsschedule), so
bsbifunc_corpse, _distance and _stop store `(int)` of it as their script result. Find, the definer's inferred inline,
is declared inline and defined by bsschedule (z3). 8 units moved. Left: bsbifunc_schedules, which defines the six
schedules with a constructor-less view (the original has no __sinit for them although BSSchedule has a constructor).

### PopUpMessage.h (hB10, 2026-12-07)
New include/game/PopUpMessage.h: 76 bytes, popup.cpp's class as it stands (functions, result types, members).
Moved: popup, bsbifunc, pumhandler. Left: the 7 bsbifunc prompt units (fragcount, hinttext, mphealth, playerammo,
promptbuffer, promptinteger, prompttext) each define a `static PopUpMessage g_popUpMessage` with a constructor-less
view; the original has no __sinit there, so with the real class (constructor and destructor) their function set
changes. Same pattern as bsbifunc_schedules' BSSchedule globals: what the original declared there is open.

### SoundSchedule.h (hB10, 2026-12-07)
New include/game/SoundSchedule.h: 8 bytes (g_SoundSchedule), soundschedule.cpp's members (m_count, m_records) and
functions; AddSound returns void (the definer; sound.cpp's view said int but does not use it); EBSEventEnum behind
CStaticObject.h's guard (try_header.py PROVIDES entry); Find, the definer's inferred inline, declared inline and
defined by soundschedule (z3). All 8 units moved.

### SProfileBin.h (hB10, 2026-12-07)
New include/game/SProfileBin.h: the debug profiler bin (24 bytes; g_ProfileBins[31] declared there): m_parent (-1 from
the weak constructor), m_name (debug_prof's Set), m_time and m_count (the timers' -=/+= OSGetTick and ++),
m_field0c, m_field10. debug_prof's inferred inline Set is declared inline and defined there (z3). All 9 units moved;
Moh2, mainloop and scene_update read m_values[1]/[4], now m_time/m_count.

### CMatrixStack.h (hB10, 2026-12-07)
New include/game/CMatrixStack.h: matstack.cpp's class (m_size, m_index, m_stack; the static s_currentStack); CMatrix
and CVector3 only forward-declared (no change to the question-17 headers). The views' inferred inlines (Current,
dmcluster_init's Top is the same, PreTranslate, RotateX/Y/Z) are declared inline and defined by the files that use
them (z3). All 11 units moved (try_header.py knows the class: OFFSET_NAMES, VIEW_PATH, VIEW_REWRITES).
- hA14, the BSGO_Basic table views hB10 left to BSGO_Basic's owner are on BSGO_Basic.h: collisionvolume
  (`m_script->basic->Destroy()`, labels renumbered, (p)), bsmachin and bsbifunc_corpse (`basic->GetSceneNode()`: the
  inline weak copy goes to weak_duplicates, (ab)), static_obj_setlight (`*(int*)...->basic->GetScriptData() <= 0`, no
  config change), buddy (GetState is GetScriptData, cast to its BSStateView record; GetOwner is GetSceneNode, still
  cast to its BSOwnerView, an ISceneNode view whose +0x94 slot is AsSoldierObject; CBuddySoldier is CSoldierObject:
  moving those two needs CSoldierObject.h in buddy.cpp, left for now).
- hA14, buddy: CBuddySoldier is CSoldierObject and BSOwnerView is ISceneNode (`basic->GetSceneNode()->AsSoldierObject()`,
  `((ISceneNode*)caller)->AsSoldierObject()`) on CSoldierObject.h; ISceneNode::AsSoldierObject and
  CAnimObject::GetScriptObject weak copies -> weak_duplicates ((ab)).

### Where hA14 stopped (2026-12-07)
Landed (image identical; hashes in research/log/autopilot.md, tag [port hA14]): bb01eb4a (SExtent POD base;
scene_rmextents/_list_reserve/_dtor, skybox, weapon), 4bceadf4 (camera views -> CCamera in 7 units; AIFilter_queries;
proxtrig_leafs; static_obj_type tidy), 3767fdeb (DwiContainers.h list = world_object's; world_object on it),
0130c592 (scene_rmextents on CScene.h; list::insert returns the node), b550e33c (BSGO_Basic table views, 5 units),
then buddy's soldier/owner views.
Own views now: ISceneNode 11, IMovingSceneNode 6, CPlayerObject 7, CStaticObject 3, CCamera 3 (Moh2, camera,
scene_draw), CWorldObject 1 (world_object), UserInterface 1 (Moh2), CAIFilterObject 1 (thrownbullet), BSGO_Dummy 3
(objcreate, thrown_obj, thrownbullet), CScene 0, BSGO_Basic 0.
Left, with the reason:
- Question 17 (own CVector3/CMatrix/CLine3 views): AIFilter_linechecks, AIFilter_collisiondist, Soldier_object_attach,
  Moh2 (also UserInterface, CCamera), bsbifunc_makenoise(_bi), player_begincrouch, player_vec_sub, projectilebullet,
  thrown_obj, thrownbullet, particlesystem_active's CameraView. (z5): player_fastvec, bsbifunc_mmg.
- camera, scene_draw (and Moh2) CCamera: the planes are a CFrustum member with an inline destructor there; (bb) shows
  the header can't have it (player_ctor would emit a weak __dt__8CFrustumFv the original lacks).
- world_object's CWorldObject view: CWorldObject.h holds CMemFactory (dwi), list<CCompartment> and CWorldVolume as byte
  ranges (decision (b)); typing them needs CCompartment.h (15 own views) and CWorldVolume.h (9), hB-line classes.
- objcreate's BSGO_Dummy: decision (bc).
- objcreate_destroy's DestructableNodeView (an ISceneNode subclass with out-of-line bounding-volume getters, so no
  ISceneNode inline copy is emitted): the destructables' nodes are CCollisionVolume, CStaticObject or CThrownObject, so
  no single real class is evidenced; kept.
- scene_list_reserve/scene_list_extent (and alarm, world_volume): own dwi::list views; their weak reserve/~list are
  out of line and explicitly instantiated, which DwiContainers.h's in-class members can't give (see above).
- AIFilter_player/_ctor/_update, AIFilter_tank_dtor/_update, AIFilter_soldier_dtor: their CSceneObjectView
  (= ISceneNode), CPlayerDoodadView (= CAIPlayerDoodad) and CPlayerView (= CPlayerObject) are left to hB10, whose
  CAIFilter* units they are (noted in scratch/port1/hB10/notes.md).

### CAnimatedVolume.h (hB10, 2026-12-07)
New include/game/CAnimatedVolume.h: animated_volume.cpp's class (CVolSphere base, the dispatch virtuals, Set; m_valid
at +0x20, m_data, m_map, m_boxes[24], m_object). m_object is CAnimObject* (forward-declared); animated_volume casts it
to its CAnimObjectView for GetTM and the bones (ruling 5; mapping that view onto CAnimObject.h is left). Its inferred
inlines UpdateBox/UpdateBoxes are declared inline and defined there (z3). 12 units moved (animated_volume and
capsule_plane relabelled; anim_obj's m_flag20 is m_valid). Left: cdbgeom_volbox, cdbobject_leaf and sphere, which
have their own CVolBox/CVolSphere views that clash with the header's includes.

### CSoundSysLock.h, CDmaTag.h, CDmaPacket.h (hB10, 2026-12-07)
New include/game/CSoundSysLock.h (the data-less scoped sound lock: constructor and destructor): its 8 users moved.
New include/game/CDmaTag.h (m_next, m_data as void*: each bin's tag data is its own record, so compartment_render
and staticmesh index it as `(unsigned long*)`, skybox reads it as its SSkyFace, projectilebullet as its STracer) and
include/game/CDmaPacket.h (the write position m_cur at +8 and the bins' inline template Add; sprite's Write and
skybox's word Add are that Add). All 7 + 7 own views moved (skybox and projectilebullet relabelled).

### CSoundStream.h (hB10, 2026-12-07)
New include/game/CSoundStream.h: sound.cpp's class (32 bytes: m_stream, m_overhead, m_play; GetStatus and
GetRequestStatus return the library's int); sound.cpp's play-options view is the nested CSoundStream::PlayOpts (the
library functions taking it have C linkage, so no symbol changes). All 8 own views moved (sound and 7 ShellMenu units).

### CAnimDatabase.h (hB10, 2026-12-07)
New include/game/CAnimDatabase.h: animdb.cpp's class (176 bytes, g_AnimDB declared there; two AnimDatabaseGroup records
of an object type, a count and 20 files); GetStateInfo returns void* (anim_callback_weapon casts to its state-info
view); FindGroup, the definer's inferred inline, declared inline and defined by animdb (z3). All 7 units moved.

### CAnimObjectFactory.h (hB10, 2026-12-07)
New include/game/CAnimObjectFactory.h: AnimObjFactory.cpp's class (28 bytes, g_AnimObjFactory declared there;
EObjectClass behind a guard, try_header.py PROVIDES entry). The definer's anonymous unions (+0x0c m_textures /
m_texturePack, +0x14 m_count / m_numDefs) keep one name each: anonymous unions get @-numbered names that renumber every
includer's labels; AnimObjFactory casts the loaded pack once. AllocateObject returns CAnimObject* (the definer);
objcreate_german/_collvol cast to CSoldierObject* (ruling 5). All 8 units moved.

### CSurfaceType.h, CCDBTriangle.h (hB10, 2026-12-07)
New include/game/CSurfaceType.h (static only; surfacetype's result types): all 8 units moved. New
include/game/CCDBTriangle.h (48 bytes: the three vertices; the six functions): 3 units moved; cdbgeom,
cdbgeom_triangle_ctor, cdbgeom_triangle_line and cdbobject_leaf are left because their own CVector3 views clash with
CVector3.h (question 17).

### BIFEntry views, CAnimCallbacks.h, _ProximityData.h, BulletHitEvent.h (hB10, 2026-12-07)
Five bsbifunc units' BuiltInFunction view is BIFFile.h's BIFEntry (m_pop = argumentCount, m_numArgs = parameterCount).
New include/game/CAnimCallbacks.h (static only: the state callbacks, animfinish_cb, _TurnFindTurnAnimInfo, the
interface opcodes): all 5 units moved. New include/game/_ProximityData.h (the trigger masks and leafs, proxtrig_leafs'
names; proxtrig_point's `mask` is `triggers`): all 5 moved. New include/game/BulletHitEvent.h (the 24-byte script
event block; player_bullet's m_direction/m_damageType/m_location are m_side/m_type/m_part): all 5 moved.

### CSoundStream status records, CFader.h, CDestructorQueue.h (hB10, 2026-12-07)
CSoundStream.h now defines the library's SSndStreamStatus and SSndStrmRequestStatus (the 3 ShellMenu views gone).
New include/game/CFader.h (static only): 4 units moved; CFaderControl stays in its 4 files because its colour members
need a CColor, which has no shared header (its views differ: with and without a constructor). New
include/game/CDestructorQueue.h (its Entry record nested; the inline constructor, destructor and push_back declared
inline and defined by destructor_queue, z3): all 3 units moved.

### PopUpMessageHandler.h, KEYMAP.h, aistatus_match (hB10, 2026-12-07)
New include/game/PopUpMessageHandler.h (pumhandler's class on PopUpMessage.h; g_pPopUpMessageHandler is the per-player
array [4]; Moh2's m_delta is m_speed): all 4 units moved. New include/game/KEYMAP.h (the 64 KeyMapEntry pairs,
g_config_keymap[4]; input_manager's key/input are button/action): all 4 moved. CAIStatus.h now defines aistatus_match
(var, value, comparison): the AIStatus, AIObject_visionseek, AITankObject and AISoldierObject views gone (the AI
objects' field0/4/8 are var/value/comparison).

### CoverPointTypes.h, LoadElf.h (hB10, 2026-12-07)
New include/game/CoverPointTypes.h (the cover-type mask wrapper; both operator| overloads the views had): all 4
CoverPoint units moved. New include/game/LoadElf.h (the module loader and its hand-off block at 0x80003100; Get is
static and returns LoadElf*, which loadelf now casts to; m_state, m_mission, m_stage, m_hasData, m_marker as the shell
views use them; Moh2's m_reason and shellinit's m_currentMission/m_currentStage renamed): all 4 moved.

### CViewport.h, CFontDriver.h, CAnimMatrixCache.h (hB10, 2026-12-07)
New include/game/CViewport.h (viewport's class with Moh2's inline constructor; +0x18 is m_mode, the id scene_draw
draws by): viewport and scene_draw moved; Moh2 is left (its own CVector3 view clashes with CVector3.h, question 17).
New include/game/CFontDriver.h (the driver's static callbacks and their pointer table): all 3 moved. New
include/game/CAnimMatrixCache.h (with its records AnimCacheVector/Matrix/Entry/Slot, the files' *View records
renamed): all 3 moved.

### CObjLocationCollisionMap.h, UISParam_t.h, BulletDecal.h (hB10, 2026-12-07)
New include/game/CObjLocationCollisionMap.h (24 LocationInfo records and a count, 0x124; LocationInfo's fields are
m_location, m_priority, m_enabled: animated_volume's entry view and location_collision's m_value/m_flag renamed): all 3
units moved. New include/game/UISParam_t.h (the UI plug-ins' parameter word): 6 units moved. New
include/game/BulletDecal.h (with SDecalVertex and its colour bytes SDecalColor; decal_link reads v.color.r etc.): all 3
moved.

### CBulletDecalTextureBin.h (hB10, 2026-12-07)
New include/game/CBulletDecalTextureBin.h (on CUcodeRenderBin.h and CTexture.h; decal.cpp's inline Init; +0x68 is
m_shape): decal_link and decal_reset moved; decal is left (its own CRenderBin/CUcodeRenderBin views come first, as
CUcodeRenderBin's notes say). The compartment bins (CCptSimpleBin, CCptShadowBin, CCptShadowCleanUpBin, CPTMaterial,
CCPTMatBin) wait on the compartment units' own CRenderBin views (compartment_init, _shadowbins, _draw).

### BS_STRUCT_HitByBulletInfo_struct.h, CConfigFile.h, CVector2.h, CMemBuffer.h, CBlendBufferCache.h (hB10, 2026-12-07)
BulletHitEvent.h was the hit event block with an inferred name; the original's name is BS_STRUCT_HitByBulletInfo_struct
(SetMPShotLocation__13CPlayerObjectFP32BS_STRUCT_HitByBulletInfo_struct), so the header is now
include/game/BS_STRUCT_HitByBulletInfo_struct.h and explosion_dtor and player_crouch moved onto it too (7 units).
New include/game/CConfigFile.h (with CConfigSection; FindValue inline, z3 in configfile): 2 units. New
include/game/CVector2.h: 2 units. New include/game/CMemBuffer.h and include/game/CBlendBufferCache.h (Allocate and the
cache constructor inline, z3 in dmmorph): dmmorph and dmmorph_buffers.

### SProfHistBin.h, UISString_t.h, CFrustum.h, GermanCreationEntry.h, CLightPool.h, CAttachableObject.h, tBigSwizzler.h (hB10, 2026-12-07)
New include/game/SProfHistBin.h (on SProfileBin.h; 7212 bytes): debug_prof and its constructor's unit. New
include/game/UISString_t.h (length, chars; GameMessage's ->text is ->chars): TibText, GameMessage. New
include/game/CFrustum.h (ten CPlanes, on CPlane.h, which is only included): camera, scene_draw (relabelled). New
include/game/GermanCreationEntry.h (trigger, index, wait; the queue g_pGermanCreationQueue): objcreate,
objcreate_create, objcreate_german, objcreate_collvol (the last two's GermanQueueEntry is it). New
include/game/CLightPool.h (with CLightPoolEntry; inline Init and Reset): compartment_initclass, compartment_shadowbins.
New include/game/CAttachableObject.h (on CStaticObject.h; attachobject's class): attachobject, bsbifunc_attach,
hierobject; Tank_object (code differs) and staticobjfactory (its ctor-less view: the function set changes with the
real class's weak destructor) are left. New include/game/tBigSwizzler.h (GXTexObj typed only when the includer has the
SDK, as CMSHMatBin.h): bigswizzler, bigyuvswizzler.

### CCSGVolume.h, CFaderControl.h (hB10, 2026-12-07)
New include/game/CCSGVolume.h (on IVolume.h; csg_volume's class: m_object, m_count; the TestCollision overloads
override IVolume's): 14 units moved, most of them dropping an empty `class CCSGVolume : public IVolume {}` stand-in;
box_dispatch and cdbobject_csg are left (their own IVolume views). New include/game/CFaderControl.h (on CColor.h,
which every user already includes): all 4 units moved, and CFader.h's comment points to it. CFadeOut (the death fade,
player_death and Moh2) stays in its files: in the header it renumbers fader's labels.

### _spritepolyvert.h, Pause.h (hB10, 2026-12-07)
New include/game/_spritepolyvert.h (u, v, x, y, z and the colour as one word: the users initialise vertex tables as
aggregates, {u, v, x, y, z, 0x80808080}, which a CColor member with constructors would not allow): ConfigGC, Moh2,
Pause, ShellMenu_update, player_draw, player_weapon_draw, pumhandler moved. Left: sprite (the definer; its own CColor
view and colour reads), TibPolygon_process and the UserInterface_* units that read the colour bytes (a cast to CColor
each, ruling 5; not done here to stay off the UserInterface files). New include/game/Pause.h (on _spritepolyvert.h and
IStudio.h; PauseState guarded, try_header.py PROVIDES entry; DrawObjectives z3 in Pause.cpp; g_Pause): Pause,
devicemgr, mainloop, player_death, player_draw, pumhandler, GameMessage (its m_flag94 is m_hideObjectives) moved; Moh2
is left (its code differs with the header).

### tidy: unused type definitions (hB10, 2026-12-07)
From hA14's scan of type definitions whose name occurs once in their file: dropped from AIFilter_player
(ScriptDataView, AIVisionView), AIFilter_player_ctor (AIVisionView, CPlayerDoodadView, ScriptDataView),
AIFilter_player_update (ScriptDataView), bsbifunc_mpprompt (CAIObject). The other listed ones are still needed: their
class is reached through a member's type (g_aigAIFilterGlobalObject.m_pathNodes->..., a CAIObject* member), which a
name count misses (AIFilter_runaway, bsbifunc_movewalk, AISplinePath_astar/_finalpoint/_prepare, bsbifunc_collision,
bsbifunc_dump).

### TibPolygon_process on _spritepolyvert.h; CAISplinePathSegment.h (hB10, 2026-12-07)
TibPolygon_process moved onto _spritepolyvert.h (its colour bytes through `((unsigned char*)&out->color)[i]`). New
include/game/CAISplinePathSegment.h (on CVector3.h, which is only included; CAIFilterRealVector3 forward-declared for
GetClosestParameter's reference; Set declared inline and defined by AISplinePath_generate, z3): AISplinePath_finalpoint,
_prepare, _generate, bsbifunc_mpprompt, player_weapon moved; AISplinePath_segment (the definer) is left: its own
CVector3 view clashes with CVector3.h (question 17).

### pc-hazards: _spritepolyvert colour words (hB10, 2026-12-07)
research/notes/pc-hazards.md: new section for the vertex colour word (its initialisers are GameCube byte images).

### _spritepolyvert.h: four UserInterface units (hB10, 2026-12-07)
UserInterface_bulletstats, _draw, _radar and _score moved onto _spritepolyvert.h; they read and write the colour bytes
through `((CColor*)&v.color)->a` and `*(CColor*)&v.color = color` (ruling 5). UserInterface_drawcompass and
_hitstatus are left: with the header their code differs beyond the casts (int-to-float conversions move; their views
type +0x00..+0x14 differently). UserInterface and _timestamp change their function set with it. sprite (the definer,
its own CColor) is left. pc-hazards.md's colour-word row lists the four.

### tidy: redundant externs (hB10, 2026-12-07)
Units that include Pause.h, KEYMAP.h, CAnimDatabase.h, CAnimObjectFactory.h or PopUpMessageHandler.h no longer
repeat the header's extern of g_Pause, g_config_keymap, g_AnimDB, g_AnimObjFactory or g_pPopUpMessageHandler
(16 units, 35 lines).

### CDualConfig.h (hB10, 2026-12-07)
New include/game/CDualConfig.h (0x44, g_ControllerConfig declared there; ConfigGC's class with its inline constructor).
ConfigGC's anonymous unions are gone: +0x00 m_sprite, +0x04 m_buttonFont, +0x08 m_rowFont keep one name each and the
destructor deletes them as `(CRenderBin*)` (the original's virtual deletes); its labels relabelled (decision (p)).
+0x0d is m_active (ShellMenu_update's name; GameMessage's m_flag0d), +0x3c m_texts is a CUserMessageTable* (shellinit's
m_messages; ConfigGC's TextTableView was that class: CopyText reads m_messages[id].m_text and m_count), +0x40 m_config
(GameMessage's m_setting, ShellMenu_sku's m_controller). ConfigGC's KeyMapView is KEYMAP.h's KEYMAP. All 7 units moved.

### Landing tool: research/tools/commit_paths.sh (hB11, 2026-12-07)
The agents' patch-landing scripts (scratch/port1/*/land.sh) now share their commit step: research/tools/commit_paths.sh
stages only the given paths that exist (a deletion or rename is already staged by `git apply --3way`, and `git add` of
the vanished path failed: hB10's landDE.fail1.log) and commits exactly those paths. tests/test_commit_paths.py covers a
rename plus a delete and checks that other staged changes are not swept in. research/tools/land.sh (whole-tree
`git add -A` of directories) already handled deletions and is unchanged.

### (bg) inline empty constructor: no (hB11, 2026-12-07)
Tested on bsbifunc_schedules' BSSchedule statics: with `BSSchedule() {}` (and the header's out-of-line destructor) CW
still emits `__sinit_bsbifunc_schedules_cpp` and registers the destructor (__register_global_object, weak
__dt__ when the destructor is inline too); with the constructor alone and no destructor it still emits an empty
`__sinit` (a lone blr). The real constructors aren't empty either (BSSchedule clears m_active, PopUpMessage calls
Reset). So the 8 units (bsbifunc_schedules; bsbifunc_fragcount, _hinttext, _mphealth, _playerammo, _promptbuffer,
_promptinteger, _prompttext) keep their stand-in views. Reason: they are fragments of bsbifunc.cpp, whose one
`__sinit_bsbifunc_cpp` (placed by the bsbifunc unit) constructs and registers these statics; the fragment that defines
the file's .bss block writes the destructor-chain records out by hand (DtorChainView). They move with a bsbifunc.cpp
merge (one __sinit for the file), not by a header form.

### CAIFilterPlayerObject.h; CAIDoodad m_flags/m_previousFlags; AIFilter player/soldier views (hB11, 2026-12-07)
CAIDoodad +0x08/+0x0c are `unsigned int m_flags, m_previousFlags` (the AI filters' views; the header had placeholders):
141 includers byte-exact (header_change), AISoldierDoodad renamed. New include/game/CAIFilterPlayerObject.h (0x18:
m_nextCheck at +0x14). The original's GetLookDirection override is weak (0x8005a410) and the destructor is out of
line, so the destructor is the key function: AIFilter_player now compiles the table and lists
__vt__21CAIFilterPlayerObject as a file duplicate (its .data is already a stripped section); AIFilter_queries keeps
its weak GetLookDirection (decision (y)). All 5 views moved: AIFilter_player, _player_ctor, _player_update,
AIPlayerDoodad, AIFilter_queries. hA14's mapping applied in AIFilter_player and _player_update: CSceneObjectView ->
ISceneNode (unknown00c() is GetSceneNode), CPlayerDoodadView -> CAIPlayerDoodad, CPlayerView -> CPlayerObject;
AIFilter_player's ISceneNode::GetScriptObject call adds that weak copy as a weak duplicate (original 0x8001af78, (ab)).
AIFilter_soldier_dtor moved onto CAIFilterSoldierObject.h, CSoldierObject.h and CAISoldierDoodad.h (its CSoldierView,
CSoldierDoodadView, script views and CAIFilterSoldierObject view gone): the table __vt__22CAIFilterSoldierObject is now
compiled and stripped from .data (file duplicate, (au)); ISceneNode/CAnimObject GetScriptObject are weak duplicates.
Left: the units' CAIObject/CAIPlayerObject/CAISoldierView views (CAIObject embeds CAIFilterRealPosition, question 17);
AIFilter_tank_dtor/_tank_update (their CTankView needs CTankObject, a per-file-base class; CTankDoodadView becomes a
CAITankDoodad header with it).

### CWorldVolume.h; box_dispatch, cdbobject_csg off their own IVolume views (hB11, 2026-12-07)
New include/game/CWorldVolume.h (on IVolume.h, CVector3.h, DwiContainers.h; 0x50: the sub-volume list
dwi::list<const CCDBObject*> at +0x04, m_min +0x28, m_max +0x38, data48; the destructor is the key function,
TestCollision(const CCSGVolume&) its own virtual after IVolume's, TestCollisionWithSubVolumes a member template).
animated_volume and capsule_plane (relabelled) and world_object (its IVolume::GetExtents weak duplicate is no longer
compiled, dropped) moved onto it. world_volume (the definer) keeps its own view: its file-private CVector3 (question
17) and its own dwi::list with the placed out-of-line weak members. CWorldObject.h (decision (be), hA14 notes): m_volume
typed as CWorldVolume and m_requests always typed (5 includers exact; explosion_dtor, scene_draw relabelled).
box_dispatch moved onto IVolume.h, CVolBox.h, CCSGVolume.h, CCDBObject.h and CWorldVolume.h (all its stand-ins gone).
cdbobject_csg moved onto IVolume.h, CCSGVolume.h and CCDBObject.h: its CDBDataView root (+0x30) is CDB's m_branches
(`*m_db->m_branches`); IVolume::TestCollision(const CCDBObject&)'s weak copy, now referenced, is a weak duplicate (ab).
Left in this group: capsule_dispatch, capsule_dispatch2, fiber, sphere (their own CVector3 views, question 17), decal
and the compartment bins (own CRenderBin views; next).

### decal and 6 more units off their own CRenderBin views (hB11, 2026-12-07)
decal moved onto CRenderBin.h, CUcodeRenderBin.h and CBulletDecalTextureBin.h: CRenderBinData's data00/data0c/data10 are
the header's m_prev/m_lastTag/m_firstTag (decal's `(int)child` stores are typed now); its inferred AddChild is declared
inline in CRenderBin.h and defined by decal (z3; 72 CRenderBin.h includers byte-exact). The header's inline CRenderBin
bodies make decal compile CRenderBin/CUcodeRenderBin's weak members and tables: weak duplicates (ab), the tables and
Init's exception record parked as stripped objects. move_header.py CRenderBin moved compartment_shadowbins, debug_prof,
dmesh_bins, dmesh_cremapbin_ctor, particlesystem_texturebin_dtor and sprite (their stale view comments dropped).
Left (research/layout/header_moves/CRenderBin.tsv): compartment_bins and compartment_renderbin place CRenderBin's weak
Render/Link and Init/IsUsed copies (decision (y)), which the header defines in-class, so they can't define them again
(declaring them only in CRenderBin.h would move every includer's weak copies: a header_change over ~72 units);
compartment_draw and compartment_initclass define bin statics whose construction the original does elsewhere (with the
header's constructors they compile a __sinit, the (bg) pattern); font, particlesystem_active/_create/
_cpropertyparticlesystem_dtor (code or data bytes differ), motionblur (data layout), skybox (pool), compartment_init,
compartment_renderbin_dtor, dmesh, particlesystem_register (no_compile: views with a priority constructor, int-typed
links, a bins list).

### CCompartment.h (hB11, 2026-12-07)
New include/game/CCompartment.h (on ISceneNode.h and CCDBObject.h; 0x68, 8-aligned): the table's overrides from
__vt__12CCompartment (destructor first, the key function; the weak bounding-volume getters declared only, decision
(y): compartment_weak places them), every out-of-line member, and the data: +0x24 unknown24, +0x28 CCDBObject m_cdb,
+0x50 m_index (Init's first argument; world_object matches compartment indices on it and the texture-swap cache uses it
as the row), +0x54 char* m_buffer (the streamed data world_object hands over), +0x58 CPTHeader* m_header (the tree; the
root node is m_header->m_nodes), +0x5c CDB* m_database, +0x60 m_drawEnabled (IsDrawEnabled), +0x61 m_loaded.
world_object's inferred GetCDBObject is declared inline and defined there (z3). Moved: compartment, compartment_ctor
(now compiles the table: __vt__12CCompartment is a file duplicate in its stripped .data), compartment_initclass,
compartment_nodeshadows, compartment_reset, compartment_texswap, mainloop_game, shadow, world_object (relabelled where
needed; placeholder names data50.., m_swapSet, m_geometry, m_collision, m_name renamed).
Left: compartment_draw (defines the file-.bss static g_GlobalCpt; with the header's constructor it compiles a __sinit,
the (bg) pattern), compartment_sharedsize, _fastvec_tri, _init, _weak (their own CCDBObject, dwi::fast_vec and
CTextureSwapCache views come first), Moh2 (question 17).

### IVisitor.h, CTextureSwapCache.h; CWorldObject's compartment list; two more CCompartment units (hB11, 2026-12-07)
IVisitor settled: new include/game/IVisitor.h, `dwi::IVisitor<T>` with an inline destructor and `bool Visit(T&) = 0`.
bool from the evidence: the caller tests the result (scene_visit's VisitAllStaticObjects/VisitAllNodesInVolume) and
the defined override returns one (AIFilter_visit's MechanicCollisionChecker::Visit); the void views
(AIFilter_mechchecker_dtor, explosion_obstruct) only declare it, and the result type isn't mangled. 9 units moved
(AIFilter_collisiondist, _linechecks, _visit, _mechchecker_dtor, bsbifunc_explosion (its weak IVisitor destructor copy
as a weak duplicate, exception record parked), explosion_dtor, explosion_obstruct, impact_dtor, scene_visit).
volume_query_test keeps its view: it places the weak destructor (0x8001c030, decision (y)) and an explicit
specialisation of the header's in-class body is not emitted.
CTextureSwapCache settled: new include/game/CTextureSwapCache.h with one 16-bit entry record (m_frame:3, m_active:1,
m_index:12), m_rows at +0x8000, the inline constructor and Clear, the out-of-line destructor. The byte-union units
(compartment_texswap, _fastvec_tri) read `m_frame` directly and stay byte-exact (CW narrows the bit-field access to the
byte, as hB10 saw for ShellMenu). 7 units moved (compartment_ctor, _fastvec_tri, _init (its ctor-less .bss stand-in
TextureSwapCacheView now holds STextureSwapEntry), _renderbin, _reset, _sharedsize, _texswap).
CWorldObject.h (decision (be)): m_compartments typed as dwi::list<CCompartment> (0x88 as before; 5 includers exact).
compartment_sharedsize moved onto CCompartment.h/CCDBObject.h (GlobalReset defined inline before LoadShared, the
same-file auto-inline convention); compartment_fastvec_tri onto CCompartment.h, CCDBObject.h and DwiContainers.h:
its fast_vec view's constructor stored m_size twice, which the shared constructor can't (adding the store breaks 4
cdbobject units), so the unit calls clear() right after constructing each vector (the store is the original's).
Left of CCompartment's views: compartment_draw (.bss static, the (bg) pattern), compartment_init (its own render-bin
and ctor-less .bss views), compartment_weak (own fast_vec instantiation), Moh2 (question 17).

### CHierObject.h, CPublisher.h (hB11, 2026-12-07)
New include/game/CHierObject.h: hierobject.cpp's class as the definer has it (on CAttachableObject.h, CCSGVolume.h,
CMatrix.h, CVector3.h, DwiContainers.h; the damage ranges, the attached list with its 32-entry storage, the inferred
inline helpers; AttachedEntry, the list's entry, moved with it). +0x5f0 m_matrix5f0 (a placeholder) is m_mountMatrix
(player_mmg's name, decision (c)); player_mmg's m_attached/m_turning bits are the definer's m_paused/m_independent.
10 units moved: hierobject, bsbifunc_hierfire, _hiermap, _rotate, _translate, csg_volume, player_beginupdate,
player_mmg, scene_visit, weapon (relabelled where needed). Left: Tank_object (its own CAttachableObject view, whose code
differs with the header, hB10), objcreate_swap and staticobjfactory (their own placement operator new and
CAttachableObject/CTankObject views; staticobjfactory's function set changes with the real classes).
New include/game/CPublisher.h (on DwiHashMap.h; SItem, the callback type, ESubjectEvent): Moh2 moved. Parked: the
publisher units and static_obj_setlight, thrownbullet, mainloop_game. DwiHashMap.h defines the file-static
dwi_prime_list, so a unit that includes it compiles that table; static_obj_setlight, thrownbullet and mainloop_game
have no such table in the original, and the publisher fragments' table/hash_map views would have to give way in the
same move. A CPublisher.h whose m_map doesn't need DwiHashMap.h (or a DwiHashMap.h whose prime list is declared
extern) would unblock them; both change other files' data, so they wait.

### CLight.h (hB11, 2026-12-07)
New include/game/CLight.h: light.cpp's class (on IMovingSceneNode.h, CMatrix.h; GXLightObj under the SDK guard as in
tBigSwizzler.h). The inline constructor and Update*/SetRange helpers only light.cpp uses: declared inline, to be
defined there (z3). +0x24/+0x28 are scene_now's m_prev/m_next (light.cpp's data24/data28 placeholders, decision
(c)); animated's and compartment_render's m_radius is the definer's m_range, compartment_render's m_lightObj its
m_light. 8 units moved: lightvolman_volumes (also onto msl_sqrtf.h, same body), propdat, objcreate_create, scene_now,
scene_draw, animated, compartment_render, mainloop_game. Left: light.cpp itself, Soldier_object_attach,
bsbifunc_particle, thrownbullet (each has its own CVector3, question 17).

### Where hB11 stopped (2026-12-07)
New headers: CAIFilterPlayerObject, CWorldVolume, CCompartment, IVisitor, CTextureSwapCache, CHierObject, CPublisher,
CLight (CWorldObject's m_volume and compartment list now typed, (be)). Next, in order:
1. CTankObject (7 views; unblocks Tank_object's CHierObject move, AIFilter_tank_dtor/_tank_update and a CAITankDoodad
   header), then CThrownObject (8 views).
2. CPublisher's other users: give DwiHashMap.h an extern prime list (the table defined in one fragment) or a map
   view that doesn't define it; both change other files' data, so it needs a check over DwiHashMap.h's 23 includers.
3. The CRenderBin and CCompartment leftovers listed in scratch/port1/hB11/notes.md (compartment_draw's __sinit,
   compartment_bins/_renderbin decision (y) vs the header's in-class bodies).
4. volume_query_test: the IVisitor explicit-specialisation weak destructor isn't emitted from the header.

### CTankObject.h, CAITankDoodad.h (hB12, 2026-12-07)
New include/game/CTankObject.h: Tank_object.cpp's class on CHierObject.h (0x1000 bytes: staticobjfactory's new[]
element size), with the doodad +0x740, m_lookSubObject +0x794 (bsbifunc_hierfire/_hiermap's m_lookObject, decision
(c)), the slot map, the three weapons, two CVolSpheres, m_aimTarget/m_altAimTarget +0x810/+0x820 (hierfire's names;
AIFilter_tank_update writes them) and m_aiFilterStorage +0x830, where CAITankDoodad::Init places its
CAIFilterTankObject. VerifyAIDataSize is static (mainloop calls it with no object). New include/game/CAITankDoodad.h
(AITankDoodad.cpp's class, GetSceneNode declared only, (y)).
CWeapon.h (34 includers exact): m_muzzleFlash typed CStaticObject* (weaponfactory's g_pStaticObjectMuzzleFlashNPC,
decision (w)) and GetMuzzleFlash() added, name inferred from Tank_object (its Draw needs the inline for its registers).
Moved: Tank_object (off its CAttachableObject, CHierObject, CWeapon, IVolume/CVolSphere, CAITankDoodad and collision
views; its CWeapon m_mode/m_fromTank are the header's m_clsnId/muzzleFlash; ~IVolume a weak duplicate, (ab)),
AITankDoodad (`return m_tank;`, `new (tank->m_aiFilterStorage)`), bsbifunc_hierfire, bsbifunc_hiermap,
AIFilter_soldier_movetarget, mainloop, AIFilter_tank_dtor and AIFilter_tank_update (CTankView/CTankDoodadView and the
script views gone: BSObject::basic, TriggerObject_struct::core, BSGO_Tank::m_health; the two GetScriptObject weak
copies are weak duplicates). Left: staticobjfactory and objcreate_swap (their own placement new), the tank units'
CAIObject/CAITankObject/CAIFilterTankObject views (CAIObject embeds CAIFilterRealPosition, question 17).

### CThrownObject.h (hB12, 2026-12-07)
New include/game/CThrownObject.h: thrown_obj.cpp's class on CStaticObject.h (0x300 bytes), its in-class virtual bodies,
its inline helpers declared only (thrown_obj defines them, (z3)). +0x2d0 is a whole BSGO_Dummy (0x18): thrown_obj's
view of BSGO_Dummy had no members, so its m_self/m_value2e4 are the dummy's scene node and proximity word. +0x2b8
m_orientation (player_weapon_object_head/player_commit's m_rotation), +0x2f8 m_drop (bsbifunc_distance/_corpse's name;
the definer only sets it to -1, decision (l)). Moved: bsbifunc_corpse, bsbifunc_distance (relabelled),
objcreate_thrown, player_weapon_object_head (CStaticObject::SetCollisionId's weak copy a weak duplicate, (ab)),
player_commit (SetCollisionId, SetPosition and BeginUpdate called through IMovingSceneNode, decision (n): the original
emits ISceneNode/IMovingSceneNode's weak copies there). Left: thrown_obj and Soldier_object_attach (own CVector3,
question 17), staticobjfactory (own placement new, with CHierObject's leftovers).

### CPublisher fragments, dwi_prime_list (hB12, 2026-12-07, decision (bk))
Evidence: the original has 25 local copies of dwi_prime_list__3dwi, one per file (Moh2.cpp, publisher.cpp, ...), and
none in static_obj.cpp, thrownbullet.cpp or mainloop.cpp; CW emits the header's static table even unreferenced, so
the table stays a static in DwiHashMap.h. A fragment of a file that holds a copy, other than the one placing it,
compiles the table too and pools it at the file's copy (`pooled_sections` .rodata with a pool reference, as
publisher_reset already did). Moved: publisher_reset and publisher_publish onto CPublisher.h/DwiHashMap.h.
DwiHashMap.h gains view-only inlines from publisher_publish (iterator(), iterator::Differs, find_next) and CPublisher.h
an inline SItem() (the header's erase default-constructs its value; publisher_publish's own copy-constructing erase
was the same code with it; PathNodeList_erase needs the default-then-assign form). Both headers' 23 other includers
exact. publisher_publish no longer explicitly instantiates the map: the implicit instance lands at the unit's end as
before. Left: publisher_setsubject (IObserver::SetSubject is a member template the shared IObserver in ISceneNode.h
lacks), publisher (defines ISubject/IObserver; ISceneNode.h's ISubject lacks NotifyObservers and declares
IDestructible::Destroy inline), static_obj_setlight, thrownbullet, mainloop: their original files have no table, so
they can't include DwiHashMap.h; their CPublisher views declare only the static functions (no layout).

### PlacementNew.h (hB12, 2026-12-07)
New include/game/PlacementNew.h: the global inline placement operator new, with DwiContainers.h's GAME_HOST_LIBC guard
(on PC it comes from <new>). DwiContainers.h includes it (188 includers exact). The 11 units that defined their own
copy without the guard (a PC redefinition against <new>) include it instead: alarm, AnimObjFactory, compartment_init,
dmesh, light, objcreate_swap, scene_list_reserve, staticmesh, staticobjfactory, UserInterface_init, world_volume.

### staticobjfactory onto the object headers (hB12, 2026-12-07)
staticobjfactory moved off its CTankObject, CHierObject, CAttachableObject and CThrownObject views (CTankObject.h,
CThrownObject.h). Its five pool slot views (the free-list link at +0x24) are the real classes, linked through
CStaticObject::m_link (decision (a)); the recycled ring is a CThrownObject array (RecycledThrownView gone; its deleted
bit and the flag at bit 3 are CThrownObject's deleted/flag3). new CAttachableObject[] now compiles the inline
destructor: a weak duplicate (original 0x800971f8, (ab)), relabelled.

### objcreate_swap onto CTankObject.h/CHierObject.h (hB12, 2026-12-07)
objcreate_swap moved off its CTankObject, CHierObject, CStaticObjectFactory and mesh views. Its placeholders resolve
to the headers: slot 0x60 is GetScriptObject (the chain +8/+4/+72 is BSObject::triggerObject, ::core, MOH_core::crc),
slot 0x164 CleanUp, InitWeapons is CTankObject::InitAI (slot 0x170), the mesh view CStaticMesh::m_mesh;
SetCollisionId takes (EClsnId)23 (ruling 10). The virtual calls compile four weak copies placed elsewhere in the
original (ISceneNode::AsHierObject, CStaticObject's AsHierTankObject, GetScriptObject, SetCollisionId): weak
duplicates, (ab); relabelled. CHierObject's view leftovers are done (Tank_object, staticobjfactory, objcreate_swap).

### Where hB12 stopped (2026-12-07)
New headers: CTankObject, CAITankDoodad, CThrownObject, PlacementNew; CWeapon m_muzzleFlash typed; (bk) settled
(per-file prime tables, fragments pool). CHierObject's view leftovers done. Next, in order:
1. CRenderBin (14 units): the all-inline CRenderBin makes includers emit its table/RTTI with the names in the wrong
   order (font, motionblur: the original has CRenderBinData's name first); the old views declare Init/IsUsed out of
   line. Needs a ruling on making Init/IsUsed declared-only (y) despite (bl) (scratch/port1/hB12/notes.md).
2. CPublisher: publisher_setsubject and publisher need IObserver::SetSubject and ISubject::NotifyObservers on
   ISceneNode.h's classes (hA header, ~340 includers); static_obj_setlight/thrownbullet/mainloop keep static-only
   views (their original files have no prime table).
3. DwiContainers.h fast_vec begin()/end() are const; the original's are non-const (compartment_weak).
4. thrown_obj, Soldier_object_attach, Moh2, light: question 17.

### CRenderBin::IsUsed declared only; 8 units onto CRenderBin.h (hB13, 2026-12-07, decision (bm))
(bm)'s check, measured with header_change over all 79 includers: Init is inlined by staticmesh.cpp
(CMshSimpleBin::Init calls CRenderBin::Init directly; 92 bytes inlined vs 40 with a call), so Init keeps its in-class
body ((bl)). IsUsed is inlined only by compartment_shadowbins (CCptShadowCleanUpBin::IsUsed, 28 bytes), a fragment of
compartment.cpp, the file whose span holds IsUsed's weak copy (0x80073b84, before the fragment). So IsUsed is declared
only in the header and defined inline in compartment.cpp: compartment_shadowbins carries the inline definition (as
the earlier part of its file would). IsUsed is then CRenderBin's key function, so includers that build a derived bin
no longer emit CRenderBin's weak table, Init/IsUsed/Link/Render copies or RTTI: 19 configs drop those weak duplicates
and relabel (fixweak, decision (ab)/(p)); ConfigGC's .data linked_size goes (its table was the only extra object).
Moved off their own CRenderBin views: font, motionblur, skybox (Init now a weak duplicate: their derived tables
reference it), dmesh (the `(int)`/GAME_ADDR32 casts on the bin links gone: the header's links are CRenderBin*),
particlesystem_active, particlesystem_create, particlesystem_cpropertyparticlesystem_dtor (their placeholder slot
lists had assumed a CRenderBin with no virtuals or a void Render: Render is now the int override, the shifted
placeholders dropped, so the remaining names match their slot offsets), particlesystem_register (its InsertAfter
view member is a file-local static inline, like its FindBin; no evidence it is a member).
Left with their own views: compartment_bins, compartment_renderbin (place the weak Init/Render/Link copies: Init's
in-class body, (bl)), compartment_renderbin_dtor (the destructor's, (bl)), compartment_draw, compartment_initclass
(file statics with no constructor; with the header they emit __sinit, (bg): the compartment.cpp merge),
compartment_init (next).

### fast_vec begin()/end() non-const (hB13, 2026-12-07, decision (bn))
The original's only fast_vec begin/end symbols are non-const (begin__Q23dwi18fast_vec<P6CLight>Fv,
end__Q23dwi18fast_vec<P6CLight>Fv; size is const, size__...CFv), so DwiContainers.h's begin()/end() are non-const.
cdbobject_trigroups walks a `const fast_vec&` (TestCollisionWithTriGroups's mangled parameter is RCQ23dwi24fast_vec),
so the header also keeps a const pair returning `const T*`, and trigroups iterates with `CDBTriGroup* const*`.
All 190 includers byte-exact (header_change), no relabels. compartment_weak (places fast_vec<CLight*>'s weak copies)
still keeps its view until the compartment.cpp merge: an explicit instantiation would emit members the original lacks.

### compartment_init onto CRenderBin.h (hB13, 2026-12-07)
compartment_init drops its CRenderBinData/CRenderBin view (its m_head is the header's m_children) and the unused
CUcodeRenderBin/CCptSimpleBin/CCptShadowCleanUpBin/CCptShadowBin class views (only CCPTMatBin is built here). With
the header's inline destructor, CCPTMatBin's constructor's exception record makes the unit compile CRenderBin's
weak destructor (its original copy is compartment_renderbin_dtor's, 0x80074290): a weak duplicate (ab), which needs
strip_unused on (its extab/extabindex records stripped; __dl__FPv external for the stripped copy). The file's .bss
block keeps its constructor-less views ((bg): the compartment.cpp merge).

### CFont.h, CScreen.h users (hB13, 2026-12-07)
try_header kept: font, font_driver, font_render (off their CFont views), TibText and sound (off their CScreen views;
TibText's g_screen is the header's CScreenFieldMode, its m_scaleX/m_scaleY the header's m_widthScale/m_heightScale).
Left: CFont's TibText, UserInterface_bulletstats/_score/_weaponname (no_compile: their FONT view's m_font/FONT_getrecta
spelling), font_centeredf (dependencies); CScreen's Moh2 (Q17), UserInterface_init, rcmp_main, scene_draw, viewport
(no_compile: view-only members) and sprite (labels).

### CAISplinePathTraversal.h, CParticleSystem.h users (hB13, 2026-12-07)
try_header kept: AIObject_ctor, AIObject_spline, AIObject_visionseek, AISplinePath_prepare,
AISplinePath_traversal_dtor ("include" added to its include_dirs), bsbifunc_aim (off their CAISplinePathTraversal
views); particlesystem_register (off its static-only CParticleSystem view). Left: AISplinePath_astar,
AISplinePath_finalpoint (no_compile: view-only GetDistanceXYReal/IsPointReached spellings on CAIFilterReal*, Q17
headers), AISplinePath_traversal_ctor (bytes differ); CParticleSystem's bsbifunc_particle, particlesystem_active,
_create, _link, _texture (placeholder slot names: unknown54, view members), particlesystem_cpropertyparticlesystem_dtor
(file duplicate).

### dmesh, dmesh_bins onto CUcodeRenderBin.h (hB13, 2026-12-07)
dmesh_bins drops its CUcodeRenderBin view (relabelled). dmesh's view declared a Render override the original lacks
(no Render__15CUcodeRenderBin symbol), which kept the table out; with the header (all-inline, as the original's weak
table and Link/destructor copies show) dmesh emits CUcodeRenderBin's weak table and its Init/Render/Link copies:
weak duplicates (ab), IsUsed__10CRenderBinFv external. Left: particlesystem, particlesystem_manager_dtor (their
CParticleSystemManager table/IsUsed weak copies change with the header; needs a closer look), compartment_bins and
compartment_shadowbins (they place CRenderBin's/CUcodeRenderBin's weak copies, (bl)).

### CDeviceManager.h, CVolFiber.h, IVolume.h, CSprite.h users (hB13, 2026-12-07)
try_header kept: GameMessage, Pause, ShellMenu_mp, input_init ("include" added to its include_dirs) off their
CDeviceManager views; anim_obj, impact_dtor, weapon off their CVolFiber views; thrownbullet off its IVolume view;
AnimObjFactory off its CSprite view. Left (from the same runs): devicemgr (no_compile); CVolFiber's 8 no_compile units
(CVector3/CLine3 spellings, question 17); IVolume's bsbifunc_particle, cdbobject_ctor, volume_query_test (no_compile),
cdbgeom_volbox_line, light, projectilebullet (lost); CCDBObject's 7, CWorldVolume's 5, CStaticMesh's 5, CAIDoodad's
4, CCDBTriangle's 4, SClsnContact's 6 are all no_compile or lost (mostly CVector3.h spelling errors, question 17).

### particlesystem, particlesystem_manager_dtor onto CUcodeRenderBin.h (hB13, 2026-12-07)
Their CUcodeRenderBin views declared Link without a body or no Link (the original's Link is weak, 0x80076e14). With
the header both compile CUcodeRenderBin's Link copy (weak duplicate) and particlesystem its weak table
(.data stripped object, weak duplicate) and CRenderBin's Init copy; IsUsed__10CRenderBinFv external; particlesystem_
manager_dtor no longer compiles CRenderBin::Link (dropped by fixweak). CUcodeRenderBin's own views now: only
compartment_bins, compartment_init's file statics and compartment_shadowbins (weak-copy placers, (bl)).

### Where hB13 stopped (2026-12-07)
(bm) and (bn) done; compartment_init on CRenderBin.h; about 30 more units moved (CFont, CScreen, CAISplinePathTraversal,
CParticleSystem, CUcodeRenderBin, CDeviceManager, CVolFiber, IVolume, CSprite). Own-view ranking at the end (grep of
`class X {` for X with a header): CVector3 33, CLine3 23, CAIFilterRealPosition 14, CMatrix 13 (all question 17),
CVolFiber 9, ISceneNode 11, CVolCapsule 11, PopUpMessage 7 ((bg)), CBullet/CPlayerObject/CPlane/CCDBObject 7. What is
left is almost all gated: question 17 (CVector3/CLine3/CPlane/CAIFilterReal* spellings in the no_compile units),
(bg)/(bc)/(bl) (compartment.cpp, bsbifunc.cpp, objcreate.cpp merges), (z5). Not gated and not done: CFont's
UserInterface_* units (their FONT view: m_font, FONT_getrecta), CScreen's UserInterface_init/rcmp_main/scene_draw/
viewport (view-only members to resolve against CScreen.h), CParticleSystem's 5 particlesystem_* units (map their
placeholder slots to CParticleSystem.h's names), CPublisher's setsubject/publisher (ISceneNode.h's IObserver/ISubject,
hA header, (be)). Details: scratch/port1/hB13/notes.md.

### viewport onto CScreen.h (hB13, 2026-12-07)
viewport drops its CScreen view: slots vf28/vf24 are the header's GetWidth/GetHeight, its CScreenMode view's +0x18 is
GXRenderModeObj::field_rendering (the header's m_mode). Byte-exact.
rcmp_main drops its CScreen/_GXRenderModeObj views: g_screen is the header's CScreenFieldMode, the mode's +4/+8 are
GXRenderModeObj::fbWidth/xfbHeight, and its "front buffer" at +0xf8 is the header's m_copyBuffer (decision (c)).

### UserInterface_score, _bulletstats, _weaponname onto CFont.h (hB13, 2026-12-07)
Their CFont views held the FONT handle as `int m_font`; on the header it is `FONT* m_font`, and their FONT_getrecta
declarations take `struct FONT*` (as font.cpp's definition does; extern "C", so no symbol change). Byte-exact. Left
for CFont: TibText (its FONT view), font_centeredf (dependencies).
Addendum to "Where hB13 stopped": viewport and rcmp_main (CScreen) and the three UserInterface CFont units above landed
after it. CScreen left: UserInterface_init (calls GetDepthBufferMax statically), scene_draw (GetTMViewToScreen and
CDrawContext's constructor signature, CMatrix), sprite (labels), Moh2 (Q17).

### CParticleSystem placeholder units; CParticleSystemTextureBin.h (hB14, 2026-12-07)
The placeholder slots map to CParticleSystem.h by __vt__23CPropertyParticleSystem: particlesystem_active's vf1c..vfc8
view is the header (IsVisible at +0xcc, its sort key m_depth = m_cameraDistSq); particlesystem_create's GetVelocity at
+0x70 is GetParticleAcceleration (the record field it rewrites, params.values.velocity, is the same +0xc0 as
params.system.acceleration, now spelled that way); bsbifunc_particle's unknown54 is GetLocalToWorld. The derived-system
views in particlesystem_active pad with `0x120 - sizeof(CParticleSystem)` because sizeof is 0x8c with its own
(4-aligned) CVector3 view and 0x90 with the shared one.
GetEmmisionRate/GetEmmisionDelay now return int (were short): UpdateSystem (particlesystem_texture) uses the results
without extsh; the getters' `lha` reads a short field the same way for either type. 26 includers byte-exact.
New include/game/CParticleSystemTextureBin.h (vtable: only the destructor overridden, so the destructor is the key
function): CTexture m_texture +0x20, ShapeFile* m_shape +0x60. CParticleSystem::m_textureBin (+0x74) points to it:
GetTexture returns m_textureBin->m_shape (particlesystem_texture), and particlesystem_link's "ShapeFile at +0x74 whose
texture is loaded" was the bin's m_texture. particlesystem_register moved onto it.
Left: particlesystem_texturebin_dtor (on the header it would emit the table, which the original has in
particlesystem.cpp's data with RTTI while the unit compiles -RTTI off; it keeps its Render-first view);
particlesystem_cpropertyparticlesystem_dtor (union CVector3 and the inline constructor, question 17).

### CScreen and CFont leftovers (hB14, 2026-12-07)
UserInterface_init: GetDepthBufferMax is a member (Screen.cpp's body reads m_depthFormat); the original's call keeps
GetCurrent's result in r3 as `this`, so the source is `CScreen* screen = CScreen::GetCurrent(); if (screen)
bulletText->SetDepth(screen->GetDepthBufferMax());` (the form ConfigGC, pumhandler and UserInterface_timestamp use).
On CScreen.h, byte-exact. scene_draw: its view's slot +0x48 `const CMatrix& GetTMViewToScreen()` is the header's
`CMatrix* GetTMViewToScreen()`; the CDrawContext argument is `*screen.GetTMViewToScreen()` (same code). On CScreen.h.
TibText: its FONT handle `long m_handle` is CFont.h's `FONT* m_font`; FONT_getrecta takes `struct FONT*` (extern "C").
font_centeredf: the original inlined CFont::DrawText (font.cpp, same file); the unit defines DrawText again before
DrawTextCenteredF and lists it as a file duplicate (external 0x8007cf50), with its extab/extabindex entries as
stripped objects (linked_size). CScreen left: sprite (labels), Moh2.

### Question 17 (B) LANDED: CVector3 union storage U4 (hC6, 2026-12-07)
Ruled (B) by the maintainer. One landing: include/game/CVector3.h takes design U4 (hC4's measurement above):
`struct CVector3Base { CVector3Data d; }` (aligned 8), CVector3Data = `union { double pair[2]; float v[4];
CVector3XYZW c; }`, operator= `d = other.d` by value (player.cpp's weak __as__), copy constructor `: CVector3Base(other)`.
- Rewrite: clang-AST, type-exact (scratch/port1/hC4/extract.py + apply.py, SP=v), re-run on the landing's base:
  3012 sites in 121 files (headers CAIFilterRealVector3, CAnimatedPlayer, CLine3, CPlane, ISceneNode; CVector3.h by hand).
- Unit fixes (hC5's forms, scratch/port1/hC5/notes.md): anim_callback_init turn_cb stores through
  `CVector3XYZW& t = target.d.c;`; AIFilter_soldier_update's two copy chains become copy constructions;
  animmorph drops the 11-12 Assign helper (`CVector3 left = view;`), extab labels @237/@238 -> @230/@231 under (p).
- light leaves its own CVector3 view and LightDirectionView in the same landing (it no longer compiles otherwise:
  ISceneNode.h's inline spells d.v), relabelled under (p).
- Every CVector3.h includer verified with one_unit on the landed tree (full pass + the units touched upstream re-run
  after the rebase); scratch/port1/hC6/notes.md has the counts.

**U4 spelling rule.** Members are spelled `d.v[i]` (x = d.v[0], y = d.v[1], z = d.v[2], w = d.v[3]); Set alone stores
through `d.c.x/y/z`. Spelling is codegen under MWCC (element vs member access schedule differently: plane_ctor needs
Dot in d.v, box_sphere needs Set in d.c). A new inline in CVector3.h gets its spelling tested over every includer
(one_unit), not chosen by taste; includers spell d.v[i] and use d.c only where a unit is shown to need it (turn_cb's
reference local). try_header.py's `_cvector3_view` re-spelling still writes x/y/z and needs the d.v form before
CVector3 own views can be retried with it.

### plane_ctor, AnimObjFactory, box_sphere, particlesystem dtor off their own CVector3 views (hC6, 2026-12-07)
Unblocked by Q17 (B); hC4's moves (scratch/port1/hC4/unionB.patch) re-applied on a590eb3c, each VERIFIED with one_unit.
- plane_ctor: own CVector3/CMatrix/CLine3/CPlane views replaced by the shared headers (GetDir -> GetDirection);
  `include` added to its include_dirs.
- AnimObjFactory: CVector3 view replaced; `CVector3::EndianSwap` (declared inline in CVector3.h) defined in the unit (z3).
- box_sphere: CVector3 view replaced (Negate -> SetNegative, its void Normalize -> Unitize); its own CLine3 view stays.
- particlesystem_cpropertyparticlesystem_dtor: CVector3 view replaced; its own CMatrix view stays.

### ISubject::NotifyObservers on ISceneNode.h; SubjectEvent.h; Pause, CPlayerWeaponObject, CDrawContext units (hB14, 2026-12-07)
New include/game/SubjectEvent.h (ESubjectEvent and the SubjectCallback type, from the mangled names), included by
CPublisher.h and ISceneNode.h. ISceneNode.h's ISubject declares NotifyObservers (weak in the original; publisher
places the copy, decision (y)). 241 includers byte-exact, 0 relabelled (header_change; line in hA14's notes, (be)).
publisher drops its IDestructible/ISubject/IObserver views (strip_unused on; IDestructible::Destroy's weak copy, which
its RTTI tables reference, is a weak duplicate of Moh2's). It keeps a two-function CPublisher view: CPublisher.h
brings DwiHashMap.h's file-static dwi_prime_list, which this fragment does not hold. static_obj_setlight takes its
ESubjectEvent from SubjectEvent.h (its CPublisher view stays for the same reason).
NOT landed: IObserver's member template `template <class T> void SetSubject(T**, T*, SubjectCallback)` on
ISceneNode.h. Declaring it renumbers the `@N` labels of 51 includers (header_change RELABELLED, all then exact).
Held back because hC6's CVector3 landing was due; with it, publisher_setsubject and publisher_secb move too (both
verified). Redo with header_change on the current tree.
UserInterface_update, UserInterface_draw onto Pause.h (their g_Pause views; m_state is the header's PauseState).
animintf onto CPlayerWeaponObject.h (m_player +0x30e0). Soldier_object_bounds onto CDrawContext.h (its view of
reference members was a copy-only view; try_header kept).

### player_begincrouch onto CPlayerObject.h, CVolCapsule.h, CShellMenu.h (hC6, 2026-12-07)
Unblocked by Q17 (B) (BeginStand's SetAxis copies now store as the original). hA11's WIP (scratch/port1/hC4/bc_wip.cpp)
with hA11's capsule patch: CVolCapsule.h gains view-only accessors GetAxis/SetAxis/GetRadius (names inferred, ruling 11;
115 CVolCapsule.h includers stay exact). Rebased onto HEAD: g_Shell from CShellMenu.h (m_complete, m_mp.mission/stage);
the health is read as static_obj_setlight does, `*(int*)m_script->basic->GetScriptData()` (BSObject.h, BSGO_Basic.h),
replacing the WIP's BSClassView/BSObject views. Config: the unit now emits ISceneNode::GetWorldBoundingVolume weak
(0x8001aed4) instead of IVolume::TransformedCopy (now out of line in the header): weak_duplicates/externals swapped
as hC4 did (decision (ab)); extab labels @116/@117 -> @209/@210 under (p). VERIFIED.

### Five units whose header move only renumbers labels (hB14, 2026-12-07)
try_header lost these on "Stripped object is not one compiler object" only; relabelled against a control compile
(decision (p)), all byte-exact: box_dispatch2 onto CVolFiber.h, bsbifunc_mpprompt onto CWeapon.h (its
EWeaponShootType from the header), compartment_init onto CCDBObject.h, sprite onto CSprite.h (the definer; Init is
the header's in-class body, whose weak copy sprite.cpp places), weapon onto CBullet.h (its slot view `AsThrown` at
+0x13c; the compiled weak AsThrown copy is a weak duplicate of the original's at 0x800950e0, decision (ab)).
Also: weapon and anim_obj onto CThrownBullet.h, skybox and sphere onto CVector4.h (same relabel step); thrownbullet onto
CLight.h and CLightVolumeManager.h (its 28-byte view: the header's 24 bytes, decision (as)), thrown_obj onto
CLightVolumeManager.h, sphere onto CVolSphere.h (try_header kept). thrownbullet's two stale view comments dropped.
Bookkeeping: db6376c2 also carried try_header's regenerated research/layout/header_moves rows for ten classes (a
`commit -a` in the work tree swept them in); they are try_header output from 12-07 before hC6's landing.

### IObserver::SetSubject on ISceneNode.h; publisher_setsubject, publisher_secb; animintf, bsbifunc_particle (hB14, 2026-12-07)
ISceneNode.h's IObserver declares the member template `template <class T> void SetSubject(T**, T*, SubjectCallback)`
(its one instance SetSubject<ISubject> is publisher.cpp's file-local copy, placed by publisher_setsubject). Declaring
a member template renumbers the compiler's `@N` labels: 52 includers relabelled in their configs (decision (p)), all
242 includers byte-exact (header_change; line in hA14's notes, (be)). publisher_setsubject and publisher_secb drop their
IObserver/ESubjectEvent views (their CPublisher/hash_map views stay: CPublisher.h would bring dwi_prime_list).
animintf onto CAnimatedPlayer.h; bsbifunc_particle onto CLight.h (CLight declares its own SetTMLocalToWorld, so
IMovingSceneNode's weak copy is no longer compiled there and leaves weak_duplicates, (ab)).

### More moves after hC6 (hB14, 2026-12-07)
sphere onto CAnimatedVolume.h (try_header kept). bsbifunc_distance, bsbifunc_targetsearch onto CAIDoodad.h (their
`filter` is the header's m_filter). attachobject, hierobject, thrown_obj onto CStaticMesh.h (their `data` is the header's
`StaticMesh* m_mesh`; thrown_obj's compiled IsLightingEnabled copy is a weak duplicate of 0x800acfac, (ab)).
attachobject onto CAnimObject.h (+0x24b4 is m_moved, +0xf40 m_matrices[0]; GetScriptObject's weak copy a weak
duplicate, IMovingSceneNode::SetTMLocalToWorld's no longer compiled, (ab)).
CAnimObject.h: the placeholders data24/data28/data2c are now `CAnimObject* m_prev, m_next` (the scene's animated-object
list, CScene m_animHead/m_animTail; names from scene_now's view) and `CAnimObject* m_freeNext` (CAnimObjectFactory's
free list; AnimObjFactory's view calls it m_next), decision (c). anim_obj and player_weapon_object's constructors
spell them so; 77 includers byte-exact (header_change). scene_now onto CAnimObject.h.
Left for CAnimObject: AnimObjFactory (its CAnimMorph view's SetSkeleton/BindMesh are not in CAnimMorph.h),
Soldier_object_bounds (30 weak copies incl. ~CSoldierObject, whose original copy is not retained), Moh2 and
Soldier_object_attach (own CVector3 views). CSoldierObject: bsbifunc_soundinfo copies a 0x20-byte record over
+0x3140..+0x315c, which the header has as eight m_value31xx fields.

### (bg) bsbifunc.cpp: the tail merged (mG, 2026-12-07)
The bsbifunc unit now compiles the whole tail of bsbifunc.cpp (0x800307dc-0x80034d2c, 90 functions, 17,744 B, 20
units -> 1: shake, reload, events, playercoll, collision, ground, aistatus, movewalk, obstacle, coverleave, orient,
coverpoint, cover, coverstart, astar, aim, choosetarget, ai, schedules and the old __sinit unit). bsbifunc_schedules'
statics are now the real objects (BSSchedule, PopUpMessage, CScreenFlash, the hint and prompt buffers) defined once
with their constructors, so its DtorChainView/size views are gone: 1 of the 8 (bg) units done. The other 7
(fragcount, hinttext, mphealth, playerammo, promptbuffer, promptinteger, prompttext) lie before
BIFunc_PlayerScreenFlash (0x80030658, row 89, 39 lines, declined by-value operator=), which splits the file's code;
they join when that function matches (or when run B, 0x8001e7b8-0x80030658, 64 units, is merged as its own stage,
which still needs the .bss views because __sinit is in this unit). DoTargetCheck (row 90, 2 lines) splits run A
(aemsvalues, corpsesearch) from run B. The tail's .rodata is pooled (the block header's head items are other units'
data), so ai's 142 B and the PopUpMessageHandler file names (27 B) are now pool references, not placed: unowned
.rodata 8,541 -> 8,707 B. Placing a pooled section's tail needs a port_unit/data_strip change (backlog).

### CInputManager, CBulletFactory units (hB14, 2026-12-07)
Pause onto CInputManager.h: its view derived CInputManager from CDeviceManager and called `g_inputMgr.IsReady(i)`, which
is CDeviceManager::IsReady(int) (CInputManager's own IsReady takes nothing); on the header the call is
`g_inputMgr.m_deviceMgr.IsReady(i)` (member at +0, same code). input_init onto CInputManager.h the same way
(`m_deviceMgr.Init()`; its field244a[0..4] are m_inverted and m_zooming[4]); the IsReady it inlines (input.cpp,
deferred) is defined again before Init as a file duplicate of input_manager's (external 0x80084a0c, strip_unused on,
its extab entries stripped). thrownbullet onto CBulletFactory.h (its own EThrownBulletTypes dropped).

### try_header under U4; 14 more units off their own CVector3/CMatrix/CLine3/CPlane views (hC6, 2026-12-07)
try_header.py now re-spells for the union storage: plain x/y/z/w uses of a view's CVector3 are rewritten type-exactly
before the move (new research/tools/cvector3_respell.py, clang AST, the landing's method for one file); anonymous-union
`v[i]`/`pair[i]` become `d.v[i]`/`d.pair[i]`, `v.x` and bare `c.x` become `d.v[i]`, whole-`d` copies are native; CMatrix
`m[i][j]` rows become `row.d.v[j]`, vector-part members `member.d.v[i]`. Results (header_moves/*.tsv):
CVector3 6 kept + 17 lost + 5 no_compile; CMatrix 2 kept; CLine3 7 kept; CPlane 1 kept.
Moved, each VERIFIED with one_unit:
- CVector3: AIFilter_collisiondist, CoverPoint_invalidate, box_line, capsule_dispatch, capsule_dispatch2, thrown_obj;
  AIFilter_linechecks and sphere (extab labels relabelled under (p)).
- CMatrix: CoverPoint_invalidate, particlesystem_cpropertyparticlesystem_dtor.
- CLine3: AIFilter_collisiondist, box_line, box_linedist, box_sphere, capsule_dispatch, capsule_dispatch2,
  cdbobject_fastvec_push; AIFilter_linechecks, cdbobject_trigroups (relabelled).
- CPlane: cdbgeom_volbox.
Not moved: thrownbullet (CVector3: 8 lines in one function after the relabel), capsule_create (CLine3: function set
changes), fiber (CLine3: the copy redefines CVector3Data under one_unit).
- sphere's CMatrix, CLine3 and CPlane views also go (chained try_header copies, relabelled under (p)): sphere is now
  wholly on the shared vector headers.

### Where hB14 stopped (2026-12-07)
Done: the five CParticleSystem placeholder units (all but the texture-bin dtor), CScreen's UserInterface_init and
scene_draw, CFont's TibText and font_centeredf, CPublisher's IObserver::SetSubject / ISubject::NotifyObservers on
ISceneNode.h (publisher, publisher_setsubject, publisher_secb), and a post-hC6 sweep (try_header over 37 classes): about
50 units moved in 7 landings (7003911a 5b54b840 db6376c2 4a61d412 5e828733 3043a1b7 7fcdb2c7). Left outside the
CVector3/CLine3 own-view units (the hC6 line) and the merges ((bg)/(bl)/(bc)): particlesystem_texturebin_dtor (RTTI
table placement), sprite's CScreen/CColor (CColor aggregate), cdbgeom_volbox_line (needs a CCDBVolBox header,
CCDBVolBox : CVolBox), projectilebullet/static_obj_setlight/bsbifunc_mmg/Soldier_object_bounds (weak-copy placement),
bsbifunc_aim/_movewalk (CAIFilterObject members), AnimObjFactory (CAnimMorph SetSkeleton/BindMesh), bsbifunc_soundinfo
(a SoundInfo record over CSoldierObject +0x3140..+0x315c). Recipes and details: scratch/port1/hB14/notes.md.

### thrownbullet onto CVector3.h (Unitize through Length()); Soldier_object_attach onto CVector3/CMatrix.h (hA15, 2026-12-07)
- CVector3.h: Unitize computes its length through Length() instead of sqrtf(LengthSq()). thrownbullet's own view
  (Normalize = Length() then three `*= 1.0f / length`) was the last difference: in ConstrainVelocity CW numbers the
  sqrtf `volatile float y` stack slots by inline nesting depth, and only the deeper form puts m_normal's at 8(r1).
  header_change over all 354 includers: byte-exact, 4 relabelled (impact_dtor, light, sound, sphere; decision (p)).
  thrownbullet drops its CVector3 view (relabelled); its CMatrix, ISceneNode and IMovingSceneNode views stay.
- Soldier_object_attach: CVector3 and CMatrix views replaced by the headers; its MSHAttachNode copy goes (StaticMeshFile.h
  defines it once CMatrix.h is in). VERIFIED.
- (bz) player_begincrouch's ISceneNode::GetWorldBoundingVolume: the original's only copy is Moh2's at 0x8001aed4,
  outside player_begincrouch's span (0x8009d0f8..), so under (ab) it is correctly a weak duplicate. No change.

### Moh2 onto eight shared headers; projectilebullet, capsule_create, fiber, line (hA15, 2026-12-07)
- Moh2: its CVector3 view (16-aligned) only worked with its own CMatrix view; both go together (CMatrix.h's 16-aligned
  rows keep .bss), then CPlane, ISceneNode, IMovingSceneNode, CCamera (its CCamera view needs no CFrustum here),
  CPlayerObject and CLight (try_header kept each). Its CPlayerObject view's fields are UserInterface's, by the header's
  names: m_showUI = m_ui.m_letterBox (+0xa70+0x800), m_timeRemaining/m_timeFlash = m_ui.m_timeLeft/m_timeFade.
  Left in Moh2: CScreen/CViewport (CColor aggregate, hB14), Pause, CRenderList and the InitClass-only stubs.
- CVector3.h: view-only `operator+` (projectilebullet's, through the (fff) constructor; ruling 11). header_change over
  all 356 includers: byte-exact, 0 relabelled. projectilebullet drops its CVector3 view (relabelled); its CMatrix view
  stays (15 functions differ on CMatrix.h).
- CLine3.h: GetSquaredDistanceBetweenSegments returns bool, as its defining file line.cpp has it (decision (c); the
  parallel test stays in r3, no caller reads it); header comment corrected (the out-of-line members are line.cpp's).
  138 includers byte-exact. line moves onto CLine3.h (its GetLengthSquared is the header's GetLengthSq).
- debug_picker: config takes include/ and source_root src/game like the other units (plane_ctor precedent). It keeps
  its own CLine3 view: it places the weak ~CLine3, whose in-class body the header keeps ((bl)).
- capsule_create, fiber onto CLine3.h: the header's ~CLine3 is a weak duplicate of debug_picker's copy ((ab)); fiber
  also onto CVector3.h and CMatrix.h (relabelled, (p)); fiber's CPlane move changes its sections (kept).

### CCDBVolBox.h; six cdbgeom/cdbobject units onto it (hA15, 2026-12-07)
New include/game/CCDBVolBox.h (cdbgeom.cpp's box volume built from a CDBBox; derives from CVolBox, no data of its own).
Its table __vt__10CCDBVolBox (0x80183978) lies in cdbgeom_volbox's .data, so TestCollision(const CVolSphere&) (defined
there) is declared first as the key function (decision (x)); the other overrides follow the table's slot order. The
original's weak copies (destructor; TestCollision for IVolume, CVolBox, CCDBObject, CVector3, CWorldVolume) are all
cdbgeom's: the destructor and TestCollision(const CVolBox&) keep in-class bodies because includers inline them
(cdbobject_leaf calls CVolBox::TestCollision directly), the other four are declared only ((y), (bl)).
- cdbgeom_fiber, cdbobject_intersect, cdbgeom_volbox_ctor, cdbobject_leaf: views replaced (the last two relabelled, (p)).
- cdbgeom_volbox: also onto CVolBox.h (m_half[i]/m_axes[i] are m_halfWidth/Depth/Height, m_basisX/Y/Z); it emits the
  table, so the in-class destructor and CVolBox test are weak duplicates of cdbgeom's (strip_unused on, their callees
  in externals; (ab)/(bp)).
- cdbgeom_volbox_line: its CCDBVolBox-on-IVolume and IVolume views replaced by CVolBox.h/CCDBVolBox.h.
- Left: cdbgeom places the weak copies and keeps its own view until cdbgeom.cpp is merged ((bl)); CDBBox is still
  defined in cdbgeom_volbox_ctor (CDBFile.h's CDBLeafNode m_box[60] is the same 60-byte record).
- try_header gotcha: for a unit that defines a header class's members out of line, try_header's moved copy can drop
  those definitions (cdbgeom_volbox lost its five TestCollision bodies); check the moved copy's diff.

### AnimObjFactory onto the soldier headers; CSoldierSoundInfo; bsbifunc_soundinfo (hA15, 2026-12-07)
- AnimObjFactory: its CAnimated/CAnimObject/CSoldierObject/CAnimatedPlayer/CPlayerWeaponObject views go (CAnimObject.h,
  CSoldierObject.h, CAnimatedPlayer.h, CPlayerWeaponObject.h). Its view names map to the headers': SetSkeleton is
  CAnimated::BindSkeleton (table slot +0x20; the call stays virtual), m_animated is m_skinned (+0x30), the free-list
  m_next is m_freeNext. The raw AT() offsets are now header fields (m_morphTarget, m_modelTexture, m_headTexture,
  m_modelTextureFlag, m_helmetChance, m_helmetDamageScale); CAnimObjDef's textures are CTexture*. +0x4430 (inside
  m_shadow) stays a raw offset.
- CSoldierObject.h: m_value43a4 is m_helmetValue (AnimObjFactory writes the TLT helmetValue there, decision (c)).
- CSoldierObject.h: the eight m_value3140..m_value315c fields are one 32-byte record, `CSoldierSoundInfo m_soundInfo`
  (+0x3140), which the scripts copy in and read back by address (bsbifunc_soundinfo). Its copy is memberwise: the
  first 12 bytes as words (a nested plain 3-float record, CSoldierSoundInfoVector, which Soldier_object_cleanup zeroes
  as floats), +0x10 as a float, the rest as words. Type and member names are placeholders. Soldier_object_cleanup and
  CAnimatedPlayer.h's inline constructor spell the fields through it; header_change: 45 includers byte-exact, 0
  relabelled. bsbifunc_soundinfo drops its SoundInfoView/CSoldierObject views.
- CDBFile.h: CDBBox (named by __ct__10CCDBVolBoxFRC6CDBBox) moves there from cdbgeom_volbox_ctor, and CDBLeafNode's
  `unsigned char m_box[60]` is typed `CDBBox m_box`; cdbobject_leaf/_intersect build their CCDBVolBox from
  `leaf.m_box` without the byte-array cast. 11 CDBFile.h includers byte-exact.
- thrownbullet onto CMatrix.h and ISceneNode.h (its data0c/10/14/18 are m_extentMinX/MaxX/MinY/MaxY; relabelled, (p)).
  Its IMovingSceneNode, CAIFilterObject and BSGO_Dummy ((bc)) views stay.

### Collision-volume units onto CVolFiber/CVolCapsule/CWorldVolume/ISceneNode.h (hA15, landed by hA16, 2026-12-07)
try_header sweep after the vector-family moves (research/layout/header_moves rows for CVolFiber, CVolCapsule,
CWorldVolume, CAIFilterRealPosition, ISceneNode); each unit VERIFIED with one_unit:
- capsule_dispatch, capsule_dispatch2, sphere onto CVolFiber.h; fiber, sphere onto CVolCapsule.h; capsule_dispatch,
  capsule_dispatch2, fiber, sphere onto CWorldVolume.h (fiber/sphere relabelled, (p); capsule_dispatch's
  IVolume::TestCollision(CVolCapsule) weak duplicate is no longer compiled and leaves the list, fixweak).
- PathNodeList_disable onto CAIFilterRealPosition.h.
- AIFilter_linechecks, AIFilter_collisiondist onto ISceneNode.h: they now compile ISceneNode::GetWorldBoundingVolume
  weak (original copy Moh2's, 0x8001aed4: weak duplicate, (ab)); the dwi::IVisitor<ISceneNode> table duplicate is no
  longer compiled (fixweak); relabelled.
Not moved (reasons in scratch/port1/hA15/notes.md): light (IVolume: extab differs), static_obj_setlight (CBullet: code),
static_obj_pathbegin (CAIFilterRealPosition: code), Soldier_object_attach (ISceneNode: 30 weak ISceneNode copies with
no single retained original), the other CAIFilterRealPosition views (code differs).

### Layout tables regenerated after batch 5 (hA16, 2026-12-07, decision (ak))
layout_lint on a clean tree at 05a979b6: 786 files compiled, 11 failed (all research/drafts files that stopped compiling
after question 17 (B); dR2 re-spells them under (cd)); 1108 classes; conflicts 64 -> 52 (50 member, 2 width), 9 where a
draft has a layout no matched file has. The top remaining conflict classes are records, not shared class headers:
SNDVOICEVIEW and PATHTRACK (5 each), CAIObject (4), SNDMIXVIEW (3).
research/layout/header_moves re-run for all 98 classes on the same tree (try_header, views from that lint): 165 own
views left in those classes; 9 kept, 63 lost, 93 no_compile. Kept (moves to try next): Moh2 onto CAnimObject,
CPlayerWeaponObject, CCompartment, CProjectileBullet; Soldier_object_bounds onto CWeapon; dmesh_bins onto CTexture;
cdbgeom_volbox onto CAnimatedVolume; UserInterface, UserInterface_timestamp onto _spritepolyvert.h.

### Parked units and the refreshed header_moves' kept rows (hA16, 2026-12-07)
Each unit VERIFIED with one_unit on the landing base; label renumbering relabelled under (p), weak copies the
original places elsewhere listed as weak duplicates under (ab) (fixweak).
- sprite onto CColor.h, _spritepolyvert.h and CScreen.h: the parked CColor move works once the vertex is the shared
  _spritepolyvert (colour as one word, read through `(const CColor*)&vert.color`, ruling 5). The unit's own vertex
  struct held a CColor member, and with CColor's constructors that changed CSprite::Link's frame. Added to the
  _spritepolyvert row of pc-hazards.md.
- light onto IVolume.h: ~IVolume (original copy 0x8001c078, elsewhere) is now a weak duplicate; relabelled.
  (hA15's "extab differs" was the stripped labels.)
- static_obj_setlight onto CBullet.h and CThrownBullet.h: its own CThrownBullet view derived from the header's
  CBullet put m_type at +0x140; with CThrownBullet.h it is +0xa4 again. The view's Deflect slot (+0x14c) is the
  header's Penetrate (decision (c)). Six CBullet inlines are weak duplicates; GetForward's stripped extab entry.
- Soldier_object_bounds onto CWeapon.h, and its muzzle-flash view replaced by CWeapon's `CStaticObject*
  m_muzzleFlash` through CStaticObject.h (Draw +48, SetTMLocalToWorld +232 are CStaticObject's slots; no cast).
- dmesh_bins onto CTexture.h; cdbgeom_volbox onto CAnimatedVolume.h; UserInterface, UserInterface_timestamp onto
  _spritepolyvert.h; Moh2 onto CAnimObject.h, CPlayerWeaponObject.h, CCompartment.h, CProjectileBullet.h.
Parked under (bl) (the original places the weak copy of a header in-class body in this fragment): skybox
(CTexture's `CTexture() {}`), bsbifunc_mmg (CStaticObject::GetScriptObject).
Still parked: bsbifunc_makenoise/_bi (MakeNoiseFromInputTrigger in _bi keeps the trigger position in f29-f31 only
with the view's member-initialiser constructor and a field-by-field copy; on CVector3.h it goes through the stack;
tried the (fff) CAIFilterRealPosition copy, a 12-byte CAIFilterRealPosition temp, the float-array constructor);
projectilebullet CMatrix (code: its view's matrix offsets) and static_obj_pathbegin CAIFilterRealPosition (code
differs, -12 B).

### AIFilter_runaway, AISoldierObject onto CAIFilterRealPosition.h (hA16, 2026-12-07)
Both views had their own operator= body (z, y loaded first; the header's has y declared first). Through the
header's inline operator= the two floats swap registers; written out at the call site in the header's own order
(`float y; float z = o.z; y = o.y; ...`, decision (k)) both are VERIFIED. Other CAIFilterRealPosition views:
- AITankObject: its view is 16 bytes (a `w` member), and the constructor's __construct_array passes element size 16
  with CAIFilterRealPosition's own (weak, empty) constructor for `m_positions[3]` at +1912. So either the original
  CAIFilterRealPosition is 16 bytes or the element is a 16-byte type that reuses the base's constructor. Parked:
  a size question for the class (the header has 12, from 35 matched views).
- bsbifunc_corpse: its view's (fff) constructor takes (x, z, y) (MWCC evaluates arguments right to left, so the
  loads come y, z, x); neither the header constructor nor default + Set gives that order (10 lines). Parked.
- SearchNode (53 lines, three functions), static_obj_pathbegin (-12 B): code differs; parked.

### Moh2 onto Pause.h (hA16, 2026-12-07)
Moh2's Pause view had `unsigned char m_flag95`; Pause.h has `bool m_flag95` (Pause.cpp and GameMessage store
false/true). RestartGame's `paused` local becomes `bool` too, and the unit is VERIFIED (with the unsigned char local
the bool load compiles a clrlwi and swaps two registers). Measured and parked: font_render CColor (GetColor's
byte copy of a CColor with constructors swaps registers, 16 lines), UserInterface_drawcompass _spritepolyvert
(its vertex has a CColor member; through the shared word-colour vertex DrawCompass differs by 704 lines),
Soldier_object_bounds CAISoldierDoodad (its own CSoldierObject view sizes the doodad 0xe80; waits for the unit's
CSoldierObject move), Moh2 CViewport (GameLoop/__sinit, 348 lines).

### ConfigGC onto CSprite.h; dmesh_bins onto CDmaTag.h; AIObject_updatetarget onto CAIFilterRealPosition.h (hA16, 2026-12-07)
- ConfigGC: its CSprite view put the size bit-fields at +0x60; they are CSprite.h's `m_texture.m_width/m_height`
  (CTexture at +0x24, bit-fields at +0x3c); the placement operator new is the header's (decision (b)). Relabelled.
- dmesh_bins: CDmaTag's +4 is `void* m_data`; the unit reads it as `(CDMeshLinkView*)tag->m_data`.
- AIObject_updatetarget: its view had two copy bodies, operator= (z first) and Assign (y first). Assign's body is
  the header's operator=, so `position.Assign(p)` becomes `position = p`; VERIFIED.

### weapon.cpp onto CWeapon.h; capsule units onto CVolCapsule.h; fiber onto CVolFiber.h (hA16, 2026-12-07)
The defining file of CWeapon now uses the shared header (VERIFIED). Its definitions follow the header's types:
GetWeaponSoundType returns `short` (the callers player and bsbifunc_grenade sign-extend the result; the definer's
code is the same `lha` either way), GetBulletSprite returns `CSprite*` (the CBulletFactory result cast from void*;
player_weapon uses it as a CSprite*). The muzzle-flash extern takes weaponfactory's type (`CStaticObject*`), so
no cast. The view's m_position/m_speedScale are the header's m_weaponPosition/m_weaponSpeedScale (CStaticObject
has its own m_position).
- capsule_create (CVolCapsule's defining file: TransformedCopy, Create), capsule_dispatch, capsule_dispatch2,
  capsule_plane onto CVolCapsule.h: their views named the members m_value/m_axis; the header's m_radius/m_line
  (the readers' names, decision (l): capsule_create only copies the radius). VERIFIED, no relabelling.
- fiber (CVolFiber's defining file) onto CVolFiber.h. The header gains what fiber.cpp defines or uses: the
  out-of-line copy constructor (__ct__9CVolFiberFRC9CVolFiber) and Set (Set__9CVolFiberF8CVector38CVector3), and
  the inline empty default constructor Create uses (no symbol). header_change: all 22 other includers VERIFIED.

### scene_query, cdbobject_ctor, cdbobject_intersect onto CCDBObject.h; hierobject, anim_obj, world_object onto SClsnContact.h; bsbifunc_particle, light (hA16, 2026-12-07)
- scene_query: CCDBObject.h needs CVector3 complete, so CVector3.h is included before it. VERIFIED.
- cdbobject_ctor: its config gains the `include` directory (it had only the libc one); the members are the header's
  m_min/m_max (its view called them data08/data18, 16-byte doubleword-pair vectors: the CVector3 union copy is the
  same code); IVolume's table is no longer compiled (IVolume's key function, (aj)), so it leaves weak_duplicates
  (fixweak). VERIFIED.
- bsbifunc_particle onto IVolume.h: its bounding-volume view (centre at +64) is the type-3 world volume read as a
  CVolBox (`static_cast<const CVolBox*>(volume)->m_center`, a real downcast, decision (ao)); relabelled.
- hierobject, anim_obj, world_object onto SClsnContact.h. The contact's +0x24 is the triangle (`const CDBTri*
  m_tri`) or the body part (`int m_part`): hierobject passes `contact->m_part` (its view's m_state); anim_obj and
  world_object read the triangle's info word through CDBFile.h (`m_tri->m_info.m_word.m_other`, the surface type,
  and `.m_index`, the texture-swap index) instead of their SurfaceView records (anim_obj's `short m_type : 11`
  compiles the same as the header's int bit-field). anim_obj and world_object relabelled. CDBTriTexIndex's
  `m_other` is the surface type in every reader; a rename to m_surface is a byte-neutral follow-up.
- cdbobject_intersect onto CCDBObject.h: its view's database record put "the root branch node" at +48; that is
  CDBFile.h's CDB::m_branches (the first branch is the root), read through the header's m_db.
Parked under (bl): csg_volume SClsnContact (the header's AddContact(contact, index) inline is its code exactly,
but the original places SClsnContact's weak constructor in this fragment and the header's in-class `{}` is inlined).
- light onto CVolSphere.h too (its view's (const CVector3&, float) constructor is the header's (CVector3, float) one at the call site; relabelled).

### thrown_obj onto ISceneNode.h (hA16, 2026-12-07)
Its ISceneNode view (with the `#define GAME_ISCENENODE_H` guard trick and its own base chain) is gone; the extent
entries data0c/10/14/18 are the header's m_extentMinX/MaxX/MinY/MaxY. VERIFIED, no relabelling.

### Where hA16 stopped (2026-12-07)
Landed: hA15's batch 5; the layout tables (64 -> 52 conflicts) and header_moves for all 98 classes; then about 30 units
off their own views (sections above). Header_moves rows are as of 05a979b6; the moves landed since make some stale
(re-run try_header per class before using them).
Left, with the reason:
- (bl)/(bc)/(cj), waiting for file merges: skybox (CTexture), bsbifunc_mmg (CStaticObject::GetScriptObject),
  csg_volume (SClsnContact's constructor), volume_query_test (~IVolume), compartment_* (CRenderBin), box_ivolume,
  cdbgeom_vector, cdbgeom (CCDBVolBox), debug_picker (~CLine3), particlesystem_texturebin_dtor.
- CAIFilterRealPosition's size: AITankObject's __construct_array builds `m_positions[3]` with element size 16 and
  CAIFilterRealPosition's own constructor; alarm, AIFilter_linechecks, AIFilter_collisiondist and
  bsbifunc_getobjinfo derive their view from CVector3 (passed as CVector3&, no copy). layout_lint: 0xc in 33 views,
  0x10 in 7. Either the original class is 16 bytes (derived from CVector3, or padded) or these readers use a
  16-byte relative; a question for the coordinator before any header_change.
- Code differs: bsbifunc_makenoise/_bi (CVector3 copy kept in registers only with the view's constructor),
  bsbifunc_corpse ((x, z, y) constructor), SearchNode, static_obj_pathbegin, projectilebullet (CMatrix offsets),
  font_render (CColor return copy), UserInterface_drawcompass (CColor vertex), Moh2 CViewport, box_testtriangle.
- Bigger moves not started: player (CBullet: 8 functions differ after the move), Soldier_object_attach, thrownbullet,
  thrown_obj's CStaticObject/IMovingSceneNode views, world_volume (its dwi::list has a two-argument push_back
  DwiContainers.h lacks), player_weapon_object_init (CAnimObject member at +0xce4), font_driver (a 72-byte font
  texture, not CTexture).

### CAIFilterRealPosition is 16 bytes (hA17, 2026-12-07, decision (ct))
The class gains an unused fourth word `w` (CAIFilterRealVector3 loses its own `w`; both stay 16 bytes). Evidence:
AITankObject's __construct_array (element size 16, the class's own weak constructor). header_change over the 32
includers: 19 failed, every one because a view padded the holder's next member from +0xc after a position. With
the padding shifted by 4 (scratch/port1/hA17/pad16.py; AIObject*, AISoldierObject, CoverPoint_invalidate,
ObstacleAvoidance, PathNodeList_closest/_disable, anim_callback_init, bsbifunc, bsbifunc_makenoise/_bi, and
CAIPlayerObject's `unknown024[4]` dropped in AIFilter_player/_ctor/_update) all 32 are VERIFIED, frames included.
CPathNode's position is NOT a CAIFilterRealPosition: m_searchNode is at +0xc (AIObject_visionseek, SearchNode), so
visionseek's view types it as three floats (CPathNodePosition, SearchNode's CPathNodePositionView). The
PathNodeList_closest/_disable and AIFilter_runaway views still type it CAIFilterRealPosition (they read only
+0..+0xb and +0x10 on); a shared CPathNode.h settles it.

### CDBTriTexIndex m_other -> m_surface (hA17, 2026-12-07, decision (cv))
Byte-neutral rename (anim_obj, world_object VERIFIED).

### Five units onto the 16-byte CAIFilterRealPosition.h (hA17, 2026-12-07)
- SearchNode, AITankObject: their own views (SearchNode's 8-aligned (fff) class, AITankObject's 16-byte one with `w`)
  are the header now; no other change. VERIFIED.
- static_obj_pathbegin onto CAIFilterRealVector3.h (for the out-of-class (CVector3) constructor); its extab labels
  renumbered by two (@226/@227 -> @228/@229, set by hand: fixweak mapped them to the wrong entries).
- AIFilter_linechecks, AIFilter_collisiondist: their views derived the position from CVector3 so `CLine3 line(start,
  end)` sliced it; now `CLine3 line(*(const CVector3*)&start, *(const CVector3*)&end)` (ruling 5; pc-hazards.md).
Still own views: alarm (calls the default constructor out of line: `CAIFilterRealPosition();` declared, not inline),
bsbifunc_getobjinfo (CVector3-derived view with an operator= from CVector3 and `-=`). The other files only
forward-declare the class.

### bsbifunc_corpse, AIObject_reachable, font_render, projectilebullet (hA17, 2026-12-07)
- bsbifunc_corpse and AIObject_reachable onto CAIFilterRealPosition.h (reachable through CAIFilterRealVector3.h):
  both copies are written out with the header's (fff) constructor, z and y read into locals first
  (`float z = p.z; float y = p.y; CAIFilterRealPosition to(p.x, y, z);`, decision (cu)). corpse's view had an
  (x, z, y) constructor, reachable's a copy constructor loading x, y, z; declaring y before z swaps two registers.
- font_render onto CColor.h: GetColor returns `CColor(color.r, color.g, color.b, color.a)` (the original's byte by
  byte return copy; its view had a member-wise copy constructor).
- projectilebullet onto CMatrix.h: CMatrix's 16-byte alignment makes the unit's CBullet view 0xa0 bytes, so its
  CProjectileBullet view's leading padding becomes `unknown0a0[4]` (as CBullet.h says: derived members from +0xa4);
  stripped labels renumbered (fixweak).

### thrownbullet onto IMovingSceneNode.h and SClsnContact.h (hA17, 2026-12-07)
Its private IMovingSceneNode copy (and the `#define GAME_IMOVINGSCENENODE_H` guard trick) and its SClsnContact view
(m_normalX/Y/Z) are gone: the contact's normal is the header's `m_normal`. Labels renumbered (fixweak). VERIFIED.
CVolFiber.h and CPublisher.h moves compile the same code but bring a weak ~CLine3 (original copy 0x8001c5d0, elsewhere:
a weak duplicate under (ab)) whose extab entries fixweak can't map; not landed.

### Measured, not landed (hA17, 2026-12-07)
- player onto CThrownBullet.h (CBullet's `GetDamageType` is the header's GetScriptBulletType): the code is the same
  (fcmp's 8 "differing" functions are relocations only), but six inline CBullet virtuals become weak copies
  (GetForward, GetFiredBy, GetDamage, GetScriptBulletType, AsThrown, AsProjectile; the original's at
  0x800950a4..0x800950e8, outside player.cpp: weak duplicates under (ab)) and relabelling then fails with "Cannot
  strip an object present in the target" (@2335). Needs a hand relabel of player.json's extab labels.
- player_weapon_object_init: its view's `AttachMeshView* m_mesh` at +0xce4 is CAnimated::m_skeleton (CAnimSkinned at
  +0x30, skeleton at +0xcb4), read as an attach-point table (count, points[i].name/.bone/.matrix): CharSkel.h would
  need that view of the skeleton record; plus m_scale/m_finished names.
- world_volume onto DwiContainers.h: besides the two-argument push_back (a different body: tail read first, a
  null-checked placement new), CWorldVolume's constructor differs (the view's list default constructor stores its
  head through a `self` copy). Both would be new header members; not tried further.
- box_testtriangle onto CVector3.h: CVolBox::TestCollision(CPlane) 842 lines, -16 B. alarm, bsbifunc_getobjinfo:
  CAIFilterRealPosition views derived from CVector3 (alarm calls the default constructor out of line).

### Layout tables and header_moves after hA17 (2026-12-07)
layout_lint on a clean tree at b9a516c3: 796 files compiled, 0 failed; 1126 classes; 53 conflicts (51 member, 2 width);
the one new row is a draft's (CharSkel_t `bones`, DMClusterSkelTraverseHeirarchy). header_moves re-run for the classes
hA17 touched: CAIFilterRealPosition 2 own views left (alarm, bsbifunc_getobjinfo: no_compile), CColor 0, CMatrix 2
(box_ivolume, particlesystem_active: no_compile), IMovingSceneNode 3 (Soldier_object_attach, projectilebullet:
no_compile; thrown_obj: lost), SClsnContact 1 (csg_volume, parked under (bl)).

### CPathNode.h (hA18, 2026-12-07, decision (da))
New include/game/CPathNode.h: 24 bytes, a three-float CPathNodePosition (project name) at +0, m_searchNode +0xc,
m_childCount +0x10 (the name follows the attested AddChildrenToSearchNodeQueue; PathNodeList_closest called them
neighbours), m_enabled/m_flags bits of +0x11, m_children +0x14. Moved, all VERIFIED: AIObject_visionseek, SearchNode
(their 12-byte position views are the header's), PathNodeList_closest (copies of a node's position into a
CAIFilterRealPosition written with the header's (fff) constructor, `CAIFilterRealPosition copy(n.x, n.y, n.z)`, and
`p->Set(o.x, o.y, o.z)` for the assignment: same code, decision (f)/(cz)), PathNodeList_disable (its view-only inline
GetPosition() becomes `const CAIFilterRealPosition& position = CAIFilterRealPosition(n.x, n.y, n.z);`),
AIFilter_runaway. No CPathNode own views are left in src/ (the CPathNodeList ctor draft keeps its own).

### thrownbullet onto CVolFiber.h; getobjinfo, makenoise (hA18, 2026-12-07)
- player (the merged player.cpp) onto CThrownBullet.h, LANDED by hA19 (re-verified on main): its CBullet/CThrownBullet
  views become the headers (GetDamageType is GetScriptBulletType); the six inline CBullet virtuals it then emits
  (GetForward, GetDamage, GetScriptBulletType, GetFiredBy, AsThrown, AsProjectile; originals 0x800950a4..0x800950e8)
  are weak duplicates under (ab), GetForward's extab/extabindex entries stripped, the rest relabelled by fixweak. The
  relabel renumbers CFadeOut's RTTI base list (@5448 -> @5466); per decision (di) tests/test_data_strip.py
  ForeignTypeRecords now looks the label up from the object (rtti_base_lists on __RTTI__8CFadeOut) instead of naming
  it. scratch/port1/hA18/wd.py does the weak-duplicate bookkeeping (weak_duplicates, externals, the copy's extab
  labels, linked_size).
- thrownbullet onto CVolFiber.h: the weak ~CLine3 it now emits (original 0x8001c5d0) is a weak duplicate, extab entries
  stripped. VERIFIED. CPublisher.h is NOT used: it includes DwiHashMap.h, whose file-static dwi_prime_list (108 B
  .rodata) the original thrownbullet.cpp doesn't have, so the original's CPublisher declaration came without the map;
  thrownbullet keeps its two-function CPublisher view.
- bsbifunc_getobjinfo onto CAIFilterRealVector3.h: `-=` written out on x/y/z; `pos = targetPos` is the header's
  implicit CAIFilterRealPosition(CVector3) conversion (the by-value temporaries the original has). VERIFIED.
- bsbifunc_makenoise onto CVector3.h, ISceneNode.h, CAIDoodad.h, CPlayerObject.h: the position copy goes through
  CAIFilterRealPosition's operator= (the original's float-by-float order, inlined at two depths; no CVector3
  spelling gives both; pc-hazards.md); ISceneNode's GetPosition/GetAIDoodad weak copies are weak duplicates.
  VERIFIED. bsbifunc_makenoise_bi NOT moved: its BIFunc_MakeNoise* keep the trigger position's three floats in
  f29-f31 until the inlined copy, the shared CVector3 (union storage) is stored at once (-24 B each).
- alarm stays: it calls CAIFilterRealPosition's constructor out of line (AITankObject's weak copy), which the header's
  inline constructor can't give, and passes the object as a CVector3&.

### player_weapon_object_init onto CPlayerWeaponObject.h (hA18, 2026-12-07)
Its AttachMeshView at +0xce4 is CAnimated::m_skeleton (CharSkel_t: bonecount +16, bones +20, CharBone_t name/boneIndex/
matrix), so the view's inline Find becomes a file-local inferred inline `FindAttachPoint(CharSkel_t*, name, unsigned
long& index)` called on `m_skinned.m_skeleton` (GetSkeleton() there swaps two registers); m_scale is the header's
CVector3; m_flag2452 is m_singleAnimEndsEvent; m_firePoint is m_attachNode. Header: m_unknown30f4 becomes `unsigned
int` (BeginUpdate's cmplwi) and m_attachNode `unsigned long` (the search's index type); header_change over the 16 other
includers VERIFIED, the unit VERIFIED (labels renumbered by fixweak).

### Moh2 onto CViewport.h (hA18, 2026-12-07)
Moh2's g_mpViewports[6] initialiser copies each temporary with CViewport's implicit copy assignment, and the original
copies no word at +0x1c: the header's `unknown1c[4]` becomes implicit padding (a comment), so the copy matches.
header_change: scene_draw, viewport VERIFIED; Moh2 VERIFIED (its view's `field18` is the header's m_mode).

### font_driver onto CTexture.h (hA18, 2026-12-07)
font_driver's "CTexture" view was 0x48 bytes with the font at +0x40 and the FONT record at +0x44 and a memset
constructor: the shared CTexture is 0x40 (no members there), so the font texture is a class derived from it. Declared in
the unit as `CFontTexture : public CTexture` (project name, not attested; its constructor zeroes all 0x48 bytes; the
base's empty inline constructor emits nothing). VERIFIED.

### UserInterface_drawcompass onto CViewport.h (hA18, 2026-12-07)
Its ViewportView is g_viewport's CViewport (scaleX/scaleY = m_left/m_top, width/height = m_width/m_height). VERIFIED.
Its _spritepolyvert view (CColor colour, bytes at +0x10) stays: on _spritepolyvert.h (unsigned long colour, float z) the
function grows 72 B whether the colour bytes are written through CColor* or unsigned char* casts (the loop is
scheduled differently), so the header's types are not the original's view for this file.

### projectilebullet onto IVolume.h and CLine3.h; AIFilter_collisiondist/_linechecks onto CVolFiber.h (hA18, 2026-12-07)
projectilebullet's IVolume and CLine3 views are the headers; the weak copies it then emits (IVolume's GetExtents,
TestCollision(CVolFiber), TestVisibility, TransformedCopy; ~CLine3) have their original copies in other files, so they
are weak duplicates under (ab) (strip_unused on, extab entries stripped; scratch/port1/hA18/wd.py, auto2.sh).
AIFilter_collisiondist and _linechecks drop their CVolFiber views. All VERIFIED.
Measured, not landed (auto2.sh, "lost" rows of header_moves): AISplinePath_segment, cdbgeom_triangle_ctor (CVector3.h:
the class's constructor grows, the default CVector3 ctor becomes a weak copy); box_ivolume (CVolBox::TestCollision
+304 B, Abs inlined); particlesystem_active (function set); bsbifunc_mmg (CStaticObject: GetScriptObject's placed
copy goes missing); skybox (CTexture: an __arraydtor goes missing); fiber (CPlane: TestCollision(CPlane) +16 B);
Soldier_object_bounds (CAnimObject: the CSoldierObject bounding-volume getters change, and an ISceneNode weak copy has
no retained original); light, sprite, static_obj_setlight: no own view of the class left.
- cdbobject_trigroups onto CVolCapsule.h (its empty CVolCapsule view): IVolume's TestCollision(CPlane) weak copy is no
  longer emitted, so its weak-duplicate entry goes (fixweak). VERIFIED.
- Also measured, not landed: thrown_obj (IMovingSceneNode: data layout), animmorph_as (CAnimMorph: AsAnimMorph's placed
  copy goes missing), Soldier_object_lit (CStaticMesh: IsLightingEnabled missing), cdbobject/_line (CCDBObject: the
  TestCollision overloads they define go missing), cdbobject_leaf (CVolSphere: +16 B), Soldier_object_bounds
  (CAISoldierDoodad: register differences), mainloop_game (CPublisher: dwi_prime_list again).

### Layout tables after hA18 (2026-12-07)
layout_lint on a clean tree at ccb0bc1d: 796 files compiled, 0 failed; 1121 classes; 53 conflicts (51 member, 2 width).
CPathNode has one layout in every view; only the CPathNodeList ctor draft names +0x10/+0x14 m_linkCount/m_links.

## anim_callback_aim keeps its own views (2026-12-07, loop13 mAE, decision (ew))

The new fragment unit anim_callback_aim (row 59 aim_cb, 3fc8f261) declares its own views of CMatrix, ISceneNode and the
AI objects. On the shared CMatrix.h the function scores 489, because CMatrix.h's GetRight/GetFront/GetUp return by value.
Open item: move it onto the shared headers once CMatrix.h gains by-reference accessors that keep every includer
byte-exact, or when anim_callback.cpp is merged whole.

## Run 2 of the cleanup, agent dD: one shared header per type in src/game (2026-12-16)

Every file is whole now, so most of the earlier "waits for the merge" notes above no longer apply.

### ISceneNode's extent entries typed
m_extentMinX..m_extentMaxY are `SExtent*` (they were `void*`). Proof: CScene::AddNodeExtents stores `&*list.insert(...)`
of its `dwi::list<ISceneNode::SExtent>` in them. The eight private record views that read the float at +8 through them
(ExtentNodeView in six files, SortKeyView, BOUNDVIEW, CameraFollowerView, SweepEndpoint, WorldBoundView, SExtentView) and
their accessor inlines are gone: the users write `m_extentMinX->value`. All 71 includers verified.

### ScreenExport.h, ObjectiveList.h, ShellSoundEvent.h; umTable on CUserMessageTable.h
- ScreenExport.h (new): ScreenInfoView and LibraryInfoView with the two selecting pointers, typed (isexportdefs.cpp and the two
  group files had them as `void*`). ShellMenu's own view, `LibraryInfo->sprites` at +140, is `LibraryInfo[11].objects`
  (the shell's library 11 holds the journal pages).
- ObjectiveList.h (new): the two layouts disagreed: Pause.cpp 100 entries of 8 bytes, ShellMenu.cpp 16 of 16 with a state
  word. Pause.cpp's is right: the symbol is 0x324 = 4 + 100 * 8 bytes, and GetLevelStats's loop compiles to an empty
  counted loop (its result is unused), so ShellMenu's view had nothing behind it but the unsigned count. The +4 byte is
  the message's length (SUserMessage::m_length), not a type.
- player, mainloop, Moh2 and Pause had three private views of umTable; they use CUserMessageTable.h.

### ConfigView.h, CFog.h; viewport, screen and surface views
- ConfigView.h (new): g_config's nine partial views (and shadow.cpp's ShadowConfigView) are one struct; a switch is named
  after the drawing code it turns off (inferred; in no symbol). Nothing in the image sets one after the constructor.
- CFog.h (new): Moh2's colour/distances and scene.cpp's two planes are one 0x50-byte class; FogView (staticmesh, dmesh,
  particlesystem) is CDrawContext::m_fog itself. compartment.cpp uses both, and CExplosion.h, since dA moved it.
- ViewportView (player, pumhandler, sprite, player_weapon_object) is CViewport; CScreenView (popup, ConfigGC) is
  CScreenFieldMode; Moh2's CDrawContext is the shared one.
- SurfaceView (player, thrown_obj, impact_dtor) and decal's SurfaceInfo are CDBFile.h's CDBTri info word.

### CBulletDecalManager.h, CSkyBox.h, CMotionBlur.h, CFadeOut.h; skybox.cpp is a deferred file
- The four classes had one full definition and partial views in Moh2, mainloop, world_object and player; each is a header now.
- skybox.cpp's private CTexture ("an __arraydtor goes missing", parked since hA16) held the header back: the file emitted
  CTexture's weak constructor by a placed definition. The file is `-inline deferred,auto` in reverse image order, with
  CSkyBox's constructor out of line between DestroyInstance and the destructor: the weak CTexture constructor then falls
  after the destructor and IsVisible/IsDrawEnabled first, as in the image, with no placed copy (only SVertex's is
  left). The linker strips the constructor, which its one caller inlines. The same change puts .sdata2 and the first 180 bytes of
  .rodata in the original's order, so the unit owns all its data.

### CAIObject.h and the AI types around it
New: CAIObject.h (0x738 bytes), CAISoldierObject.h, CAITankObject.h, CAIPlayerObject.h, CAIFilterTankObject.h, CAIFilterSoundInfo.h,
CAIFilterRealEulerDirection.h, CCoverPoint.h, CPathNodeList.h, CObstacleAvoidance.h; `_aifilter_simple_v3` is in CAISplinePath.h.
CAIObject's ten private definitions outside AIObject.cpp and AIObject_ctor.cpp are gone. What decided where they disagreed:
- The layout is AIObject.cpp's, completed by the others. The three "extra" members after its CObstacleAvoidance belong to that class:
  its full size is 0x3a0 (ObstacleAvoidance.cpp), so +0x670 is its m_owner and +0x67c its m_clearanceSquared.
- CAISoldierObject is 0x7c8 bytes, from the `operator new` size in CAIFilterSoldierObject's constructor; the last 32 have no known use.
- StartCoverPointWalkToStored returns bool and ChooseCoverPoint a CCoverPoint*: their callers in bsbifunc.cpp use the result
  (AIObject.cpp has both as void). SetTarget returns the target (AIObject.cpp).
- CPathNodeList::EnableAll is not static: its caller in AIFilter.cpp loads `this`. The header only declares dwi::hash_map (a
  static member may have an incomplete type), so dwi_prime_list stays out of its users.
- ObstacleAvoidance.cpp needs the GetStatusFlags() inline: a plain member read shares one load between the test and the clear.
- The status variables 0 to 5, 8 and 13, "health" or "data1b4" before, are m_status.m_values[n].
AIObject.cpp and AIObject_ctor.cpp are on the headers too (dA, 2026-12-16): no CAIObject member disagreed, only names; none of the header's
names was wrong. ChooseCoverPoint and StartCoverPointWalkToStored return their results there now. CAIObject's and CAIFilterTrackView's
inline helpers are declared in the header and defined in AIObject.cpp. One unit was tried again on the shared class: the destructor still expands
RemoveFromGlobalList (424 B for 324). Private in AIObject.cpp: SoundEventView, the event block (no other file reads it).

### The bullet classes, CExplosion.h, CImpact.h, CMemFactory.h; the display-mesh records
- CExplosion.h, CImpact.h, CMemFactory.h (new). projectilebullet, thrownbullet and world_object use the shared classes throughout (eleven
  private classes gone in the first). CBullet's +0x24 is `EClsnId m_collisionId` and +0x28 `m_kind` (1 projectile, 2 thrown);
  GetScriptBulletType returns EScriptBulletType: CExplosion's mangled constructor takes its result.
- CMemFactory stays out of DwiContainers.h: there it renumbers the `@N` symbols of some 30 units.
- BSValueView is BIFFile.h's. alarm.cpp keeps its own list (on DwiContainers.h's, reserve differs in 221 words and the range
  constructor is not emitted) and CAIFilterRealPosition (it calls the constructor out of line). CPublisher stays private in mainloop,
  static_obj and thrownbullet: CPublisher.h holds a hash_map by value, so it brings in DwiHashMap.h's 108-byte prime list.
- DMRender.h has DMLighting_T too and is used by dmrender, dmgeom, dmcluster and dmmorph. A light direction is a CVector4 built by a
  four-float constructor (inferred, its loads run z, y, x); dmrender.cpp copies a colour as two doublewords and keeps a small view for that.
- CPartBin.h (new), from dmesh.cpp. dmmorph.cpp's "morph data" is the mesh's part array: the targets are 56-byte records with the list
  pointer at +0x30, which is CPartBin::m_lists, and "dlSize"/"dl" are the first part's list size and list in the render record.
- CSpriteBase (bulletfactory, weaponfactory) had no use.

### Single shadows, the animation frames, the script data
Files that still had a private copy of a class a header defines, now on the header: thrown_obj (CStaticObject, CThrownObject, IMovingSceneNode,
BSGO_Dummy, MotionKey), light (CLight), sphere (CDrawContext, and CCamera for its "frustum view"), Moh2 (CScreen, CScreenFieldMode), fiber
(CPlane), devicemgr, destructor_queue, MemoryCardGC; Screen.cpp and light.cpp include the SDK's GX headers.
- thrown_obj had defined IMovingSceneNode.h's guard to keep its own copy. With CThrownObject.h the unit compiles the type records of
  BSGO_Basic and BSGO_Dummy, which the linker strips (as in thrownbullet.cpp).
- CScreen::Wait returns int: Moh2.cpp converts the result to float as a signed number.
- fiber: CPlane::GetIntersection does return unsigned char (plane_ctor.cpp needs the clrlwi); the caller keeps it in one and tests
  `hit & (t >= 0 && t <= 1)`.
- CStaticAnimMesh.h: the private base is proven, the original's type record lists no base.
- AnimMotFrame.h: AnimMotWeightFrame_t, AnimMotFrameList_t and CharFrame_t. animmorph's frames looked 4 bytes out because its list starts
  them at +4; all three views agree (+4 the blend weight, +0x44 the compressed data, +0x48 the frame). skelblend's "reference" is AnimFile.h's
  AnimCompressedData_t and its tables, and AnimSeqFrameList_t is the same record as AnimEmotAnimation_t.
- ScriptData.h: BSGO_Basic::GetScriptData returns the address of m_health, so the eleven script data views of bsbifunc, player and buddy
  are the game object's members from there on: one record for the player and one for a soldier.
- impact_dtor's "user data" is the trigger's MOH_core_Struct (state.team).
- New too: CCollisionVolume.h, TibLibraryObject.h, MGTriggerObject.h, SysCriticalSection.h.
Kept private, with what was tried:
- camera.cpp's CCamera (a CFrustum member). With the member in CCamera.h, player.cpp and Moh2.cpp compile a weak ~CFrustum the original has
  not; confirmed again on the whole files.
- world_volume.cpp's dwi::list: its default constructor sets the head's links through a copy of `this` in the body. The header's form leaves 16
  words in CWorldVolume's constructor, and that body leaves 129 in CWorldObject's and 202 in CScene's. insert(), though, is its push_back
  with a position. Its CWorldVolume and CCDBObject copies follow from the list.
- csg_volume.cpp's SClsnContact: the file emits the weak constructor, which the header's in-class one would inline away (4 bytes lost).
- debug_picker.cpp (CLine3) and volume_query_test.cpp (IVisitor, IVolume) consist of the weak copies themselves.

### UIStudio.h: the UI studio's records
One definition each of UISInfo_t (five views), UISScreen_t, UISControlInfo_t, UISStackInfo_t (three each), UISThreadGroupInfoT, UISModal_t,
UISRateFnc_t, UISTransform_t and UISParam_t (a union now: a plug-in reads its long, the script interpreter the rest); all five UIS files are
exact without a relabel. What decided:
- The offsets agreed everywhere once the views were laid over each other; UIStudio.c's unions (two names for one slot) came from that.
  UISStack.c's `flags` is +0x20, the event mask; its "saved stacks" are the modal screens, and UISUtils.c's 52-byte records the rate functions.
- A control's +0x08..+0x37 is the UISTransform_t that iSirenTransformfnc gets, +0x3c and +0x4c the colour's factors and offsets: the twenty
  `valueNN` floats UISGetActionPtrValue picks from are these.
- The callback types come from the registered functions' mangled names. One table, +0x3c, is called as "functions", "plug-ins" and
  "visibility functions": all UISPluginFnc_t.

### BSCode.h: the behaviour scripts' classes, codes, states and threads
BSClass_struct, BSCode_struct, BSMachineThread_struct, BSStateView (three to four views each), the two handler entries, the message registration and
the thread's message list: one definition each; the six bs*.cpp files are exact without a relabel. What decided: bsfile.cpp reads
the whole records (100, 28, 20, 8 and 12 bytes) under its own names, and the machine's partial views fit them one for one: its "states" are
BSCode_struct, "opcodes" BSStateView, "arguments" event handlers, "parameters" message handlers, "lists" the code bases. In
BSFileReadClass the swap overload a field picks is in the code, so two swaps keep a cast (the code word through the pointer
overload; the event and message numbers as signed shorts). bsmessage.cpp's "target" is the receiver's thread.

### Placeholder member names in src/game (2026-12-16): what named them
775 placeholder members in src/game and include/game before the cleanup, 568 after the shared headers, 421 after two passes. By evidence:
- Strings and function names: the core record's propId ("Prop %d ... possible duplicate ID"), CAnimObject::m_canBePushed (BIFunc_SetCanBePushed),
  Pause::m_quitGame ("PAUSE_QUIT_GAME"), CThrownBullet::m_exploding (Explode), CShellMenu::m_turnedOff (TurnShellOff), the jaw's m_target and m_weight
  (SetBlendTargetWeight), the particle record's words and end colour (GetSeed, GetParticleColor, GetParticleAlpha, ...).
- A typed user of the same bytes: BPDHeader's tables (the record type each loop patches), xyzProperty_Struct (the core's first 44 bytes),
  the prop BSP leaf's waypoints (WaypointAt reads them as trigger indices), BSScheduleRegistrationRecord_struct (the calls its fields go to),
  the soldier record's sightDistance, hearing, state and the two track levels (CAIFilterSoldierObject::SetOneTimeVars, SetAIObjectSharedDataPropVars).
- Use alone, so inferred: CJawController's timing, the thrown object's airborne/onGround/pushed, CCamera's two valid flags, AnimSeqAnimInfo_t's
  framesParsed/flags/loopDepth, BSSchedule's m_frame/m_period/m_maxPerUpdate, CTexture::m_hasPalette, CDMesh's counts.
Left as they are: members only cleared or copied (CSoldierSoundInfo, CScreen +0x1c/+0x54/+0x58, most of CPlayerObject's), records only the property getters
read (fogParams, cameraShaker, the projectile generators: the getters number them, nothing uses them), and the sound bank's tags. CShellMenu::m_flag6568
is set by message 971 and cleared on entering the main screen: two readings fit. CSkyBox, ISceneNode and ConfigView words: no reader.
CSoundTable::SSoundParms had two wrong names: its first two bytes are the range of sounds one is picked from, not volumes (they fill the event
word that thrownbullet.cpp sets to 16 or 17 and UserInterface.cpp to 0, 1 or 2 before the pitch); the word at +8 is the volume.


## Cleanup run 2, lane dC: EA library headers (2026-12-16)

### SNDSystem.h: sndgs, the voice record, the system options

One definition each of SNDGSVIEW (568 B, the symbol's size), SNDVOICEVIEW (128 B), SNDSYSOPTS/SNDSYSCAPS/SNDSYSHOOKS/SNDSYSTEM, SNDFXBUS and
the sound memory pool. All 52 users exact, none relabelled. `sndgs` is only named by its symbol, so the `...VIEW` names stay. What decided
the members where two views disagreed:

- The options are copied by plain structure assignment. CW copies a structure (C++) member by member when the copy's inline size allows,
  so `sndgs.opts = system->opts` gives exactly the run of loads and stores that ssysinit.c and snddrv.c had spelled out: 1- and 2-byte
  members singly, `char[7]` through `__copy`, an array row of 8 bytes as a word pair. The same copy also shows the nesting: SNDSYS_getopts
  copies the whole 208 bytes as three blocks, so limits, options and hooks are nested records.
- The options end in one `unsigned short azimuths[8][4]`, not two `[4][4]`: with two arrays the generated operator= is over the default
  `inline_max_size` (512) by one statement and SNDPLATFORM_outputset calls it instead of copying in place.
- slib.c's "per-key scale" table (+0x6c, index +0x5b) is the volume oscillator: ssysreal.c steps the index once per tick and stagpat.c
  starts it at random. stagpat.c's `links2`/the patch header's `links` are channel azimuths, not voice numbers: snddrv.c hands them to
  SNDI_aztospkrvol, and they start from sndgs.pan. svol.c's "channel table" is the voice table.
- +0x5d (state) is a signed char: salloc.c and ssysreal.c sign-extend it; comparisons with 1 elsewhere don't show the sign.
- +0x2a..0x80 of sound.cpp's SoundSysOptsView gave the game's side: speakers 1/2/3 for mono/stereo/surround, two render modes.

SNDDRV_getmastervoice and SNDPLATFORM_setdrylevel add the member's offset to the scaled index before the table's base. Plain
`sndgs.voices[i].master` doesn't; any extra layer does (a cast, or an inline function returning the record's address). snddrv.c uses an
inferred inline `voiceptr(index)`, like sst.c's `streamptr`.

### SNDTypes.h and SNDStream.h: the sound library's records, the stream record

SNDTypes.h: SNDPLAYOPTS (24 B), SNDSAMPLEFORMAT (4), SNDSAMPLEATTR (84), SNDSAMPLEDESC (20), SNDUSERDATAINFO (20), SNDTAGINFO, SNDLINKNODE/LIST,
SINT64. SNDStream.h: SNDSTREAMCHANNEL (0x110), SNDSTREAMREQUEST, SSndStreamStatus, SSndStrmRequestStatus. All 34 users exact.

- SNDPLAYOPTS: spktplay.c and stagpat.c store its members into the voice record and the driver calls, sst*.c set them from named functions
  (SNDSTRM_lowpass and so on), splysdef.c gives the defaults. volume is signed (both readers sign-extend it), dryLevel is not. CSoundStream's
  nested PlayOpts was the same type: no mangled name holds it, so m_play and gMusicOpts are SNDPLAYOPTS.
- SNDSAMPLEATTR: SND_attrsetdef's record (SNDATTR) is this one: SNDI_patchtohdr passes it, 84 bytes. Its last two arrays are the patch's user
  data (tag 20), which sst.c reports to the user-data clients: pathxSND.c and sst.c had other names for them. That report is sbadd.c's
  SNDUSERDATAINFO with the request's handle in its fifth word, which settles the record's size (20 B).
- A list node's own data follows SNDLINKNODE's next/prev, so a stream request derives from it (inferred name SNDSTREAMREQUEST); sst.c had
  defined SNDLINKNODE itself as the request.
- The stream's player and serial words are volatile and `external` is signed throughout: sst.c's unions of both readings weren't needed.
- SINT64 is lo, hi (slinklst.c defines the functions); saemsbnk.c had them swapped, unseen because it only passes the value on.
- SSndStreamStatus/SSndStrmRequestStatus are the game's mangled names (CSoundStream::GetStatus) for what SNDSTRM_status and
  SNDSTRM_requeststatus fill in; pathxSND.c and saemsstr.c had views of the same records.

### SNDFilter.h, SNDMixer.h, SNDUnpack.h: the software mixer

All 40 users exact, none relabelled. What decided the members:

- SFILTER (28 B): process, restore, in[2], out[2], priority, port. sfilter.c (the chain functions) and the create functions of all ten effect
  filters set the same seven members. Deriving the states from it gives exactly the sizes in sfxrevc.c's filtersizetable and in the mixer's
  allocations, so those are written as sizeof. The FIR filters' "cutoff" at +80/+84 are SNDFIRSTATE's low and high (sfir.c), which makes
  the three states 88 bytes as the table says.
- port (+0x1a): SFILTER_connect stores the output number in it and every process function hands it to its input's process as the last
  argument; MIX_playinit stores the channel there.
- The mixer's scale function is (count, scale, source, destination): smixfx.c loads the buffer argument after the constant, smixer.c fits
  both orders. mixc's own code doesn't show it (float and integer registers are numbered apart).
- sndmix.unpackInit/unpackSize hold three entries per format: once, looping, from packets (the sinit*.c files and MIX_playinit agree).
- UTALKSTATE includes its 432 decoded samples (sdecmut.c); the unpackers had split them off. CEAXABLKDecf ends in a MXAPACKETF, which it
  had cast its last four members to.
- The reverb's comb filter was sfxrevc.c's SNDFBENTRYVIEW, smixfx.c's REVERBVIEW and sfxrev.c's REVERBSTATE: the last one's names say what
  the members do, so they stay.

Left private: smixfx.c's FXMODULEVIEW (it steps the filter records in units of 20 bytes, where sfxrevc.c steps them in bytes: the original
differs there) and sfxrevc.c's REVERBHEADERVIEW (the version 0 effect file, one user).

### SNDDriver.h, SNDPacketPlayer.h: the driver and the packet player

All users exact. What decided the members:

- A driver voice (48 bytes) had two views, one per group of functions. +0x08 is the sample's ARAM address or -1, +0x0f is set when the AX
  voice is to be freed at the next tick (SNDDRV_freenextframe counts them down), +0x15 is set whenever there is no AX voice.
- snddrv.silence, silencePcm and silenceAdpcm are one address in bytes, 16-bit samples and ADPCM nibbles (times 1, /2, *2 at their store).
- The transfers' +0x34 is sndgs.ticks when they are posted; nextdma is one counter that had four names.
- The DMA callback's argument is an ARQRequest: the id it reads at +4 is the request's owner.
- sdfx.c now takes the SDK's include directories, for the driver record's AX types.
- Tags 152..155 (SNDIPATCHHEADER.stretch, SNDSAMPLEATTR.stretch): the driver hands them to MIX_playinit, which hands them to
  SFILTER_timestretchinit.

### AEMS.h (and AEMSModuleBank.h): the audio event system

All five users exact. What decided the members:

- A component definition starts with 12 bytes common to all kinds: id, kind, inputs, outputs, and one AEMSLINKDEFVIEW (target list, count)
  for each output. The player's "timeUsed" and "frameUsed" are the counts of its second and third output: nothing is computed for an output
  that goes nowhere. So the player's +0x14 and +0x18 are its outputs 2 and 3, remaining and position in ms (as saemsbnk.c computes them).
- MODULE's +6 is compared with updatemodules' argument: 1 after an event, 0 from the 100 Hz timer (onEvent).
- patchBank, midiBank, streamFile and streamOffset: the loader's SNDAEMSalmbpatchbankhandle, ...midibankhandle, ...streamfilename and
  ...streamfileoffset are stored there. The sound number's ranges 0x4000, 0x8000 and 0xc000 select the patch, MIDI and stream players;
  nothing in the game sets the MIDI ones.
- sndaems.period is 10, the ms between updates; component delays and times are divided by it.

### REALMemory.h, REALThread.h, REALPrint.h, FILESYS.h, FILEHANDLE.h, FONTDRIVER.h: EA's REAL library

All 28 users exact. What decided the members:

- MEMCLASS is 92 bytes. Seven files gave it an eight-word mutex, meminit.cpp and memrestore.cpp an OS block at +88: a MUTEX is 28 bytes
  (mutex2.cpp: a word and an OSMutex), so both fit. Its +0x30 is what MEM_tailsize returns.
- The MB_ flags stay `static const int` in the header. As macros, MEMCLASS_create and FREE_add differ.
- BPoolMan keeps its free list as a BList member: ARAM_NEW_pool and ARAM_alloc_node are only exact through a pointer to it.
- HANDLE_def: filesys.cpp saw a big file's entry at +264, filedev.cpp the FILE or DVDFileInfo there. The type at +0 says which.
- An operation's kind is the byte that FILESYS_completeop and iFILE_ExecCommand switch on; gFileDevice's third word is the priority limit
  and the fourth the number queued.
- hlafile.cpp called FILESYS_read as (file, buffer, position, ...), but filesys.cpp takes (handle, position, buffer, ...). Its request's
  "buffer" started at 0 for a load and its "position" at the allocated buffer: the two names were swapped. avplayer.cpp and
  world_object.cpp already declared ASYNCFILE_read and ASYNCFILE_release in the right order.
- FONTnulldriver.draw takes a const FONTCHAR* (NULL_draw's mangled name).

### RCMP.h, MPC_CODEC_INTERNAL.h, mpeg2dec.h: the movie player

All 15 users exact in the image. What decided the members:

- RCMP_SYSTEM's last word is MEM_alloc's flags: avplayer.cpp hands it to ASYNCFILE_load as such, bigswizzler.cpp to MEM_alloc. Its hooks
  have MEM_allocalign's and MEM_free's signatures (rcmp2real.cpp installs those).
- FRAME's picture is m_Shape: the codec allocates it as "MPC_FRAME::m_Shape". Five files had their own view of it.
- CHUNK is (stream block, codec data, size): avplayer.cpp releases the first and sets the second past the block's tag and size; the codec
  reads the second. CODEC_IDATA's last word is added to the two reference frames when the codec allocates its frames.
- ChooseCodec returns Init's result (avplayer.cpp compares it with 2) and passes the chunk on (Init reads it).
- MPC_CODEC_INTERNAL's frames are getpic.cpp's forward, backward, current and output, set by Update_Picture_Buffers.
- Where an inline function is defined matters. rcmp_main.cpp emits AV_PLAYER's operator delete before RCMP_PlayMovie, so it and
  avplayer.cpp each define it. VIDEO_DRIVER's destructor is inline in the two displays only, and has no class delete: the image's copy
  (hwvideodisplaylist.cpp's) calls the global one. So swvideodisplaylist.cpp's delete is GCSW_VD's; only its discarded functions changed.
- The weak TDLNODE destructor must be defined before the class that uses it, or its symbol is global.

Left private: the functions' own GXRenderModeObj and GX declarations in the two displays (the SDK's, not RCMP's).

### Names: the path player

PATHX_statusall fills a track from SSndStrmRequestStatus's m_played, m_remaining and m_buffered (or a sound's SNDtimeremaining), so its
words are those. path.c's uses agree: it takes the second result modulo a beat as the time to the next one.

Members of the sound library that keep a placeholder, with what was looked for: the system options nothing reads or only the defaults set
(SNDSYSOPTS +0x20, +0x34, +0x4a, +0x4c and the zeroed ones), the four shutdown hooks no file in the game sets (sndgs+0x1bc, +0x1c0, +0x1c8,
+0x1cc), patch tags 8 and 37 (stored, never read), and path.c's +0x28 and +0x0c bits (written, never read).

### Names from Rising Sun

Rising Sun (GR8E69) has symbols for functions and types only; the member names in its repository are inferred. So the names below were traced
in its executable, by use (the layouts differ).

- Patch tag 128 (SNDIPATCHHEADER::codecVersion, SNDSAMPLEATTR::codecVersion): SNDPLATFORM_playtimbre and SNDPLATFORM_packetplay pass it to
  MIX_playinit, which puts it in UNPACKINITPARAMS; SFILTER_unpackmtfinit calls Snd::CMTBLKDecf::SetCodecVersion(0) for 2 or less, else 1. The
  name is the symbol's. The default is 2 in both games.
- Patch tag 26 (loopDataOffset) and UNPACKINITPARAMS::loopdata, inferred: playtimbre adds the first channel's sample offset and this one,
  MIX_playinit passes the address on, and SFILTER_unpackmtlf feeds the decoder from it at each loop. Frontline passes -1.
- SNDMIX::quality, inferred: MIX_setpitch compares it with 50 to choose the resampler's high quality, in both games.

Not taken, or not there: tags 8 and 37 are stored and never read there either. No function there reads the limits at +0x00 and +0x02 (its
"outputrate" names only repeat the value 32000) or options +0x49 and +0x4b (ours at +0x4a and +0x4c), except to copy the whole block.
SNDSYS_restore calls the same unnamed hooks, and nothing found sets them. path.c's unread bits, the FONTDRIVEREXT gaps and SNDSAMPLEATTR +0x04
are unnamed there too. It has no AEMS code.
