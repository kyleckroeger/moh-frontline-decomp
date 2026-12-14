// proxtrig.cpp: the proximity triggers.
// IsPointInTrigger tests a point against a trigger's shape, chosen by the type
// in its core: 0 a sphere, 1 an upright cylinder (radius, top and bottom
// heights), 2 a box oriented by the core's rotation quaternion (the third axis
// reuses the second half size as its upper bound, as in the original); other
// types are never inside. Sizes are 12.4 fixed-point shorts.
// TriggerActivateMessages sends the activate or deactivate message list of
// every trigger of the object's leaf whose bit is set in the proximity mask.
// TriggerEnterAndLeaveMessages sends the enter and leave messages of the
// triggers an object's proximity data gained or lost: with the same leaf as
// before (or no previous leaf) it walks the bits of the changed trigger mask,
// otherwise it merges the sorted trigger lists of the two leaves. An entry's
// top bit selects a light volume (entered or left through the object's moving
// scene node). A climbing trigger (type 5, crc 0x2070a66d) toggles the player's
// climbing state; a type-0 core with id 0x4d078f23 acquires its four sets in
// the scene's world.
// CheckLeafsTriggers tests a point against each trigger and light volume of a
// BSP leaf, one bit per entry, and keeps the previous mask and leaf.
// ForceUpdateProximityTriggerStatus updates one object (unless its script
// object's id is -1): while the object is still inside the cached leaf's bounds
// that leaf is checked again, otherwise the property BSP tree is walked,
// alternating between the y and x splits. UpdateProximityTriggerStatus counts
// the pop-up message timer down and updates the active players, the Germans,
// and the boxes and tanks that use triggers.
//
// The functions, classes and globals are named by the symbols. The inline
// helpers, the flag names and the record members are inferred.
// IsPointInLightVolume is inferred too: every call is inlined, and its double
// constant comes before IsPointInTrigger's in the original's .sdata2, so it
// stood out of line here and the linker dropped the unused copy. The players'
// and the lists' updates are separate inlines that differ only in how they
// toggle the axis.
class BSObject;
class CBullet;
class CCollision;
class CDrawContext;
class CLight;
class CMatrix;
class CPlayerObject;
class IMovingSceneNode;

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/GamePtr32.h"
#include "game/ISceneNode.h"
#include "game/BSObject.h"
#include "game/BSGO_Basic.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/PropBSP.h"
#include "game/_ProximityData.h"
#include "game/CPlayerObject.h"
#include "game/CWorldObject.h"
#include "game/CScene.h"

extern CScene g_scene;
extern BPDLightVolume* g_pLightVolumes;
extern _PropBSPNode* g_pPBSPHead;
extern BSGO_Basic* g_pGermanList;
extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;

// The frames left of the pop-up message.
static int g_PopUpMsgTimer;

void BSSendMessage(unsigned short, BSObject*, TriggerObject_struct*, BSObject*, void*);

inline void EnterTrigger(BSGO_Basic* object, unsigned short entry, bool restore) {
    unsigned int count = 0;
    unsigned int* messages = 0;
    unsigned int index = entry & 0x7FFF;
    unsigned int i;
    TriggerObject_struct* trigger;
    if ((entry & 0x8000) >> 15) {
        IMovingSceneNode* node = object->GetSceneNode()->AsMovingNode();
        if (node)
            node->EnterLightVolume(&g_pLightVolumes[index]);
        return;
    }
    trigger = &g_pTriggerObjects[index];
    MOH_core_Struct* core = g_pTriggerObjects[index].core;
    if (core->type) {
        if (restore && core->restoreEnter) {
            count = g_pTriggerObjects[index].core->restoreEnter->count;
            messages = g_pTriggerObjects[index].core->restoreEnter->messages;
        } else if (!restore && core->enter) {
            count = core->enter->count;
            messages = core->enter->messages;
        }
        for (i = 0; i < count; i++, messages++)
            BSSendMessage(*messages, g_pTriggerObjects[index].bsObject, trigger, object->m_object, 0);
        if (trigger->core->type == 5 && trigger->core->crc == 0x2070a66d && !restore)
            ((CPlayerObject*)object->GetSceneNode())->SetClimbingState(true);
    } else {
        switch (core->id) {
        case 0x4d078f23:
            if (!restore) {
                const CWorldObject::SAcquireSet set = {((BPDAcquireRecord*)g_pTriggerObjects[index].core)->acquire[0], ((BPDAcquireRecord*)g_pTriggerObjects[index].core)->acquire[1], ((BPDAcquireRecord*)g_pTriggerObjects[index].core)->acquire[2], ((BPDAcquireRecord*)g_pTriggerObjects[index].core)->acquire[3]};
                static_cast<CWorldObject*>(g_scene.m_world)->Acquire(set, true);
            }
            break;
        }
    }
}
inline void LeaveTrigger(BSGO_Basic* object, unsigned short entry, bool restore) {
    unsigned int count = 0;
    unsigned int* messages = 0;
    unsigned int index = entry & 0x7FFF;
    unsigned int i;
    TriggerObject_struct* trigger;
    if ((entry & 0x8000) >> 15) {
        IMovingSceneNode* node = object->GetSceneNode()->AsMovingNode();
        if (node)
            node->ExitLightVolume(&g_pLightVolumes[index]);
        return;
    }
    if (!g_pTriggerObjects[index].core->type)
    return;
    if (restore && g_pTriggerObjects[index].core->restoreLeave) {
        count = g_pTriggerObjects[index].core->restoreLeave->count;
        messages = g_pTriggerObjects[index].core->restoreLeave->messages;
    } else if (!restore && g_pTriggerObjects[index].core->leave) {
        count = g_pTriggerObjects[index].core->leave->count;
        messages = g_pTriggerObjects[index].core->leave->messages;
    }
    trigger = &g_pTriggerObjects[index];
    for (i = 0; i < count; i++, messages++)
        BSSendMessage(*messages, g_pTriggerObjects[index].bsObject, trigger, object->m_object, 0);
    if (trigger->core->type == 5 && trigger->core->crc == 0x2070a66d && !restore)
        ((CPlayerObject*)object->GetSceneNode())->SetClimbingState(false);
}

bool IsPointInLightVolume(const BPDLightVolume& volume, const CVector3& point) {
    PropPlane4* plane = volume.planes;
    for (int i = 0; i < volume.planeCount; i++, plane++) {
        if (plane->x * point.d.v[0] + plane->y * point.d.v[1] + plane->z * point.d.v[2] + plane->d < 0.0)
            return false;
    }
    return true;
}

static inline void Set3(float& a, float& b, float& c, float x, float y, float z) { a = x; b = y; c = z; }

static inline void Dots(float& d0, float& d1, float& d2, const CVector3& r0, const CVector3& r1, const CVector3& r2, float dx, float dy, float dz) {
    Set3(d0, d1, d2, r0.Dot(dx, dy, dz), r1.Dot(dx, dy, dz), r2.Dot(dx, dy, dz));
}

static inline void ToLocal(const CMatrix& m, const CVector3& point, float& d0, float& d1, float& d2) {
    CVector3 pos;
    pos = m.GetRow(3);
    float dy = point.d.v[1] - pos.d.v[1];
    float dx = point.d.v[0] - pos.d.v[0];
    float dz = point.d.v[2] - pos.d.v[2];
    Dots(d0, d1, d2, m.GetRow(0), m.GetRow(1), m.GetRow(2), dx, dy, dz);
}

bool IsPointInTrigger(const CVector3& point, const TriggerObject_struct* trigger) {
    MOH_core_Struct* core = trigger->core;
    CVector3 center(core->position[0], core->position[1], core->position[2]);
    bool result;
    float dy;
    float dx;
    float dz;
    float radius;
    float bottom;
    float top;
    switch (core->shape) {
    case 0: {
        dx = point.d.v[0] - center.d.v[0];
        dy = point.d.v[1] - center.d.v[1];
        dz = point.d.v[2] - center.d.v[2];
        radius = core->size[0] / 16.0f;
        if (dx * dx + dy * dy + dz * dz > radius * radius)
            result = false;
        else
            result = true;
        break;
    }
    case 1: {
        radius = core->size[0] / 16.0f;
        dy = point.d.v[1] - center.d.v[1];
        dx = point.d.v[0] - center.d.v[0];
        bottom = core->size[2] / 16.0f;
        dz = point.d.v[2] - center.d.v[2];
        top = core->size[1] / 16.0f;
        if (dx * dx + dy * dy > radius * radius)
            result = false;
        else if (dz <= top && dz >= bottom)
            result = true;
        else
            result = false;
        break;
    }
    case 2: {
        CMatrix matrix;
        trigger->core->rotation.GetMatrix(matrix);
        matrix.SetPos(CVector3(trigger->core->position[0], trigger->core->position[1], trigger->core->position[2]));
        core = trigger->core;
        float hx;
        float hy;
        float hz;
        Set3(hz, hy, hx, core->size[1] / 16.0f / 2.0f, -(core->size[2] / 16.0f) / 2.0f, core->size[0] / 16.0f / 2.0f);
        float d0;
        float d1;
        float d2;
        ToLocal(matrix, point, d0, d1, d2);
        if (d0 > hx || d0 < -hx)
            result = false;
        else if (d1 > hy || d1 < -hy)
            result = false;
        else if (d2 <= hy && d2 >= -hz)
            result = true;
        else
            result = false;
        break;
    }
    default:
        result = false;
        break;
    }
    return result;
}

static inline void SendMessages(unsigned short* trigger, bool activate, BSGO_Basic* object, unsigned int* messages = 0, unsigned int count = 0) {
    unsigned int i;
    unsigned int index = *trigger & 0x7FFF;
    if ((*trigger & 0x8000) >> 15)
        return;
    if (!g_pTriggerObjects[index].core->type)
        return;
    if (activate && g_pTriggerObjects[index].core->activate) {
        count = g_pTriggerObjects[index].core->activate->count;
        messages = g_pTriggerObjects[index].core->activate->messages;
    } else if (!activate && g_pTriggerObjects[index].core->deactivate) {
        count = g_pTriggerObjects[index].core->deactivate->count;
        messages = g_pTriggerObjects[index].core->deactivate->messages;
    }
    for (i = 0; i < count; i++, messages++) {
        BSSendMessage(*messages, g_pTriggerObjects[index].bsObject, &g_pTriggerObjects[index], object->m_object, 0);
    }
}

void TriggerActivateMessages(BSGO_Basic* object, bool activate) {
    unsigned short* trigger;
    unsigned short* end;
    _ProximityData* proximity;
    unsigned int mask;
    unsigned int bit;
    proximity = object->GetProximityData();
    bit = 1;
    mask = proximity->triggers;
    end = proximity->leaf->triggers + proximity->leaf->triggerCount;
    for (trigger = proximity->leaf->triggers; trigger != end; trigger++, bit <<= 1) {
        if (mask & bit)
            SendMessages(trigger, activate, object);
    }
}

void TriggerEnterAndLeaveMessages(BSGO_Basic* object, bool restore) {
    _ProximityData* proximity = object->GetProximityData();
    if (proximity->leaf == proximity->previousLeaf || !proximity->previousLeaf) {
        unsigned int changed = proximity->triggers ^ proximity->previousTriggers;
        int entered = changed & proximity->triggers;
        int left = changed & proximity->previousTriggers;
        int i;
        for (i = 0; entered; entered >>= 1, i++) {
            if (entered & 1)
                EnterTrigger(object, proximity->leaf->triggers[i], restore);
        }
        for (i = 0; left; left >>= 1, i++) {
            if (left & 1)
                LeaveTrigger(object, proximity->leaf->triggers[i], restore);
        }
    } else {
        unsigned short* current;
        unsigned short* previous;
        unsigned short* currentEnd;
        unsigned short* previousEnd;
        unsigned int currentBit;
        unsigned int previousBit;
        unsigned int currentMask;
        unsigned int previousMask;
        current = proximity->leaf->triggers;
        previous = proximity->previousLeaf->triggers;
        currentMask = proximity->triggers;
        previousMask = proximity->previousTriggers;
        currentEnd = proximity->leaf->triggers + proximity->leaf->triggerCount;
        previousEnd = proximity->previousLeaf->triggers + proximity->previousLeaf->triggerCount;
        currentBit = 1;
        previousBit = 1;
        for (;;) {
            if (current == currentEnd || previous == previousEnd)
                break;
            if (*current < *previous) {
                if (currentBit & currentMask)
                    EnterTrigger(object, *current, restore);
                currentBit <<= 1;
                current++;
            } else if (*current > *previous) {
                if (previousBit & previousMask)
                    LeaveTrigger(object, *previous, restore);
                previousBit <<= 1;
                previous++;
            } else {
                unsigned int inCurrent = currentBit & currentMask;
                unsigned int inPrevious = previousBit & previousMask;
                if (inCurrent && !inPrevious)
                    EnterTrigger(object, *current, restore);
                else if (inPrevious && !inCurrent)
                    LeaveTrigger(object, *previous, restore);
                currentBit <<= 1;
                previousBit <<= 1;
                current++;
                previous++;
            }
        }
        for (; current != currentEnd; current++) {
            if (currentMask & currentBit)
                EnterTrigger(object, *current, restore);
            currentBit <<= 1;
        }
        for (; previous != previousEnd; previous++) {
            if (previousMask & previousBit)
                LeaveTrigger(object, *previous, restore);
            previousBit <<= 1;
        }
    }
}

void CheckLeafsTriggers(const _PropBSPLeaf* leaf, const CVector3& point, _ProximityData* data, bool a, bool b) {
    unsigned int bit = 1;
    unsigned int inside = 0;
    for (unsigned int i = 0; i < leaf->triggerCount; i++) {
        unsigned short entry = leaf->triggers[i];
        unsigned int index = entry & 0x7fff;
        if ((entry >> 15) & 1) {
            if (IsPointInLightVolume(g_pLightVolumes[index], point))
                inside |= bit;
        } else if (a && !b) {
            TriggerObject_struct* trigger = &g_pTriggerObjects[index];
            MOH_core_Struct* core = trigger->core;
            if (core->type != 0 && (core->restoreEnter || core->restoreLeave || core->activate) && IsPointInTrigger(point, trigger))
                inside |= bit;
        } else if (!b) {
            TriggerObject_struct* trigger = &g_pTriggerObjects[index];
            MOH_core_Struct* core = trigger->core;
            int type = core->type;
            if (type == 0 || core->enter || core->leave || core->deactivate) {
                if (IsPointInTrigger(point, trigger))
                    inside |= bit;
            } else if (type == 5) {
                if (core->crc == 0x2070a66d && IsPointInTrigger(point, trigger))
                    inside |= bit;
            }
        }
        bit <<= 1;
    }
    data->previousTriggers = data->triggers;
    data->triggers = inside;
    data->previousLeaf = data->leaf;
    data->leaf = (_PropBSPLeaf*)leaf;
}

inline bool IsInLeaf(const _PropBSPLeaf* leaf, const CVector3& pos) {
    if (leaf && pos.d.v[0] <= leaf->maxX && pos.d.v[0] >= leaf->minX && pos.d.v[1] <= leaf->maxY && pos.d.v[1] >= leaf->minY)
        return true;
    return false;
}

inline bool IsInFront(const _PropBSPNode* node, float y, float x, bool axis) {
    if (axis) {
        if (y > node->split)
            return true;
        return false;
    }
    if (x > node->split)
        return true;
    return false;
}

void ForceUpdateProximityTriggerStatus(BSGO_Basic* object, bool flag) {
    _ProximityData* data = object->GetProximityData();
    if (!data)
        return;
    if (object->m_object && object->m_object->uniqueID == -1)
        return;
    CVector3 pos;
    object->GetSceneNode()->GetPosition(pos);
    if (IsInLeaf(data->leaf, pos)) {
        CheckLeafsTriggers(data->leaf, pos, data, true, flag);
        TriggerEnterAndLeaveMessages(object, true);
        return;
    }
    float x;
    float y = pos.d.v[1];
    _PropBSPNode* node;
    bool axis = true;
    x = pos.d.v[0];
    node = g_pPBSPHead;
    for (;;) {
        if (IsInFront(node, y, x, axis)) {
            if (node->backIsLeaf) {
                CheckLeafsTriggers(node->back.leaf, pos, data, true, flag);
                break;
            }
            node = node->back.node;
        } else {
            if (node->frontIsLeaf) {
                CheckLeafsTriggers(node->front.leaf, pos, data, true, flag);
                break;
            }
            node = node->front.node;
        }
        axis = axis == false;
    }
    TriggerEnterAndLeaveMessages(object, true);
}

struct CTriggerUser {
    unsigned char unknown000[0x1e0];
    unsigned char bit7 : 1;
    unsigned char bit6 : 1;
    unsigned char bit5 : 1;
    unsigned char bit4 : 1;
    unsigned char bit3 : 1;
    unsigned char bit2 : 1;
};

inline bool UsesTriggers(const CTriggerUser* user) {
    bool result = false;
    if (user->bit6 || user->bit5 || user->bit2)
        result = true;
    return result;
}

inline void UpdateStatus(BSGO_Basic* object, bool a, bool b) {
    _ProximityData* data = object->GetProximityData();
    if (!data)
        return;
    if (object->m_object && object->m_object->uniqueID == -1)
        return;
    CVector3 pos;
    object->GetSceneNode()->GetPosition(pos);
    if (IsInLeaf(data->leaf, pos)) {
        CheckLeafsTriggers(data->leaf, pos, data, a, b);
        TriggerEnterAndLeaveMessages(object, a);
        return;
    }
    float y = pos.d.v[1];
    bool axis = true;
    float x = pos.d.v[0];
    _PropBSPNode* node = g_pPBSPHead;
    for (;;) {
        if (IsInFront(node, y, x, axis)) {
            if (node->backIsLeaf) {
                CheckLeafsTriggers(node->back.leaf, pos, data, a, b);
                break;
            }
            node = node->back.node;
        } else {
            if (node->frontIsLeaf) {
                CheckLeafsTriggers(node->front.leaf, pos, data, a, b);
                break;
            }
            node = node->front.node;
        }
        axis = !axis;
    }
    TriggerEnterAndLeaveMessages(object, a);
}

inline void UpdatePlayerStatus(CPlayerObject* player, bool a, bool b) {
    BSGO_Basic* object = &player->m_scriptObject;
    _ProximityData* data = object->GetProximityData();
    if (!data)
        return;
    if (object->m_object && object->m_object->uniqueID == -1)
        return;
    CVector3 pos;
    object->GetSceneNode()->GetPosition(pos);
    if (IsInLeaf(data->leaf, pos)) {
        CheckLeafsTriggers(data->leaf, pos, data, a, b);
        TriggerEnterAndLeaveMessages(object, a);
        return;
    }
    float y = pos.d.v[1];
    bool axis = true;
    float x = pos.d.v[0];
    _PropBSPNode* node = g_pPBSPHead;
    for (;;) {
        if (IsInFront(node, y, x, axis)) {
            if (node->backIsLeaf) {
                CheckLeafsTriggers(node->back.leaf, pos, data, a, b);
                break;
            }
            node = node->back.node;
        } else {
            if (node->frontIsLeaf) {
                CheckLeafsTriggers(node->front.leaf, pos, data, a, b);
                break;
            }
            node = node->front.node;
        }
        axis = axis == false;
    }
    TriggerEnterAndLeaveMessages(object, a);
}
void UpdateProximityTriggerStatus() {
    int i;
    BSGO_Basic* user;
    if (g_PopUpMsgTimer > 0)
        g_PopUpMsgTimer--;
    for (i = 0; i < g_scene.m_playerCount; i++) {
        CPlayerObject* player = g_scene.GetPlayer(i);
        if (player && player->m_triggerChecks)
            UpdatePlayerStatus(player, false, false);
    }
    for (user = g_pGermanList; user; user = user->m_next)
        UpdateStatus(user, true, false);
    for (user = g_pBoxList; user; user = user->m_next) {
        CTriggerUser* t = (CTriggerUser*)user->GetSceneNode()->AsStaticObject();
        if (t && UsesTriggers(t))
            UpdateStatus(user, true, false);
    }
    for (user = g_pTankList; user; user = user->m_next) {
        CTriggerUser* t = (CTriggerUser*)user->GetSceneNode()->AsHierObject();
        if (t && UsesTriggers(t))
            UpdateStatus(user, true, false);
    }
}
