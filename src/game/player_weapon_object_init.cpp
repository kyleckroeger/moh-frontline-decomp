// A fragment of player_weapon_object.cpp (0x800a8638):
// CPlayerWeaponObject::BeginUpdate reports a change of the weapon's reserve
// (+644) outside multiplayer (dump collisions of type 1 for the weapon type,
// with whether the reserve is below the properties' value at +18, compared as
// unsigned words), and while the flag bit 0x40 of +12754 is set updates the
// animation and, unless the player's bit 0x80 of +919 is set, the weapon
// transforms and the weapon; with a muzzle flash (and the player's bit 0x40
// of +918 clear) it picks a random flash angle up to 6.28 * dt and, when the
// muzzle-flash object is set, spawns the flash effect (+12704, else
// 0x67d7fa88; not in multiplayer) at the fire attach matrix scaled by +12696,
// rotated by the angle, through the bone, the scale at +12568 and the matrix
// at +9024. The mesh pointer kept in a local between the two matrix
// constructions is inferred from the load order.
// CPlayerWeaponObject::UpdateWeaponTransforms takes the player's world
// transform into the matrix at +9024, applies the player's matrix at +192,
// then a local transform (the offset at +12536 raised by 1 in y, the
// rotations at +12552 with the player's angles at +1100 and +1104 added to x
// and z), copies a player flag bit (bit 3 of +916), gives the weapon the
// camera's (+2000) position and forward vector, and for the weapon types with
// a muzzle flash sets a flag bit and the muzzle-flash static object and finds
// the mesh's (+3300) "Fire" attach point (the first one when none is named
// so), keeping its index (+12712) and copying its matrix (+12608); with the
// flag set the attach point's position is built from the scale at +12568,
// the attach matrix, the bone's matrix, the matrix at +9024 and the camera's
// matrix at +128, and stored at +12584. The jump from the switch to the
// search after the default case and the inline search helper (which keeps
// the mesh pointer it searched) are inferred from the code layout.
// CPlayerWeaponObject::Shutdown destroys its weapon (+12516) through the
// weapon factory and removes the object from the scene; Init clears +12760,
// keeps the player (+12512), resets the matrix at +9024, four flag bits of
// +12754 and +12756 (-1) and the 80 matrices from +3904, creates the weapon
// of the given type for the player, marks +9298, adds the object to the
// scene and clears +12532, the vector at +12584 and +12720. The classes and
// functions are named by the symbols; the class is CPlayerWeaponObject.h's,
// and the attach points are the skeleton's named bones (CharSkel.h), searched
// by an inferred inline helper. The rest of the file is in other units.
#include "game/CWeapon.h"




#include "game/CVector3.h"


#include "game/CMatrix.h"


class CCollision;
class CDrawContext;
class CBullet;
class CLight;

#include "game/ISceneNode.h"


#include "game/CPlayerObject.h"




#include "game/WeaponProperties.h"



extern "C" int stricmp(const char*, const char*);

#include "game/CharSkel.h"

// inferred inline helper (the attach point named `name` among the skeleton's bones, else the first)
static inline CMatrix* FindAttachPoint(CharSkel_t* skeleton, const char* name, unsigned long& index) {
    unsigned long i;
    for (i = 0; i < skeleton->bonecount; i++) {
        if (stricmp(skeleton->bones[i].name, name) == 0)
            break;
    }
    if (i == skeleton->bonecount)
        i = 0;
    index = i;
    return skeleton->bones[i].matrix;
}

extern int g_pStaticObjectMuzzleFlashPlayer;

#include "game/CWeaponFactory.h"

#include "game/CScene.h"


#include "game/CRenderBin.h"


#include "game/CParticleSystem.h"


enum EDumpType {};
void EnableDumpCollisionsByType(EDumpType, int, bool);
float MathFunRandomReal(float, float);

extern bool g_bInMultiplayerMode;
extern CScene g_scene;

#include "game/CPlayerWeaponObject.h"


void CPlayerWeaponObject::BeginUpdate(float dt) {
    if (m_weapon && !g_bInMultiplayerMode) {
        short reserve = m_weapon->m_reserve;
        if (reserve != m_unknown31d4) {
            EnableDumpCollisionsByType((EDumpType)1, m_weapon->m_type, (unsigned int)reserve < (unsigned int)m_weapon->m_properties->maxReserve);
            m_unknown31d4 = reserve;
        }
    }
    if (m_drawEnabled) {
        UpdateAnimation(dt);
        if (!m_player->m_weaponHidden) {
            UpdateWeaponTransforms();
            m_weapon->Update(dt, false);
            if (m_weapon->GetMuzzleFlashStatus() && !m_player->m_noShells) {
                m_flashAngle = 0.0f;
                m_flashAngle = MathFunRandomReal(0.0f, 6.28f * dt);
                float scale = m_flashScale;
                if (m_unknown30f4) {
                    CMatrix world;
                    CharSkel_t* mesh = GetSkeleton();
                    CMatrix scaling;
                    scaling.BuildScale(scale);
                    CMatrix rotation(m_fireMatrix);
                    rotation.RotateY(m_flashAngle);
                    rotation.Multiply(scaling, rotation);
                    world.Multiply(rotation, m_matrices[mesh->bones[m_attachNode].boneIndex]);
                    scaling.BuildScale(m_scale);
                    world.Multiply(world, scaling);
                    world.Multiply(world, m_tm);
                    unsigned long effect = 0x67d7fa88;
                    if (m_flashEffect)
                        effect = m_flashEffect;
                    if (!g_bInMultiplayerMode) {
                        CParticleSystem* system = CParticleSystem::Create(effect);
                        if (system)
                            system->SetLocalToWorld(world);
                    }
                }
            }
        }
    }
}

void CPlayerWeaponObject::UpdateWeaponTransforms() {
    // through ISceneNode* (decision (n)), as the camera calls below
    ((ISceneNode*)m_player)->GetTMLocalToWorld(m_tm);
    CMatrix head;
    head = m_player->m_cameraTM;
    m_tm.Multiply(head, m_tm);
    CMatrix local;
    CVector3 offset = m_offset;
    offset.d.v[1] += 1.0f;
    local.BuildTrans(offset);
    local.RotateX(m_rotation[0] + m_player->m_peek);
    local.RotateY(m_rotation[1]);
    local.RotateZ(m_rotation[2] + m_player->m_duck);
    m_tm.Multiply(local, m_tm);
    m_flag0 = m_player->m_aiming;
    CCamera* camera = &m_player->m_camera;
    CVector3 forward;
    CVector3 position;
    // through ISceneNode*: the original emitted ISceneNode's weak copy here (decision (n))
    ((ISceneNode*)camera)->GetForward(forward);
    ((ISceneNode*)camera)->GetPosition(position);
    m_weapon->m_weaponPosition = position;
    m_weapon->m_direction = forward;
    switch (m_weapon->m_type) {
    case 5:
    case 6:
    case 7:
    case 8:
    case 14:
    case 15:
    case 16:
    case 20:
    case 21:
    case 24:
    case 25:
    case 29:
    case 30:
    case 33:
    case 34:
    case 35:
    case 36:
        m_flag3 = 1;
        m_unknown30f4 = g_pStaticObjectMuzzleFlashPlayer;
        break;
    case 37:
    default:
        m_flag3 = 0;
        m_unknown30f4 = 0;
        goto done;
    }
    m_fireMatrix = *FindAttachPoint(m_skinned.m_skeleton, "Fire", m_attachNode);
done:
    if (m_flag3) {
        int bone = GetSkeleton()->bones[m_attachNode].boneIndex;
        CMatrix matrix;
        matrix.BuildScale(CVector3(m_scale.d.v[0], m_scale.d.v[1], m_scale.d.v[2]));
        matrix.Multiply(matrix, m_fireMatrix);
        matrix.Multiply(matrix, m_matrices[bone]);
        matrix.Multiply(matrix, m_tm);
        matrix.Multiply(matrix, camera->m_worldToCamera);
        m_flashPosition = matrix.GetPos();
    }
}

void CPlayerWeaponObject::Shutdown() {
    if (m_weapon)
        g_WeaponFactory.DestroyWeapon(m_weapon);
    g_scene.Remove(*this);
}

void CPlayerWeaponObject::Init(EWeaponTypes type, int index, CPlayerObject* player) {
    m_sleeveTexture = 0;
    m_player = player;
    m_tm.Ident();
    m_flag0 = 0;
    m_drawEnabled = 0;
    m_selectable = 0;
    m_flag3 = 0;
    m_unknown31d4 = -1;
    for (int i = 0; i < 80; i++)
        m_matrices[i].Ident();
    m_weapon = g_WeaponFactory.CreateWeapon(type, player, index);
    m_singleAnimEndsEvent = true;
    g_scene.Add(*this);
    m_unknown30f4 = 0;
    m_flashPosition = CVector3(0.0f, 0.0f, 0.0f);
    m_state = 0;
}
