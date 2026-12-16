// projectilebullet.cpp, the whole file. It is compiled with deferred inlining
// and written last function first (the image order is the reverse), which
// puts the render bins' RTTI names first in .rodata as in the original.
//
// The CProjectileBulletRenderBin destructor (weak) and Link (GX state for
// textured, vertex-coloured, blended quads with depth test but no depth
// writes; each linked tracer drawn as a white quad from the four corners
// STracer::GetVerts gives in camera space; depth writes back on and the camera
// axes marked cached) with the weak STracer::GetVerts emitted after it (the
// segment's ends moved either way along a side vector: the camera's Y axis
// minus, or negated minus, its X axis as the segment runs, normalised and
// scaled by the tracer's width times a mode factor).
//
// CProjectileBulletRenderBin::Render: the first time, the camera's rightward
// and upward axes are cached in the file's g_XAxis and g_YAxis; the tracer's
// segment and width go into the packet as one STracer (40 bytes) and the
// camera matrix is kept in g_WorldToCamera.
// CProjectileBullet's GetVelocity (the direction at +96 scaled by the speed at
// +180), SetExclusionPair (re-includes the collision with the previous
// excluded node in g_scene, then stores the new one), GetScriptBulletType
// (maps the projectile type at +164 to the script's bullet type, with a
// warning for an unknown type) and IsVisible (the second fiber volume's
// visibility test).
// Draw (nothing when the cheat flag at g_cheats+11 is set; in multiplayer a
// player's bullet is hidden from the other viewports while it is younger than
// MP_PROJBULLET_DRAW_DELAY; nothing for a zero width; otherwise a tracer from
// the previous position moved along the world fiber's line by the offset at
// +184 to that point plus the velocity, scaled by 0.09 * (width - 0.5) +
// 0.455, goes to g_pRenderList with g_BulletBin, the draw context kept in
// g_pContext). GetCollisionId.
// Penetrate pushes the bullet through a surface: its forward direction scaled
// so its component along the collision normal is CONTACT_EPSILON (or, when
// nearly parallel, the normal times plus or minus CONTACT_EPSILON by the
// sign) is added to the matrix position, and the dead flag is cleared.
// CommitUpdate marks the bullet for destruction when its life (+144) is used
// up or it is dead, else copies the matrix position to the current position.
// AttemptUpdate (the value at +148 reset to FLT_MAX, the matrix moved from
// the position along its forward row by speed * time, the local fiber rebuilt
// from (0, -step, 0) to the origin and transformed into the world fiber, whose
// extents, widened by CONTACT_EPSILON, go to the four extent nodes),
// BeginUpdate (the matrix position copied to the current and previous
// positions, the value at +148 reset to FLT_MAX, and the life at +144 counted
// down to zero), OnCollision (marks the bullet dead and lets the other node
// handle the hit), Shutdown (sets the shut-down flag, then CBullet's),
// Destroy (returns the bullet to g_pBulletFactory) and MarkForDestruction
// (ISubject's, then marks it dead, removes it from g_scene, clears the
// collision id and releases the attached effect at +352 through its slot
// +28). Init: after CBullet's it records the type and properties, the life and
// the speed (scaled), a random value (0.2-0.5 in multiplayer, else 0-0.5),
// the position, collision id and owner; it builds the matrix from the
// position and the normalised direction (the other rows from the axis least
// aligned with it), joins the scene, sets up its fibers and excludes
// collisions with player 0's body when the fiber does not already touch it.
// With the tracer cheat it attaches the tracer particle system (slower in
// mission 6 stage 1 outside multiplayer), and it loads the bullet bin's
// texture once from the level's big file.
// InitClass (keeps the render list and screen in the file's statics and
// registers the bullet render bin with the list), the destructor (the two
// fiber volumes destroyed in reverse order, then CBullet's) and the default
// constructor (CBullet's constructor, the two fibers through their inline
// constructors, and the word at +40 set to 1), operator new[] (DWI_alloc),
// the weak Init, bounding-volume, damage, firer and cast accessors, and the
// static initialiser: the file's camera matrix (its inline constructor
// initialises the matrix class once) and the tracer render bin (built through
// the inline CRenderBinData/CRenderBin constructors with priority 7, its flag
// cleared, and its destructor registered).
//
// The classes, functions and globals are named by the mangled symbols and the
// virtual tables (slot names from __vt__17CProjectileBullet and
// __vt__7CCamera); the members, their names, the views (cheats, shell,
// player, draw context, properties, extent nodes, attached effect) and the
// type numbers are inferred. CVector3 is a double-pair view (copies move
// doubleword pairs). The accessors are inline in the original (weak
// symbols); they are defined __declspec(weak) in the original text order.
#include "game/LevelFileContents.h"
#include <dolphin/gx.h>
#include <math.h>

class CDrawContext;
class CBullet;
class CCollision;
class CLine3;
class CScreen;
class CDmaTag;
struct STracer;
class CDmaPacket;
class CRenderList;
class CPlayerObject;
class CLight;
class BPDLightVolume;

void DebugMsg(const char*, ...);
void* DWI_alloc(const char*, int, int);

/* inferred: CVector3 as four floats (copies move doubleword pairs) */
#include "game/CVector3.h"


#include "game/CMatrix.h"

#include "game/CLine3.h"


class ISceneNode;

#include "game/CScene.h"


extern CScene g_scene;

class IVolume;
class CScriptObject;
class CAIDoodad;

#include "game/IMovingSceneNode.h"

#include "game/CCollision.h"

#include "game/IVolume.h"


#include "game/CParticleSystem.h"
#include "game/CBulletFactory.h"
#include "game/CPlayerObject.h"
#include "game/CDrawContext.h"

/* inferred: the bullet type's properties (speed at +0, damage at +48, life at
   +52, tracer width at +56) */
#include "game/BulletProperties.h"

#include "game/CShellMenu.h"


#include "game/Cheats.h"

extern bool g_bInMultiplayerMode;
// The file's globals in the original's section order.
float MP_PROJBULLET_DRAW_DELAY = 1.0f;
extern float MP_PROJBULLET_DRAW_DELAY;
float MathFunRandomReal(float, float);

class ShapeFile;
#include "game/CTexture.h"


ShapeFile* TLT_LoadFileFromLevelBigFile(const char*, int*);

/* Inferred: a render tag's link and its tracer. */
#include "game/CDmaTag.h"

/* Inferred: the packet's write cursor at +8. */
#include "game/CDmaPacket.h"

/* Inferred: a tracer's segment and width (40 bytes, added to the packet). */
struct STracer {
    void GetVerts(CVector3*);

    CVector3 m_start;
    float m_width;
    CVector3 m_end;
};

/* inferred: the tracer handed from Draw to the render bin */
struct TracerData {
    CVector3 start;
    CVector3 unknown10;
    CVector3 end;
    CVector3 unknown30;
    float width;
};


class CProjectileBulletRenderBin : public CRenderBin {
public:
    virtual ~CProjectileBulletRenderBin();
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);
    CProjectileBulletRenderBin() : m_loaded(false) { m_priority = 7; }

    bool m_loaded;
    CTexture m_texture;
};

#include "game/CRenderList.h"


class CProjectileBullet;

#include "game/CProjectileBullet.h"

extern const float CONTACT_EPSILON;

static CMatrix g_WorldToCamera;
static CProjectileBulletRenderBin g_BulletBin;
static CVector3 g_XAxis;
static CVector3 g_YAxis;
static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static CDrawContext* g_pContext;
static bool g_bCached;

/* Init and the code after Penetrate use an inline fabs (Penetrate uses the
   math.h macro, __fabs). */
#undef fabs
inline double fabs(double x) { return __fabs(x); }

__declspec(weak) CProjectileBullet* CProjectileBullet::AsProjectile() {
    return this;
}

__declspec(weak) ISceneNode* CProjectileBullet::GetFiredBy() const {
    return m_owner;
}

__declspec(weak) float CProjectileBullet::GetDamage() const {
    return m_properties->damage;
}

__declspec(weak) IVolume* CProjectileBullet::GetWorldBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_fiberB;
}

__declspec(weak) IVolume* CProjectileBullet::GetLocalBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_fiberA;
}

__declspec(weak) void CProjectileBullet::Init() {
    CBullet::Init();
}

void* CProjectileBullet::operator new[](unsigned long size) {
    return DWI_alloc(0, size, 1024);
}

CProjectileBullet::CProjectileBullet() {
    m_kind = 1;
}

CProjectileBullet::~CProjectileBullet() {
}

void CProjectileBullet::InitClass(CRenderList* list, CScreen* screen) {
    g_pRenderList = list;
    g_pScreen = screen;
    list->Register(g_BulletBin);
}

void CProjectileBullet::Init(EProjectileBulletTypes type, ProjectileBulletProperties_struct* properties, const CVector3& position,
                             const CVector3& direction, float speed, EClsnId id, float, ISceneNode* owner) {
    CBullet::Init();
    m_type = type;
    m_properties = properties;
    m_life = properties->life;
    m_speed = speed * m_properties->weight;
    if (g_bInMultiplayerMode)
        m_offset = MathFunRandomReal(0.2f, 0.5f);
    else
        m_offset = MathFunRandomReal(0.0f, 0.5f);
    m_position = position;
    m_prevPosition = position;
    m_collisionId = id;
    m_owner = owner;
    m_excluded = 0;
    m_dead = false;
    m_shutdown = false;
    m_effect = 0;
    m_tm.BuildTrans(position);
    CVector3 front = direction;
    front.Normalize();
    CVector3 right;
    CVector3 up;
    if (fabs(front.d.v[2]) < fabs(front.d.v[0])) {
        up.Set(0.0f, 0.0f, 1.0f);
        right.Cross(front, up);
        up.Cross(right, front);
    } else {
        if (front.d.v[1] < 0.0f)
            right.Set(-1.0f, 0.0f, 0.0f);
        else
            right.Set(1.0f, 0.0f, 0.0f);
        up.Cross(right, front);
        right.Cross(front, up);
    }
    m_tm.SetFront(front);
    m_tm.SetRight(right);
    m_tm.SetUp(up);
    g_scene.Add(*this);
    m_fiberA.Set(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, 0.0f));
    CPlayerObject* player = g_scene.GetPlayer(0);
    m_fiberB.TransformedCopy(m_fiberA, m_tm);
    ISceneNode* body = &player->m_hearing;
    IVolume* volume = body->GetWorldBoundingVolume((EVolumeType)0);
    CCollision collision;
    if (volume->TestCollision(m_fiberB, collision, false) != 1)
        g_scene.ExcludeCollision(*this, *body, -1);
    if (g_cheats.m_noMuzzleFlash) {
        float factor;
        if (g_Shell.Get_currentMission() == 6 && g_Shell.Get_currentStage() == 1 && !g_bInMultiplayerMode)
            factor = 0.85f;
        else
            factor = 0.3f;
        m_effect = CParticleSystem::Create(0x6cdc8936);
        if (m_effect) {
            m_speed *= factor;
            CVector3 velocity = m_tm.front;
            velocity *= 60.0f * m_speed;
            m_effect->SetSystemInitialVelocity(velocity);
            m_effect->SetLocalToWorld(m_tm);
        }
    }
    if (!g_BulletBin.m_loaded) {
        g_BulletBin.m_loaded = true;
        LevelFileContentsStruct_* entry = TLT_FindNextResourceByType((TLTResourceID)13, 0);
        g_BulletBin.m_texture.Set(TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTLevelResource, entry)->bulletTexture.value, 0), false);
    }
}

void CProjectileBullet::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    m_dead = true;
    g_scene.Remove(*this);
    m_collisionId = (EClsnId)-1;
    if (m_effect) {
        m_effect->DeActivate();
        m_effect = 0;
    }
}

void CProjectileBullet::Destroy() {
    g_pBulletFactory->DestroyBullet(this);
}

void CProjectileBullet::Shutdown() {
    m_shutdown = true;
    CBullet::Shutdown();
}

void CProjectileBullet::OnCollision(const CCollision& collision) {
    ISceneNode* other = collision.m_first;
    if (other == this)
        other = collision.m_second;
    m_dead = true;
    other->HandleBulletCollision(this, collision);
}

void CProjectileBullet::BeginUpdate(float dt) {
    CVector3 pos = m_tm.pos;
    m_position = pos;
    m_prevPosition = m_position;
    m_closest = 3.4028235e+38f;
    if (m_life > 0.0f) {
        m_life -= dt;
        if (m_life < 0.0f)
            m_life = 0.0f;
    }
}

void CProjectileBullet::AttemptUpdate(float dt) {
    m_closest = 3.4028235e+38f;
    float step = m_speed * dt;
    const CVector3& dir = m_tm.GetFront();
    float dx = step * dir.d.v[0];
    float dy = step * dir.d.v[1];
    float dz = step * dir.d.v[2];
    CVector3 newPos(m_position.d.v[0] + dx, m_position.d.v[1] + dy, m_position.d.v[2] + dz);
    m_tm.SetPos(newPos);
    CVector3 start(0.0f, -step, 0.0f);
    m_fiberA.Set(start, CVector3(0.0f, 0.0f, 0.0f));
    m_fiberB.TransformedCopy(m_fiberA, m_tm);
    CVector3 low;
    CVector3 high;
    m_fiberB.GetExtents(low, high);
    m_extentMinX->value = low.d.v[0] - CONTACT_EPSILON;
    m_extentMinY->value = low.d.v[1] - CONTACT_EPSILON;
    m_extentMaxX->value = CONTACT_EPSILON + high.d.v[0];
    m_extentMaxY->value = CONTACT_EPSILON + high.d.v[1];
}

void CProjectileBullet::CommitUpdate() {
    if (m_life <= 0.0f || m_dead) {
        MarkForDestruction(1);
    } else {
        CVector3 pos = m_tm.pos;
        m_position = pos;
    }
}

void CProjectileBullet::Penetrate(const CCollision& collision) {
    // the first contact's m_normal (+0), read through this file's CVector3 view (Q5 cast)
    const CVector3& normal = *(const CVector3*)collision.m_contacts;
    CVector3 dir;
    GetForward(dir);
    float d = dir.Dot(normal);
    if ((float)__fabs(d) > 1e-5f) {
        dir *= CONTACT_EPSILON / (float)__fabs(d);
    } else if (d > 0.0f) {
        dir.d.v[0] = CONTACT_EPSILON * normal.d.v[0];
        dir.d.v[1] = CONTACT_EPSILON * normal.d.v[1];
        dir.d.v[2] = CONTACT_EPSILON * normal.d.v[2];
    } else {
        dir.d.v[0] = -CONTACT_EPSILON * normal.d.v[0];
        dir.d.v[1] = -CONTACT_EPSILON * normal.d.v[1];
        dir.d.v[2] = -CONTACT_EPSILON * normal.d.v[2];
    }
    SetPosition(m_tm.GetPos() + dir);
    m_dead = false;
}

EClsnId CProjectileBullet::GetCollisionId() const {
    return m_collisionId;
}

void CProjectileBullet::Draw(CDrawContext& context) {
    if (g_cheats.m_noMuzzleFlash)
        return;
    if (g_bInMultiplayerMode && m_owner && m_owner->AsPlayerObject() &&
        context.GetViewport() != m_owner->AsPlayerObject()->GetViewport() &&
        m_life > (float)m_properties->life - MP_PROJBULLET_DRAW_DELAY)
        return;
    if (m_properties->width == 0.0f)
        return;
    TracerData data;
    CVector3 velocity;
    GetVelocity(velocity);
    velocity *= 0.09f * (m_properties->width - 0.5f) + 0.455f;
    float offset = m_offset;
    const CVector3& dir = m_fiberB.GetLine().GetDirection();
    float x = offset * dir.d.v[0];
    float y = offset * dir.d.v[1];
    float z = offset * dir.d.v[2];
    CVector3 start(m_prevPosition.d.v[0] + x, m_prevPosition.d.v[1] + y, m_prevPosition.d.v[2] + z);
    CVector3 end(start.d.v[0] + velocity.d.v[0], start.d.v[1] + velocity.d.v[1], start.d.v[2] + velocity.d.v[2]);
    data.width = m_properties->width;
    data.start = start;
    data.end = end;
    g_pContext = &context;
    g_pRenderList->Render(g_BulletBin, &data);
}

bool CProjectileBullet::IsVisible(CDrawContext& context) const {
    return m_fiberB.TestVisibility(context);
}

EScriptBulletType CProjectileBullet::GetScriptBulletType() const {
    switch (m_type) {
    case 0:
    case 1:
        return (EScriptBulletType)10;
    case 2:
    case 3:
        return (EScriptBulletType)0;
    case 4:
    case 5:
        return (EScriptBulletType)4;
    case 6:
        return (EScriptBulletType)12;
    case 7:
    case 8:
        return (EScriptBulletType)13;
    case 9:
        return (EScriptBulletType)11;
    case 10:
    case 13:
        return (EScriptBulletType)5;
    case 11:
        return (EScriptBulletType)14;
    case 12:
        return (EScriptBulletType)15;
    case 14:
    case 15:
        return (EScriptBulletType)6;
    case 16:
    case 17:
        return (EScriptBulletType)1;
    case 18:
    case 19:
        return (EScriptBulletType)16;
    case 20:
    case 21:
        return (EScriptBulletType)19;
    case 22:
    case 23:
        return (EScriptBulletType)20;
    case 24:
    case 25:
        return (EScriptBulletType)2;
    case 26:
    case 27:
        return (EScriptBulletType)18;
    case 28:
        return (EScriptBulletType)17;
    case 29:
        return (EScriptBulletType)27;
    default:
        DebugMsg("WARNING: Unknown proj bullet type in GetScriptBulletType.  Type %d\n", m_type);
        return (EScriptBulletType)4;
    }
}

void CProjectileBullet::SetExclusionPair(ISceneNode* node) {
    if (m_excluded)
        g_scene.IncludeCollision(*m_excluded, *this);
    m_excluded = node;
}

void CProjectileBullet::GetVelocity(CVector3& velocity) {
    CVector3 direction = m_tm.front;
    float speed = m_speed;
    velocity.d.v[0] = speed * direction.d.v[0];
    velocity.d.v[1] = speed * direction.d.v[1];
    velocity.d.v[2] = speed * direction.d.v[2];
}

inline void STracer::GetVerts(CVector3* verts) {
    CVector3 side;
    CVector3 dir;
    dir.d.v[0] = m_end.d.v[0] - m_start.d.v[0];
    dir.d.v[1] = m_end.d.v[1] - m_start.d.v[1];
    dir.d.v[2] = m_end.d.v[2] - m_start.d.v[2];
    if (dir.Dot(g_XAxis) * dir.Dot(g_YAxis) > 0.0f) {
        side.d.v[0] = g_YAxis.d.v[0] - g_XAxis.d.v[0];
        side.d.v[1] = g_YAxis.d.v[1] - g_XAxis.d.v[1];
        side.d.v[2] = g_YAxis.d.v[2] - g_XAxis.d.v[2];
    } else {
        CVector3 flipped(-1.0f * g_YAxis.d.v[0], -1.0f * g_YAxis.d.v[1], -1.0f * g_YAxis.d.v[2]);
        side.d.v[0] = flipped.d.v[0] - g_XAxis.d.v[0];
        side.d.v[1] = flipped.d.v[1] - g_XAxis.d.v[1];
        side.d.v[2] = flipped.d.v[2] - g_XAxis.d.v[2];
    }
    float width = m_width * (g_bInMultiplayerMode ? 0.05f : 0.025f);
    side.Normalize();
    side.d.v[0] *= width;
    side.d.v[1] *= width;
    side.d.v[2] *= width;
    verts[0].d.v[0] = m_start.d.v[0] + side.d.v[0];
    verts[0].d.v[1] = m_start.d.v[1] + side.d.v[1];
    verts[0].d.v[2] = m_start.d.v[2] + side.d.v[2];
    verts[1].d.v[0] = m_start.d.v[0] - side.d.v[0];
    verts[1].d.v[1] = m_start.d.v[1] - side.d.v[1];
    verts[1].d.v[2] = m_start.d.v[2] - side.d.v[2];
    verts[2].d.v[0] = m_end.d.v[0] - side.d.v[0];
    verts[2].d.v[1] = m_end.d.v[1] - side.d.v[1];
    verts[2].d.v[2] = m_end.d.v[2] - side.d.v[2];
    verts[3].d.v[0] = m_end.d.v[0] + side.d.v[0];
    verts[3].d.v[1] = m_end.d.v[1] + side.d.v[1];
    verts[3].d.v[2] = m_end.d.v[2] + side.d.v[2];
}

int CProjectileBulletRenderBin::Render(CDmaPacket& packet, void* data) {
    TracerData* tracer = (TracerData*)data;
    if (!g_bCached) {
        g_bCached = true;
        g_pContext->m_camera->GetRightward(g_XAxis);
        g_pContext->m_camera->GetUpward(g_YAxis);
    }
    STracer copy;
    copy.m_start = tracer->start;
    copy.m_end = tracer->end;
    copy.m_width = tracer->width;
    g_WorldToCamera = *g_pContext->m_worldToCamera;
    STracer* out = (STracer*)packet.m_cur;
    out->m_start = copy.m_start;
    out->m_end = copy.m_end;
    out->m_width = copy.m_width;
    packet.m_cur += sizeof(STracer);
    return 0;
}

void CProjectileBulletRenderBin::Link(CDmaTag* tag, CDmaPacket& packet) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60, GX_FALSE, 125);
    GXSetNumTevStages(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    m_texture.Load(packet, 0);
    for (CDmaTag* t = tag; t; t = t->m_next) {
        CVector3 verts[4];
        float matrix[3][4];
        ((STracer*)t->m_data)->GetVerts(verts);
        g_WorldToCamera.GetGAMECUBEMatrix34(matrix);
        GXLoadPosMtxImm(matrix, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(verts[0].d.v[0], verts[0].d.v[1], verts[0].d.v[2]);
        GXColor4u8(255, 255, 255, 255);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(verts[1].d.v[0], verts[1].d.v[1], verts[1].d.v[2]);
        GXColor4u8(255, 255, 255, 255);
        GXTexCoord2f32(0.0f, 1.0f);
        GXPosition3f32(verts[2].d.v[0], verts[2].d.v[1], verts[2].d.v[2]);
        GXColor4u8(255, 255, 255, 255);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(verts[3].d.v[0], verts[3].d.v[1], verts[3].d.v[2]);
        GXColor4u8(255, 255, 255, 255);
        GXTexCoord2f32(1.0f, 0.0f);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    g_bCached = true;
}

/* ---- definitions ---- */
__declspec(weak) CProjectileBulletRenderBin::~CProjectileBulletRenderBin() {
}
