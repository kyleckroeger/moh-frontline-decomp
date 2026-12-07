// A fragment of player_weapon_object.cpp; the file name is this project's. CPlayerWeaponObject, the functions at the start of the file: initialisation,
// identity casts, visibility (the draw-enabled virtual), the sleeve texture
// from the level's texture pack, destruction through the animated-object
// factory, the player's muzzle flag and the weapon name. The classes are the
// shared headers (CPlayerWeaponObject.h on CAnimObject.h). IsVisible is the
// class's key function, so this fragment emits __vt__19CPlayerWeaponObject and
// the RTTI records before it (compiled with RTTI on, as the original file was:
// its table points at __RTTI__19CPlayerWeaponObject); the file's .data and
// .sdata start here, with g_fNearMultiplier. CreateEjectedShell, the
// last of them, throws a spent casing of the given type from the weapon's
// "Casing" node (else its "Fire" node; neither: nothing): the casing starts
// at the node's world position (the node's matrix scaled by the weapon's
// scale and placed by its bone, through the weapon's matrix) with a random
// velocity per casing type (two type CRCs and a default; in units per frame,
// times 0.016683) turned by the weapon's matrix plus half the owner's
// velocity, and a random spin applied to the weapon's orientation; it is then
// started. The skeleton, casing and owner views and the node search are
// inferred; the constants and node names are .sdata2 pool entries. The rest
// of the file is not reconstructed.
#include "game/LevelFileContents.h"
extern "C" char* strcpy(char*, const char*);
extern "C" int stricmp(const char*, const char*);

float MathFunRandomReal(float, float);


#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CQuaternion.h"


// The file's first .sdata object (player_weapon_draw reads it: the near-plane factor of the weapon's projection).
// Placed here, the file's first fragment, so this unit's .sdata starts where the file's does (decision (ar)).
static float g_fNearMultiplier = 0.05f;

struct TriggerObject_struct;

class CThrownObject {
public:
    virtual void vf008();
    virtual void vf00c();
    virtual void vf010();
    virtual void BeginUpdate(float);
    virtual void vf018();
    virtual void vf01c();
    virtual void vf020();
    virtual void vf024();
    virtual void vf028();
    virtual void vf02c();
    virtual void vf030();
    virtual void vf034();
    virtual void vf038();
    virtual void vf03c();
    virtual void vf040();
    virtual void vf044();
    virtual void vf048();
    virtual void vf04c();
    virtual void vf050();
    virtual void vf054();
    virtual void vf058();
    virtual void SetCollisionId(int);
    virtual void vf060();
    virtual void vf064();
    virtual void vf068();
    virtual void vf06c();
    virtual void vf070();
    virtual void vf074();
    virtual void vf078();
    virtual void vf07c();
    virtual void vf080();
    virtual void vf084();
    virtual void vf088();
    virtual void vf08c();
    virtual void vf090();
    virtual void vf094();
    virtual void vf098();
    virtual void vf09c();
    virtual void vf0a0();
    virtual void vf0a4();
    virtual void vf0a8();
    virtual void vf0ac();
    virtual void vf0b0();
    virtual void vf0b4();
    virtual void vf0b8();
    virtual void vf0bc();
    virtual void vf0c0();
    virtual void vf0c4();
    virtual void vf0c8();
    virtual void vf0cc();
    virtual void vf0d0();
    virtual void vf0d4();
    virtual void vf0d8();
    virtual void vf0dc();
    virtual void vf0e0();
    virtual void vf0e4();
    virtual void vf0e8();
    virtual void vf0ec();
    virtual void vf0f0();
    virtual void vf0f4();
    virtual void vf0f8();
    virtual void vf0fc();
    virtual void vf100();
    virtual void vf104();
    virtual void SetPosition(CVector3);
    void SetVelocity(CVector3&);

    unsigned char unknown004[692];
    CQuaternion m_rotation;
};

CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);

#include "game/CharSkel.h"


class CDrawContext;
class CCollision;
class CMatrix;
class CVector3;
class CTexture;
void* TLT_LoadFromRepository(const char*, int*, bool*);

#include "game/CTexturePack.h"

class CWeaponFlagsView {
public:
    unsigned char unknown000[704];
    unsigned char flag0 : 1;
    unsigned char flag1 : 1;
    unsigned char flag2 : 1;
    unsigned char flag3 : 1;
    unsigned char flag4 : 1;
    unsigned char muzzle : 1;
    unsigned char flag6 : 1;
    unsigned char flag7 : 1;
};

#include "game/CPlayerObject.h"


#include "game/CScene.h"


extern CScene g_scene;

struct BSObject;

#include "game/CAnimObject.h"
#include "game/CPlayerWeaponObject.h"


class CAnimObjectFactory {
public:
    void ReleaseObject(CAnimObject*);

    unsigned char data[16];
};

extern CAnimObjectFactory g_AnimObjFactory;


__declspec(weak) void CPlayerWeaponObject::Init() {
    // The CAnimObject base is at the start of the object.
    CAnimObject::Init();
}

__declspec(weak) const CPlayerWeaponObject* CPlayerWeaponObject::AsPlayerWeaponObject() const {
    return this;
}

__declspec(weak) CPlayerWeaponObject* CPlayerWeaponObject::AsPlayerWeaponObject() {
    return this;
}

__declspec(weak) BSObject* CPlayerWeaponObject::GetScriptObject() const {
    return 0;
}

bool CPlayerWeaponObject::IsVisible(CDrawContext&) const {
    return ((const CAnimObject*)this)->IsDrawEnabled();
}

void CPlayerWeaponObject::SetSleeveTexture(char* name) {
    bool loaded = false;
    LevelFileContentsStruct_* contents = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    CTexturePack* pack = (CTexturePack*)TLT_LoadFromRepository(TLT_RESOURCE_DATA(TLTLevelResource, contents)->texturePack.value, 0, &loaded);
    m_sleeveTexture = pack->FindTexture(name);
}

void CPlayerWeaponObject::Destroy() {
    g_AnimObjFactory.ReleaseObject((CAnimObject*)this);
}

void CPlayerWeaponObject::InitClass() {
}

void SetMuzzleStatusForPlayer(bool) {
    CWeaponFlagsView* weapon = (CWeaponFlagsView*)(g_scene.GetPlayer(0)->GetCurrentWeapon());
    weapon->muzzle = true;
}

void CPlayerWeaponObject::SetWeaponName(const char* name) {
    if (name)
        strcpy(m_weaponName, name);
    else
        m_weaponName[0] = 0;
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
    world.BuildScale(CVector3(m_scale.x, m_scale.y, m_scale.z));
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
    shell->SetCollisionId(-1);
    shell->SetVelocity(velocity);
    CMatrix spin(m_tm);
    spin.RotateX(rx);
    spin.RotateY(ry);
    spin.RotateZ(rz);
    shell->m_rotation.SetFromMatrix(spin);
    shell->BeginUpdate(1.0f);
}
