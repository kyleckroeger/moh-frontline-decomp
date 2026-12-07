// A fragment of bsbifunc.cpp (0x80023048): GetMPWeaponPrompt, which maps a
// script bullet type (0 to 25) to the text id of its multiplayer weapon prompt
// (-1 for other types) through a jump table. The cases are written in the order
// of their bodies in the original. It is followed by FireProjectileAtPath: a
// projectile of the weapon with the given CRC (bullet type, speed and
// projectile flag from its properties; type 0, speed 5 otherwise) fired from a
// script object (a bone of its node's skeleton, its node's position, or its
// trigger's position) towards a point of a spline path (the position along the
// path scaled by its segment count, expanded within that segment), with the
// aim adjusted by the accuracy. The file name is this project's; the original
// record is bsbifunc.cpp and the functions around these are not reconstructed.
// The functions, classes and EScriptBulletType are named by the mangled
// symbols; the enumerator names are unknown (the cases are written as numbers)
// and the int return type is inferred, as are the vector, matrix, skeleton,
// weapon, spline path, AI filter and script object views (members at their
// offsets, names not original) and the path accessors.
#include <math.h>

enum EScriptBulletType {};

int GetMPWeaponPrompt(EScriptBulletType type) {
    switch (type) {
    case 7:
        return 407;
    case 0:
        return 408;
    case 4:
        return 409;
    case 8:
        return 410;
    case 9:
        return 411;
    case 10:
        return 412;
    case 11:
        return 415;
    case 12:
        return 416;
    case 5:
        return 417;
    case 13:
        return 418;
    case 14:
        return 419;
    case 15:
        return 420;
    case 16:
        return 423;
    case 17:
        return 424;
    case 6:
        return 425;
    case 18:
        return 426;
    case 19:
        return 429;
    case 20:
        return 432;
    case 2:
        return 433;
    case 1:
        return 435;
    case 21:
        return 437;
    case 22:
        return 438;
    case 23:
        return 439;
    case 3:
        return 440;
    case 24:
        return 441;
    case 25:
        return 767;
    }
    return -1;
}

#include "game/CVector3.h"

#include "game/CQuaternion.h"


class CCollision;
class CDrawContext;
class CMatrix;
class CBullet;
class CLight;
class CSoldierObject;
class CStaticObject;
class CAIDoodad;
struct BSObject;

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

enum EWeaponShootType {};

class CWeapon {
public:
    void Shoot(EWeaponShootType, float, float);

    unsigned char unknown000[480];
    unsigned char m_drawn : 1;
    unsigned char unknown1e0 : 7;
};

class CSoldierObject {
public:
    CWeapon* GetCurrentWeapon() const;

    unsigned char unknown0000[16400];
    CWeapon* m_weapons[25];
    int m_currentWeapon;
};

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


struct MeshView {
    unsigned char unknown00[4];
    StaticMesh* data;
};

class CStaticObject {
public:
    unsigned char unknown00[48];
    MeshView* mesh;
};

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

class CBulletFactory {
public:
    CBullet* CreateBullet(int, bool, CVector3, CVector3, float, EClsnId, float, ISceneNode*);
};

extern CWeaponFactory* g_pWeaponFactory;
extern CBulletFactory* g_pBulletFactory;

/* File-local in bsbifunc.cpp (defined with FireProjectile); declared non-static here. */
void AdjustAim(CVector3& dir, float accuracy);

class CAISplinePathSegment {
public:
    void Expand(float, CVector3&);

    unsigned char unknown00[72];
};

class CAISplinePath {
public:
    void GetPoint(float position, CVector3& point) {
        float t = position * m_count;
        int segment = (int)t;
        t -= segment;
        m_segments[segment].Expand(t, point);
    }
    CAISplinePathSegment* m_segments;
    unsigned long m_count;
    unsigned long m_id;
};

class CAISplinePathManager {
public:
    CAISplinePath* GetPath(unsigned long id) {
        unsigned long i;
        for (i = 0; i < m_count; i++) {
            if (id == m_paths[i].m_id)
                break;
        }
        return &m_paths[i];
    }
    unsigned long m_count;
    CAISplinePath* m_paths;
};

class CAIFilterGlobal {
public:
    unsigned char unknown00[12];
    CAISplinePathManager* m_splinePaths;
    unsigned char unknown10[8];
};

extern CAIFilterGlobal g_aigAIFilterGlobalObject;

void BIFunc_FireProjectileAtPath(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int crc = *(*stack - (count - 1));
    float accuracy = *(float*)(*stack - (count - 2));
    BSObject* from = *(BSObject**)(*stack - (count - 3));
    unsigned long pathId = *(*stack - (count - 4));
    float position = *(float*)(*stack - (count - 5));
    int boneId = *(*stack - (count - 6));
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
    if (from && from->user && from->user->GetSceneNode()) {
        if (boneId) {
            StaticMesh* data = from->user->GetSceneNode()->AsStaticObject()->mesh->data;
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
        start = CVector3(from->trigger->core->position);
    }
    CAISplinePath* path = g_aigAIFilterGlobalObject.m_splinePaths->GetPath(pathId);
    CVector3 end;
    path->GetPoint(position, end);
    end -= start;
    AdjustAim(end, accuracy);
    g_pBulletFactory->CreateBullet(type, projectile, start, end, speed, (EClsnId)4, 1.0f, (ISceneNode*)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
