// A fragment of static_obj.cpp (0x800ae8c0):
// CStaticObject::AttemptCollisionDamage, for a damageable object with damage
// to deal, fires script event 192 on the other node with a 20-byte block
// (owner reference, 1 or 0 under the invincibility cheat for a player, 1, 5,
// 9); CStaticObject::BeginPathMotionUpdate records the starting position (+368)
// and value (+504) of a path motion, flags the motion (bit 0x40 of +480) and
// updates its destination and speed; CStaticObject::UpdatePathMotionDestAndSpeed
// steps the path traversal to its next point, sets the target (+488) and
// adjusts the speed by path state (state 3 keeps a gap to a leader node). The class and functions are named by
// the mangled symbols; CStaticObject is the shared header's (members and flag
// names inferred there). The event block carries the object's script object. The
// AI position keeps this file's 16-byte view (built from a CVector3; the shared
// CAIFilterRealPosition.h is 12 bytes), so the leader's position is read through
// a reference cast. The rest of the file is not part of this unit.

#include "game/Cheats.h"


/* inferred: CVector3 assignments move it as a doubleword pair */
#include "game/CVector3.h"


/* inferred: an AI position (x, y, z) built from a vector */
class CAIFilterRealPosition {
public:
    CAIFilterRealPosition() {}
    CAIFilterRealPosition(CVector3 v) : x(v.x), y(v.y), z(v.z) {}
    float GetDistanceSquaredXYZReal(const CAIFilterRealPosition&) const;

    float x;
    float y;
    float z;
    float w;
} __attribute__((aligned(8)));

class CShellMenu {
public:
    unsigned int Get_currentMission();
    unsigned int Get_currentStage();

    unsigned char unknown0000[6620];
};

extern CShellMenu g_Shell;
extern bool g_bInMultiplayerMode;

class BSObject;

/* inferred: the collision-damage event block */
struct CollisionDamageEvent {
    BSObject* m_owner;  // the object's script object
    int m_value04;
    int m_value08;
    int m_value0c;
    int m_value10;
};


#include "game/CStaticObject.h"


#include "game/CPlayerObject.h"


#include "game/CCollision.h"

// view-only helper (ruling 11; inline in the original): the transform's position row, by value
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }


void CStaticObject::AttemptCollisionDamage(const CCollision& collision) {
    if (!m_damageable)
        return;
    ISceneNode* other;
    ISceneNode* node;
    float zero = 0.0f;
    if (m_acceleration == zero && m_speed == zero)
        return;
    other = node = collision.GetOther(this);
    CollisionDamageEvent event;
    event.m_owner = m_script;
    event.m_value04 = 1;
    event.m_value10 = 9;
    event.m_value08 = 1;
    event.m_value0c = 5;
    if (g_cheats.m_invincible && node->AsPlayerObject())
        event.m_value04 = 0;
    if (other->GetScriptObject())
        BSObjectTriggerEvent(other->GetScriptObject(), 192, &event, 0, true);
}

void CStaticObject::BeginPathMotionUpdate(float) {
    m_pathPosition = PositionRow(this);
    m_pathSpeed = m_speed;
    m_scriptMove = true;
    UpdatePathMotionDestAndSpeed();
}

/* inferred helper */
inline float Dot3(float a0, float a1, float b0, float b1, float c0, float c1) { return a0 * a1 + b0 * b1 + c0 * c1; }

void CStaticObject::UpdatePathMotionDestAndSpeed() {
    CAIFilterRealPosition here(m_pathPosition);
    CAIFilterRealPosition next;
    switch (m_pathState) {
    case 0:
    case 1:
    default:
        if (m_speed <= 0.0f) {
            if (m_pathState == 6)
                m_pathState = 1;
            else
                m_pathState = 0;
            m_speed = 0.0f;
            m_acceleration = 0.0f;
            m_scriptMove = false;
        }
    case 2:
    case 3: {
        CAIFilterRealPosition final;
        m_traversal.GetNextPointForward(here, &next, 0);
        m_traversal.GetFinalPointForward(&final);
        float distance = here.GetDistanceSquaredXYZReal(final);
        if (distance < 400.0f) {
            float time = m_speed / (2.0f * m_deceleration);
            float stop = 0.001 * (time * time);
            if (m_traversal.m_state == 7 || distance < stop * stop) {
                m_pathState = 4;
                here.GetDistanceSquaredXYZReal(next);
                m_traversal.GetFinalPointForward(&next);
            }
        }
        m_pathDest = *(CVector3*)&next;
        break;
    }
    case 4: {
        m_traversal.GetFinalPointForward(&next);
        if (here.GetDistanceSquaredXYZReal(next) < 4.0f) {
            TriggerScriptEvent(55, 0, false);
            m_speed = 0.0f;
            m_acceleration = 0.0f;
            m_traversal.m_path = 0;
            m_pathState = 0;
            m_scriptMove = false;
        }
        m_pathDest = *(CVector3*)&next;
        break;
    }
    }
    switch (m_pathState) {
    case 2:
        break;
    case 3: {
        CAIFilterRealPosition leader;
        m_pathLeader->GetPosition(*(CVector3*)&leader);
        float dx = next.x - here.x;
        float dy = next.y - here.y;
        float dz = next.z - here.z;
        float tx = leader.x - here.x;
        float ty = leader.y - here.y;
        float tz = leader.z - here.z;
        float along = dx * tx + dy * ty + dz * tz;
        float length = Dot3(dx, dx, dy, dy, dz, dz);
        length = sqrtf(length);
        if (length != 0.0f) {
            float scale = 1.0f / length;
            dx *= scale;
            dy *= scale;
            dz *= scale;
        }
        dx *= along;
        dy *= along;
        dz *= along;
        leader.x = here.x + dx;
        leader.y = here.y + dy;
        leader.z = here.z + dz;
        float gap = leader.GetDistanceSquaredXYZReal(here);
        if (along > 0.0f)
            gap = gap + m_pathGap;
        else
            gap = -gap + m_pathGap;
        if (g_Shell.Get_currentMission() == 4 && g_Shell.Get_currentStage() == 2 && !g_bInMultiplayerMode) {
            if (gap > 25.0f)
                m_acceleration = m_pathMaxSpeed;
            else if (gap < -25.0f)
                m_acceleration = -0.6f * m_pathMaxSpeed;
            else
                m_acceleration = 0.2f * m_pathMaxSpeed;
        } else {
            if (gap > 25.0f)
                m_acceleration = m_pathMaxSpeed;
            else if (gap < -25.0f)
                m_acceleration = 0.0f;
            else
                m_acceleration = 0.6f * m_pathMaxSpeed;
        }
        break;
    }
    case 4:
        m_acceleration = 0.0100100115f;
        break;
    case 5:
    case 6:
        m_acceleration = 0.0f;
        break;
    }
}
