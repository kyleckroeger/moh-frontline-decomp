// A fragment of bsbifunc.cpp (0x8002fb28): the animation built-ins.
// PlayAnimationOnOther sets an animation state on the object given as the
// fourth argument; PlayAnimationNoTranslation, PlayLocomotion and
// PlayAnimation set CAnimObject's m_movePending and m_useTranslation (+0x2458,
// +0x2459: off, on or off-then-on) and set the state on the built-in's object,
// queueing it when SetAnimationState returns -65536 and the script data's first
// word is not positive. Each reads its arguments below the script stack top and
// pops the built-in's arguments; the rate, 1.0f, is an entry of the file's
// .sdata2 pool. Between them is the weak CAnimObject::GetScriptObject (the
// shared header's inline). The file name is this project's; the original record
// is bsbifunc.cpp, and PlayAnimation after these is not reconstructed.
// CAnimObject is the shared game/CAnimObject.h; the script object and script
// data views are inferred (members at their offsets, names not original).
// PlayAnimation's separate object local reproduces its register choice (found
// with decomp-permuter).
struct PlayerScriptDataView {
    int m_value00;
};

#include "game/BSGO_Basic.h"


class BSObject {
public:
    unsigned char unknown00[12];
    BSGO_Basic* user;
};

#include "game/CAnimObject.h"

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_PlayAnimationOnOther(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    unsigned short state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    CAnimObject* object = (CAnimObject*)*(*stack - (count - 4));
    object->SetAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayAnimationNoTranslation(int** stack, void* user) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = false;
    ((CAnimObject*)user)->m_useTranslation = false;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)((CAnimObject*)user)->GetScriptObject()->user->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayLocomotion(int** stack, void* user) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = true;
    ((CAnimObject*)user)->m_useTranslation = true;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)((CAnimObject*)user)->GetScriptObject()->user->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayAnimation(int** stack, void* user) {
    CAnimObject* object;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = false;
    ((CAnimObject*)user)->m_useTranslation = true;
    object = (CAnimObject*)user;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)object->GetScriptObject()->user->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
