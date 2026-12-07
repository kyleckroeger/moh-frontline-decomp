#!/usr/bin/env python3
"""try_header.py: what moving every matched unit to a shared class header would cost.

PortReadiness step 3.3-3.4. For each unit whose source defines its own view of CLASS,
this builds a copy of the source with that definition (and the helper types and inline
functions the header now provides) replaced by #include "game/<CLASS>.h", then compiles,
links and verifies the unit exactly as research/tools/one_unit.py does. The unchanged
source is verified the same way first, as a control.

Nothing under src/ or config/ is changed: copies and builds go to scratch/try/<unit>/.

    try_header.py CLASS [--jobs 4] [--only UNIT...]
        writes research/layout/header_moves/CLASS.tsv: unit, source, status, detail

Statuses: kept (verified with the header), lost (compiles, doesn't verify),
no_compile (the header lacks something the file uses), control_fail (the unit doesn't
verify unchanged in this harness; not counted).
"""
import argparse, glob, json, os, re, shutil, sys, traceback
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cvector3_respell  # noqa: E402

ROOT = Path(os.environ.get("TRY_HEADER_ROOT", Path(__file__).resolve().parents[2]))
CONFIG = ROOT / "config/GMFE69"
OUT = ROOT / "research/layout/header_moves"
# TRY_HEADER_DIR / TRY_HEADER_WORK let a header be tried before it is committed (a private
# scratch directory holds the draft header, the copies and the builds).
HEADER_DIR = Path(os.environ.get("TRY_HEADER_DIR", ROOT / "include"))
WORK = Path(os.environ.get("TRY_HEADER_WORK", ROOT / os.environ.get("SCRATCH_WORK", "scratch") / "try"))

# What a header provides besides its class, by class: removed from the moved copy too.
PROVIDES = {
    "CVector3": {"types": ["CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"], "functions": ["sqrtf"]},
    # CMatrix.h includes CVector3.h: a unit already on CVector3.h may still define its helpers
    "CMatrix": {"types": ["CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"]},
    # ISceneNode.h has the class's bases and includes CMatrix.h
    "ISceneNode": {"types": ["IDestructible", "ISubject", "IObserver", "CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"],
                   "enums": ["EClsnId"]},
    # CScreen.h has CScreenFieldMode, the render mode record and includes CColor.h/CRect.h
    "CCamera": {"types": ["IMovingSceneNode", "CPlane", "IDestructible", "ISubject", "IObserver",
                          "CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"], "enums": ["EClsnId"]},
    "CInputManager": {"types": ["CDeviceManager", "CGCDevice", "CGCActuatorView"]},
    # CRenderBin.h has its non-polymorphic base
    "CRenderBin": {"types": ["CRenderBinData"]},
    "CAIFilterObject": {"enums": ["aifilter_target_mode"]},
    "CFont": {"types": ["CRenderBin", "CRenderBinData"], "enums": ["ERenderPriority"]},
    "CUcodeRenderBin": {"types": ["CRenderBin", "CRenderBinData"]},
    "CSprite": {"types": ["CRenderBin", "CRenderBinData"], "enums": ["ERenderPriority"]},
    "CPlayerObject": {"types": ["IMovingSceneNode", "CCamera", "CPlane", "UserInterface", "CAIDoodad", "CAIPlayerDoodad", "IDestructible", "ISubject", "IObserver",
                                "CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"], "enums": ["EClsnId", "EWeaponTypes"]},
    # CStaticObject.h has the base chain, CQuaternion and the two member classes
    "CStaticObject": {"types": ["IMovingSceneNode", "ISceneNode", "IDestructible", "ISubject", "IObserver",
                                "CQuaternion", "CLightVolumeManager", "CAISplinePathTraversal",
                                "CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"], "enums": ["EClsnId", "EBSEventEnum"]},
    # CWeapon.h has the weapon enums (EWeaponTypes guarded, shared with CPlayerObject.h)
    "CWeapon": {"enums": ["EWeaponTypes", "EWeaponShootType"]},
    # CAnimated.h has the DM render/cluster records (DMRender.h), the anim channel record and the root view
    "CAnimated": {"types": ["DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T", "DMGeomPartData_T", "DMMorphObject_T",
                            "CVector4", "AnimChannel_t", "AnimChannelView", "AnimRootView"]},
    # CAnimSkinned.h/CAnimMorph.h have their base (CAnimated.h)
    "CAnimSkinned": {"types": ["CAnimated", "DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T", "DMGeomPartData_T",
                               "DMMorphObject_T", "CVector4", "AnimChannel_t", "AnimChannelView", "AnimRootView"]},
    "CAnimMorph": {"types": ["CAnimated", "DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T", "DMGeomPartData_T",
                             "DMMorphObject_T", "CVector4", "AnimChannel_t", "AnimChannelView", "AnimRootView"]},
    # CSoldierObject.h has its base (CAnimObject.h) and the mood enum
    # decision (s): the holder classes bring the CAnimated family and their other member classes with them
    "CSoldierObject": {"types": ["CAnimObject", "CJawController", "CAnimated", "CAnimSkinned", "CAnimMorph", "DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T", "DMGeomPartData_T", "DMMorphObject_T", "CVector4", "AnimChannel_t", "AnimChannelView", "AnimRootView", "CLightVolumeManager", "CCharacterShadow", "CAISoldierDoodad", "CAIDoodad"], "enums": ["EMoodType", "EJawType"]},
    "CAnimObject": {"types": ["CAnimated", "CAnimSkinned", "DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T",
                              "DMGeomPartData_T", "DMMorphObject_T", "CVector4", "AnimChannel_t", "AnimChannelView",
                              "AnimRootView", "CLightVolumeManager"]},
    "CJawController": {"enums": ["EJawType"]},
    # CVolBox.h includes IVolume.h: a box file's own IVolume view goes with it
    "CVolBox": {"types": ["IVolume"]},
    "CCDBObject": {"types": ["IVolume"]},
    "CPlayerWeaponObject": {"types": ["CAnimObject", "CAnimated", "CAnimSkinned", "CAnimMorph", "DMRenderObject_T", "DMGeometryState_T", "DMClusterObject_T", "DMGeomPartData_T", "DMMorphObject_T", "CVector4", "AnimChannel_t", "AnimChannelView", "AnimRootView", "CLightVolumeManager", "CCharacterShadow", "CAISoldierDoodad", "CAIDoodad"], "enums": ["EWeaponTypes", "EWeaponShootType"]},
    "CScreen": {"types": ["CColor", "CRect", "GXRenderModeObj", "_GXRenderModeObj", "CScreenFieldMode",
                          "CVector3Base", "CVector3XYZW", "CVector3Data", "CVector3Pair"],
                "enums": ["EScreenWidth", "EFrameFormat", "EDepthFormat"]},
    "SoundSchedule": {"enums": ["EBSEventEnum"]},
    "CAnimObjectFactory": {"enums": ["EObjectClass"]},
    "Pause": {"enums": ["PauseState"]},
    "CAIFilterGlobal": {"enums": ["COVERPOINT_WALK_MODE", "COVERPOINT_TYPE", "ECoverPointSelectionType", "DWI_OBJECT_CRC_ENUM"]},
}


EARLY_INCLUDE = {"CCollision": True, "CCDBObject": True, "CVolBox": True, "CVector3": True, "CMatrix": True, "CBullet": True, "CPlayerWeaponObject": True, "CJawController": True, "CAnimObject": True, "CSoldierObject": True, "CWeapon": True, "CStaticObject": True, "CScreen": True, "CPlayerObject": True, "CAIFilterObject": True, "CFont": True, "CSprite": True}


# Spellings of the class's fields that only some views have, rewritten to the header's.
# Only forms specific to the class: anything else fails to compile and is counted.
_XYZW = "xyzw"
REWRITES = {
    # The header keeps the fields in a union member d (question 17 (B), 2026-12-07): the views' d.v[i],
    # d.c.x, d.pair and whole-d copies are the header's own spellings; a bare union member c (c.x) becomes d.v[i].
    "CVector3": [
        (r"(?<=[.>])(?<!\bd\.)c\.([xyzw])\b", lambda m: "d.v[%d]" % _XYZW.index(m[1])),
        (r"(?<![\w.>])c\.([xyzw])\b", lambda m: "d.v[%d]" % _XYZW.index(m[1])),
    ],
}


def block_end(text, brace):
    depth, i = 1, brace + 1
    while depth and i < len(text):
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
    return i


def type_span(text, name):
    """(start, end) of a top-level class/struct/union definition of name, through its ';'."""
    m = re.search(r"^(?:class|struct|union)\s+" + re.escape(name) + r"\b[^;{]*\{", text, re.M)
    if not m:
        return None
    end = block_end(text, m.end() - 1)
    semi = text.index(";", end)
    return m.start(), semi + 1


def function_span(text, name):
    m = re.search(r"^(?:extern\s+)?(?:inline\s+)?[\w\s\*&]+\b" + re.escape(name) + r"\s*\([^;{]*\)\s*\{", text, re.M)
    if not m:
        return None
    return m.start(), block_end(text, m.end() - 1)


def _arity(params):
    params = params.strip()
    return 0 if params in ("", "void") else params.count(",") + 1


ROWS = ["right", "front", "up", "pos"]
_EXPR = r"([\w\]\[]+(?:(?:\.|->)[\w\]\[]+)*)"  # a postfix chain: a.b->c[i]


def _cmatrix_view(out, view):
    """Rewrite a CMatrix view's field spellings to the header's rows right/front/up/pos."""
    fields = dict((n, t) for t, n in re.findall(r"^\s*((?:unsigned\s+)?\w+)\s+(\w+)(?:\[[^;]*)?;", view, re.M)
                  if t not in ("static", "return", "typedef", "friend"))
    names = {"forward": "front", "position": "pos", "m_right": "right", "m_front": "front", "m_up": "up", "m_pos": "pos"}
    for old, new in names.items():
        if old in fields:
            out = re.sub(r"(?<=\.|>)" + old + r"\b", new, out)
    decl = re.search(r"^\s*float\s+m\s*((?:\[\d+\])+)\s*;", view, re.M)
    if not decl:
        return out
    dims = [int(d) for d in re.findall(r"\d+", decl[1])]
    # bodies of out-of-line CMatrix members: there the bare m is the field
    spans = []
    for m in re.finditer(r"\bCMatrix::~?\w+\s*\([^;{]*\)\s*(?:const\s*)?\{", out):
        spans.append((m.end(), block_end(out, m.end() - 1)))

    def sub(pattern, repl, s):
        res, last = [], 0
        for a, b in spans:
            res.append(s[last:a]); res.append(re.sub(pattern, repl, s[a:b])); last = b
        res.append(s[last:])
        return "".join(res)

    if dims == [4, 4] or dims == [3, 4]:
        two = lambda pre: (lambda m: f"{pre(m)}{ROWS[int(m['i'])]}.d.v[{int(m['j'])}]")
        one = lambda pre: (lambda m: f"{pre(m)}{ROWS[int(m['i'])]}.d.v")
        anyi = lambda pre: (lambda m: f"((float(*)[4])&{pre(m)}right)")
        q = lambda m: m["x"] + m["op"]
        bare = lambda m: ""
        out = re.sub(_EXPR.replace("(", "(?P<x>", 1) + r"(?P<op>\.|->)m\[(?P<i>\d)\]\[(?P<j>\d)\]", two(q), out)
        out = re.sub(_EXPR.replace("(", "(?P<x>", 1) + r"(?P<op>\.|->)m\[(?P<i>\d)\](?!\[)", one(q), out)
        out = re.sub(_EXPR.replace("(", "(?P<x>", 1) + r"(?P<op>\.|->)m\b(?!\w)", anyi(q), out)
        out = sub(r"(?<![\w.>])m\[(?P<i>\d)\]\[(?P<j>\d)\]", two(bare), out)
        out = sub(r"(?<![\w.>])m\[(?P<i>\d)\](?!\[)", one(bare), out)
        out = sub(r"(?<![\w.>&])m\b(?!\w)", anyi(bare), out)
    elif dims == [16]:
        flat = lambda pre: (lambda m: f"{pre(m)}{ROWS[int(m['k']) // 4]}.d.v[{int(m['k']) % 4}]")
        anyk = lambda pre: (lambda m: f"((float*)&{pre(m)}right)")
        q = lambda m: m["x"] + m["op"]
        bare = lambda m: ""
        out = re.sub(_EXPR.replace("(", "(?P<x>", 1) + r"(?P<op>\.|->)m\[(?P<k>1[0-5]|\d)\]", flat(q), out)
        out = re.sub(_EXPR.replace("(", "(?P<x>", 1) + r"(?P<op>\.|->)m\b(?!\w)", anyk(q), out)
        out = sub(r"(?<![\w.>])m\[(?P<k>1[0-5]|\d)\]", flat(bare), out)
        out = sub(r"(?<![\w.>&])m\b(?!\w)", anyk(bare), out)
    return out


# The original's slot names, by class (research/layout/vtables.tsv, primary part).
def _slots(cls):
    names = []
    for line in (ROOT / "research/layout/vtables.tsv").read_text().splitlines()[1:]:
        c = line.split("\t")
        if c[1] == cls and c[5] == "0" and c[6] == "slot":
            m = re.match(r"(\w+)__", c[8]) if c[8] != "0" else None
            names.append(m[1] if m else None)
    return names


def _fields(view):
    return set(n for t, n in re.findall(r"^\s*((?:unsigned\s+)?[\w:]+\s*\**)\s*(\w+)(?:\[[^;]*)?;", view, re.M))


def _rename_access(out, old, new):
    return re.sub(r"(?<=\.|>)" + old + r"\b", new, out)


def _virtual_names(out, view, cls, nbase=0):
    """A view's virtuals renamed to the original's names by slot (views without bases, or with
    nbase inherited slots): calls through . and -> are renamed."""
    slots = _slots(cls)
    decl = re.findall(r"^\s*virtual\s+[^;{(]*?(~?\w+)\s*\(", view, re.M)
    for i, name in enumerate(decl):
        k = nbase + i
        if name.startswith("~") or k >= len(slots) or not slots[k] or slots[k] == name:
            continue
        if name in [n for n in decl if n == slots[k]]:
            continue
        out = re.sub(r"(?<=\.|>)" + name + r"(?=\s*\()", slots[k], out)
    return out


def _cscreen_view(out, view):
    fields = _fields(view)
    names = {"m_scaleX": "m_widthScale", "m_scaleY": "m_heightScale", "m_scale": "m_heightScale",
             "m_frontBuffer": "m_copyBuffer"}
    for old, new in names.items():
        if old in fields:
            out = _rename_access(out, old, new)
    out = re.sub(r"^unsigned long CScreen::GetVSyncs\(\)", "int CScreen::GetVSyncs()", out, flags=re.M)
    out = re.sub(r"^extern\s+CScreen\s+g_screen\s*;", "extern CScreenFieldMode g_screen;", out, flags=re.M)
    if not re.search(r"^\s*(class|struct)\s+CScreen\s*:", view, re.M):
        out = _virtual_names(out, view, "CScreen")
    return out


_VIEWS = None


def _lint_view(path, cls):
    """The file's view of cls as the layout lint read it (build/layout/views.json): {offset: name}."""
    global _VIEWS
    if _VIEWS is None:
        p = ROOT / "build/layout/views.json"
        _VIEWS = json.loads(p.read_text())["views"] if p.exists() else {}
    for v in _VIEWS.get(path, []):
        if v["name"] == cls and v["members"]:
            return {m[1]: m[0] for m in v["members"] if m[2] is None}
    return {}


def _lint_bits(path, cls):
    """The view's bitfields (by start bit; any width): {(offset, bit): name}."""
    _lint_view(path, cls)
    for v in _VIEWS.get(path, []):
        if v["name"] == cls and v["members"]:
            return {(m[1], m[2]): m[0] for m in v["members"] if m[2] is not None}
    return {}


_PLACEHOLDER = re.compile(r"^(unknown|pad|field|unk|data|_)[0-9a-fA-F_]*$")


def _offset_names(out, view, cls, path):
    """Fields the view names differently from the header at the same offset: accesses through
    . and -> renamed, and bare names inside the class's out-of-line member bodies."""
    want = dict(OFFSET_NAMES.get(cls, {}))
    have = _lint_view(path, cls)
    for (off, bit), name in _lint_bits(path, cls).items():
        if (off, bit) in OFFSET_BITS.get(cls, {}):
            have[(off, bit)] = name
            want[(off, bit)] = OFFSET_BITS[cls][(off, bit)]
    for off, name in have.items():
        new = want.get(off)
        if isinstance(new, tuple):  # a header union: any of its names is kept, others take the first
            new = name if name in new else new[0]
        if not new or new == name or _PLACEHOLDER.match(name) or name.startswith("__vptr"):
            continue
        out = _rename_access(out, name, new)
        spans = [(m.end(), block_end(out, m.end() - 1)) for m in
                 re.finditer(r"\b" + cls + r"::~?\w+\s*\([^;{]*\)\s*(?:const\s*)?(?::[^{;]*)?\{", out)]
        for a, b in reversed(spans):
            out = out[:a] + re.sub(r"(?<![\w.>])" + name + r"\b", new, out[a:b]) + out[b:]
    return out


# One-bit flags by (offset, bit from the most significant), for _offset_names.
OFFSET_BITS = {"CStaticObject": {(o, i): n for o, ns in (
    (0x1e0, ["m_drawEnabled", "m_scriptMove", "m_scriptTurn", "m_scriptValue", "m_transformDelta", "m_animMove", "m_flag1e0_02", "m_damageable"]),
    (0x1e1, ["m_noSteer", "m_dumped", "m_scriptHold"]),
) for i, n in enumerate(ns)}, "CPlayerObject": {(o, i): n for o, ns in (
    (0x394, ["m_landed", "m_onFloor", "m_onGround", "m_collided", "m_aiming", "m_flag394_04", "m_flag394_02", "m_climbing"]),
    (0x395, ["m_crouched", "m_crouchStarted", "m_cameraShaking", "m_peeking", "m_onPath", "m_forceApplied", "m_flag395_02", "m_flag395_01"]),
    (0x396, ["m_usingMountedWeapon", "m_noShells", "m_peekStarted", "m_mgIsHier", "m_mountingMG", "m_mgHasWeapon", "m_noExplosionPush", "m_flag396_01"]),
    (0x397, ["m_weaponHidden", "m_dead", "m_fallingDamage", "m_flag397_10", "m_canCrouch", "m_motionShaking", "m_flag397_02", "m_wielding"]),
    (0x398, ["m_triggerChecks", "m_superAim", "m_flag398_20", "m_flag398_10", "m_flag398_08", "m_flag398_04", "m_flag398_02", "m_flag398_01"]),
) for i, n in enumerate(ns)}}


# The header's field names by offset, for _offset_names.
OFFSET_NAMES = {
    "ISceneNode": {0x4: "m_scenePrev", 0x8: "m_sceneNext"},
    "CPlayerObject": {0x24: "m_doodad", 0x78: "m_value078", 0x7c: "m_value07c", 0x80: "m_tm", 0xc0: "m_cameraTM", 0x100: "m_localVolume3", 0x104: "m_worldVolume3", 0x110: "m_boxA", 0x160: "m_boxB", 0x1b0: "m_localCapsule", 0x200: "m_worldCapsule", 0x250: "m_script", 0x258: "m_velocity", 0x268: "m_localVelocity", 0x278: "m_force", 0x288: "m_position", 0x298: "m_crouchHeight", 0x29c: "m_yaw", 0x2a0: "m_pitch", 0x2a4: "m_heightSpeed", 0x2a8: "m_collisions", 0x2c0: "m_hearing", 0x390: "m_value390", 0x39c: "m_footstepTimer", 0x3a0: "m_cameraShakeStrength", 0x3a4: "m_cameraShakeRate", 0x3a8: "m_cameraShakeTime", 0x3ac: "m_motionShakeStrength", 0x3b0: "m_motionShakeTime", 0x3b4: "m_motionShakeElapsed", 0x3b8: "m_deathTime", 0x3c0: "m_cameraForward", 0x3e0: "m_lastGroundPosition", 0x3f0: "m_peekRight", 0x400: "m_path", 0x404: "m_nextPath", 0x408: "m_pathTime", 0x40c: "m_pathRate", 0x410: "m_fallStartZ", 0x414: "m_mgYawLimit", 0x418: "m_mgPitchLimit", 0x41c: "m_mgYaw", 0x420: "m_mgPitch", 0x42c: "m_fov", 0x430: "m_zoomFov", 0x434: "m_targetFov", 0x438: "m_fovSpeed", 0x43c: "m_muzzleFlash", 0x440: "m_recoilYaw", 0x444: "m_recoilPitch", 0x448: "m_field448", 0x44c: "m_peek", 0x450: "m_duck", 0x454: "m_fireDelay", 0x458: "m_grenadeHoldTime", 0x45c: "m_currentWeapon", 0x460: "m_weapons", 0x514: "m_soldierWeapons", 0x5c8: "m_mgObject", 0x5cc: "m_weaponNode", 0x5d0: "m_lastMG", 0x5d4: "m_mgWeaponA", 0x5d8: "m_mgWeaponB", 0x5dc: "m_lastWeapon", 0x5e0: "m_mountedWeapon", 0x5f0: "m_flashMatrix", 0x630: "m_mountMatrix", 0x670: "m_mgSaved", 0x6b0: "m_mgCollisionId", 0x6b4: "m_turnScale", 0x6b8: "m_savedClipSize", 0x6cc: "m_collisionId", 0x6d0: "m_flashScale", 0x6e0: "m_mgDirection", 0x6f0: "m_mgIndex", 0x6f4: "m_crossHair", 0x6f8: "m_throwHelmet", 0x700: "m_handMatrix", 0x740: "m_scriptPosition", 0x750: "m_soundHandle", 0x752: "m_landTimer", 0x754: "m_fireValue", 0x758: "m_delta", 0x75c: "m_fallScale", 0x760: "m_value760", 0x764: "m_controller", 0x768: "m_viewport", 0x76c: "m_playerIndex", 0x770: "m_scriptObject", 0x7b0: "m_speedState", 0x7b4: "m_recoil", 0x7b8: "m_lastPitch", 0x7bc: "m_recoilStep", 0x7c0: "m_value7c0", 0x7c4: "m_value7c4", 0x7c8: "m_soldier", 0x7d0: "m_camera", 0xa70: "m_ui", 0x1234: "m_unknown1234", 0x1270: "m_showUI", 0x1288: "m_viewport1288", 0x128c: "m_timeRemaining", 0x1290: "m_timeFlash", 0x1298: "m_value1298", 0x129a: "m_name", 0x12b0: "m_team", 0x12b4: "m_jumping", 0x12b8: "m_jumpTimer", 0x12bc: "m_startYaw", 0x12c0: "m_startPitch"},
    "CStaticObject": {0x24: "m_link", 0x28: "m_prev", 0x2c: "m_next", 0x30: "m_mesh", 0x40: "m_matrix", 0x80: "m_speedScale", 0x88: "m_lookTraversal", 0xb0: "m_traversal", 0xd8: "m_speed", 0xdc: "m_pathMaxSpeed", 0xe0: "m_acceleration", 0xe4: "m_deceleration", 0xe8: "m_turnSlowdown", 0xec: "m_pathLeader", 0xf0: "m_pathGap", 0xf4: "m_yawRate", 0xf8: "m_pitchRate", 0xfc: "m_maxTurnRate", 0x100: "m_turnAccel", 0x104: "m_pathState", 0x108: "m_localVolume3", 0x10c: "m_localVolume", 0x110: "m_volume110", 0x114: "m_worldVolume", 0x118: "m_script", 0x120: "m_position", 0x130: "m_keyOffset", 0x140: "m_keyRotation", 0x150: "m_rotation", 0x160: "m_velocity", 0x170: "m_pathPosition", 0x180: "m_animRotation", 0x190: "m_scriptRotation", 0x1a0: "m_nextRotation", 0x1b0: "m_value1b0", 0x1b4: "m_value1b4", 0x1b8: "m_moveTime", 0x1bc: "m_turnTime", 0x1c0: "m_valueTime", 0x1c4: "m_moveEvent", 0x1c8: "m_turnEvent", 0x1cc: "m_valueEvent", 0x1d0: "m_moveStep", 0x1d4: "m_turnStep", 0x1d8: "m_valueStep", 0x1dc: "m_collisionId", 0x1e4: "m_mechFlags", 0x1e8: "m_pathDest", 0x1f8: "m_pathSpeed", 0x1fc: "m_animEvent", 0x200: "m_animStart", 0x204: "m_animLast", 0x208: "m_frameCount", 0x20c: "m_animTime", 0x210: "m_ticksPerFrame", 0x214: "m_drawMode", 0x218: "m_keyEvent", 0x21c: "m_startKey", 0x220: "m_lastKey", 0x224: "m_keyCount", 0x228: "m_keyTime", 0x22c: "m_keyFrames", 0x230: "m_key", 0x234: "m_rotationRate", 0x238: "m_targetRotation", 0x248: "m_keys", 0x24c: "m_attachedLight", 0x250: "m_attachOffset", 0x260: "m_lightVolumes"},
    "CScene": {0x0: "m_head", 0x4: "m_tail", 0x8: "m_players", 0x18: "m_world", 0x1c: "m_camera",
               0x20: "m_staticHead", 0x24: "m_staticTail", 0x28: "m_animHead", 0x2c: "m_animTail",
               0x30: "m_lightHead", 0x34: "m_lightTail", 0x38: "m_nodeCount", 0x3c: "m_staticCount",
               0x40: "m_animCount", 0x44: "m_lightCount", 0x48: "m_updating", 0x4c: "m_playerCount",
               0x50: "m_lights", 0x68: "m_shadows", 0x80: "m_extentsX", 0xac: "m_extentsY", 0xd8: "m_pairsX",
               0xf0: "m_pairsY", 0x108: "m_collisions", 0x118: "m_exclusions", 0x130: "m_commands"},
    "CInputManager": {0x2430: "m_keymap", 0x2434: "m_playerKeymaps", 0x2444: "field2444",
                      0x2445: "m_feedback", 0x2446: "m_feedbackOff", 0x244a: "m_inverted",
                      0x244b: "m_zooming"},
    "CCamera": {0x24: "m_near", 0x28: "m_far", 0x2c: "m_width", 0x30: "m_height", 0x40: "m_tm",
                0x80: "m_worldToCamera", 0xc0: "m_projection", 0x100: "m_worldToScreen",
                0x140: "m_perspective", 0x141: "m_flag141", 0x142: "m_projectionValid",
                0x143: "m_flag143", 0x150: "m_planes", 0x290: "m_script", 0x294: "data294"},
    "CAIFilterGlobal": {0x0: "m_frame", 0x4: "m_time", 0xc: "m_splines", 0x10: "m_pathNodes", 0x14: "m_largestObjectSize"},
    "TriggerObject_struct": {0x0: "flags", 0x4: "core", 0x8: "bsObject"},
    "CMatrixStack": {0x0: "m_size", 0x4: "m_index", 0x8: "m_stack"},
    "BSObject": {0x0: "scriptClass", 0x4: "threads", 0x8: "triggerObject", 0xc: "basic", 0x10: "uniqueID", 0x14: "initialised"},
}


def _ccamera_view(out, view, path=None):
    if path:
        out = _offset_names(out, view, "CCamera", path)
    if not re.search(r"^\s*(class|struct)\s+CCamera\s*:", view, re.M):
        out = _virtual_names(out, view, "CCamera")
    return out


def _cinputmanager_view(out, view, path=None):
    out = re.sub(r"^int CInputManager::VerifyAnalog\(\)", "bool CInputManager::VerifyAnalog()", out, flags=re.M)
    return _offset_names(out, view, "CInputManager", path) if path else out


VIEW_REWRITES = {"CMatrix": _cmatrix_view, "CScreen": _cscreen_view, "CCamera": _ccamera_view,
                 "CInputManager": _cinputmanager_view}
VIEW_REWRITES["CScene"] = lambda out, view, path=None: _offset_names(out, view, "CScene", path) if path else out
VIEW_REWRITES["BSObject"] = lambda out, view, path=None: _offset_names(out, view, "BSObject", path) if path else out
VIEW_REWRITES["CMatrixStack"] = lambda out, view, path=None: _offset_names(out, view, "CMatrixStack", path) if path else out
def _cplayerobject_view(out, view, path=None):
    if path:
        out = _offset_names(out, view, "CPlayerObject", path)
    if not re.search(r"^\s*(class|struct)\s+CPlayerObject\s*:", view, re.M):
        out = _virtual_names(out, view, "CPlayerObject")
    else:
        for old, new in (("GetInventory", "GetScriptObject"), ("SetScriptObject", "SetScript")):
            if re.search(r"\bvirtual\b[^;]*\b" + old + r"\s*\(", view):
                out = re.sub(r"(?<=\.|>)" + old + r"(?=\s*\()", new, out)
    return out


VIEW_REWRITES["CPlayerObject"] = _cplayerobject_view


def _cvector3_view(out, view):
    """Member spellings of CVector3 views that name the fields through their own members (hA4),
    for the header's union storage (question 17 (B), 2026-12-07: `d.v[i]`, Set through `d.c`):
    an anonymous union {double pair[2]; float v[4];} becomes the header's d.v / d.pair, a
    `VECTOR3VIEW v` (x, y, z) d.v[i], and a whole `CVector3Data d` is the header's own member.
    Plain x/y/z/w uses are re-spelled before this, type-exactly (cvector3_respell.py, attempt())."""
    chain = r"([A-Za-z_][\w\]\[]*(?:(?:\.|->)[A-Za-z_][\w\]\[]*)*?)"
    # (an anonymous union only: a union member `union {...} d;` is already the header's d)
    if re.search(r"union\s*\{[^}]*\bfloat\s+v\[4\][^}]*\}\s*;", view):
        out = re.sub(chain + r"(\.|->)v\[", r"\1\2d.v[", out)
    if re.search(r"union\s*\{[^}]*\bdouble\s+pair\[2\][^}]*\}\s*;", view):
        out = re.sub(chain + r"(\.|->)pair\[", r"\1\2d.pair[", out)
    if re.search(r"^\s*\w+\s+v\s*;", view, re.M):
        out = re.sub(r"(\.|->)v\.([xyzw])\b", lambda m: m[1] + "d.v[%d]" % "xyzw".index(m[2]), out)
    if re.search(r"^\s*CVector3Data\s+d\s*;", view, re.M):
        if re.search(r"CVector3\s*\(\s*const\s+CVector3Data\s*&", view):
            # the view converts its union back to a vector: the vector itself (copy constructor)
            out = re.sub(chain + r"(\.|->)d\b(?!\s*[.\[(=])", r"\1", out)
    # the header's operator*(float, const CVector3&), where the file spells it the same way
    out = re.sub(r"^inline CVector3 operator\*\(float (\w+), const CVector3& (\w+)\)\s*\{\s*return CVector3\("
                 r"\1 \* \2\.(?:x|d\.v\[0\]), \1 \* \2\.(?:y|d\.v\[1\]), \1 \* \2\.(?:z|d\.v\[2\])\);\s*\}[ \t]*\n", "", out, flags=re.M)
    # forward declarations of the header's helper types (a view's `union CVector3Pair;`)
    out = re.sub(r"^(?:union|struct|class)\s+(?:CVector3Pair|CVector3Data|CVector3Base)\s*;[ \t]*\n", "", out, flags=re.M)
    # a file that wrapped MSL's sqrtf in namespace std: the header's sqrtf is the same function
    if not re.search(r"namespace\s+std\s*\{[^}]*\bsqrtf\b", out):
        out = re.sub(r"\bstd::sqrtf\b", "sqrtf", out)
    # a void Normalize() with Unitize's body (x *= 1.0f / length, three times): the header's Unitize
    if re.search(r"void\s+Normalize\s*\(\s*\)\s*\{\s*float\s+length\s*=\s*(?:std::)?(?:sqrtf\s*\(\s*LengthSq\s*\(\s*\)\s*\)|Length\s*\(\s*\))\s*;"
                 r"\s*if\s*\(\s*length\s*!=\s*0\.0f\s*\)\s*\{(?:\s*[\w.\[\]]+\s*\*=\s*1\.0f\s*/\s*length\s*;){3}\s*\}\s*\}", view):
        out = re.sub(r"(?<=[.>])Normalize(?=\s*\(\s*\))", "Unitize", out)
    # the view guarded the shared header out
    out = re.sub(r"^#define GAME_CVECTOR3_H[ \t]*\n", "", out, flags=re.M)
    # Negate(v) with SetNegative's body (x = -v.x, ...): the header's name for the same inline
    if re.search(r"void\s+Negate\s*\(\s*const\s+CVector3\s*&\s*(\w+)\s*\)\s*\{\s*(?:d\.c\.)?x\s*=\s*-\1\.(?:d\.c\.)?x;\s*"
                 r"(?:d\.c\.)?y\s*=\s*-\1\.(?:d\.c\.)?y;\s*(?:d\.c\.)?z\s*=\s*-\1\.(?:d\.c\.)?z;\s*\}", view):
        out = re.sub(r"(?<=[.>])Negate(?=\s*\()", "SetNegative", out)
    return out


VIEW_REWRITES["CVector3"] = _cvector3_view


def _result_types(out, view, cls):
    """Virtuals the view declares with a pointer result of its own view type (AIDoodadView*, a
    BSObject view, a volume view) where the header returns a real class: the view type takes the
    real name in the whole file, when the file doesn't define that name itself. Code is unchanged;
    a rename that reaches a mangled name fails verification."""
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    real = {}
    for r, n in re.findall(r"^\s*virtual\s+(\w+)\s*\*\s*(\w+)\s*\(", header, re.M):
        real.setdefault(n, r)
    done = set()
    for r, n in re.findall(r"^\s*virtual\s+(?:const\s+)?(\w+)\s*\*\s*(\w+)\s*\(", view, re.M):
        want = real.get(n)
        if not want or want == r or r in done or r in ("void", "char", "int") or want in ("void", "char", "int"):
            continue
        if not re.search(r"^\s*(?:class|struct)\s+" + r + r"\b", out, re.M):
            continue
        if re.search(r"^\s*(?:class|struct)\s+" + want + r"\b[^;{]*\{", out, re.M):
            continue
        out = re.sub(r"\b" + r + r"\b", want, out)
        done.add(r)
    if done:  # forward declarations the rename made repeat: keep the first
        seen = set()
        def once(m):
            if m[2] not in done and m[2] not in real.values():
                return m[0]
            if m[2] in seen:
                return ""
            seen.add(m[2])
            return m[0]
        out = re.sub(r"^(struct|class)\s+(\w+)\s*;[ \t]*\n", once, out, flags=re.M)
    return out


def _void_ptr_casts(out, view, cls):
    """When a virtual the view declares as TYPE* returns void* in the header, add (TYPE*) casts
    at the use sites so the implicit conversion error goes away (Q5 pointer-cast-only rule).
    Handles:
    - TYPE* var = ...->n()   -->  TYPE* var = (TYPE*)...->n()
    - ...->n()->field        -->  ((TYPE*)...->n())->field
    - *...->n() op val       -->  *(TYPE*)...->n() op val
    """
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    hdr_ret = {}
    for r, n in re.findall(r"^\s*virtual\s+(\w+)\s*\*\s*(\w+)\s*\(", header, re.M):
        hdr_ret.setdefault(n, r)
    for r, n in re.findall(r"^\s*virtual\s+(?:const\s+)?(\w[\w ]*)\s*\*\s*(\w+)\s*\(", view, re.M):
        r = r.strip()
        want = hdr_ret.get(n)
        if want != "void" or r == "void":
            continue
        # Pattern 1: TYPE* var = ...->n(...)  -- add cast before the RHS
        # Match any pointer-type assignment where n() appears on the RHS
        out = re.sub(
            r'^(\s*)([\w][\w ]*)\s*\*\s*(\w+)\s*=\s*([^;\n]+?->\s*' + re.escape(n) + r'\s*\([^)]*\))',
            lambda m: f'{m.group(1)}{m.group(2)}* {m.group(3)} = ({m.group(2).strip()}*){m.group(4)}',
            out, flags=re.MULTILINE
        )
        # Pattern 1b: bare assignment var = ...->n() (variable declared with r* elsewhere)
        # The identifier is not followed by * (which would make it a type name in a declaration)
        out = re.sub(
            r'\b(\w+)(?!\s*\*)(\s*=\s*)(?!\s*\(' + re.escape(r) + r'\s*\*)([^;\n]+?->\s*'
            + re.escape(n) + r'\s*\([^)]*\))',
            lambda m, r=r: f'{m.group(1)}{m.group(2)}({r}*){m.group(3)}',
            out
        )
        # Pattern 2: ...->n()-> (chain field access): wrap the whole LHS+call in a cast
        out = re.sub(
            r'([^;\n]+?->\s*' + re.escape(n) + r'\s*\([^)]*\))(\s*->)',
            lambda m, r=r: f'(({r}*){m.group(1)}){m.group(2)}',
            out
        )
        # Pattern 3: *...->n() op  (dereference the result): add cast after *
        out = re.sub(
            r'\*([^;\n]+?->\s*' + re.escape(n) + r'\s*\([^)]*\))(?=\s*[><!= ])',
            lambda m, r=r: f'*({r}*){m.group(1)}',
            out
        )
    return out


def _view_layout(view, start=None):
    """[(offset, type, name, size)] of a simple view's data members: pointers, 4-byte scalars, bools/
    chars and byte arrays (None when it has anything else). The table pointer comes first when the view
    declares a virtual."""
    body = view[view.index("{") + 1:view.rindex("}")]
    while True:  # inline member bodies are not members
        i = body.find("{")
        if i < 0:
            break
        body = body[:i] + ";" + body[block_end(body, i):]
    off = start if start is not None else 4 if re.search(r"\bvirtual\b", body) else 0
    sizes = {"int": 4, "long": 4, "float": 4, "unsigned": 4, "unsigned int": 4, "unsigned long": 4,
             "bool": 1, "char": 1, "unsigned char": 1, "signed char": 1, "short": 2, "unsigned short": 2,
             "unsigned int": 4, "GXTexObj": 0x20, "GXTlutObj": 0xc}
    res = []
    bit = None  # (byte offset, next bit) of a run of one-byte bitfields
    for m in re.finditer(r"^[ \t]*(?![ \t])(?!virtual\b|enum\b|typedef\b|friend\b|static\b|public:|private:|protected:)"
                         r"([^;(){}\n]*?)\s*;", body, re.M):
        d = re.fullmatch(r"((?:const\s+)?(?:unsigned\s+|signed\s+)?\w+)\s*(\**)\s*(\w+)\s*(?:\[\s*(\w+)\s*\])?"
                         r"(?:\s*:\s*(\d+))?", m[1].strip())
        if not d:
            return None
        if d[5]:  # a bitfield, keyed by (its unit's offset, first bit from the top)
            k = sizes.get(d[1])
            if not k:
                return None
            w = int(d[5])
            if bit is None or bit[2] != k or bit[1] + w > 8 * k:
                off = (off + k - 1) // k * k
                bit = (off, 0, k)
                off += k
            res.append(((bit[0], bit[1]), d[1], d[3], 0))
            bit = (bit[0], bit[1] + w, k)
            continue
        bit = None
        n = int(d[4], 0) if d[4] else 1
        size = 4 if d[2] else sizes.get(d[1])
        if size is None:
            return None
        align = min(size, 4)
        off = (off + align - 1) // align * align
        res.append((off, d[1] + d[2], d[3], size * n))
        off += size * n
    return res


def _view_size(view):
    lay = _view_layout(view)
    if lay is None:
        return None
    body = view[view.index("{") + 1:view.rindex("}")]
    end = max([(o[0] + 1 if isinstance(o, tuple) else o + n) for o, _, _, n in lay]
              + [4 if re.search(r"\bvirtual\b", body) else 0])
    return (end + 3) // 4 * 4


def _derived_pads(out, view, cls, size, base=None):
    """A view without data members is 4 bytes (the table pointer); a class the file derives from it
    directly pads from +4 with its first data member, a byte array (`unsigned char unknown0004[N];`).
    On the header the base is SIZE bytes, so that array shrinks by SIZE - 4 (a name spelling the
    offset 4 takes the new offset)."""
    body = view[view.index("{") + 1:view.rindex("}")]
    member = re.compile(r"^[ \t]*(?![ \t])(?!virtual\b|enum\b|typedef\b|friend\b|static\b|public:|private:|protected:)([^;(){}\n]*?)\s*;", re.M)
    if base is None:
        if any(m[1].strip() for m in member.finditer(body)):
            return out
        base = 4
    if base >= size:
        return out
    res, last = [], 0
    for m in re.finditer(r"^(?:class|struct)\s+\w+\s*:\s*public\s+" + cls + r"\s*\{", out, re.M):
        a, b = m.end(), block_end(out, m.end() - 1)
        first = next((d for d in member.finditer(out, a, b) if d[1].strip()), None)
        if not first:
            continue
        arr = re.fullmatch(r"(unsigned\s+)?char\s+(\w+)\s*\[\s*(\w+)\s*\]", first[1].strip())
        if not arr or int(arr[3], 0) < size - base:
            continue
        name = arr[2]
        off = re.fullmatch(r"(unknown|pad|data|_unk|unk)(0*%x)" % base, name)
        if off:
            name = f"{off[1]}{size:0{len(off[2])}x}"
        n = int(arr[3], 0) - (size - base)
        if n:
            res.append(out[last:first.start(1)]); res.append(f"{arr[1] or ''}char {name}[{n}]"); last = first.end(1)
        else:  # the whole array is the header's: drop the member and its line
            ls = out.rfind("\n", 0, first.start()) + 1
            le = out.index("\n", first.end()) + 1
            res.append(out[last:ls]); last = le
    res.append(out[last:])
    return "".join(res)


def _member_view(out, view, cls, header_size, base_size=None, vptr_first=True):
    """Data members renamed to the header's by offset (accesses through . and ->, bare names in the
    class's out-of-line members); a member typed as a pointer to the file's own view type, where the
    header has a real class, makes that view type take the real name (as _result_types); classes
    derived from the view lose the padding that the header's members now cover."""
    derived = re.match(r"(?:class|struct)\s+\w+\s*:", view)
    lay = _view_layout(view, base_size if derived and base_size else None if vptr_first else 0)
    if lay is None:
        return out
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    hview = header[re.search(r"^class\s+" + cls + r"\b[^;{]*\{", header, re.M).start():]
    hview = hview[:block_end(hview, hview.index("{")) + 1]
    hview = re.sub(r"^#else\b.*?^#endif[^\n]*\n", "", hview, flags=re.M | re.S)  # the first branch counts
    hview = re.sub(r"^#.*\n", "", hview, flags=re.M)
    hl = _view_layout(hview, base_size if vptr_first else 0)
    if hl is None:
        return out
    hlay = {o: (t, n) for o, t, n, _ in hl}
    for off, typ, name, size in lay:
        if off not in hlay or _PLACEHOLDER.match(name):
            continue
        htyp, hname = hlay[off]
        # another class of the file has a member of that name: a token rename would reach it too
        span = type_span(out, cls)
        rest = out[:span[0]] + out[span[1]:] if span else out
        if name != hname and re.search(r"^[ \t]*[\w:<>]+[\s\*&]+" + name + r"\s*(\[[^\]]*\]|:\s*\d+)?\s*;", rest, re.M):
            # only accesses through names the file declares as CLS*
            idents = set(re.findall(r"\b" + cls + r"\s*\*\s*(\w+)", out))
            if idents:
                out = re.sub(r"\b(" + "|".join(sorted(idents)) + r")(\s*->\s*)" + name + r"\b", r"\1\2" + hname, out)
            continue
        if name != hname:
            out = _rename_access(out, name, hname)
            owners = [cls] + re.findall(r"^(?:class|struct)\s+(\w+)\s*:\s*public\s+" + cls + r"\b", out, re.M)
            spans = [(m.end(), block_end(out, m.end() - 1)) for m in
                     re.finditer(r"\b(?:" + "|".join(owners) + r")::~?\w+\s*\([^;{]*\)\s*(?:const\s*)?(?::[^{;]*)?\{", out)]
            for a, b in reversed(spans):
                out = out[:a] + re.sub(r"(?<![\w.>])" + name + r"\b", hname, out[a:b]) + out[b:]
        t, want = typ.rstrip("*").strip(), htyp.rstrip("*").strip()
        if typ.endswith("*") and htyp.endswith("*") and t != want and want != "void" and t not in ("void", "char", "int") \
                and re.search(r"^\s*(?:class|struct)\s+" + t + r"\b[^;]*\{", out, re.M) \
                and not re.search(r"^\s*(?:class|struct)\s+" + want + r"\b[^;{]*\{", out, re.M):
            out = re.sub(r"\b" + t + r"\b", want, out)
            seen = set()
            def once(m):
                if m[2] != want:
                    return m[0]
                if m[2] in seen:
                    return ""
                seen.add(m[2])
                return m[0]
            out = re.sub(r"^(struct|class)\s+(\w+)\s*;[ \t]*\n", once, out, flags=re.M)
    size = None if derived or not vptr_first else _view_size(view)
    if size is not None and size < header_size:
        out = _derived_pads(out, view, cls, header_size, base=size)
    return out


_KEYWORDS = {"return", "case", "else", "do", "sizeof", "delete", "throw"}


def _void_member_casts(out, view, cls, base_size=None, vptr_first=True):
    """Q5 (2026-12-06): a data member the header types void* that the view typed as a pointer to its
    own type is read through a cast to that type at each use (rvalue) site; stores, address-of and
    declarations of the name are left alone."""
    derived = re.match(r"(?:class|struct)\s+\w+\s*:", view)
    lay = _view_layout(view, base_size if derived and base_size else None if vptr_first else 0)
    if lay is None:
        return out
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    hview = header[re.search(r"^class\s+" + cls + r"\b[^;{]*\{", header, re.M).start():]
    hview = hview[:block_end(hview, hview.index("{")) + 1]
    hview = re.sub(r"^#.*\n", "", hview, flags=re.M)
    hl = _view_layout(hview, base_size if vptr_first else 0)
    if hl is None:
        return out
    hlay = {o: (t, n) for o, t, n, _ in hl}
    for off, typ, name, size in lay:
        if off not in hlay or not typ.endswith("*"):
            continue
        htyp, hname = hlay[off]
        t = typ[:-1].strip()
        if htyp.replace(" ", "") != "void*" or t in ("void", "char") or typ.count("*") != 1:
            continue
        if not re.search(r"\b" + t + r"\b", out):
            continue
        pat = re.compile(r"(?<![\w.>])((?:\w+\s*(?:->|\.)\s*)*)" + hname + r"\b")
        res, last = [], 0
        for m in pat.finditer(out):
            after = out[m.end():m.end() + 3]
            if re.match(r"\s*=(?!=)", after) or re.match(r"\s*[;,)\[]", after) and False:
                continue
            before = out[max(0, m.start() - 40):m.start()].rstrip()
            if before.endswith("&") and not before.endswith("&&"):
                continue
            if before.endswith("*") and re.search(r"[\w\s]\*$", before) and re.search(r"\b\w+\s*\*+$", before) \
                    and not re.search(r"(=|\(|,|return)\s*\*+$", before):
                continue  # a declaration TYPE* name
            pw = re.search(r"(\w+)$", before)
            if pw and pw[1] not in _KEYWORDS:
                continue  # a declaration TYPE name
            if before.endswith(("::", "~")):
                continue
            res.append(out[last:m.start()]); res.append(f"(({t}*){m.group(0)})"); last = m.end()
        res.append(out[last:])
        out = "".join(res)
    return out


def _header_layout(cls, base_size=None):
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    hview = header[re.search(r"^class\s+" + cls + r"\b[^;{]*\{", header, re.M).start():]
    hview = hview[:block_end(hview, hview.index("{")) + 1]
    hview = re.sub(r"^#else\b.*?^#endif[^\n]*\n", "", hview, flags=re.M | re.S)
    hview = re.sub(r"^#.*\n", "", hview, flags=re.M)
    return _view_layout(hview, base_size)


def _pointer_casts(out, name, view_t, header_t, owners=()):
    """Accesses of member NAME (header type header_t*, the file's view type view_t*): reads become
    ((view_t*)NAME), stores NAME = (header_t*)(value) (Q5: pointer casts at the use sites)."""
    pat = re.compile(r"(?<![\w.>])((?:\w+\s*(?:->|\.)\s*)*)" + name + r"\b")
    res, last = [], 0
    for m in pat.finditer(out):
        before = out[max(0, m.start() - 40):m.start()].rstrip()
        if before.endswith("&") and not before.endswith("&&"):
            continue
        if re.search(r"\b\w+\s*\*+$", before) and not re.search(r"(=|\(|,|return|\[)\s*\*+$", before):
            continue
        pw = re.search(r"(\w+)$", before)
        if pw and pw[1] not in _KEYWORDS:
            continue
        if before.endswith(("::", "~")):
            continue
        st = re.match(r"\s*=(?!=)\s*", out[m.end():])
        if st:
            if header_t == "void":
                continue
            e = out.index(";", m.end())
            res.append(out[last:m.end() + st.end()]); res.append(f"({header_t}*)("); res.append(out[m.end() + st.end():e])
            res.append(")"); last = e
            continue
        res.append(out[last:m.start()]); res.append(f"(({view_t}*){m.group(0)})"); last = m.end()
    res.append(out[last:])
    return "".join(res)


def _derived_members(out, view, cls, header_size):
    """Classes the file derives from its view of CLS whose own members cover the header's storage
    (the view is shorter than the header): members at a header member's offset take its name (with
    Q5 casts when the pointer types differ), padding arrays inside the header's storage go."""
    hl = _header_layout(cls)
    if hl is None:
        return out
    hlay = {o: (t, n, z) for o, t, n, z in hl}
    vbody = view[view.index("{") + 1:view.rindex("}")]
    vvirt = bool(re.search(r"\bvirtual\b", vbody))
    vsize = _view_size(view)
    if vsize is None:
        return out
    member = re.compile(r"^[ \t]*(?![ \t])(?!virtual\b|enum\b|typedef\b|friend\b|static\b|public:|private:|protected:)([^;(){}\n]*?)\s*;", re.M)
    for dname in re.findall(r"^(?:class|struct)\s+(\w+)\s*:\s*public\s+" + cls + r"\s*\{", out, re.M):
        dm = re.search(r"^(?:class|struct)\s+" + dname + r"\s*:\s*public\s+" + cls + r"\s*\{", out, re.M)
        a, b = dm.end(), block_end(out, dm.end() - 1)
        dtext = out[dm.start():b]
        dvirt = bool(re.search(r"\bvirtual\b", dtext))
        start = vsize if vvirt or not dvirt else max(vsize, 4) if vsize else 4
        if start >= header_size:
            continue
        lay = _view_layout("{" + re.sub(r"\bvirtual\b", "", dtext[dtext.index("{") + 1:]), start)
        if lay is None:
            continue
        drops, renames, shrink = [], [], {}
        ok = True
        for off, typ, nm, size in lay:
            if isinstance(off, tuple) or off >= header_size:
                continue
            arr = re.fullmatch(r"(unsigned\s+)?char", typ) and size > 1
            if arr and (_PLACEHOLDER.match(nm) or re.match(r"(unknown|pad|data|_unk|unk)[0-9a-fA-F]+$", nm)):
                if off + size <= header_size:
                    drops.append(nm)
                else:
                    shrink[nm] = (off + size - header_size, header_size)
                continue
            if off in hlay and size == hlay[off][2]:
                renames.append((nm, typ, hlay[off][1], hlay[off][0]))
                drops.append(nm)
                continue
            ok = False
        if not ok:
            continue
        body = out[a:b]
        for nm in drops:
            body = re.sub(r"^[ \t]*[^;(){}\n]*?\b" + nm + r"\b\s*(\[[^\]]*\])?\s*;[ \t]*\n", "", body, count=1, flags=re.M)
        for nm, (n, at) in shrink.items():
            o = re.fullmatch(r"(unknown|pad|data|_unk|unk)([0-9a-fA-F]+)", nm)
            new = f"{o[1]}{at:0{len(o[2])}x}" if o else nm
            body = re.sub(r"\b" + nm + r"\s*\[[^\]]*\]", f"{new}[{n}]", body, count=1)
        out = out[:a] + body + out[b:]
        for nm, typ, hname, htyp in renames:
            if nm != hname:
                out = _rename_access(out, nm, hname)
                owners = [cls, dname] + re.findall(r"^(?:class|struct)\s+(\w+)\s*:\s*public\s+" + dname + r"\b", out, re.M)
                spans = [(m.end(), block_end(out, m.end() - 1)) for m in
                         re.finditer(r"\b(?:" + "|".join(owners) + r")::~?\w+\s*\([^;{]*\)\s*(?:const\s*)?(?::[^{;]*)?\{", out)]
                for x, y in reversed(spans):
                    out = out[:x] + re.sub(r"(?<![\w.>])" + nm + r"\b", hname, out[x:y]) + out[y:]
            vt, ht = typ.rstrip("*").strip(), htyp.rstrip("*").strip()
            if typ.endswith("*") and htyp.endswith("*") and vt != ht and typ.count("*") == 1 and vt not in ("void",):
                out = _pointer_casts(out, hname, vt, ht)
    return out


VIEW_REWRITES["CStaticMesh"] = lambda out, view: _member_view(out, view, "CStaticMesh", 0xc)
VIEW_REWRITES["CSprite"] = lambda out, view: _member_view(out, view, "CSprite", 0x64, 0x20)
VIEW_REWRITES["CTexture"] = lambda out, view: _member_view(out, view, "CTexture", 0x40)
VIEW_REWRITES["CFont"] = lambda out, view: _member_view(out, view, "CFont", 0x28, 0x20)
VIEW_REWRITES["CAIFilterObject"] = lambda out, view: _void_member_casts(
    _member_view(_derived_members(out, view, "CAIFilterObject", 0x14), view, "CAIFilterObject", 0), view, "CAIFilterObject")
VIEW_REWRITES["BSGO_Basic"] = lambda out, view: _void_ptr_casts(
    _member_view(_result_types(out, view, "BSGO_Basic"), view, "BSGO_Basic", 0x10, vptr_first=False),
    view, "BSGO_Basic")
VIEW_REWRITES["ISceneNode"] = lambda out, view, path=None: _derived_pads(_result_types(
    _offset_names(out, view, "ISceneNode", path) if path else out, view, "ISceneNode"), view, "ISceneNode", 0x24)
def _cstaticobject_view(out, view, path=None):
    if path:
        out = _offset_names(out, view, "CStaticObject", path)
    if not re.search(r"^\s*(class|struct)\s+CStaticObject\s*:", view, re.M):
        out = _virtual_names(out, view, "CStaticObject")
    return out


VIEW_REWRITES["CStaticObject"] = _cstaticobject_view

# CWeapon (2026-12-06, hB): CStaticObject's names below +0x280, weapon.cpp's from +0x280.
OFFSET_NAMES["CWeapon"] = {**OFFSET_NAMES["CStaticObject"], **{
    0x280: "m_properties", 0x284: "m_reserve", 0x286: "m_loaded", 0x288: "m_fireTimer", 0x28c: "m_reloadState",
    0x290: "m_shootValue", 0x294: "m_clsnId", 0x298: "m_type", 0x29c: "m_cookTime", 0x2a0: "m_direction",
    0x2b0: "m_weaponPosition", 0x2c4: "m_flashTime", 0x2c8: "m_flashDuration", 0x2cc: "m_muzzleFlash",
    0x2d0: "m_weaponSpeedScale", 0x2d4: "m_owner", 0x2d8: "m_scriptObject", 0x2f0: "m_unknown2f0",
    0x2f4: "m_unknown2f4", 0x2f8: "m_unknown2f8"}}
OFFSET_BITS["CWeapon"] = {**OFFSET_BITS["CStaticObject"], **{(0x2c0, i): n for i, n in enumerate(
    ["reloading", "fired", "falling", "infiniteAmmo", "flashShown", "muzzleFlash"])}}
# the header's pointer members by offset: a view typing one as its own type is renamed or cast (Q5)
CWEAPON_PTRS = {0x280: "WeaponProperties_struct", 0x2cc: "void", 0x2d4: "ISceneNode"}


def _cweapon_view(out, view, path=None):
    lint = None
    if path:
        out = _vector_parts(out, view, "CWeapon", path)
        for v in (_VIEWS or {}).get(path, []) if _lint_view(path, "CWeapon") is not None else []:
            if v["name"] == "CWeapon" and v["members"]:
                lint = v
        out = _offset_names(out, view, "CWeapon", path)
    if not re.search(r"^\s*(class|struct)\s+CWeapon\s*:", view, re.M):
        out = _virtual_names(out, view, "CWeapon")
    for m in (lint or {}).get("members", []):
        name, off, typ = OFFSET_NAMES["CWeapon"].get(m[1]), m[1], m[5] or ""
        want = CWEAPON_PTRS.get(off)
        if m[2] is not None or not want or not typ.endswith("*"):
            continue
        t = typ.rstrip("*").strip()
        if t == want or t in ("void", "char", "int"):
            continue
        if want != "void" and re.search(r"^\s*(?:class|struct)\s+" + t + r"\b[^;]*\{", out, re.M) \
                and not re.search(r"^\s*(?:class|struct)\s+" + want + r"\b[^;{]*\{", out, re.M):
            out = re.sub(r"\b" + t + r"\b", want, out)
            seen = set()
            def once(k):
                if k[2] != want:
                    return k[0]
                if k[2] in seen:
                    return ""
                seen.add(k[2])
                return k[0]
            out = re.sub(r"^(struct|class)\s+(\w+)\s*;[ \t]*\n", once, out, flags=re.M)
        else:
            span = type_span(out, "CWeapon")
            rest = out[:span[0]] + out[span[1]:] if span else out
            out = _pointer_casts(rest, name, t, want) if not span else \
                out[:span[0]] + out[span[0]:span[1]] + _pointer_casts(out[span[1]:], name, t, want)
    return out


VIEW_REWRITES["CWeapon"] = _cweapon_view


# CAnimObject and CSoldierObject (2026-12-06, hB): the headers' names by offset (CSoldierObject adds its
# own from +0x30e0 to CAnimObject's).
OFFSET_NAMES["CAnimObject"] = {
    0x24: "data24", 0x28: "data28", 0x2c: "data2c", 0x30: "m_skinned", 0xf40: "m_matrices", 0x2340: "m_tm",
    0x2380: "m_localVolume3", 0x2384: "m_localVolume", 0x2388: "m_worldVolume3", 0x238c: "m_worldVolume",
    0x2390: "m_script", 0x2394: "m_collisionId", 0x2398: "m_volume", 0x239c: "unknown239c",
    0x23a0: "m_moveTarget", 0x23b0: "m_yaw", 0x23b4: "unknown23b4", 0x23b8: "m_lastPosition",
    0x23c8: "m_velocity", 0x23d8: "m_animDelta", 0x23e8: "m_animScale", 0x23ec: "m_lastYaw", 0x23f0: "m_turn",
    0x23f4: "unknown23f4", 0x23f8: "m_bonePosition", 0x2408: "m_boneRotation", 0x2418: "m_nextBonePosition",
    0x2428: "m_nextBoneRotation", 0x2438: "m_collisions", 0x2450: "m_flag2450", 0x2451: "m_flag2451",
    0x2452: "m_finished", 0x2453: "m_finishPending", 0x2454: "m_onGround", 0x2455: "m_falling",
    0x2456: "m_forced", 0x2457: "m_noRotation", 0x2458: "unknown2458", 0x2459: "m_useTranslation",
    0x245a: "m_attached", 0x245b: "m_attachedToLocation", 0x245c: "unknown245c", 0x2460: "m_fixedTM",
    0x24a0: "m_queued", 0x24a1: "unknown24a1", 0x24a2: "m_queuedState", 0x24a4: "m_queuedTime",
    0x24a8: "m_queuedValue", 0x24ac: "m_queuedData", 0x24b0: "m_finishing", 0x24b1: "m_hasMoveTarget",
    0x24b2: "m_keepZ", 0x24b3: "m_detectGround", 0x24b4: "m_moved", 0x24b5: "m_stopped", 0x24b6: "unknown24b6",
    0x24b8: "m_lightVolumes", 0x24bc: "unknown24bc", 0x24d0: "m_surfaceSound", 0x24d2: "unknown24d2",
    0x24d8: "m_collisionStorage", 0x30d8: "m_value30d8", 0x30dc: "unknown30dc"}
OFFSET_NAMES["CSoldierObject"] = {**OFFSET_NAMES["CAnimObject"], **{
    0x30e0: "m_doodad", 0x3134: "m_modelTexture", 0x3138: "m_headTexture", 0x313c: "m_modelTextureFlag",
    0x313d: "unknown313d", 0x3140: "m_value3140", 0x3144: "m_value3144", 0x3148: "m_value3148",
    0x314c: "m_value314c", 0x3150: "m_value3150", 0x3154: "m_value3154", 0x3158: "unknown3158",
    0x315c: "m_value315c", 0x3160: "m_flag3160", 0x3161: "m_noExplosionPush", 0x3162: "unknown3162",
    0x3170: "m_head", 0x3f60: "m_aimMatrix", 0x3fa0: "m_aimOffset", 0x3fb0: "unknown3fb0",
    0x3fc0: "m_floatingBoneAttached", 0x3fc1: "unknown3fc1", 0x3fc4: "m_floatingObject", 0x3fc8: "unknown3fc8",
    0x3fd0: "m_floatingMatrix", 0x4010: "m_weapons", 0x4034: "m_attachments", 0x4054: "m_attachTypes",
    0x4074: "m_currentWeapon", 0x4078: "unknown4078", 0x4080: "m_handMatrices", 0x4280: "m_emitterValid",
    0x4281: "unknown4281", 0x4284: "m_emitterIndex", 0x4288: "unknown4288", 0x4290: "m_emitterMatrix",
    0x42d0: "m_morphTarget", 0x42d4: "m_expression", 0x42d8: "m_nextExpression", 0x42dc: "m_weight",
    0x42e0: "m_nextWeight", 0x42e4: "m_weightMax", 0x42e8: "m_nextWeightMax", 0x42ec: "m_weightRate",
    0x42f0: "m_nextWeightRate", 0x42f4: "m_blinkTimer", 0x42f8: "m_blinkMin", 0x42fc: "m_blinkMax",
    0x4300: "m_blinkClose", 0x4304: "m_blinkOpen", 0x4308: "m_blinkDelay", 0x430c: "unknown430c",
    0x4310: "m_blinkStart", 0x4314: "m_blinkShut", 0x4318: "m_blinkEnd", 0x431c: "m_faceStateSet",
    0x431d: "unknown431d", 0x431e: "m_faceState", 0x4320: "m_localVolume1", 0x4340: "m_worldVolume1",
    0x4360: "m_localVolume2", 0x4380: "m_worldVolume2", 0x43a0: "m_voice", 0x43a4: "m_value43a4",
    0x43a8: "m_helmetChance", 0x43ac: "m_helmetDamageScale", 0x43b0: "m_fading", 0x43b1: "unknown43b1",
    0x43b4: "m_fadeTime", 0x43b8: "m_fadeDuration", 0x43bc: "m_value43bc", 0x43c0: "m_fadeFlag",
    0x43c1: "m_headTrackPlayer", 0x43c2: "unknown43c2", 0x43c4: "m_headTrackTarget",
    0x43c8: "m_headTrackChanged", 0x43cc: "unknown43cc", 0x43d0: "m_shadow", 0x4434: "m_self", 0x4438: "m_alpha",
    0x443c: "unknown443c", 0x4440: "m_jaw", 0x4480: "m_mood", 0x4484: "m_firingMMG", 0x4485: "unknown4485",
    0x4488: "m_mmg", 0x448c: "m_mmgWeapon", 0x4490: "m_hitTimer", 0x4494: "m_hitCount",
    0x4498: "m_headTransState", 0x4499: "unknown4499", 0x44a0: "m_rootMotion"}}


# A view that spells a header CVector3 member as three scalars (m_impulseX/Y/Z at +o, +o+4, +o+8): accesses
# become the header member's components (`m_velocity.d.v[0]`, union spelling since question 17 (B)), 2026-12-06 hB.
VECTOR_MEMBERS = {
    "CAnimObject": {0x23a0: "m_moveTarget", 0x23b8: "m_lastPosition", 0x23c8: "m_velocity", 0x23d8: "m_animDelta",
                    0x23f8: "m_bonePosition", 0x2418: "m_nextBonePosition"},
    "CWeapon": {0x2a0: "m_direction", 0x2b0: "m_weaponPosition"},
}
VECTOR_MEMBERS["CSoldierObject"] = {**VECTOR_MEMBERS["CAnimObject"], 0x3fa0: "m_aimOffset", 0x44a0: "m_rootMotion"}


def _vector_parts(out, view, cls, path):
    _lint_view(path, cls)
    for v in (_VIEWS or {}).get(path, []):
        if v["name"] != cls or not v["members"]:
            continue
        for m in v["members"]:
            name, off, bit, size, typ = m[0], m[1], m[2], m[4], m[5]
            if bit is not None or size != 4 or typ not in ("float", "int", "long"):
                continue
            for base, h in VECTOR_MEMBERS.get(cls, {}).items():
                if 0 <= off - base < 12 and name != h:
                    new = h + ".d.v[%d]" % ((off - base) // 4)  # the header's union spelling (question 17 (B))
                    out = _rename_access(out, name, new)
                    spans = [(k.end(), block_end(out, k.end() - 1)) for k in
                             re.finditer(r"\b" + cls + r"::~?\w+\s*\([^;{]*\)\s*(?:const\s*)?(?::[^{;]*)?\{", out)]
                    for a, b in reversed(spans):
                        out = out[:a] + re.sub(r"(?<![\w.>])" + name + r"\b", new, out[a:b]) + out[b:]
    return out


def _canim_view(cls):
    def rewrite(out, view, path=None):
        if path:
            out = _vector_parts(out, view, cls, path)
            out = _offset_names(out, view, cls, path)
        if not re.search(r"^\s*(class|struct)\s+" + cls + r"\s*:", view, re.M):
            out = _virtual_names(out, view, cls)
        return out
    return rewrite


VIEW_REWRITES["CAnimObject"] = _canim_view("CAnimObject")
VIEW_REWRITES["CSoldierObject"] = _canim_view("CSoldierObject")


# CPlayerWeaponObject (2026-12-06, hB): CAnimObject's names and its own from +0x30e0.
OFFSET_NAMES["CPlayerWeaponObject"] = {**OFFSET_NAMES["CAnimObject"], **{
    0x30e0: "m_player", 0x30e4: "m_weapon", 0x30e8: "m_scopeSprite", 0x30ec: "m_scopeSprite2", 0x30f0: "m_crosshair",
    0x30f4: "m_unknown30f4", 0x30f8: "m_offset", 0x3108: "m_rotation", 0x3118: "m_scale", 0x3128: "m_flashPosition",
    0x3140: "m_fireMatrix", 0x3180: "m_zoom", 0x3184: "m_zoomFov", 0x3188: "m_zoomTurnScale", 0x318c: "m_value318c",
    0x3190: "m_value3190", 0x3194: "m_recoilRecovery", 0x3198: "m_flashScale", 0x319c: "m_flashAngle",
    0x31a0: "m_flashEffect", 0x31a8: "m_attachNode", 0x31ac: "m_zoomType", 0x31b0: "m_state", 0x31b4: "m_weaponName",
    0x31d4: "m_unknown31d4", 0x31d8: "m_sleeveTexture"}}
OFFSET_BITS["CPlayerWeaponObject"] = {(0x31d2, i): n for i, n in enumerate(
    ["m_flag0", "m_drawEnabled", "m_selectable", "m_flag3"])}
VECTOR_MEMBERS["CPlayerWeaponObject"] = {**VECTOR_MEMBERS["CAnimObject"], 0x30f8: "m_offset", 0x3118: "m_scale",
                                         0x3128: "m_flashPosition"}
VIEW_REWRITES["CPlayerWeaponObject"] = _canim_view("CPlayerWeaponObject")

# CBullet (2026-12-06, hB)
OFFSET_NAMES["CBullet"] = {0x24: "data24", 0x28: "data28", 0x30: "m_position", 0x40: "m_prevPosition", 0x50: "m_tm",
                           0x90: "data90", 0x94: "data94"}
VECTOR_MEMBERS["CBullet"] = {0x30: "m_position", 0x40: "m_prevPosition"}
VIEW_REWRITES["CBullet"] = _canim_view("CBullet")

# CVolBox (2026-12-06, hB)
OFFSET_NAMES["CVolBox"] = {0x4: "m_halfWidth", 0x8: "m_halfDepth", 0xc: "m_halfHeight", 0x10: "m_basisX", 0x20: "m_basisY",
                           0x30: "m_basisZ", 0x40: "m_center"}
VECTOR_MEMBERS["CVolBox"] = {0x40: "m_center"}


def _volbox_half(out, view):
    """A view spelling the half extents as one array (`float m_half[3]` first in the class, at +4): constant
    indices become the header's three members, others index from m_halfWidth (a pointer form, Q5)."""
    m = re.search(r"^\s*(?:class|struct)\s+CVolBox\b[^{;]*\{(.*?)^\};", view, re.S | re.M)
    first = m and re.search(r"^\s*float\s+(\w+)\s*\[\s*3\s*\]\s*;", m[1], re.M)
    if not first or re.search(r"^\s*(?:float|int|unsigned|CVector3|CMatrix)\b[^(]*;", m[1][:first.start()], re.M):
        return out
    name = first[1]
    names = ["m_halfWidth", "m_halfDepth", "m_halfHeight"]
    out = re.sub(r"\b" + name + r"\s*\[\s*([0-2])\s*\]", lambda k: names[int(k[1])], out)
    out = re.sub(r"\b" + name + r"\s*\[", "(&m_halfWidth)[", out)
    # the array passed as a pointer
    out = re.sub(r"(?<![.>\w])" + name + r"\b(?!\s*[\[(])", "&m_halfWidth", out)
    return out


def _volbox_view(out, view, path=None):
    out = _volbox_half(out, view)
    # the basis is three members (hB3): a view's basis array's constant elements take their names
    out = re.sub(r"\bm_basis\[([012])\]", lambda m: "m_basis" + "XYZ"[int(m.group(1))], out)
    out = _canim_view("CVolBox")(out, view, path)
    # a basis array under another name, renamed by offset to m_basisX: its elements
    return re.sub(r"\bm_basisX\s*\[([012])\]", lambda m: "m_basis" + "XYZ"[int(m.group(1))], out)


VIEW_REWRITES["CVolBox"] = _volbox_view
# CCDBObject (2026-12-06, hB)
OFFSET_NAMES["CCDBObject"] = {0x4: "m_db", 0x8: "m_min", 0x18: "m_max"}
VECTOR_MEMBERS["CCDBObject"] = {0x8: "m_min", 0x18: "m_max"}
VIEW_REWRITES["CCDBObject"] = _canim_view("CCDBObject")

# CCollision (2026-12-06, hB): collision.cpp's names; a view's pointer member typed as its own view type takes
# the header's type name (ContactView -> SClsnContact), or reads are cast (Q5).
OFFSET_NAMES["CCollision"] = {0x0: "m_first", 0x4: "m_second", 0x8: "m_time", 0xc: "m_scale", 0x14: "m_result",
                              0x18: "m_contacts", 0x1c: "m_numContacts"}
OFFSET_BITS["CCollision"] = {(0x10, 0): "m_scaleTime", (0x10, 1): "m_single", (0x10, 2): "m_volume"}
PTR_TYPES = {"CCollision": {0x0: "ISceneNode", 0x4: "ISceneNode", 0x18: "SClsnContact"}}


def _ptr_members(out, cls, path):
    _lint_view(path, cls)
    lint = next((v for v in (_VIEWS or {}).get(path, []) if v["name"] == cls and v["members"]), None)
    for m in (lint or {}).get("members", []):
        name, off, typ = OFFSET_NAMES[cls].get(m[1]), m[1], m[5] or ""
        want = PTR_TYPES.get(cls, {}).get(off)
        if m[2] is not None or not want or not name or not typ.endswith("*"):
            continue
        t = typ.rstrip("*").strip()
        if t == want or t in ("void", "char", "int"):
            continue
        # rename the view's own pointee type to the header's, unless it is a shared class (a file's CVector3
        # view at that offset is not a view of the contact: hB3, projectilebullet)
        if re.search(r"^\s*(?:class|struct)\s+" + t + r"\b[^;]*\{", out, re.M) \
                and not (HEADER_DIR / "game" / f"{t}.h").exists() \
                and not (HEADER_DIR / "game" / f"{want}.h").exists() and "<" not in want \
                and not re.search(r"^\s*(?:class|struct)\s+" + want + r"\b[^;{]*\{", out, re.M):
            out = re.sub(r"\b" + t + r"\b", want, out)
            seen = set()
            def once(k):
                if k[2] != want:
                    return k[0]
                if k[2] in seen:
                    return ""
                seen.add(k[2])
                return k[0]
            out = re.sub(r"^(struct|class)\s+(\w+)\s*;[ \t]*\n", once, out, flags=re.M)
        else:
            out = _pointer_casts(out, name, t, want)
    return out


def _ccollision_view(out, view, path=None):
    if path:
        out = _offset_names(out, view, "CCollision", path)
        out = _ptr_members(out, "CCollision", path)
    return out


VIEW_REWRITES["CCollision"] = _ccollision_view


# CParticleSystem (2026-12-06, hB2): on CRenderBin; members from +0x20 as the defining fragments name them.
PROVIDES["CParticleSystem"] = {"types": ["CRenderBin", "CRenderBinData"]}
OFFSET_NAMES["CParticleSystem"] = {0x20: "m_boundsMin", 0x30: "m_boundsMax", 0x40: "m_localMin", 0x50: "m_localMax",
                                   0x60: "m_center", 0x70: "m_cameraDistSq", 0x74: "m_textureBin",
                                   0x78: "m_activationTicks", 0x7c: "m_deactivationTicks", 0x80: "m_emitTicks",
                                   0x84: "m_ticks"}
OFFSET_BITS["CParticleSystem"] = {(0x88, i): n for i, n in enumerate(
    ["m_active", "m_emitting", "m_boundingBoxValid", "m_moving", "m_hasRotation", "m_flags"])}
VECTOR_MEMBERS["CParticleSystem"] = {0x20: "m_boundsMin", 0x30: "m_boundsMax", 0x40: "m_localMin", 0x50: "m_localMax",
                                     0x60: "m_center"}
PTR_TYPES["CParticleSystem"] = {0x74: "CParticleSystemTextureBin"}


def _cparticle_view(out, view, path=None):
    out = _canim_view("CParticleSystem")(out, view, path)
    if path:
        out = _ptr_members(out, "CParticleSystem", path)
    return out


VIEW_REWRITES["CParticleSystem"] = _cparticle_view
EARLY_INCLUDE["CParticleSystem"] = True
NEEDS_CVECTOR3 = {"CParticleSystem"}

# CAIDoodad / CAISoldierDoodad (2026-12-06, hB2): include/game/CAIDoodad.h holds both.
OFFSET_NAMES["CAIDoodad"] = {0x4: "m_filter"}
OFFSET_NAMES["CAISoldierDoodad"] = {0x4: "m_filter", 0x50: "m_soldier"}
PTR_TYPES["CAIDoodad"] = {0x4: "CAIFilterObject"}
PTR_TYPES["CAISoldierDoodad"] = {0x50: "CSoldierObject"}
PROVIDES["CAISoldierDoodad"] = {"types": ["CAIDoodad"]}


def _doodad_view(cls):
    def rewrite(out, view, path=None):
        out = _canim_view(cls)(out, view, path)
        if path:
            out = _ptr_members(out, cls, path)
        return out
    return rewrite


VIEW_REWRITES["CAIDoodad"] = _doodad_view("CAIDoodad")
VIEW_REWRITES["CAISoldierDoodad"] = _doodad_view("CAISoldierDoodad")
# CAIPlayerDoodad (2026-12-06, hA5): include/game/CAIPlayerDoodad.h on CAIDoodad.h.
OFFSET_NAMES["CAIPlayerDoodad"] = {0x4: "m_filter", 0x50: "m_player"}
PTR_TYPES["CAIPlayerDoodad"] = {0x50: "CPlayerObject"}
PROVIDES["CAIPlayerDoodad"] = {"types": ["CAIDoodad"]}
VIEW_REWRITES["CAIPlayerDoodad"] = _doodad_view("CAIPlayerDoodad")

# CCharacterShadow (2026-12-06, hB2): on CVolBox.h; shadow.cpp's names.
OFFSET_NAMES["CCharacterShadow"] = {0x10: "m_box", 0x60: "m_drawEnabled", 0x64: "m_owner", 0x68: "m_value68",
                                    0x6c: "m_value6C"}
PROVIDES["CCharacterShadow"] = {"types": ["IVolume", "CVolBox"]}
VIEW_REWRITES["CCharacterShadow"] = _doodad_view("CCharacterShadow")

# SClsnContact (2026-12-06, hB2): normal, point, depth, the triangle/part union, volume, link.
OFFSET_NAMES["SClsnContact"] = {0x0: "m_normal", 0x10: "m_position", 0x20: "m_depth", 0x24: ("m_tri", "m_part"),
                                0x28: "m_object", 0x2c: "m_next"}
VECTOR_MEMBERS["SClsnContact"] = {0x0: "m_normal", 0x10: "m_position"}
VIEW_REWRITES["SClsnContact"] = _canim_view("SClsnContact")
NEEDS_CVECTOR3.add("SClsnContact")
# CDrawContext (2026-12-06, hB5): include/game/CDrawContext.h, names by the majority of the views.
OFFSET_NAMES["CDrawContext"] = {0x0: "m_worldToClip", 0x40: "m_clipToScreen", 0x80: "m_worldToScreen",
                                0xc0: "m_localToWorld", 0xc4: "m_worldToCamera", 0xc8: "m_cameraToClip",
                                0xcc: "m_clipToNDC", 0xd0: "m_NDCToScreen", 0xd4: "m_camera", 0xd8: "m_fog",
                                0xdc: "m_fieldDC", 0xe0: "m_scale", 0xf0: "m_lights", 0xf4: "m_shadows",
                                0xf8: "m_lightVolume", 0xfc: "m_light", 0x100: "m_clipFlags", 0x104: "m_screenMin",
                                0x10c: "m_screenMax", 0x114: "m_viewport"}
VECTOR_MEMBERS["CDrawContext"] = {0xe0: "m_scale"}
PTR_TYPES["CDrawContext"] = {0xd4: "CCamera", 0xd8: "CFog", 0xf0: "dwi::fast_vec<CLight*>",
                             0xf4: "dwi::fast_vec<CCharacterShadow*>", 0xf8: "BPDLightVolume", 0xfc: "CLight"}


def _cdrawcontext_view(out, view, path=None):
    out = _canim_view("CDrawContext")(out, view, path)
    if path:
        out = _ptr_members(out, "CDrawContext", path)
    return out


VIEW_REWRITES["CDrawContext"] = _cdrawcontext_view
NEEDS_CVECTOR3.add("CDrawContext")
VIEW_PATH = {"CDrawContext", "SClsnContact", "CCharacterShadow", "CAIDoodad", "CAISoldierDoodad", "CAIPlayerDoodad", "CParticleSystem", "CCollision", "ISceneNode", "CCDBObject", "CVolBox", "CBullet", "CPlayerWeaponObject", "CAnimObject", "CSoldierObject", "CWeapon", "CStaticObject", "CCamera", "CInputManager", "CScene", "CPlayerObject", "BSObject", "CMatrixStack"}


def moved(text, cls, path=None):
    span = type_span(text, cls)
    if not span:
        return None
    MARK = "\x00INCLUDE\x00"
    out = text[:span[0]] + MARK + text[span[1]:]
    extra = PROVIDES.get(cls, {})
    first = span[0]
    for name in extra.get("types", []):
        while True:
            s = type_span(out, name)
            if not s:
                break
            first = min(first, s[0])
            out = out[:s[0]] + out[s[1]:]
    for name in extra.get("enums", []):
        m = re.search(r"^enum\s+" + re.escape(name) + r"\s*\{[^}]*\}\s*;[ \t]*\n?", out, flags=re.M)
        if m:
            first = min(first, m.start())
        out = re.sub(r"^enum\s+" + re.escape(name) + r"\s*\{[^}]*\}\s*;[ \t]*\n?", "", out, flags=re.M)
    inc = f'#include "game/{cls}.h"\n'
    # a header whose members are CVector3 values needs it complete; a file with no vector of its own gets
    # the shared one with it
    if cls in NEEDS_CVECTOR3 and not re.search(r"^(class|struct)\s+CVector3\b[^;]*$|game/CVector3\.h|game/CMatrix\.h",
                                                out, re.M):
        inc = '#include "game/CVector3.h"\n' + inc
    if EARLY_INCLUDE.get(cls) and out.index(MARK) > first:
        # the header goes where the first type it provides was (the file uses it before the view)
        out = out.replace(MARK, "")
        first = min(first, len(out))
        # first is a position in the text before later removals; back up to a line start
        first = out.rfind("\n", 0, first) + 1 if first else 0
        out = out[:first] + inc + out[first:]
    else:
        out = out.replace(MARK, inc)
    for name in extra.get("functions", []):
        s = function_span(out, name)
        if s:
            out = out[:s[0]] + out[s[1]:]
    # a file that guarded the shared header out (`#define GAME_CMATRIX_H` above its own view)
    out = re.sub(r"^#define GAME_" + cls.upper() + r"_H[ \t]*\n", "", out, flags=re.M)
    for pattern, repl in REWRITES.get(cls, []):
        out = re.sub(pattern, repl, out)
    if cls in VIEW_REWRITES:
        if cls in VIEW_PATH:
            out = VIEW_REWRITES[cls](out, text[span[0]:span[1]], path)
        else:
            out = VIEW_REWRITES[cls](out, text[span[0]:span[1]])
    # Out-of-line definitions of the class's methods the header now defines inline
    # (units emit the original's weak copies this way): the header's body replaces them.
    header = (HEADER_DIR / f"game/{cls}.h").read_text()
    inline = set(re.findall(r"^\s+(?:[\w&\*]+\s+)*?(\w+|operator\S+?)\s*\(([^;{]*)\)\s*(?:const\s*)?(?::[^{;]*)?\{", header, re.M))
    inline = {(n, _arity(p)) for n, p in inline}
    pat = re.compile(r"^(?:__declspec\(weak\)\s+)?(?:inline\s+)?[\w\s&\*]*?\b" + re.escape(cls)
                     + r"::(~?\w+|operator\S+?)\s*\(([^;{]*)\)\s*(?:const\s*)?(?::[^{;]*)?\{", re.M)
    while True:
        # by name and parameter count: an inline overload doesn't remove an out-of-line one
        m = next((m for m in pat.finditer(out) if (m[1], _arity(m[2])) in inline), None)
        if not m:
            break
        out = out[:m.start()] + out[block_end(out, m.end() - 1):]
    return out


def verify(unit, work):
    """one_unit.py's flow, for a unit dict and work directory; returns (ok, detail)."""
    sys.path.insert(0, str(ROOT / "tools"))
    import project_build as pb
    from audit import load_target
    from formats import Elf32
    from setup import setup
    from setup_compiler import setup_compiler
    from sdk_build import compile_sdk, sdk_link_script
    from tool_runner import run
    from data_strip import root_local_functions, strip_objects
    from extab_patch import apply_patches, load_patches
    uid = unit["id"]
    _, original = load_target()
    tools = setup()
    compiler, wrapper = setup_compiler(unit["compiler_version"], "GC")
    linker, _ = setup_compiler("3.8.1", "ProDG")
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    env = os.environ.copy()
    env["SN_NGC_PATH"] = "Z:" + str(compiler).replace("/", "\\")

    def execute(stage, *args):
        run(args, work, work / f"{stage}.log", env)
    try:
        compile_sdk(unit, compiler, wrapper, work, execute)
    except Exception:
        log = (work / "compile.log").read_text(errors="replace") if (work / "compile.log").exists() else ""
        lines = [l.strip() for l in log.splitlines() if l.strip().startswith("#") and "Error" not in l]
        return "no_compile", " ".join(lines[:4])[:300]
    try:
        pb.check_pool(original, Elf32((work / "compiled.o").read_bytes()), unit)
        units = [json.loads((CONFIG / n).read_text()) for n in json.loads((CONFIG / "project.json").read_text())["units"]]
        patches = load_patches([u for u in units if u["id"] != uid] + [unit]).get(uid, [])
        (work / "input.o").write_bytes(root_local_functions(strip_objects(apply_patches((work / "compiled.o").read_bytes(), patches), unit), unit))
        obj = Elf32((work / "input.o").read_bytes())
        pb.validate_object(obj, unit)
        (work / "source.ld").write_text(sdk_link_script(unit, obj, original, tools, work, execute))
        kept_text = [(f["section"], f["address"], f["address"] + f["size"]) for f in obj.symbols()
                     if f["type"] == 2 and f["name"] not in unit["discarded_functions"]
                     and obj.sections[f["section"]]["name"] in pb.CODE_SECTIONS] if unit["strip_unused"] else []
        roots = [f["name"] for f in unit["functions"] + unit.get("label_functions", []) if f["binding"]] + sorted(
            {s["name"] for s in obj.symbols() if s["binding"] and s["type"] == 0 and s["section"]
             and s["section"] < 0xFF00 and obj.sections[s["section"]]["name"] in pb.CODE_SECTIONS
             and any(i == s["section"] and a <= s["address"] < b for i, a, b in kept_text)})
        strip_args = ["--strip-unused"] + [a for n in roots for a in ("--undefined", n)] if unit["strip_unused"] else []
        if unit.get("retain_function_symbols", False):
            (work / "functions.keep").write_text("".join(f["name"] + "\n" for f in unit["functions"] + unit.get("label_functions", [])))
            strip_args += ["--retain-symbols-file", "functions.keep"]
        execute("link", wrapper, linker / "ngcld.exe", *strip_args, "--fix-sda", "-T", "source.ld", "-o", "compiled.elf")
        pb.verify_unit(original, Elf32((work / "compiled.elf").read_bytes()), unit)
        return "kept", ""
    except Exception as e:
        return "lost", " ".join(str(e).split())[:300]


def attempt(job):
    uid, cls = job
    unit = json.loads((CONFIG / f"{uid}.json").read_text())
    base = WORK / uid
    status, detail = verify(unit, base / "control")
    if status != "kept":
        return uid, unit["source"], "control_fail", detail
    text = (ROOT / unit["source"]).read_text(errors="replace")
    if cls == "CVector3" and cvector3_respell.available():
        # the header keeps the fields in a union (d.v[i]): re-spell the file's plain x/y/z/w uses first
        inc = [str(ROOT / d) for d in unit["include_dirs"]]
        sites = cvector3_respell.uses(str(ROOT / unit["source"]), inc)
        text = cvector3_respell.respell(text.encode(errors="replace"), sites)[0].decode(errors="replace")
    new = moved(text, cls, unit["source"])
    copy = base / "src" / Path(unit["source"]).name
    copy.parent.mkdir(parents=True, exist_ok=True)
    copy.write_text(new)
    unit = dict(unit, source=str(copy.relative_to(ROOT)), include_dirs=([str(HEADER_DIR.relative_to(ROOT))] if HEADER_DIR != ROOT / "include" else []) + unit["include_dirs"] + ["include"])
    try:
        status, detail = verify(unit, base / "moved")
        for _ in range(12):  # Q5: pointer casts where the file reads a header pointer as its own view type
            if status != "no_compile" or not (_q5_fix(copy, base / "moved" / "compile.log")
                                               or _enum_fix(copy, base / "moved" / "compile.log")
                                               or _incomplete_fix(copy, base / "moved" / "compile.log", cls)):
                break
            status, detail = verify(unit, base / "moved")
    except Exception:
        status, detail = "error", traceback.format_exc().splitlines()[-1]
    return uid, unit["source"], status, detail


def _incomplete_fix(copy, log, cls):
    """The first compile error of the moved source is a use of a class the shared headers declare
    but don't define here (`illegal use of incomplete struct/union/class 'X'`), and include/game/X.h
    exists: include it after the class's header (hA4). Returns True when the source changed."""
    if not log.exists():
        return False
    m = re.search(r"illegal use of incomplete struct/union/class '(\w+)'", log.read_text(errors="replace"))
    if not m or not (HEADER_DIR / f"game/{m[1]}.h").exists() and not (ROOT / f"include/game/{m[1]}.h").exists():
        return False
    text = copy.read_text()
    inc = f'#include "game/{m[1]}.h"\n'
    anchor = f'#include "game/{cls}.h"\n'
    if inc in text or anchor not in text:
        return False
    copy.write_text(text.replace(anchor, anchor + inc, 1))
    return True


def _enum_fix(copy, log):
    """The first compile error of the moved source is an int literal given where the header has an enum
    (`m_collisionId = 25;`, `SetCollisionId(-1)`): cast the literal to the enum (ruling 10, 2026-12-06:
    same code, the original's enumerator names are unknown). Returns True when the source changed."""
    if not log.exists():
        return False
    text = log.read_text(errors="replace")
    m = re.search(r"#\s+(\d+): .*\n#\s+Error:.*\n#\s+illegal implicit conversion from 'int' to\s*\n?#?\s*'(\w+(?:::\w+)?)'", text)
    if not m or "In:" in text[:m.start()].split("### mwcceppc.exe Compiler:")[-1]:
        return False
    enum = m[2]
    lines = copy.read_text().split("\n")
    n = int(m[1]) - 1
    if n >= len(lines) or not re.search(r"\benum\s+" + re.escape(enum.split("::")[-1]) + r"\b", copy.read_text()
                                         + "".join(p.read_text(errors="replace") for p in (ROOT / "include/game").glob("*.h"))):
        return False
    lit = r"(-?(?:0x[0-9a-fA-F]+|\d+))"
    line = lines[n]
    new = re.sub(r"(=\s*)" + lit + r"\s*;", lambda k: f"{k[1]}({enum}){k[2]};", line, count=1)
    if new == line:
        # a single literal or int variable argument (`GetWorldBoundingVolume(volume)`)
        calls = list(re.finditer(r"(\w+\s*\(\s*)" + r"(-?(?:0x[0-9a-fA-F]+|\d+)|[A-Za-z_]\w*)" + r"(\s*\))", line))
        if len(calls) != 1:
            return False
        k = calls[0]
        new = line[:k.start()] + f"{k[1]}({enum}){k[2]}{k[3]}" + line[k.end():]
    lines[n] = new
    copy.write_text("\n".join(lines))
    return True


def _q5_fix(copy, log):
    """The first compile error of the moved source, when it is an implicit conversion between two
    class pointer types at `T* v = EXPR;` or `v = EXPR;`: cast EXPR to the target pointer type
    (Q5, 2026-12-06). Returns True when the source changed."""
    if not log.exists():
        return False
    text = log.read_text(errors="replace")
    m = re.search(r"#\s+(\d+): .*\n#\s+Error:.*\n#\s+illegal implicit conversion from '([^']*)' to\s*\n?#?\s*'([^']*)'", text)
    if not m or "In:" in text[:m.start()].split("### mwcceppc.exe Compiler:")[-1]:
        return False
    src_t, dst_t = m[2].strip(), m[3].strip()
    ptr = r"(?:const )?[A-Za-z_]\w*(?:::\w+)* \*"
    # a header's opaque byte-array member read through the file's own view type (`&p->m_record`)
    arr = r"(?:const )?unsigned char \(\*\)\[\d+\]"
    if not (re.fullmatch(ptr, src_t) or re.fullmatch(arr, src_t)) or not re.fullmatch(ptr, dst_t):
        return False
    lines = copy.read_text().split("\n")
    n = int(m[1]) - 1
    if n >= len(lines):
        return False
    line = lines[n]
    d = re.match(r"^(\s*(?:[\w:]+\s*\*\s*)?\w+(?:\[[^\]]*\])?\s*=\s*)([^;=][^;]*);(.*)$", line)
    if not d or "?" in d[2]:
        return False
    cast = dst_t.replace(" *", "*")
    lines[n] = f"{d[1]}({cast})({d[2].strip()});{d[3]}"
    copy.write_text("\n".join(lines))
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cls")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", nargs="*")
    a = ap.parse_args()
    units = json.loads((CONFIG / "project.json").read_text())["units"]
    pat = re.compile(r"^(?:class|struct)\s+" + re.escape(a.cls) + r"\b[^;{]*\{", re.M)
    jobs = []
    for name in units:
        uid = name[:-5] if name.endswith(".json") else name
        unit = json.loads((CONFIG / f"{uid}.json").read_text())
        src = ROOT / unit["source"]
        if src.exists() and pat.search(src.read_text(errors="replace")) and (not a.only or uid in a.only):
            jobs.append((uid, a.cls))
    print(f"{len(jobs)} units define their own {a.cls}", flush=True)
    rows = []
    with ProcessPoolExecutor(a.jobs) as pool:
        for row in pool.map(attempt, jobs):
            rows.append(row)
            print("\t".join(row[:3]), flush=True)
    outdir = Path(os.environ.get("TRY_HEADER_OUT", OUT))
    outdir.mkdir(parents=True, exist_ok=True)
    out = outdir / f"{a.cls}.tsv"
    if a.only and out.exists():  # merge a partial rerun into the full table
        old = {r.split("\t")[0]: r for r in out.read_text().splitlines()[1:]}
        for r in rows:
            old[r[0]] = "\t".join(r)
        lines = sorted(old.values())
    else:
        lines = sorted("\t".join(r) for r in rows)
    out.write_text("unit\tsource\tstatus\tdetail\n" + "\n".join(lines) + "\n")
    from collections import Counter
    print(Counter(l.split("\t")[2] for l in lines))


if __name__ == "__main__":
    main()
