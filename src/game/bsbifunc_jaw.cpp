// A fragment of bsbifunc.cpp (0x80024054): script built-ins that set the
// motion type of the calling node's soldier's jaw controller, set the
// soldier's blink parameters from a state argument (five floats chosen by a
// switch over the state, then a float before them cleared) and set its facial
// expression (an expression id and a float time: replacing a pending
// expression, starting the first one, or queueing a different one, with rates
// of a quarter of the times), returning -1. Each reads its arguments below the
// script stack top and pops the built-in's arguments. The file name is this
// project's; the original record is bsbifunc.cpp and the built-ins around these
// are not reconstructed. The functions, classes and globals are named by the
// mangled symbols; ISceneNode is declared with its virtual functions in the
// order of __vt__10ISceneNode (AsSoldierObject at +148); the soldier view (the
// expression fields from +17108, the blink fields from +17140, the jaw
// controller at +17472; the fields' meanings are not known), the result union
// and the built-in record view are inferred.
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
class CPlayerObject;
class CSoldierObject;
struct AIDoodadView;

#include "game/ISceneNode.h"



#include "game/CJawController.h"



#include "game/CSoldierObject.h"


struct BSBuiltinView {
    void (*function)(int**, void*);
    unsigned char unknown04[6];
    short argumentCount;
    short parameterCount;
    unsigned char unknown0e[2];
};

extern BSBuiltinView* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

union BSValueView {
    int i;
    float f;
};

void BIFunc_SetJawMotion(int** stack, void* object) {
    EJawType type = (EJawType)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsSoldierObject()->m_jaw.SetMotionType(type);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetBlinkState(int** stack, void* object) {
    int state = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    switch (state) {
    case 0:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 0.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 86400.0f;
        break;
    case 1:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 4.0f;
        soldier->m_blinkClose = 0.1f;
        soldier->m_blinkDelay = 0.1f;
        soldier->m_blinkOpen = 0.1f;
        break;
    case 6:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 4.0f;
        soldier->m_blinkClose = 1.5f;
        soldier->m_blinkDelay = 0.5f;
        soldier->m_blinkOpen = 0.5f;
        break;
    case 2:
    case 3:
        soldier->m_blinkMin = 1.0f;
        soldier->m_blinkMax = 2.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 4:
        soldier->m_blinkMin = 0.5f;
        soldier->m_blinkMax = 2.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 5:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 6.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 8:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 0.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 86400.0f;
        break;
    case 7:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 86400.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 0.5f;
        break;
    default:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 5.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    }
    soldier->m_blinkTimer = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetExpression(int** stack, void* object) {
    BSValueView value;
    int expression = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    float time = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    value.i = -1;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier->m_nextExpression >= 0) {
        soldier->m_weightMax = time;
        soldier->m_weightRate = 0.0f;
        soldier->m_weight = time;
        soldier->m_expression = expression;
        soldier->m_nextWeightMax = 0.0f;
        soldier->m_nextWeightRate = 0.0f;
        soldier->m_nextWeight = 0.0f;
        soldier->m_nextExpression = -1;
    } else if (soldier->m_expression == -1) {
        soldier->m_weightMax = time;
        soldier->m_weightRate = 0.25f * soldier->m_weightMax;
        soldier->m_weight = 0.0f;
        soldier->m_expression = expression;
    } else if (soldier->m_expression != expression) {
        soldier->m_weightRate = 0.25f * -soldier->m_weight;
        soldier->m_nextWeightMax = time;
        soldier->m_nextWeightRate = 0.25f * soldier->m_nextWeightMax;
        soldier->m_nextWeight = 0.0f;
        soldier->m_nextExpression = expression;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}
