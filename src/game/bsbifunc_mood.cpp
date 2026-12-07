// A fragment of bsbifunc.cpp (0x80024448): the script built-in that sets the
// calling node's soldier's mood, and CSoldierObject::SetMood, the weak copy of
// the header inline that follows it. It reads its argument below the script
// stack top and pops the built-in's arguments. SetMood picks per mood a face
// expression morph and weight (blended in at 0.25 per second over the current
// one, or queued as the next when one is already blending; the angry mood uses
// the soldier's own mood index at +17536), the jaw controller's motion type
// (+17472; some moods pick it at random) and the blink timing (minimum and
// maximum interval, close, open and delay times at +17140..). The file name is
// this project's; the original record is bsbifunc.cpp and the built-ins around
// it are not reconstructed. The functions, classes and globals are named by
// the mangled symbols; ISceneNode is declared with its virtual functions in
// the order of __vt__10ISceneNode (AsSoldierObject at +148); the built-in
// record view is inferred. The soldier is the shared CSoldierObject.h, whose
// SetMood is only declared (this fragment places its weak copy, decision (y));
// its expression and blink helpers are inferred header inlines.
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

#include "game/CSoldierObject.h"

extern "C" int rand();

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_SetMood(int** stack, void* object) {
    EMoodType mood = (EMoodType)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsSoldierObject()->SetMood(mood);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) void CSoldierObject::SetMood(EMoodType mood) {
    switch (mood) {
    case 6:
        SetExpression(8, 1.0f);
        m_jaw.SetMotionType((EJawType)7);
        SetBlink(1.0f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    case 0:
        SetExpression(4, 1.0f);
        if (rand() % 100 < 50)
            m_jaw.SetMotionType((EJawType)5);
        else
            m_jaw.SetMotionType((EJawType)6);
        SetBlink(2.0f, 4.0f, 0.1f, 0.1f, 0.1f);
        break;
    case 1:
        if (rand() % 100 < 50) {
            SetExpression(3, 1.0f);
            if (rand() % 100 < 50)
                m_jaw.SetMotionType((EJawType)5);
            else
                m_jaw.SetMotionType((EJawType)6);
        } else {
            SetExpression(1, 1.0f);
            if (rand() % 100 < 30)
                m_jaw.SetMotionType((EJawType)6);
            else
                m_jaw.SetMotionType((EJawType)5);
        }
        SetBlink(1.0f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    case 2: {
        SetExpression(m_mood, 1.0f);
        int roll = rand() % 100;
        if (roll < 20)
            m_jaw.SetMotionType((EJawType)3);
        else if (roll < 60)
            m_jaw.SetMotionType((EJawType)2);
        else
            m_jaw.SetMotionType((EJawType)6);
        SetBlink(0.5f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    }
    case 3:
        if (rand() % 100 < 50)
            SetExpression(11, 1.0f);
        else
            SetExpression(8, 0.7f);
        m_jaw.SetMotionType((EJawType)1);
        SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
        break;
    case 4:
        SetExpression(8, 0.7f);
        SetBlink(0.0f, 0.0f, 86400.0f, 0.5f, 0.0f);
        m_jaw.SetMotionType((EJawType)0);
        break;
    case 5: {
        int roll = rand() % 100;
        if (roll < 20) {
            SetExpression(8, 0.7f);
            SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
            m_jaw.SetMotionType((EJawType)4);
        } else if (roll < 60) {
            SetExpression(8, 0.7f);
            SetBlink(0.0f, 0.0f, 86400.0f, 0.5f, 0.0f);
            m_jaw.SetMotionType((EJawType)0);
        } else {
            SetExpression(11, 0.8f);
            SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
            m_jaw.SetMotionType((EJawType)1);
        }
        break;
    }
    default:
        SetExpression(0, 1.0f);
        m_jaw.SetMotionType((EJawType)0);
        SetBlink(2.0f, 4.0f, 0.1f, 0.1f, 0.1f);
        break;
    }
}
