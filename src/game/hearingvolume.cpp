// hearingvolume.cpp (0x80098360..0x80098de4): CHearingVolume, a scene node that hears bullets
// passing its owner. The collision id accessors (weak inline copies), the bullet whiz-by sound,
// HandleBulletCollision (normally: for a projectile bullet, call the handler with the owner,
// exclude the bullet from the volume and let it pass; with the bullet-shield cheat, a spark
// effect along the bullet's direction reflected about the contact normal), CBullet's empty
// SetExclusionPair and Penetrate (weak inline copies emitted here), the update and row
// accessors, Init, the destructor and the constructor. Merged from the fragments
// hearingvolume, hearingvolume_bullet, hearingvolume_rows, hearingvolume_init and
// hearingvolume_ctor; it defines __vt__14CHearingVolume.
//
// Names from the mangled symbols and the vtables (__vt__14CHearingVolume, __vt__7CBullet,
// __vt__10CVolSphere). CHearingVolume, IVolume, CVolSphere, CBullet are the shared headers'
// (the members are inferred in CHearingVolume.h). Inferred here: the sweep-extent records that
// ISceneNode's words +0x0c..+0x18 point at (SortKeyView), the row and extent helpers and the
// reflection helpers.
//
// The file compiles with RTTI on and deferred inlining, so the definitions below are written
// last to first (the compiler emits them in reverse; the original numbers CHearingVolume's RTTI
// records before every function's, which only the deferred compile reproduces).
class CDrawContext;
class CCollision;
class CPlayerObject;
class CThrownBullet;
class CProjectileBullet;
class BPDLightVolume;

inline double fabs(double x) { return __fabs(x); }

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/IMovingSceneNode.h"

#include "game/CBullet.h"

/* inferred: a collision contact (normal, then position at +16) */
#include "game/SClsnContact.h"


#include "game/CCollision.h"


#include "game/CParticleSystem.h"


#include "game/Cheats.h"


#include "game/CScene.h"

extern CScene g_scene;

void PlayBulletWhiz(CVector3, CVector3, CPlayerObject*);

/* inferred: a sweep-extent record; ISceneNode's words +0x0c..+0x18 point at them */
struct SortKeyView {
    unsigned char unknown00[8];
    float m_key;
};

#include "game/CHearingVolume.h"

// view-only helpers (ruling 11; inline in the original): the transform's rows by value, and the sweep-extent
// records ISceneNode's words +0x0c..+0x18 point at
static inline CVector3 UpRow(const CHearingVolume* v) { return v->m_tm.up; }
static inline CVector3 ForwardRow(const CHearingVolume* v) { return v->m_tm.front; }
static inline CVector3 RightRow(const CHearingVolume* v) { return v->m_tm.right; }
static inline CVector3 PositionRow(const CHearingVolume* v) { return v->m_tm.pos; }
static inline SortKeyView* MinX(const CHearingVolume* v) { return (SortKeyView*)v->m_extentMinX; }
static inline SortKeyView* MaxX(const CHearingVolume* v) { return (SortKeyView*)v->m_extentMaxX; }
static inline SortKeyView* MinY(const CHearingVolume* v) { return (SortKeyView*)v->m_extentMinY; }
static inline SortKeyView* MaxY(const CHearingVolume* v) { return (SortKeyView*)v->m_extentMaxY; }

CHearingVolume::CHearingVolume() {
    m_owner = 0;
}

CHearingVolume::~CHearingVolume() {
}

void CHearingVolume::Init(IMovingSceneNode* owner, EClsnId id, float radius, float height,
                          void (*callback)(IMovingSceneNode*, CBullet*)) {
    m_tm.Ident();
    m_localVolume.SetCenter(CVector3(0.0f, 0.0f, height));
    m_localVolume.SetRadius(radius);
    m_owner = owner;
    m_collisionId = id;
    m_onBullet = callback;
    m_sceneNext = 0;
    m_scenePrev = 0;
    g_scene.Add(*(ISceneNode*)this);
}

void CHearingVolume::GetTMLocalToWorld(CMatrix& matrix) const {
    matrix = m_tm;
}

void CHearingVolume::GetPosition(CVector3& v) const {
    v = PositionRow(this);
}

void CHearingVolume::GetRightward(CVector3& v) const {
    v = RightRow(this);
}

void CHearingVolume::GetForward(CVector3& v) const {
    v = ForwardRow(this);
}

void CHearingVolume::GetUpward(CVector3& v) const {
    v = UpRow(this);
}

IVolume* CHearingVolume::GetLocalBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_localVolume;
}

IVolume* CHearingVolume::GetWorldBoundingVolume(EVolumeType) const {
    return (IVolume*)&m_worldVolume;
}

void CHearingVolume::BeginUpdate(float) {
    if (m_owner) {
        m_owner->GetTMLocalToWorld(m_tm);
        m_lastPosition = PositionRow(this);
    }
}

void CHearingVolume::AttemptUpdate(float dt) {
    if (m_owner) {
        const CVector3& velocity = m_owner->GetWorldLinearVelocity();
        CVector3 step;
        step.d.v[0] = dt * velocity.d.v[0];
        step.d.v[1] = dt * velocity.d.v[1];
        step.d.v[2] = dt * velocity.d.v[2];
        m_tm.SetPos(m_lastPosition);
        m_tm.Translate(step);
    }
    m_worldVolume.TransformedCopy(m_localVolume, m_tm);
    CVector3 minimum;
    CVector3 maximum;
    m_worldVolume.GetExtents(minimum, maximum);
    MinX(this)->m_key = minimum.d.v[0];
    MinY(this)->m_key = minimum.d.v[1];
    MaxX(this)->m_key = maximum.d.v[0];
    MaxY(this)->m_key = maximum.d.v[1];
}

void CHearingVolume::CommitUpdate() {
    m_lastPosition = PositionRow(this);
}

__declspec(weak) void CBullet::SetExclusionPair(ISceneNode*) {
}

__declspec(weak) void CBullet::Penetrate(const CCollision&) {
}

inline float Dot3(float x, float y, float z, const CVector3& v) { return x * v.d.v[0] + y * v.d.v[1] + z * v.d.v[2]; }
inline void Reflect(CVector3& r, const CVector3& d, const CVector3& n) {
    float nz, scale, ny, nx, dot;
    nx = n.d.v[0];
    ny = n.d.v[1];
    nz = n.d.v[2];
    dot = Dot3(nx, ny, nz, d);
    scale = -2.0f * dot;
    r.d.v[0] = scale * nx;
    r.d.v[1] = scale * ny;
    r.d.v[2] = scale * nz;
    r.d.v[0] += d.d.v[0];
    r.d.v[1] += d.d.v[1];
    r.d.v[2] += d.d.v[2];
}
void CHearingVolume::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    if (!g_cheats.m_bulletShield) {
        if (bullet->AsProjectile()) {
            m_onBullet(m_owner, bullet);
            bullet->SetExclusionPair((ISceneNode*)this);
            bullet->Penetrate(collision);
            g_scene.ExcludeCollision(*collision.m_first, *collision.m_second, -1);
        }
        return;
    }
    SClsnContact* contact = collision.m_contacts;
    CParticleSystem* sparks = CParticleSystem::Create(0x59E08587);
    if (sparks) {
        static CVector3 vRight(1.0f, 0.0f, 0.0f);
        CMatrix matrix;
        CVector3 right;
        CVector3 front;
        CVector3 direction;
        CVector3 up;
        matrix.Ident();
        bullet->GetForward(direction);
        Reflect(up, direction, contact->m_normal);
        up.Normalize();
        if ((float)fabs(up.Dot(vRight)) <= 0.99999f) {
            front.Cross(up, vRight);
            front.Normalize();
            right.Cross(front, up);
        } else {
            right.Cross(up, CVector3(0.0f, 0.0f, 1.0f));
            right.Normalize();
            front.Cross(up, right);
        }
        matrix.SetRight(right);
        matrix.SetFront(front);
        matrix.SetUp(up);
        matrix.SetPos(contact->m_position);
        matrix.Orthonormalize();
        sparks->SetLocalToWorld(matrix);
    }
    m_onBullet(m_owner, bullet);
}

void PlayBulletWhizBys(IMovingSceneNode*, CBullet* bullet) {
    CVector3 position;
    CVector3 direction;

    bullet->GetPosition(position);
    bullet->GetForward(direction);
    PlayBulletWhiz(position, direction, g_scene.GetPlayer(0));
}

__declspec(weak) void CHearingVolume::SetCollisionId(EClsnId id) {
    m_collisionId = id;
}

/* ---- definitions ---- */
__declspec(weak) EClsnId CHearingVolume::GetCollisionId() const {
    return m_collisionId;
}
