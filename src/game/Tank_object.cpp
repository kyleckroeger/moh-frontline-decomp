// Tank_object.cpp: CTankObject, the whole file, with the class's vtable and the RTTI
// records of its chain (IDestructible .. CTankObject): the AI-doodad accessors and the
// hierarchical-tank cast (inline, emitted weak at the start of the file); firing a mapped
// weapon from its sub-object's attach point, the weapon slot map, adding a slot's weapon
// through the weapon factory and the look matrix; drawing the tank and each mapped weapon's
// muzzle flash, and the projectile-hit particle systems; the update hooks, the clean-up,
// the destructor and the two constructors.
//
// The names come from the mangled symbols; the class chain and the vtable order from
// __RTTI__11CTankObject and __vt__11CTankObject (91 slots: ISceneNode's and
// IMovingSceneNode's from the shared headers, CStaticObject's from +0x124, CHierObject's
// CleanUp and Begin*MotionUpdate, then CTankObject's InitAI). Which class first declares
// a slot follows __vt__13CStaticObject and __vt__11CHierObject. The bodies of the inline
// base virtuals follow the matched units that keep their weak copies (attachobject,
// hierobject_weak, bsbifunc_distance, bsbifunc_mmg, objcreate_setscript_static,
// bsbifunc_particle, bsbifunc_asweapon, bsbifunc_hierfire).
//
// Inferred, not in any mangled name: the data members (named by offset, as the fragments'
// views did: the script object at +0x118, the collision id at +0x1dc, the flag byte at
// +0x1e0, the attached light at +0x24c, the matrix at +0x40, the doodad at +0x740, the
// look sub-object at +0x794), the result types, and the views of CWeapon, CBullet,
// CParticleSystem, IVolume and the collision's hit. CTankObject declares its destructor
// first (the key function). The unit is compiled -inline auto,deferred, which emits the
// functions in reverse source order, so they are written last to first; the weak copies of
// the header inlines that the vtable references are weak duplicates of the original's.
#include "game/CTankObject.h"
#include "game/CCollision.h"
#include "game/SClsnContact.h"
#include "game/CBullet.h"
#include "game/CRenderBin.h"
#include "game/CParticleSystem.h"
#include "game/CWeapon.h"
#include "game/WeaponProperties.h"
#include "game/CWeaponFactory.h"
#include "game/CAIFilterGlobal.h"

class CProjectileBullet;
class CThrownObject;

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

unsigned char MathFunTestPercent(long long, long long);
long long MathFunGetRandomPercent();
float MathFunRandomReal(float, float);

extern "C" void* memset(void*, int, unsigned long);

void CTankObject::VerifyAIDataSize() {
}

CTankObject::CTankObject() {
    memset(m_weaponSlot, -1, sizeof(m_weaponSlot));
    memset(m_weapons, 0, sizeof(m_weapons));
    m_lookSubObject = 0;
    m_pathNodeTimer = 0;
    m_damageable = 1;
}

CTankObject::CTankObject(CStaticMesh* mesh, int a, int b, int c, int d, int e, CStaticObject::MotionFrame* frames)
    : CHierObject(mesh, a, b, c, d, e, frames) {
    memset(m_weaponSlot, -1, sizeof(m_weaponSlot));
    memset(m_weapons, 0, sizeof(m_weapons));
    m_lookSubObject = 0;
    m_pathNodeTimer = 0;
    m_damageable = 1;
}

void CTankObject::InitAI() {
    m_aiDoodad.Init(this);
}

void CTankObject::CleanUp() {
    int i;

    g_aigAIFilterGlobalObject.EnableAllAStarPathNodes();
    m_aiDoodad.CleanUp();
    for (i = 0; i < 3; i++) {
        if (m_weapons[i])
            g_WeaponFactory.DestroyWeapon(m_weapons[i]);
    }
    CHierObject::CleanUp();
}

CTankObject::~CTankObject() {
}

void CTankObject::BeginUpdate(float dt) {
    int i;

    CHierObject::BeginUpdate(dt);
    for (i = 0; i < 3; i++) {
        if (m_weapons[i])
            m_weapons[i]->Update(dt, false);
    }
    m_aiDoodad.PreUpdate();
}

void CTankObject::UpdateAI(float dt) {
    m_aiDoodad.Update(dt);
    if (m_pathNodeTimer <= 0) {
        g_aigAIFilterGlobalObject.EnableAllAStarPathNodes();
        g_aigAIFilterGlobalObject.DisableCollidingAStarPathNodes(GetWorldBoundingVolume((EVolumeType)0));
        m_pathNodeTimer = 60;
    } else {
        m_pathNodeTimer -= (int)dt;
    }
}

void CTankObject::AttemptUpdate(float dt) {
    CHierObject::AttemptUpdate(dt);
}

void CTankObject::CommitUpdate() {
    CHierObject::CommitUpdate();
}

void CTankObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    if (bullet->AsProjectile()) {
        CMatrix tm;
        SClsnContact* hit = collision.m_contacts;
        CParticleSystem* system;
        int i;

        tm.Ident();
        tm.SetPos(hit->m_position);
        if (MathFunTestPercent(MathFunGetRandomPercent(), 30)) {
            system = CParticleSystem::Create(0xe9ac3f2e);
            if (system)
                system->SetLocalToWorld(tm);
        }
        for (i = 0; i < 2; i++) {
            if (MathFunTestPercent(MathFunGetRandomPercent(), 65))
                system = CParticleSystem::Create(0xace69e6e);
            else
                system = CParticleSystem::Create(0xc74092f9);
            if (system)
                system->SetLocalToWorld(tm);
        }
    }
    CStaticObject::HandleBulletCollision(bullet, collision);
}

void CTankObject::Draw(CDrawContext& context) {
    int i;
    int slot;
    CStaticObject* flash;

    CHierObject::Draw(context);
    for (i = 0; i <= 7; i++) {
        slot = m_weaponSlot[i];

        if (slot >= 0 && slot < 3 && m_weapons[slot]) {
            flash = m_weapons[slot]->GetMuzzleFlash();

            if (flash && m_weapons[slot]->GetMuzzleFlashStatus() && !((int)m_weapons[slot]->m_flashTime & 3)) {
                CMatrix tm;
                tm.Ident();
                CMatrix attach;
                attach.Ident();
                float angle = MathFunRandomReal(0.0f, 6.28f);
                CHierObject* sub = GetSubObject(i);

                if (sub) {
                    tm = sub->m_matrix;
                    sub->GetAttachPointMatrix(0xe6e804d5, attach);
                    tm.Multiply(attach, tm);
                    tm.RotateY(angle);
                    if (m_weapons[slot]->m_type == 44) {
                        CMatrix scale;

                        scale.Ident();
                        scale.Scale(3.0f);
                        tm.Multiply(scale, tm);
                    }
                    flash->SetTMLocalToWorld(tm);
                    flash->Draw(context);
                }
            }
        }
    }
}

void CTankObject::GetLookMatrix(CMatrix& matrix) {
    if (m_lookSubObject) {
        matrix = GetSubObject(m_lookSubObject)->m_matrix;
    } else {
        CVector3 pos;

        matrix = m_matrix;
        pos = matrix.GetPos();
        pos.d.v[2] += 1.0f;
        matrix.SetPos(pos);
    }
}

bool CTankObject::AddWeapon(int slot, int crc) {
    if (crc == (int)0xfb9630c9) {
        m_weapons[slot] = 0;
        return false;
    }
    m_weapons[slot] = g_WeaponFactory.CreateWeaponByCRC(crc, (ISceneNode*)this, 999);
    if (m_weapons[slot]) {
        if (m_weapons[slot]->m_properties->projectile)
            m_weapons[slot]->m_clsnId = 4;
        else
            m_weapons[slot]->m_clsnId = 10;
        return true;
    }
    return false;
}

void CTankObject::MapWeaponSlot(int subObject, int slot) {
    m_weaponSlot[subObject] = slot;
}

void CTankObject::FireSubObject(int subObject) {
    CMatrix tm;
    CMatrix attach;
    CHierObject* sub;
    int slot = m_weaponSlot[subObject];

    if (slot >= 0 && slot < 3) {
        sub = GetSubObject(subObject);

        m_weapons[slot]->muzzleFlash = 1;
        tm = sub->m_matrix;
        sub->GetAttachPointMatrix(0xe6e804d5, attach);
        tm.Multiply(attach, tm);
        m_weapons[slot]->m_direction = tm.GetFront();
        m_weapons[slot]->m_weaponPosition = tm.GetPos();
        m_weapons[slot]->Shoot((EWeaponShootType)2, 1.0f, -1.0f);
    }
}
