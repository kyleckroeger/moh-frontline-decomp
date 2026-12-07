// A fragment of player.cpp (0x800a2464): CPlayerObject::AttemptUpdate and
// UpdateAI. AttemptUpdate places the multiplayer mesh (+1992) like
// CommitUpdate, stores the frame time (+1880), rebuilds the transform from
// the yaw (+668) and position (+648) and moves it by the velocity (+600)
// times the time (unless bit 0x80 or 0x02 of +918 is set), advances the
// crouch height (+664) by its speed (+676), clamped to 1.1 and a minimum
// (0.7 in multiplayer, else 0; either clamp clears bit 0x40 of +917), sets
// the local capsule's axis from the origin up to that height, transforms it
// into the world capsule and updates the sweep endpoints (+12..+24) from its
// extents widened by CONTACT_EPSILON, then clears the contact bits of +916
// and the values at +688 (unless bit 0x80 of +918) and +912. UpdateAI
// updates the player's AI doodad (+36). The classes and functions are named
// by the symbols; the members, flag names and views are inferred, including
// the CVector3 double-pair view's constructor from the union (a whole copy,
// used for the position passed to SetPos). The rest of the file is in other
// units.
/* inferred: the vector's doubleword-pair view */
#include "game/CVector3.h"





#include "game/CMatrix.h"


#include "game/IVolume.h"



/* inferred: the animated mesh the multiplayer player drives */
class CAnimMeshView {
public:
    virtual void vf08();
};

class CAnimMesh {
public:
    void* m_vtable;
};

/* inferred: a sweep endpoint (value at +8) */
struct SweepEndpoint {
    unsigned char unknown00[8];
    float m_value;
};

#include "game/CPlayerObject.h"
#include "game/CAnimatedPlayer.h"


extern bool g_bInMultiplayerMode;
extern float g_MPAnimMeshZOffset;
extern const float CONTACT_EPSILON;




class CMeshNode {
public:
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1c();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2c();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3c();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4c();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5c();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6c();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7c();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8c();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9c();
    virtual void vfa0();
    virtual void vfa4();
    virtual void vfa8();
    virtual void vfac();
    virtual void vfb0();
    virtual void vfb4();
    virtual void vfb8();
    virtual void vfbc();
    virtual void vfc0();
    virtual void vfc4();
    virtual void vfc8();
    virtual void vfcc();
    virtual void vfd0();
    virtual void vfd4();
    virtual void vfd8();
    virtual void vfdc();
    virtual void vfe0();
    virtual void vfe4();
    virtual void SetTMLocalToWorld(const CMatrix&);
    virtual void vfec();
    virtual void vff0();
    virtual void vff4();
    virtual void vff8();
    virtual void vffc();
    virtual void vf100();
    virtual void vf104();
    virtual void SetPosition(CVector3);
};

void CPlayerObject::AttemptUpdate(float delta) {
    if (g_bInMultiplayerMode) {
        if (m_dead) {
            CVector3 position = m_tm.GetPos();
            position.d.v[2] += g_MPAnimMeshZOffset;
            m_soldier->SetPosition(position);
        } else {
            CMatrix tm(m_tm);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
            m_soldier->SetTMLocalToWorld(tm);
        }
    }
    m_delta = delta;
    CVector3 move(delta * m_velocity.d.v[0], delta * m_velocity.d.v[1], delta * m_velocity.d.v[2]);
    if (!m_usingMountedWeapon && !m_noExplosionPush) {
        m_tm.BuildRotZ(m_yaw);
        m_tm.SetPos(m_position);
        m_tm.Translate(move);
    }
    float height = m_heightSpeed * delta + m_crouchHeight;
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    if (height > 1.1f) {
        m_crouchStarted = 0;
        height = 1.1f;
    } else if (height < low) {
        m_crouchStarted = 0;
        height = low;
    }
    CVector3 start;
    start.d.v[0] = start.d.v[1] = start.d.v[2] = 0.0f;
    CVector3 end(0.0f, 0.0f, height);
    m_localCapsule.m_line = CLine3(start, end);
    // through IVolume&: the original emitted IVolume's weak TransformedCopy here (decision (n))
    ((IVolume&)m_worldCapsule).TransformedCopy(m_localCapsule, m_tm);
    CVector3 low3;
    CVector3 high3;
    m_worldCapsule.GetExtents(low3, high3);
    ((SweepEndpoint*)m_extentMinX)->m_value = low3.d.v[0] - CONTACT_EPSILON;
    ((SweepEndpoint*)m_extentMinY)->m_value = low3.d.v[1] - CONTACT_EPSILON;
    ((SweepEndpoint*)m_extentMaxX)->m_value = CONTACT_EPSILON + high3.d.v[0];
    ((SweepEndpoint*)m_extentMaxY)->m_value = CONTACT_EPSILON + high3.d.v[1];
    m_onFloor = 0;
    m_onGround = 0;
    m_landed = 0;
    if (!m_usingMountedWeapon)
        m_collisions.clear();
    m_highestContact = 0.0f;
}

void CPlayerObject::UpdateAI(float delta) {
    m_doodad.Update(delta);
}
