// A fragment of player.cpp (0x800a1b88): CPlayerObject::CommitUpdate. In
// multiplayer it places the animated player mesh (+1992) at the player's
// transform (lifted by g_MPAnimMeshZOffset) and sets its locomotion
// parameters: the horizontal distance moved since the last frame (from the
// previous position at +648) is added to the mesh's current speed, with a
// direction type from the normalised forward vector (3 backwards, 1/2 to
// either side by the sign of the cross product, 0 forwards or still).
// Unless the flag at bit 0x02 of +918 is set, a fiber from 0.4 above the
// position straight down is tested against the scene's world volume
// (pass-through disabled); a hit stops the player (both velocities zeroed,
// bit 0x40 of +916 set), runs AttemptUpdate(0) and returns. With the flag
// set the transform is optionally rebuilt from the yaw and the scripted
// position, the camera (+2000) gets the eye matrix times the transform, a
// perspective from the field of view (+1068, degrees) and an update, and the
// current weapon object updates its transforms. Then the velocity is
// constrained, the position and crouch height (the local capsule's end z)
// are stored, and the mounted weapon (+1504) is updated; when it fired it
// shows a muzzle flash (unless it is the weapon at +1500), counts the shot
// and, when the flag at +1784 is set, ejects a spent casing (a thrown
// object placed by the weapon node's transform times the hand matrix at
// +1792, with a random velocity and spin). The class and functions are named
// by the mangled symbols; the members, flag names and views are inferred
// (CPlayerObject as a view with ISceneNode's virtual slots). The static
// toggle is the original's function-static flag (its guard included); it is
// only ever set and cleared. Inferred helpers: the casing ejection is an
// inline member (its locals are allocated as an inline's), the eye-matrix
// reference local, the CVector3 double-pair view's copy constructor (one
// doubleword at a time, keeping the original's dead parameter copies) and
// its constructor from the union (a whole copy, used for the scripted
// position passed to SetPos). The rest of the file is in other units.


/* inferred: the vector's doubleword-pair view */
#include "game/CVector3.h"




#include "game/CLine3.h"

#include "game/CMatrix.h"


#include "game/CQuaternion.h"


#include "game/CCollision.h"


class CVolFiber;

#include "game/IVolume.h"


#include "game/CVolFiber.h"

#include "game/CPlayerObject.h"


class CAnimatedPlayer : public ISceneNode {
public:
    void GetFlocoParams(float&, long&);
    void SetFlocoParams(float, long);
};



class CThrownObject : public IMovingSceneNode {
public:
    void SetVelocity(CVector3&);

    unsigned char unknown024[660];
    CQuaternion m_rotation;
};

struct TriggerObject_struct;
CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);
float MathFunRandomReal(float, float);

#include "game/CRenderBin.h"


#include "game/CParticleSystem.h"


class CShellMenu {
public:
    void Set_shotsFired(unsigned int, bool);

    unsigned char unknown0000[6620];
};

extern CShellMenu g_Shell;

#include "game/CScene.h"


extern CScene g_scene;

#include "game/CCDBObject.h"


#include "game/CWeapon.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CSoldierObject.h"
extern bool g_bInMultiplayerMode;
extern float g_MPAnimMeshZOffset;
extern ISceneNode* g_pStaticObjectMuzzleFlashPlayer;



/* inferred single-purpose inline (CPlayerObject.h declares it) */
inline void CPlayerObject::EjectCasing() {
    CThrownObject* thrown = CreateSpecialThrownObject(0, 0x9ab689e6, -1);
    if (thrown) {
        thrown->SetCollisionId((EClsnId)-1);
        CMatrix matrix;
        m_weaponNode->GetTMLocalToWorld(matrix);
        matrix.Multiply(m_handMatrix, matrix);
        float rx = MathFunRandomReal(-0.5f, 0.5f);
        float ry = MathFunRandomReal(-0.5f, 0.5f);
        float rz = MathFunRandomReal(-0.5f, 0.5f);
        CVector3 velocity(0.016683351f * MathFunRandomReal(2.0f, 2.5f), 0.016683351f * MathFunRandomReal(0.0f, 0.5f), 0.016683351f * MathFunRandomReal(1.0f, 2.0f));
        matrix.TransformVector(velocity, velocity);
        thrown->SetPosition(matrix.GetPos());
        thrown->SetVelocity(velocity);
        CMatrix rotation(matrix);
        rotation.RotateX(rx);
        rotation.RotateY(ry);
        rotation.RotateZ(rz);
        thrown->m_rotation.SetFromMatrix(rotation);
        thrown->BeginUpdate(1.0f);
    }
}

void CPlayerObject::CommitUpdate() {
    if (g_bInMultiplayerMode) {
        if (m_dead) {
            CVector3 position = m_tm.GetPos();
            position.z += g_MPAnimMeshZOffset;
            m_soldier->SetPosition(position);
        } else {
            CMatrix tm(m_tm);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
            m_soldier->SetTMLocalToWorld(tm);
        }
        CVector3 direction = m_tm.GetPos();
        direction.x -= m_position.x;
        direction.y -= m_position.y;
        direction.z -= m_position.z;
        direction.z = 0.0f;
        float speed = direction.Normalize();
        long type = 0;
        if (speed > 1.1920929e-07f) {
            CVector3 front = m_tm.GetFront();
            front.Normalize();
            float dot = front.x * direction.x + front.y * direction.y + front.z * direction.z;
            if (dot < -0.7071f) {
                type = 3;
            } else if (dot < 0.7071f) {
                front.z = 0.0f;
                direction.z = 0.0f;
                front.x = front.y * direction.z - front.z * direction.y;
                front.y = front.z * direction.x - front.x * direction.z;
                front.z = front.x * direction.y - front.y * direction.x;
                if (front.z > 0.0f)
                    type = 2;
                else
                    type = 1;
            }
        }
        float offset;
        long current;
        ((CAnimatedPlayer*)m_soldier)->GetFlocoParams(offset, current);
        ((CAnimatedPlayer*)m_soldier)->SetFlocoParams(speed + offset, type);
    }
    if (!m_noExplosionPush) {
        IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 start = m_tm.GetPos();
        start.z += 0.4f;
        CLine3 line(start, CVector3(start.x, start.y, -1e30f));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        static bool toggle = true;
        if (result == 1) {
            if (toggle)
                toggle = false;
            m_localVelocity.x = m_localVelocity.y = m_localVelocity.z = 0.0f;
            m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
            m_onFloor = 1;
            AttemptUpdate(0.0f);
            return;
        }
        toggle = true;
    } else {
        if (m_flag396_01) {
            m_tm.BuildRotZ(m_yaw);
            m_tm.SetPos(m_scriptPosition);
        }
        const CMatrix& eye = m_cameraTM;
        CMatrix tm(m_tm);
        CMatrix view;
        view.Multiply(eye, tm);
        m_camera.SetTMLocalToWorld(view);
        float fov = 0.017453292f * m_fov;
        m_camera.SetPerspective(fov, fov * CCamera::ASPECT_4x3);
        m_camera.AttemptUpdate(1.0f);
        CPlayerWeaponObject* weapon = CurrentPlayerWeapon();
        if (!m_weaponHidden && weapon)
            weapon->UpdateWeaponTransforms();
    }
    ConstrainVelocity();
    m_position = CVector3(m_tm.GetPos());
    m_crouchHeight = m_localCapsule.m_line.GetEnd().z;
    if (m_mountedWeapon) {
        m_mountedWeapon->Update(m_delta, !m_usingMountedWeapon);
        if (m_mountedWeapon->fired) {
            if (m_mountedWeapon != m_lastWeapon) {
                CParticleSystem* flash = CParticleSystem::Create(0x2c0c51fb);
                if (flash) {
                    CMatrix matrix;
                    g_pStaticObjectMuzzleFlashPlayer->GetTMLocalToWorld(matrix);
                    flash->SetLocalToWorld(matrix);
                }
            }
            g_Shell.Set_shotsFired(1, false);
            if (m_throwHelmet) {
                EjectCasing();
            }
        }
    }
}
