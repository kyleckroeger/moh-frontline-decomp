// A fragment of player.cpp (0x800a055c): CPlayerObject::ConstrainVelocity
// adjusts the player's velocity against this frame's collision contacts.
// With no contacts nothing happens; a (nearly) still player with no upward
// height speed has both velocities zeroed. Otherwise (unless the flag at bit
// 0x80 of +918 is set) every contact is visited: its object is notified
// (virtual slot +32), the most opposing contact normal is kept, the on-ground
// bit (0x20 of +916) survives only while every normal is floor-like
// (0.01 < z <= 0.642), and a ceiling contact while rising either stops the
// rise or, while crouch-jumping (bits 0x40 of +917 and 0x08 of +919), starts
// a fall (speed 0.0733, 0.0267 in multiplayer) when the normal is steeper
// than a limit from the contact depth and the travel direction. The
// velocity then loses its component along the most opposing normal (times
// 1.00001); a second opposing contact (beyond -0.0035 of the speed) limits
// it to the crease direction (the normalised cross product, when not
// degenerate), and a third stops the player. A changed velocity is turned
// into the local velocity (+616) through the inverse transform. The class,
// functions and globals are named by the symbols; the member names and
// views, the contact record (normal, depth, object; 24 bytes as in
// player_ctor.cpp's CClsnInfo), the bit names and the begin/data copy
// (found by the permuter) are inferred. CVector3 is the shared
// game/CVector3.h. The rest of the file is
// in other units.
extern bool g_bInMultiplayerMode;
extern const float CONTACT_EPSILON;

#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/DwiContainers.h"

#include "game/CPlayerObject.h"
#include "game/CAnimObject.h"


void CPlayerObject::ConstrainVelocity() {
    if (m_collisions.m_size == 0)
        return;
    if ((float)__fabs(m_velocity.LengthSq()) < 1e-06f && m_heightSpeed <= 0.0f) {
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
        m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        return;
    }
    if (m_usingMountedWeapon)
        return;

    CClsnInfo* end;
    CClsnInfo* begin;
    CClsnInfo* data;
    CClsnInfo* it;
    CClsnInfo* first;
    CClsnInfo* second;
    bool changed = false;
    data = m_collisions.m_data;
    begin = data;
    end = begin + m_collisions.m_size;
    first = end;
    second = end;
    float best = 0.0f;
    float best2 = best;
    float zero = best;
    float length;
    CVector3 velocity = m_velocity;
    m_onGround = 1;
    for (it = begin; it != end; ++it) {
        if (it->m_object)
            it->m_object->ConstrainVelocity();
        CVector3 normal = it->m_normal;
        float d = velocity.d.v[0] * normal.d.v[0] + velocity.d.v[1] * normal.d.v[1] + velocity.d.v[2] * normal.d.v[2];
        if (d < best) {
            best = d;
            first = it;
        }
        bool onFloor = false;
        if (it->m_normal.d.v[2] <= 0.642f && it->m_normal.d.v[2] > 0.01f)
            onFloor = true;
        m_onGround &= onFloor;
        if (m_heightSpeed > zero && it->m_normal.d.v[2] < zero) {
            if (m_crouchStarted && m_canCrouch) {
                float depth = it->m_depth;
                if (depth > zero)
                    depth = zero;
                float scale = (CONTACT_EPSILON + depth) / CONTACT_EPSILON;
                CVector3 dir = velocity;
                dir.Normalize();
                float limit = -0.28f * scale * (0.5f * (dir.d.v[0] * it->m_normal.d.v[0] + dir.d.v[1] * it->m_normal.d.v[1] + dir.d.v[2] * it->m_normal.d.v[2]) + 0.5f);
                if (limit > -0.0f)
                    limit = -0.0f;
                else if (limit < -0.28f)
                    limit = -0.28f;
                if (it->m_normal.d.v[2] < limit && m_canCrouch) {
                    m_crouched = 1;
                    m_crouchStarted = 1;
                    m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
                }
            } else if (it->m_normal.d.v[2] < -0.0f) {
                m_heightSpeed = 0.0f;
            }
        }
    }
    bool found = first != end;
    if (found) {
        float k = 1.00001f * best;
        float bx = k * first->m_normal.d.v[0];
        float by = k * first->m_normal.d.v[1];
        float bz = k * first->m_normal.d.v[2];
        m_velocity.d.v[0] = velocity.d.v[0] - bx;
        m_velocity.d.v[1] = velocity.d.v[1] - by;
        m_velocity.d.v[2] = velocity.d.v[2] - bz;
        length = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
        changed = true;
        for (it = begin; it != end; ++it) {
            if (it == first)
                continue;
            CVector3 normal = it->m_normal;
            float d = m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2];
            if (d < -0.0034906515f * length && d < best2) {
                best2 = d;
                second = it;
            }
        }
        found = second != end;
    }
    if (found) {
        CVector3& n1 = first->m_normal;
        CVector3& n2 = second->m_normal;
        CVector3 axis;
        axis.d.v[0] = n1.d.v[1] * n2.d.v[2] - n1.d.v[2] * n2.d.v[1];
        axis.d.v[1] = n1.d.v[2] * n2.d.v[0] - n1.d.v[0] * n2.d.v[2];
        axis.d.v[2] = n1.d.v[0] * n2.d.v[1] - n1.d.v[1] * n2.d.v[0];
        float len = axis.Normalize();
        found = len > 0.0034906515f;
        if (found) {
            float d = axis.d.v[0] * velocity.d.v[0] + axis.d.v[1] * velocity.d.v[1] + axis.d.v[2] * velocity.d.v[2];
            m_velocity.d.v[0] = d * axis.d.v[0];
            m_velocity.d.v[1] = d * axis.d.v[1];
            m_velocity.d.v[2] = d * axis.d.v[2];
            length = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
            changed = true;
        }
    }
    if (found) {
        for (; found && begin != end; ++begin) {
            if (begin == first || begin == second)
                continue;
            CVector3 normal = begin->m_normal;
            if (m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2] < -0.0034906515f * length) {
                changed = true;
                found = false;
                m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
            }
        }
    }
    if (changed) {
        CMatrix inverse;
        inverse.FastInverse(m_tm);
        inverse.TransformVector(m_localVelocity, m_velocity);
    }
}
