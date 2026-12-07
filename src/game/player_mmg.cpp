// A fragment of player.cpp (0x8009dab4): CPlayerObject::SetUsingMountedMachineGun.
// Mounting (when not already on or mounting a gun): the gun object is kept;
// a hierarchical gun is searched (up to 20 sub-objects) for the sub-object
// whose mesh has the pivot node (CRC 0x48c00881), which becomes the gun,
// with the base flagged attached and the sub-object turning, and the mount
// matrix's second row kept (+1760). From the gun's trigger core: the two
// turn limits (degrees to radians), the weapon (the core's own one with a
// turn rate of byte +112 / 20, else one of two by the weapon CRC), a clip
// size override (kept to restore), then the mount/pivot/muzzle node
// matrices by CRC; the player's transform is saved (relative to a
// hierarchical base), the gun's collision id saved and set to 22, the
// weapon's reload finished when the gun changed, and the closest gun
// trigger looked up (radius 10): when it belongs to this gun it is marked
// used (script event 218 with 1), or event 168 is sent when it is taken.
// Dismounting: the trigger is released (event 218 with 0), the weapon
// stops shooting, the current hand weapon is flagged, and (unless still
// mounting) the player stands at the saved position (plus 0.01 up; for a
// hierarchical gun relative to the base): yaw from the transform, pitch
// clamped to +-1.45, pushed out of contacts by 3 * CONTACT_EPSILON, camera
// at the standing offset; the gun gets its collision id and transform
// back (a hierarchical gun its identity rotation and flags), the clip size
// is restored, the state set to 1 and both mount bits cleared (twice, as
// compiled), with script event 23 for the core's own weapon. The class,
// functions and globals are named by the symbols (CAMERA_STAND_OFFSET and
// g_CameraOffset are file-local in the original and declared extern
// here); the members, the views, the virtual slot names, the core layout
// and the event meanings are inferred. The two stand-up blocks are written
// out as compiled. The rest of the file is in other units.


template <class T> T MathFunClamp(T, T, T);

extern const float CONTACT_EPSILON;

#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CQuaternion.h"


extern CVector3 g_CameraOffset;
extern CVector3 CAMERA_STAND_OFFSET;

#include "game/StaticMeshFile.h"

#include "game/CStaticMesh.h"
#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned int flags;
    MOH_core_Struct* core;
    class BSObject* bsObject;
};

struct MGTriggerObjectView {
    TriggerObject_struct* waypoint;
    TriggerObject_struct* mechanic;
    unsigned char unknown08[4];
};

extern MGTriggerObjectView g_pMGTriggerObject[32];

class ISceneNode;
int SearchForClosestMachineGun(ISceneNode*, float);
bool IsMGUsed(TriggerObject_struct*);
void MarkMGAsUsed(TriggerObject_struct*, bool);

class BSObject {
public:
    unsigned char unknown00[8];
    TriggerObject_struct* m_trigger;
};

void BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

class CHierObject;

#include "game/CStaticObject.h"
class CHierObject : public CStaticObject {
public:
    CHierObject* GetSubObject(int);
    void SetRotation(CQuaternion&);

    unsigned char unknown280[776];
    unsigned char m_attached : 1;
    unsigned char m_turning : 1;
    unsigned char m_flags588 : 6;
    unsigned char unknown589[103];
    CMatrix m_mountMatrix;
};

#include "game/CPlayerWeaponObject.h"

#include "game/WeaponProperties.h"

#include "game/CWeapon.h"




#include "game/CPlayerObject.h"


void CPlayerObject::SetUsingMountedMachineGun(bool use, CStaticObject* mg) {
    if (use && !m_usingMountedWeapon && !m_mountingMG) {
        m_weaponNode = mg;
        m_mgIsHier = mg->AsHierObject() != 0;
        if (m_mgIsHier) {
            CHierObject* hier = mg->AsHierObject();
            CHierObject* sub = 0;
            bool found = false;
            for (int i = 0; i < 20 && !found; i++) {
                sub = hier->GetSubObject(i);
                if (sub) {
                    StaticMesh* data = sub->m_mesh->m_mesh;
                    MSHAttachNode* node = data->attachNodes;
                    int count = data->attachNodeCount;
                    for (int j = 0; j < count; j++, node++) {
                        if (node->m_crc == 0x48c00881) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            m_weaponNode = sub;
            m_mgObject = hier;
            m_mgObject->m_attached = 1;
            sub->m_turning = 1;
            CMatrix mount;
            mount = sub->m_mountMatrix;
            m_mgDirection = mount.GetFront();
        } else {
            m_mgObject = 0;
        }
        CStaticMesh* mesh = m_weaponNode->m_mesh;
        BSObject* script = m_weaponNode->GetScriptObject();
        MOH_mechanicGun_Struct* record = (MOH_mechanicGun_Struct*)script->m_trigger->core;
        m_mgPitchLimit = 3.1415927f * (float)record->core.field3c / 180.0f;
        m_mgYawLimit = 3.1415927f * (float)record->core.field3a / 180.0f;
        m_flag397_02 = 0;
        if ((record->core.flags >> 1) & 1) {
            m_mountedWeapon = m_lastWeapon;
            m_mgHasWeapon = 1;
            m_turnScale = (float)record->turnRate / 20.0f;
        } else {
            m_mgHasWeapon = 0;
            m_turnScale = 1.0f;
            if (record->core.crc == 0xf6798fe8)
                m_mountedWeapon = m_mgWeaponB;
            else
                m_mountedWeapon = m_mgWeaponA;
        }
        m_savedClipSize = m_mountedWeapon->m_properties->fireDelay;
        int clip = record->clipSize;
        if (clip > 1)
            m_mountedWeapon->m_properties->fireDelay = clip;
        m_mountingMG = 1;
        StaticMesh* data = mesh->m_mesh;
        int count = data->attachNodeCount;
        MSHAttachNode* node = data->attachNodes;
        m_throwHelmet = false;
        for (int i = 0; i < count; i++, node++) {
            unsigned int crc = node->m_crc;
            if (crc == 0xe6e804d5) {
                m_flashMatrix = node->m_matrix;
            } else if (crc == 0x48c00881) {
                m_mountMatrix = node->m_matrix;
            } else if (crc == 0x11bc0f1f) {
                m_handMatrix = node->m_matrix;
                m_throwHelmet = true;
            }
        }
        m_collisionId = (EClsnId)21;
        if (!m_mgIsHier) {
            m_mgCollisionId = m_weaponNode->GetCollisionId();
            m_weaponNode->SetCollisionId((EClsnId)22);
            m_mgSaved = m_tm;
        } else {
            CVector3 offset;
            m_mgObject->GetPosition(offset);
            offset -= m_tm.GetPos();
            m_mgSaved = m_tm;
            m_mgSaved.SetPos(offset);
            m_mgCollisionId = m_mgObject->GetCollisionId();
            m_mgObject->SetCollisionId((EClsnId)22);
        }
        if (m_lastMG != m_weaponNode) {
            m_mountedWeapon->DoneReloading();
            m_mountedWeapon->m_fireTimer = 0.0f;
        }
        m_lastMG = m_weaponNode;
        m_mgIndex = SearchForClosestMachineGun((ISceneNode*)this, 10.0f);
        if (m_mgIndex >= 0) {
            if (g_pMGTriggerObject[m_mgIndex].mechanic == script->m_trigger) {
                if (IsMGUsed(g_pMGTriggerObject[m_mgIndex].waypoint)) {
                    m_mgIndex = -1;
                    BSObjectTriggerEvent(m_script, 168, 0, 0, true);
                } else {
                    if (g_pMGTriggerObject[m_mgIndex].waypoint->bsObject)
                        BSObjectTriggerEvent(g_pMGTriggerObject[m_mgIndex].waypoint->bsObject, 218, (void*)1, 0, true);
                    MarkMGAsUsed(g_pMGTriggerObject[m_mgIndex].waypoint, true);
                }
            } else {
                m_mgIndex = -1;
            }
        }
    } else if (!use && (m_usingMountedWeapon || m_mountingMG)) {
        if (m_mgIndex >= 0) {
            MarkMGAsUsed(g_pMGTriggerObject[m_mgIndex].waypoint, false);
            if (g_pMGTriggerObject[m_mgIndex].waypoint->bsObject)
                BSObjectTriggerEvent(g_pMGTriggerObject[m_mgIndex].waypoint->bsObject, 218, 0, 0, true);
            m_mgIndex = -1;
        }
        m_throwHelmet = false;
        m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (m_currentWeapon >= 0)
            m_weapons[m_currentWeapon]->m_drawEnabled = 1;
        if (!m_mgIsHier) {
            if (!m_mountingMG) {
                CVector3 position(0.0f, 0.0f, 0.01f);
                position += m_mgSaved.GetPos();
                float roll;
                m_tm.ToEulerXYZ(m_pitch, roll, m_yaw);
                m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
                m_tm.BuildRotZ(m_yaw);
                m_tm.SetPos(position);
                CVector3 push(0.0f, 0.0f, 0.0f);
                for (CClsnInfo* it = m_collisions.m_data; it != m_collisions.m_data + m_collisions.m_size; it++)
                    push += it->m_normal;
                push.Normalize();
                push *= 3.0f * CONTACT_EPSILON;
                push += m_tm.GetPos();
                m_tm.SetPos(push);
                CMatrix camera;
                g_CameraOffset = CAMERA_STAND_OFFSET;
                m_cameraTM.BuildTrans(g_CameraOffset);
                m_cameraTM.RotateX(m_pitch);
                camera.Multiply(m_cameraTM, m_tm);
                m_camera.SetTMLocalToWorld(camera);
                m_camera.AttemptUpdate(1.0f);
            }
            m_weaponNode->SetCollisionId((EClsnId)m_mgCollisionId);
            CMatrix tm;
            MOH_core_Struct* core = m_weaponNode->GetScriptObject()->m_trigger->core;
            core->rotation.GetMatrix(tm);
            CVector3 position(core->position[0], core->position[1], core->position[2]);
            tm.SetPos(position);
            m_weaponNode->SetTMLocalToWorld(tm);
        } else {
            if (!m_mountingMG) {
                CVector3 position;
                m_mgObject->GetPosition(position);
                position -= m_mgSaved.GetPos();
                position += CVector3(0.0f, 0.0f, 0.01f);
                float roll;
                m_tm.ToEulerXYZ(m_pitch, roll, m_yaw);
                m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
                m_tm.BuildRotZ(m_yaw);
                m_tm.SetPos(position);
                CVector3 push(0.0f, 0.0f, 0.0f);
                for (CClsnInfo* it = m_collisions.m_data; it != m_collisions.m_data + m_collisions.m_size; it++)
                    push += it->m_normal;
                push.Normalize();
                push *= 3.0f * CONTACT_EPSILON;
                push += m_tm.GetPos();
                m_tm.SetPos(push);
                CMatrix camera;
                g_CameraOffset = CAMERA_STAND_OFFSET;
                m_cameraTM.BuildTrans(g_CameraOffset);
                m_cameraTM.RotateX(m_pitch);
                camera.Multiply(m_cameraTM, m_tm);
                m_camera.SetTMLocalToWorld(camera);
                m_camera.AttemptUpdate(1.0f);
            }
            m_mgObject->SetCollisionId((EClsnId)m_mgCollisionId);
            m_mgObject->m_attached = 0;
            CHierObject* hier = m_weaponNode->AsHierObject();
            hier->m_turning = 0;
            CQuaternion rotation;
            rotation.Set(0.0f, 0.0f, 0.0f, 1.0f);
            hier->SetRotation(rotation);
        }
        m_mountedWeapon->m_properties->fireDelay = m_savedClipSize;
        m_collisionId = (EClsnId)1;
        m_mgYaw = 0.0f;
        m_mgPitch = 0.0f;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        if (m_mountedWeapon == m_lastWeapon)
            BSObjectTriggerEvent(m_script, 23, 0, 0, true);
    }
}
