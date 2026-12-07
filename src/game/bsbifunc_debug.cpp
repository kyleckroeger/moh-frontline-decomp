// A fragment of bsbifunc.cpp (0x8002daa8): the weak CBullet::GetPosition (the
// transform's position row, copied as two doubles), then script built-ins for a
// script error and a debug print (both only pop their arguments), a break point
// (printing a message) and enabling or disabling a weapon type for the calling
// node's player (returning the result). Each pops the built-in's arguments. The
// file name is this project's; the original record is bsbifunc.cpp and the
// built-ins around these are not reconstructed. The functions, classes and
// globals are named by the mangled symbols; CBullet, ISceneNode and
// CPlayerObject are the shared headers (CBullet's GetPosition is declared there
// and placed weak here, decision (y)); the built-in record view and argument
// helpers are inferred.
#include "game/CBullet.h"
#include "game/CPlayerObject.h"

extern "C" int printf(const char*, ...);

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

inline int BSArgInt(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index));
}

inline int BSArgBool(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index)) != 0;
}

__declspec(weak) void CBullet::GetPosition(CVector3& v) const {
    v = PositionRow();
}

void BIFunc_ScriptError(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DebugTTYPrint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_BreakPoint(int** stack, void*) {
    printf("\nbreak point!");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetWeaponEnable(int** stack, void* object) {
    EWeaponTypes type = (EWeaponTypes)BSArgInt(stack, 1);
    bool enable = BSArgBool(stack, 2);
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    bool result = player->SetWeaponEnable(type, enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}
