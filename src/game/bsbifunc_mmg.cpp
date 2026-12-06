// A fragment of bsbifunc.cpp (0x8001f824): the weak
// CStaticObject::GetScriptObject (the script object at +280), then built-ins
// that choose a mounted-machine-gun point for the object's AI filter, stop
// the MMG check (a given registration record; otherwise every registration of
// the node's script object, removed from the buddy-player schedule as the
// original does), and register the MMG check for the script object, returning
// the registration. Each reads its argument below the script stack top and
// pops the built-in's arguments; results the original keeps in memory are
// written through their address. The file name is this project's; the
// original record is bsbifunc.cpp and the built-ins around these are not
// reconstructed. The functions, classes and globals are named by the mangled
// symbols; ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode, and the static-object, doodad and built-in record views
// are inferred.
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
struct BSObject;
class CPlayerObject;
struct CAIDoodad;

#include "game/ISceneNode.h"


struct BSScheduleRegistrationRecord_struct;

class BSSchedule {
public:
    void Unregister(BSScheduleRegistrationRecord_struct*);
    void Unregister(BSObject*);
    BSScheduleRegistrationRecord_struct* Register(BSObject*, unsigned short, bool, int, int, int);

    unsigned char unknown00[16];
};

class CAIFilterObject {
public:
    int ChooseMMGPoint();
};

struct CAIDoodad {
    void* unknown00;
    CAIFilterObject* filter;
};

class CStaticObject {
public:
    BSObject* GetScriptObject() const;

    unsigned char unknown000[280];
    BSObject* m_script;
};

extern BSSchedule g_MMGPointCheckSchedule;
extern BSSchedule g_BuddyPlayerCheckSchedule;
extern BSObject* g_pBSObject;

struct BSBuiltinView {
    void (*function)(int**, void*);
    unsigned char unknown04[6];
    short argumentCount;
    short parameterCount;
    unsigned char unknown0e[2];
};

extern BSBuiltinView* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

__declspec(weak) BSObject* CStaticObject::GetScriptObject() const {
    return m_script;
}

void BIFunc_AIChooseMMGPoint(int** stack, void* object) {
    int point = 0;
    point = ((ISceneNode*)object)->GetAIDoodad()->filter->ChooseMMGPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&point;
}

void BIFunc_StopMMGCheck(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_MMGPointCheckSchedule.Unregister(record);
    else
        g_BuddyPlayerCheckSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_RegisterMMGCheck(int** stack, void*) {
    BSScheduleRegistrationRecord_struct* record = g_MMGPointCheckSchedule.Register(
        g_pBSObject, 0x102, true, *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)), 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = (int)record;
}
