// player_weapon_object.cpp: CPlayerWeaponObject, the first-person weapon model.
// Init keeps the player, resets the matrices and flags, creates the weapon of
// the given type and adds the object to the scene; Shutdown undoes it.
// UpdateWeaponTransforms places the model from the player's world and camera
// matrices, its own offset and rotations and the player's peek and duck angles,
// gives the weapon the camera's position and forward vector and, for the weapon
// types with a muzzle flash, finds the skeleton's "Fire" bone (the first bone
// when there is none) and the flash's place in front of the camera.
// BeginUpdate reports a change of the weapon's reserve to the dump collisions
// (single player), then updates the animation, the transforms and the weapon,
// and starts the flash particles at the "Fire" bone with a random angle.
// Draw projects the muzzle-flash sprite through the camera, sets up the weapon's
// own perspective matrix (its near plane scaled by g_fNearMultiplier) and draws
// the skinned model, unless the scope view hides it.
// CreateEjectedShell throws a spent casing of the given type from the "Casing"
// bone (else "Fire"; neither: nothing) with a random velocity per casing type,
// turned by the weapon's matrix, plus half the owner's velocity, and a random
// spin. AddAmo adds to the reserve and enables the pickup collisions of the
// weapon's type while it can take more. IsSelectable: types 33 and 34 while they
// have ammunition, otherwise the selectable flag.
//
// Compiled with deferred inlining and RTTI on, so the image holds the functions
// in the reverse of this order. IsVisible is the class's key function. The
// classes, functions, g_Cam2clip and g_fNearMultiplier are named by the symbols.
// Inferred: the viewport, and configuration views, the inline
// helpers and the members (CPlayerWeaponObject.h). A few calls go through
// ISceneNode* because the original calls ISceneNode's own weak copies there.
extern "C" {
double tan(double);
char* strcpy(char*, const char*);
int stricmp(const char*, const char*);
}

struct BSObject;
struct TriggerObject_struct;
class CBullet;
class CCollision;
class CDrawContext;
class CLight;
class CTexture;

enum EDumpType {};

#include "game/CVector3.h"
#include "game/CVector4.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/LevelFileContents.h"
#include "game/CharSkel.h"
#include "game/_spritepolyvert.h"
#include "game/ISceneNode.h"
#include "game/CDrawContext.h"
#include "game/CSprite.h"
#include "game/CScreen.h"
#include "game/CCamera.h"
#include "game/CRenderBin.h"
#include "game/CParticleSystem.h"
#include "game/CTexturePack.h"
#include "game/CThrownObject.h"
#include "game/CAnimObject.h"
#include "game/CAnimObjectFactory.h"
#include "game/WeaponProperties.h"
#include "game/CWeapon.h"
#include "game/CWeaponFactory.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CScene.h"
#include "game/Cheats.h"

struct ViewportView {
    float scaleX;
    float scaleY;
    float offsetX;
    unsigned char unknown0c[4];
    float width;
    float height;
};

struct ConfigView {
    unsigned char unknown00[3];
    bool m_noWeapon;
    unsigned char unknown04;
    bool m_noWeapon2;
    unsigned char unknown06[14];
};

void* TLT_LoadFromRepository(const char*, int*, bool*);
CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);
void EnableDumpCollisionsByType(EDumpType, int, bool);
float MathFunRandomReal(float, float);
void MathFunRotateAboutY(float*, float*, float);

extern bool g_bInMultiplayerMode;
extern int g_NumPlayers;
extern int g_pStaticObjectMuzzleFlashPlayer;
extern ConfigView g_config;
extern CScreenFieldMode g_screen;
extern ViewportView g_viewport;
extern CScene g_scene;
extern const float DEFAULT_FOV;

// The weapon's near plane, as a factor of the camera's.
static float g_fNearMultiplier = 0.05f;
static CMatrix g_Cam2clip;

CPlayerWeaponObject::CPlayerWeaponObject() {
    m_prev = 0;
    m_next = 0;
    m_freeNext = 0;
    m_weapon = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_script = 0;
    m_scopeSprite = 0;
    m_crosshair = 0;
    m_unknown30f4 = 0;
    m_collisionId = -1;
}

CPlayerWeaponObject::~CPlayerWeaponObject() {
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

void CPlayerWeaponObject::Shutdown() {
    if (m_weapon)
        g_WeaponFactory.DestroyWeapon(m_weapon);
    g_scene.Remove(*this);
}

// The matrix of the bone called `name`, else of the first bone.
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

void CPlayerWeaponObject::UpdateWeaponTransforms() {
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

void CPlayerWeaponObject::AttemptUpdate(float) {
}

void CPlayerWeaponObject::CommitUpdate() {
}

void CPlayerWeaponObject::Draw(CDrawContext& context) {
    if (context.m_viewport != m_player->m_viewport)
        return;
    if (m_state > 0) {
        m_state--;
        return;
    }
    if (g_bInMultiplayerMode && m_sleeveTexture)
        m_skinned.BindSleeveTexture(m_sleeveTexture);
    if (g_config.m_noWeapon || g_config.m_noWeapon2)
        return;
    float far; float near; float aspect;
    CMatrix saved;
    CMatrix proj;
    const CMatrix* viewToScreen = context.m_cameraToClip;
    saved = context.m_worldToClip;
    g_Cam2clip = *context.m_cameraToClip;
    float fov;
    if (m_player->m_fov > 0.0f)
        fov = m_zoom * (0.017453292f * m_player->m_fov);
    else
        fov = m_zoom * (0.017453292f * DEFAULT_FOV);
    if (m_weapon->GetMuzzleFlashStatus() && !m_player->m_noShells && !g_cheats.m_noMuzzleFlash) {
        float width = g_screen.GetWidth();
        float height = g_screen.GetHeight();
        float x = width * g_viewport.scaleX;
        float y = height * g_viewport.scaleY;
        CVector4 clip;
        g_Cam2clip.Transform(clip, m_flashPosition);
        clip.x /= m_flashPosition.d.v[2];
        clip.y /= m_flashPosition.d.v[2];
        clip.x *= -320.0f;
        clip.y *= 224.0f;
        clip.y = g_NumPlayers == 2 ? 0.5f * clip.y : clip.y;
        x += (4.0f + (320.0f + clip.x)) * g_viewport.width;
        float top = (224.0f + clip.y) * g_viewport.height + y;
        float size = m_flashScale;
        if (g_bInMultiplayerMode)
            size *= 0.5f;
        size = -96.0f * size;
        float neg = -size;
        _spritepolyvert verts[4] = {
            { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
            { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808055 },
        };
        verts[0].x = size;
        verts[0].y = size;
        verts[1].x = neg;
        verts[1].y = size;
        verts[2].x = neg;
        verts[2].y = neg;
        verts[3].x = size;
        verts[3].y = neg;
        _spritepolyvert* v = verts;
        for (int i = 0; i < 4; i++) {
            MathFunRotateAboutY(&v->x, &v->y, m_flashAngle);
            v->x *= g_screen.m_widthScale;
            v->x += x;
            v->y *= g_screen.m_heightScale;
            v->y += top;
            v++;
        }
        m_player->m_muzzleFlash->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
    }
    if (g_NumPlayers != 2) {
        far = context.m_camera->m_far;
        near = context.m_camera->m_near;
        aspect = tan(fov * CCamera::ASPECT_4x3);
        proj.Perspective(tan(fov), aspect, g_fNearMultiplier * near, far);
    } else {
        float far = context.m_camera->m_far;
        float near = context.m_camera->m_near;
        float aspect = tan(CCamera::ASPECT_4x3 * (0.75f * fov));
        proj.Perspective(tan(1.3333334f * fov), aspect, g_fNearMultiplier * near, far);
    }
    context.m_cameraToClip = &proj;
    context.m_worldToClip.Multiply(*context.m_worldToCamera, *context.m_cameraToClip);
    context.m_localToWorld = &m_tm;
    m_skinned.UpdateSkeletonMatrices(m_matrices, 0, 0);
    CVector3 scale = context.m_scale;
    bool draw = true;
    context.m_scale.Set(m_scale.d.v[0], m_scale.d.v[1], m_scale.d.v[2]);
    if (m_player->m_aiming) {
        int mode;
        if (g_cheats.m_zoomCheat)
            mode = 3;
        else
            mode = m_zoomType;
        if (mode == 3) {
            if (!m_weapon->reloading || (unsigned int)m_weapon->m_reserve == 0)
                draw = false;
        } else if (m_scopeSprite) {
            if (!m_weapon->reloading || (unsigned int)m_weapon->m_reserve == 0)
                draw = false;
        }
    }
    if (!g_scene.GetPlayer(0)->m_ui.m_letterBox && draw)
        m_skinned.Draw(context);
    context.m_cameraToClip = viewToScreen;
    context.m_worldToClip = saved;
    context.m_scale = scale;
}

bool CPlayerWeaponObject::IsSelectable() const {
    int type = m_weapon->m_type;
    if (type == 33 || type == 34)
        return m_weapon->m_loaded + m_weapon->m_reserve != 0;
    return m_selectable;
}

void CPlayerWeaponObject::Shoot(EWeaponShootType type, int count) {
    m_weapon->Shoot(type, count, -1.0f);
}

void CPlayerWeaponObject::DoneReloading() {
    m_weapon->DoneReloading();
}

inline void EnablePickupCollisions(bool enable, int type) {
    EnableDumpCollisionsByType((EDumpType)1, type, enable);
}

void CPlayerWeaponObject::AddAmo(int count) {
    m_weapon->AddAmo(count);
    EnablePickupCollisions(m_weapon->CanAddAmo(), m_weapon->GetType());
}

bool CPlayerWeaponObject::IsDrawEnabled() const {
    bool enabled = false;
    if (m_drawEnabled && !m_player->m_weaponHidden)
        enabled = true;
    return enabled;
}

void CPlayerWeaponObject::CreateEjectedShell(int type) {
    CharSkel_t* skeleton = GetSkeleton();
    CThrownObject* shell = CreateSpecialThrownObject(0, type, -1);
    if (!shell)
        return;
    unsigned int node;
    for (node = 0; node < skeleton->bonecount; node++) {
        if (stricmp(skeleton->bones[node].name, "Casing") == 0)
            break;
    }
    if (node == skeleton->bonecount) {
        for (node = 0; node < skeleton->bonecount; node++) {
            if (stricmp(skeleton->bones[node].name, "Fire") == 0)
                break;
        }
        if (node == skeleton->bonecount)
            return;
    }
    CMatrix local(*skeleton->bones[node].matrix);
    CMatrix world;
    world.BuildScale(CVector3(m_scale.d.v[0], m_scale.d.v[1], m_scale.d.v[2]));
    world.Multiply(world, local);
    world.Multiply(world, m_matrices[skeleton->bones[m_attachNode].boneIndex]);
    CVector3 position;
    CVector3 point;
    m_tm.TransformPoint(point, world.pos);
    position = point;
    float vx;
    float vy;
    float vz;
    float rx;
    float ry;
    float rz;
    switch (type) {
    case (int)0xf2c8fb78:
        vx = 0.016683351f * MathFunRandomReal(-2.0f, 0.0f);
        vy = 0.016683351f * MathFunRandomReal(2.0f, 4.0f);
        vz = 0.016683351f * MathFunRandomReal(2.0f, 3.0f);
        rx = MathFunRandomReal(-0.5f, 0.5f);
        ry = MathFunRandomReal(-0.5f, 0.5f);
        rz = MathFunRandomReal(-0.5f, 0.5f);
        break;
    case (int)0xb2134d62:
        vx = 0.016683351f * MathFunRandomReal(0.5f, 1.0f);
        vy = 0.016683351f * MathFunRandomReal(0.0f, 1.0f);
        vz = 0.016683351f * MathFunRandomReal(3.5f, 4.5f);
        rx = MathFunRandomReal(-0.1f, 0.1f);
        ry = MathFunRandomReal(-0.1f, 0.1f);
        rz = MathFunRandomReal(-0.1f, 0.1f);
        break;
    default:
        vx = 0.016683351f * MathFunRandomReal(2.0f, 2.5f);
        vy = 0.016683351f * MathFunRandomReal(0.0f, 0.5f);
        vz = 0.016683351f * MathFunRandomReal(1.0f, 2.0f);
        rx = MathFunRandomReal(-0.5f, 0.5f);
        ry = MathFunRandomReal(-0.5f, 0.5f);
        rz = MathFunRandomReal(-0.5f, 0.5f);
        break;
    }
    CVector3 velocity(vx, vy, vz);
    m_tm.TransformVector(velocity, velocity);
    shell->SetPosition(position);
    CVector3 scaled;
    scaled.Scale(m_player->GetWorldLinearVelocity(), 0.5f);
    velocity += scaled;
    shell->SetCollisionId((EClsnId)-1);
    shell->SetVelocity(velocity);
    CMatrix spin(m_tm);
    spin.RotateX(rx);
    spin.RotateY(ry);
    spin.RotateZ(rz);
    shell->m_orientation.SetFromMatrix(spin);
    shell->BeginUpdate(1.0f);
}

void CPlayerWeaponObject::SetWeaponName(const char* name) {
    if (name)
        strcpy(m_weaponName, name);
    else
        m_weaponName[0] = 0;
}

void SetMuzzleStatusForPlayer(bool) {
    CWeapon* weapon = g_scene.GetPlayer(0)->GetCurrentWeapon();
    weapon->muzzleFlash = true;
}

void CPlayerWeaponObject::InitClass() {
}

void CPlayerWeaponObject::Destroy() {
    g_AnimObjFactory.ReleaseObject((CAnimObject*)this);
}

void CPlayerWeaponObject::SetSleeveTexture(char* name) {
    bool loaded = false;
    LevelFileContentsStruct_* contents = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    CTexturePack* pack = (CTexturePack*)TLT_LoadFromRepository(TLT_RESOURCE_DATA(TLTLevelResource, contents)->texturePack.value, 0, &loaded);
    m_sleeveTexture = pack->FindTexture(name);
}

bool CPlayerWeaponObject::IsVisible(CDrawContext&) const {
    return ((const CAnimObject*)this)->IsDrawEnabled();
}

__declspec(weak) BSObject* CPlayerWeaponObject::GetScriptObject() const {
    return 0;
}

__declspec(weak) CPlayerWeaponObject* CPlayerWeaponObject::AsPlayerWeaponObject() {
    return this;
}

__declspec(weak) const CPlayerWeaponObject* CPlayerWeaponObject::AsPlayerWeaponObject() const {
    return this;
}

__declspec(weak) void CPlayerWeaponObject::Init() {
    // The CAnimObject base is at the start of the object.
    CAnimObject::Init();
}

