// A fragment of bsbifunc.cpp (0x800256c4): the script built-in
// DetachFromSoldier (the calling soldier detaches the object in its left
// hand for mode 0 or its right hand for mode 1; a detached object is put
// back in the scene and, if it is a weapon, flagged (bit 0x20 at +704) when
// the second argument is set, otherwise its script object is destroyed
// later), then the weak CStaticObject::AsWeaponObject (0), a weak copy
// emitted after its first user. The file name is this project's; the
// original record is bsbifunc.cpp and the functions around these are not
// reconstructed. The functions, classes and globals are named by the mangled
// symbols; ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (as in bsbifunc_attach.cpp), and the CStaticObject and
// CSoldierObject tables are padded to DetachObject (+312) and AsWeaponObject
// (+324) with placeholder slots (as in bsbifunc_attach.cpp). The weapon flag,
// script-object and built-in record views are inferred.
class CStaticObject;
class CAnimObject;
class CWeaponView;
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;

#include "game/ISceneNode.h"


class CWeaponView {
public:
    unsigned char unknown000[704];
    unsigned char m_flags2c0a : 2;
    unsigned char m_dropped : 1;
    unsigned char m_flags2c0b : 5;
};

#include "game/CStaticObject.h"


#include "game/CSoldierObject.h"


class BSGO_Basic;
void DelayDestroyObject(BSGO_Basic*);

struct ScriptObjectView {
    unsigned char unknown00[12];
    BSGO_Basic* user;
};

#include "game/CScene.h"


extern CScene g_scene;

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_DetachFromSoldier(int** stack, void* node) {
    bool keep;
    CStaticObject* object = 0;
    int* args = *stack;
    short count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    keep = *(args - (count - 2)) != 0;
    int mode = *(args - (count - 1));
    switch (mode) {
    case 0:
        object = (CStaticObject*)(((CSoldierObject*)((ISceneNode*)node)->AsSoldierObject())->DetachObject("lt_hand"));
        break;
    case 1:
        object = (CStaticObject*)(((CSoldierObject*)((ISceneNode*)node)->AsSoldierObject())->DetachObject("rt_hand"));
        break;
    }
    if (object && keep) {
        g_scene.Add(*object);
        CWeaponView* weapon = (CWeaponView*)(object->AsWeaponObject());
        if (weapon)
            weapon->m_dropped = 1;
    } else if (object) {
        // through ISceneNode*: the original emitted ISceneNode's weak copy here (decision (n))
        if (((ISceneNode*)object)->GetScriptObject()) {
            BSGO_Basic* user = ((ScriptObjectView*)((ISceneNode*)object)->GetScriptObject())->user;
            if (user)
                DelayDestroyObject(user);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}


