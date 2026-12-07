// A fragment of bsbifunc.cpp (0x80026200): the script built-in that fires a
// projectile, then AdjustAim (file-local), which scatters an aim direction: a side vector (the direction crossed with +Z) and an up vector
// (the side crossed with the direction) are normalised, scaled by two random
// values within half the given spread either way, added to the direction,
// and the result is normalised again. Then script built-ins that create a
// dump object at the calling node's position and its script trigger's
// rotation (the dump type and flag read from the trigger for trigger types
// 2, 3 and 8; nothing for type 0 or -1) and set whether the current weapon
// of the node's soldier is drawn (a flag bit of the weapon), and make the
// calling player's current weapon stop shooting (a shot of type 1; the
// constants are entries of the file's .sdata2 pool). Each reads its argument
// below the script stack top and pops the built-in's arguments. The file
// name is this project's; the original record is bsbifunc.cpp and the
// built-ins around these are not reconstructed. The functions, classes and
// globals are named by the mangled symbols; ISceneNode is declared with its
// virtual functions in the order of __vt__10ISceneNode (GetTMLocalToWorld at
// +60, GetPosition at +64, GetScriptObject at +96, AsStaticObject at +116,
// AsSoldierObject at +148, GetAIDoodad at +204); the vector view (four
// floats, 8-byte aligned, copied as two doublewords through a union, with
// inferred cross-product, normalisation and arithmetic helpers; the up
// vector is reused for the second cross product), the trigger position view
// (three floats the vector is built from), the matrix view (four vector
// rows, a class-initialising constructor), the quaternion view (built by an
// inline constructor), the trigger, script-object, soldier, weapon, weapon
// properties, static object, skeleton, bone, AI doodad and built-in record
// views are inferred (members at their offsets, names not original).
//
// BIFunc_FireProjectile reads a weapon CRC, an accuracy, a source and a
// target script object and a bone id. The weapon's properties give the
// bullet type, speed (default 5) and whether it is a projectile. The source
// position is the bone's matrix times the source node's world matrix when a
// bone id is given, else the node's position, else the trigger's position;
// the target position is the target node's position (with its AI doodad's
// velocity as a lead, scaled by the flight time) or the trigger's position.
// The aimed direction is scattered by AdjustAim, and the bullet factory
// creates the bullet with collision id 4 and the constant 512.
#include <math.h>

#include "game/CVector3.h"

float MathFunRandomReal(float, float);


#include "game/ISceneNode.h"


#include "game/BPDRecords.h"

struct TriggerObject_struct {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};

#include "game/BSGO_Basic.h"


struct BSObject {
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

#include "game/CPlayerObject.h"
#include "game/CSoldierObject.h"
#include "game/CWeapon.h"

void CreateDumpObject(const CVector3&, const CQuaternion&, int, int);

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;


#include "game/CMatrix.h"


#include "game/StaticMeshFile.h"

/* inferred: a mesh attachment point (80 bytes: matrix, name CRC); StaticMeshFile.h only declares
   it (its other readers still have their own CMatrix views) */
struct MSHAttachNode {
    CMatrix m_matrix;
    int m_crc;
    unsigned char unknown44[12];
};


#include "game/CStaticMesh.h"

struct CAIObject {
    unsigned char unknown00[168];
    CVector3 velocity;
    CVector3 GetVelocity() const { return velocity; }
};

#include "game/CAIFilterObject.h"


#include "game/CAIDoodad.h"


#include "game/WeaponProperties.h"

class CWeaponFactory {
public:
    WeaponProperties_struct* GetWeaponPropertiesByCRC(int, int*);
};

class CBullet;
class CBulletFactory {
public:
    CBullet* CreateBullet(int, bool, CVector3, CVector3, float, EClsnId, float, ISceneNode*);
};

extern CWeaponFactory* g_pWeaponFactory;
extern CBulletFactory* g_pBulletFactory;

static void AdjustAim(CVector3& dir, float accuracy);

void BIFunc_FireProjectile(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int crc = *(*stack - (count - 1));
    float accuracy = *(float*)(*stack - (count - 2));
    BSObject* from = *(BSObject**)(*stack - (count - 3));
    BSObject* to = *(BSObject**)(*stack - (count - 4));
    int boneId = *(*stack - (count - 5));
    int index = 0;
    int type = 0;
    float speed = 5.0f;
    bool projectile = true;
    WeaponProperties_struct* props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &index);
    if (props) {
        type = props->bulletType;
        speed = props->speed;
        projectile = props->projectile;
    }
    CVector3 start;
    CVector3 end;
    if (from && from->user && from->user->GetSceneNode()) {
        if (boneId) {
            StaticMesh* data = from->user->GetSceneNode()->AsStaticObject()->m_mesh->m_mesh;
            MSHAttachNode* bone = data->attachNodes;
            for (int i = 0; i < data->attachNodeCount; i++) {
                if (bone->m_crc == boneId)
                    break;
                bone++;
            }
            CMatrix matrix;
            from->user->GetSceneNode()->GetTMLocalToWorld(matrix);
            matrix.Multiply(bone->m_matrix, matrix);
            start = matrix.GetPos();
        } else {
            from->user->GetSceneNode()->GetPosition(start);
        }
    } else if (from && from->trigger && from->trigger->core) {
        MOH_core_Struct* core = from->trigger->core;
        start = CVector3(core->position);
    }
    CVector3 lead(0.0f, 0.0f, 0.0f);
    if (to && to->user && to->user->GetSceneNode()) {
        ISceneNode* node = to->user->GetSceneNode();
        node->GetPosition(end);
        lead = node->GetAIDoodad()->m_filter->m_aiObject->GetVelocity();
    } else if (to && to->trigger && to->trigger->core) {
        MOH_core_Struct* core = to->trigger->core;
        end = CVector3(core->position);
    }
    end -= start;
    float time = sqrtf(end.LengthSq()) / speed;
    lead *= time;
    end += lead;
    AdjustAim(end, accuracy);
    g_pBulletFactory->CreateBullet(type, projectile, start, end, speed, (EClsnId)4, 512.0f, (ISceneNode*)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}


static void AdjustAim(CVector3& dir, float accuracy) {
    CVector3 up(0.0f, 0.0f, 1.0f);
    CVector3 side;
    side.Cross(dir, up);
    side.Unitize();
    up.Cross(side, dir);
    up.Unitize();
    float spread = 0.5f * accuracy;
    float a = MathFunRandomReal(-spread, spread);
    float b = MathFunRandomReal(-spread, spread);
    side *= a;
    up *= b;
    dir += side;
    dir += up;
    dir.Unitize();
}

void BIFunc_CreateDumpObject(int** stack, void* object) {
    ISceneNode* node = (ISceneNode*)object;
    MOH_core_Struct* core = node->GetScriptObject()->trigger->core;
    int flag;
    int type;
    switch (core->type) {
    case 3:
        flag = ((MOH_enemy_Struct*)core)->dumpFlag;
        type = ((MOH_enemy_Struct*)core)->dumpType;
        break;
    case 8:
        flag = ((MOH_mechanicEnvMod_Struct*)core)->dumpFlag;
        type = ((MOH_mechanicEnvMod_Struct*)core)->dumpType;
        break;
    case 2:
        flag = ((MOH_mechanic_Struct*)core)->dumpFlag;
        type = ((MOH_mechanic_Struct*)core)->dumpType;
        break;
    default:
        flag = 0;
        type = 0;
        break;
    }
    if (type != 0 && type != 0xffffffff) {
        CVector3 position;
        CQuaternion rotation(core->rotation.x, core->rotation.y, core->rotation.z, core->rotation.w);
        node->GetPosition(position);
        CreateDumpObject(position, rotation, type, flag);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetWeaponDraw(int** stack, void* object) {
    bool draw = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    CWeapon* weapon = soldier->m_weapons[soldier->m_currentWeapon];
    if (weapon)
        weapon->m_drawEnabled = draw;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisablePlayerShoot(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (player->GetCurrentWeapon())
        player->GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
