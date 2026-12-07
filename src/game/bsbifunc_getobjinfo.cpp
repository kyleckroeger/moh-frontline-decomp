// A fragment of bsbifunc.cpp (0x8002c258): the built-in script function
// GetObjInfo, which returns one kind of information (the first argument) about
// the calling object or the target object (the second argument) as an int or a
// float: the player and script objects, the target's AI filter script,
// distances, pan/tilt/facing angles, line-of-sight, field-of-view and
// reachability tests, team, health and trigger flags. The file name is this
// project's; the original record is bsbifunc.cpp. The views, inlines and
// virtual function names are inferred as in the other bsbifunc fragments.
// The target is read through a single-use typed-read inline (ReadObject), and
// the byte offset of the target argument is kept in a named local that cases
// 29 and 30 reuse when they re-read the argument slot; both reproduce the
// original's register use. The rest of the file is in other units.


class CCollision;
class CDrawContext;
class CMatrix;
class CBullet;
class CLight;
class CPlayerObject;
class CAIObject;
class CAIFilterObject;
struct BSObject;

#include "game/CVector3.h"


class CAIFilterRealPosition : public CVector3 {
public:
    CAIFilterRealPosition& operator=(CVector3 v) {
        d.v[0] = v.d.v[0];
        d.v[1] = v.d.v[1];
        d.v[2] = v.d.v[2];
        return *this;
    }
};

#include "game/CPlayerObject.h"
#include "game/CScene.h"

struct ScriptDataView {
    int value;
    unsigned char unknown04[168];
    float x;
    float y;
    float z;
};

#include "game/BSGO_Basic.h"


#include "game/BPDRecords.h"

#include "game/TriggerObject_struct.h"


#include "game/BSObject.h"

class CAIObject {
public:
    bool IsObjectInLineOfSight(CAIFilterRealPosition&, float, bool);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);
    bool IsObjectReachable(const CAIFilterRealPosition&);

    unsigned char unknown000[80];
    CVector3 position;
    unsigned char unknown060[240];
    CVector3 lookPoint;
    unsigned char unknown15c[1489];
    bool lookPointSet;
};

#include "game/CAIFilterObject.h"


#include "game/CAIFilterGlobal.h"


extern CScene g_scene;
extern bool g_bInMultiplayerMode;

float MathFunGetPanAngleDiffNoRoll(CVector3*, CVector3*, CVector3*);
float MathFunGetTiltAngleDiffNoRoll(CVector3*, CVector3*, CVector3*, CVector3*);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
void MathFunRotateAboutZ(float*, float*, float);

#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

static inline CAIFilterObject* GetFilter(ISceneNode* node) {
    CAIFilterObject* filter = 0;
    if (node)
        filter = node->GetAIDoodad()->m_filter;
    return filter;
}

#define ARG(n) (*stack - (count - (n)))
#define CheckVisionLine CAIFilterGlobal::CheckVisionLineToEnvironment

static inline BSObject* ReadObject(int* p) {
    return *(BSObject**)p;
}

void BIFunc_GetObjInfo(int** stack, void* object) {
    ISceneNode* self;
    CAIFilterObject* filter;
    int targetOffset;
    BSGO_Basic* basic;
    int which;
    ISceneNode* node;
    bool isFloat;
    int iresult;
    BSObject* target;
    float fresult;
    float value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    filter = 0;
    iresult = 0;
    basic = 0;
    node = 0;
    fresult = 0.0f;
    target = ReadObject((int*)((char*)*stack - (targetOffset = (count - 2) * sizeof(int))));
    value = *(float*)ARG(3);
    self = (ISceneNode*)object;
    isFloat = false;
    which = *ARG(1);
    CVector3 selfPos;
    CVector3 targetPos;
    CAIFilterRealPosition pos;

    switch (which) {
    case 1:
        iresult = (int)g_scene.GetPlayer(0)->GetScriptObject();
        break;
    case 2:
        iresult = (int)g_pBSObject;
        break;
    case 3:
        if (target) {
            if (self)
                filter = self->GetAIDoodad()->m_filter;
            else
                filter = 0;
            iresult = (int)filter->GetTargetScript();
        }
        break;
    case 10:
        if (target)
            basic = target->basic;
        if (basic)
            node = (0, basic->GetSceneNode());
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            fresult = sqrtf(dx * dx + dy * dy);
        }
        break;
    case 11:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            selfPos -= targetPos;
            fresult = sqrtf(selfPos.d.v[0] * selfPos.d.v[0] + selfPos.d.v[1] * selfPos.d.v[1] + selfPos.d.v[2] * selfPos.d.v[2]);
        }
        break;
    case 12:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            fresult = dx * dx + dy * dy;
        }
        break;
    case 13:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            float dz = selfPos.d.v[2] - targetPos.d.v[2];
            fresult = dx * dx + dy * dy + dz * dz;
        }
        break;
    case 14:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 right;
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            self->GetRightward(right);
            fresult = MathFunGetPanAngleDiffNoRoll(&selfPos, &targetPos, &right);
            isFloat = true;
        }
        break;
    case 15:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 right;
            CVector3 forward;
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            self->GetRightward(right);
            self->GetForward(forward);
            fresult = MathFunGetTiltAngleDiffNoRoll(&selfPos, &targetPos, &right, &forward);
            isFloat = true;
        }
        break;
    case 16:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            isFloat = true;
            fresult = targetPos.d.v[2] - selfPos.d.v[2];
        }
        break;
    case 17: {
        CVector3 right;
        CAIFilterRealPosition guess;
        self->GetAIDoodad()->m_filter->GetTargetGuessPosition(guess);
        self->GetPosition(selfPos);
        guess -= selfPos;
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(guess.d.v[0], guess.d.v[1]) - facing);
        isFloat = true;
        break;
    }
    case 18: {
        CVector3 right;
        CVector3 forward;
        CAIFilterRealPosition guess;
        self->GetAIDoodad()->m_filter->GetTargetGuessPosition(guess);
        self->GetPosition(selfPos);
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        self->GetForward(forward);
        MathFunRotateAboutZ(&forward.d.v[0], &forward.d.v[1], -facing);
        guess -= selfPos;
        MathFunRotateAboutZ(&guess.d.v[0], &guess.d.v[1], -MathFunAtan2F(guess.d.v[0], guess.d.v[1]));
        float pitch = MathFunAtan2F(-forward.d.v[2], forward.d.v[1]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(-guess.d.v[2], guess.d.v[1]) - pitch);
        isFloat = true;
        break;
    }
    case 20: {
        CVector3 right;
        ScriptDataView* data = (ScriptDataView*)((BSObject*)self->GetScriptObject())->basic->GetScriptData();
        self->GetPosition(selfPos);
        targetPos.d.v[0] = data->x;
        targetPos.d.v[1] = data->y;
        targetPos.d.v[2] = data->z;
        targetPos -= selfPos;
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(targetPos.d.v[0], targetPos.d.v[1]) - facing);
        isFloat = true;
        break;
    }
    case 21: {
        CVector3 right;
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        CAIObject* ai = filter->m_aiObject;
        { float z = ai->position.d.v[2]; float y = ai->position.d.v[1]; float x = ai->position.d.v[0]; pos.Set(x, y, z); }
        self->GetPosition(selfPos);
        pos -= selfPos;
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(pos.d.v[0], pos.d.v[1]) - facing);
        isFloat = true;
        break;
    }
    case 23:
        iresult = 0;
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterRealPosition start;
            self->GetPosition(targetPos);
            start = targetPos;
            node->GetPosition(targetPos);
            pos = targetPos;
            start.d.v[2] += value;
            pos.d.v[2] += 0.8f;
            iresult = !CheckVisionLine(start, pos, 0);
        }
        break;
    case 24:
        isFloat = true;
        fresult = 0.0f;
        if (self && self->AsSoldierObject()) {
            CAIFilterObject* f = GetFilter(self);
            if (f && f->m_aiObject->lookPointSet) {
                if (target)
                    basic = target->basic;
                if (basic)
                    node = basic->GetSceneNode();
                if (node) {
                    CAIObject* ai = f->m_aiObject;
                    { float z = ai->lookPoint.d.v[2]; float y = ai->lookPoint.d.v[1]; float x = ai->lookPoint.d.v[0]; pos.Set(x, y, z); }
                    selfPos.Set(pos.d.v[0], pos.d.v[1], pos.d.v[2]);
                    node->GetPosition(targetPos);
                    selfPos -= targetPos;
                    fresult = sqrtf(selfPos.d.v[0] * selfPos.d.v[0] + selfPos.d.v[1] * selfPos.d.v[1] + selfPos.d.v[2] * selfPos.d.v[2]);
                }
            }
        }
        break;
    case 25:
        iresult = 0;
        if (self->AsSoldierObject()) {
            CAIObject* ai = GetFilter(self)->m_aiObject;
            if (ai->lookPointSet) {
                { float z = ai->lookPoint.d.v[2]; float y = ai->lookPoint.d.v[1]; float x = ai->lookPoint.d.v[0]; pos.Set(x, y, z); }
                iresult = ai->IsObjectInLineOfSight(pos, value, false);
            }
        }
        break;
    case 26:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInLineOfSight(pos, value, false);
        }
        break;
    case 27:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        }
        break;
    case 28:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        }
        break;
    case 29:
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        (*(ISceneNode**)((char*)*stack - targetOffset))->GetPosition(targetPos);
        pos = targetPos;
        iresult = filter->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        break;
    case 30:
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        (*(ISceneNode**)((char*)*stack - targetOffset))->GetPosition(targetPos);
        pos = targetPos;
        iresult = filter->m_aiObject->IsObjectReachable(pos);
        break;
    case 35:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 other;
            CVector3 forward;
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetForward(forward);
            node->GetPosition(other);
            CVector3 d;
            d.d.v[0] = selfPos.d.v[0] - other.d.v[0];
            d.d.v[1] = selfPos.d.v[1] - other.d.v[1];
            d.d.v[2] = selfPos.d.v[2] - other.d.v[2];
            float length = sqrtf(d.d.v[0] * d.d.v[0] + d.d.v[1] * d.d.v[1] + d.d.v[2] * d.d.v[2]);
            if (length != 0.0f) {
                float scale = 1.0f / length;
                d.d.v[0] *= scale;
                d.d.v[1] *= scale;
            }
            isFloat = true;
            float dot = d.d.v[0];
            dot *= forward.d.v[0];
            dot += d.d.v[1] * forward.d.v[1];
            fresult = dot;
        } else {
            isFloat = true;
            fresult = 0.0f;
        }
        break;
    case 37:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 forward;
            CVector3 other;
            self->GetForward(forward);
            self->GetPosition(selfPos);
            node->GetPosition(other);
            float dot = other.d.v[0] - selfPos.d.v[0];
            dot *= forward.d.v[0];
            float dy = other.d.v[1] - selfPos.d.v[1];
            dot += dy * forward.d.v[1];
            iresult = dot < 0.0f;
        }
        break;
    case 38:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 other;
            CVector3 right;
            node->GetRightward(right);
            self->GetPosition(selfPos);
            node->GetPosition(other);
            CVector3 d;
            d.d.v[0] = selfPos.d.v[0] - other.d.v[0];
            d.d.v[1] = selfPos.d.v[1] - other.d.v[1];
            d.d.v[2] = selfPos.d.v[2] - other.d.v[2];
            float length = sqrtf(d.d.v[0] * d.d.v[0] + d.d.v[1] * d.d.v[1] + d.d.v[2] * d.d.v[2]);
            if (length != 0.0f) {
                float scale = 1.0f / length;
                d.d.v[0] *= scale;
                d.d.v[1] *= scale;
            }
            isFloat = true;
            float dot = d.d.v[0];
            dot *= right.d.v[0];
            dot += d.d.v[1] * right.d.v[1];
            fresult = dot;
        } else {
            isFloat = true;
            fresult = 0.0f;
        }
        break;
    case 44: {
        BSObject* script = (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
        ScriptDataView* data;
        if (script && (data = (ScriptDataView*)script->basic->GetScriptData()))
            iresult = data->value;
        break;
    }
    case 45: {
        BSObject* script = (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
        MOH_mechanic_Struct* record;     // the player's record
        if (script && (record = (MOH_mechanic_Struct*)script->triggerObject->core))
            iresult = record->health;
        break;
    }
    case 60:
        if (target) {
            if (g_bInMultiplayerMode) {
                if (target && target->basic && target->basic->GetSceneNode() &&
                    target->basic->GetSceneNode()->AsPlayerObject())
                    iresult = 1;
                else
                    iresult = 0;
            } else {
                iresult = target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
            }
        }
        break;
    case 61:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 1;
            else
                iresult = target->triggerObject->core->state.team == 1;
        }
        break;
    case 62:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 0;
            else
                iresult = target->triggerObject->core->state.team == 2;
        }
        break;
    case 63:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 0;
            else
                iresult = target->triggerObject->core->state.team == 0;
        }
        break;
    case 64:
        if (target)
            iresult = target->triggerObject->core->field38;
        break;
    case 65:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 1;
            else
                iresult = target->triggerObject->core->state.team;
        }
        break;
    case 66:
        if (target)
            iresult = target->triggerObject->core->flags & 1;
        break;
    case 67:
        if (target)
            iresult = target->triggerObject->core->field3a;
        break;
    case 68:
        if (target)
            iresult = (target->triggerObject->core->flags >> 1) & 1;
        break;
    case 69:
        if (target)
            iresult = target->triggerObject->core->field3c;
        break;
    case 70:
        if (target)
            iresult = ((MOH_enemy_Struct*)target->triggerObject->core)->health;
        break;
    case 71:
        if (target)
            iresult = ((MOH_enemy_Struct*)target->triggerObject->core)->health;
        break;
    case 72:
        if (target && target->basic)
            iresult = (int)target->basic->GetSceneNode();
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    if (isFloat)
        **stack = *(int*)&fresult;
    else
        **stack = *(int*)&iresult;
}
