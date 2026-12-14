// A fragment of anim_callback.cpp (0x8005fb58): CAnimCallbacks::death_cb
// (on event 0 gathers the list entries that suit the bullet, keeps those for
// the posture, the location and the intensity, one pass each, picks one of the
// rest at random by weight, or the first entry with a warning when none is
// left, sets the result bit the animation may carry by its chance in percent
// and starts the animation), CAnimCallbacks::turn_cb
// (on event 0 picks the turn animation through _TurnFindTurnAnimInfo - its
// 7th argument is read as a float - starts it, scales its sequence by the
// returned speed, keeps the per-frame yaw step, clears flag 0x10 of the
// object, remembers whether to face the target (the float is 0) and, when
// the owner has a move pending, starts moving it toward its target over the
// turn's duration; on event 2, while the state is current, either turns the
// owner toward its AI target (stored position raised by 1, or the target's
// position) like pathing_cb, or applies the yaw step and continues the move;
// on event 1 clears the step), then CAnimCallbacks::pathing_cb
// (on event 0 starts the first entry, flagging the state when the animated
// object's skinned animation has an owner, and keeps the channel in the
// state's memory; on event 2, while the state is current and a turn is
// pending with none under way, turns the owner toward its target: the
// 24-bit yaw difference in degrees, wrapped to +-180 and clamped to 6 degrees
// times the time argument, added in radians, and the channel's yaw reset),
// then the weak CAnimated::AsAnimSkinned it calls (emitted after it), then
// CAnimCallbacks::random_cb
// (on event 0, starts the list entry picked at random by the entries' weights
// against the first entry's total) and face_cb (on event 0, starts the first
// entry), each passing 1.0 as the last argument (its meaning is unknown) and
// returning 0; the empty cases (1 and 2, or 1 and 3 in pathing_cb) are
// inferred from the switches' comparison trees. The animated object, its
// owner (CAnimObject), the soldier and the channels are the shared headers
// (CSoldierObject.h, AnimRuntime.h); the owner's AsSoldierObject is ISceneNode's
// inline, whose weak copy the original keeps in Moh2; the AI object is still
// an inferred view. Then AnimCallback_Init, which
// fills the file's state-selection table (nine state ids with their
// CAnimCallbacks selection callbacks, pathing_cb serving two states), passes
// the file's state definition to the animation system and registers the
// finish callback. The table and the definition are file-local in the
// original. The callbacks are named by the mangled symbols; the table entry
// layout (id, callback) and the definition view are inferred, and the
// callback result types are not known.
// Inferred views: a state's animation list (a count, then 12-byte entries of
// animation, flags and weight record).


#include "game/CVector3.h"
#include "game/CSoldierObject.h"
#include "game/CAIFilterRealPosition.h"

// Inferred: the AI object the soldier's doodad filter points at (members by
// offset; no shared header yet).
class CAIObject {
public:
    unsigned char unknown000[192];
    bool m_targetStored;
    unsigned char unknown0c1[3];
    CAIObject* m_target;
    unsigned char unknown0c8[40];
    CAIFilterRealPosition m_unknown0f0;
    unsigned char unknown100[80];
    CAIFilterRealPosition m_unknown150;
};

#include "game/CAIFilterObject.h"

inline bool HasTarget(CAIObject* ai) {
    return ai && (ai->m_targetStored || ai->m_target);
}

#include "game/AnimFile.h"
#include "game/AnimRuntime.h"

#include "game/CAnimCallbacks.h"


typedef int (*AnimStateSelFunc)(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);

// Inferred: a state id and its selection callback (8 bytes each, nine
// entries); the 8-byte state definition passed to the animation system.
struct AnimStateSelView {
    int state;
    AnimStateSelFunc callback;
};

struct AnimStateDefView {
    unsigned char unknown00[8];
};

extern AnimStateSelView _AnimObj_StateSelFuncArray[9];
extern AnimStateDefView _AnimObj_StateDef;

extern "C" void AnimStSetCallbackTable(AnimStateDefView*);
extern "C" void AnimStRegisterFinishCallback(int (*)(unsigned short, void*));

extern "C" int rand();
void DebugMsg(const char*, ...);
extern "C" int AnimChanStartAnim(AnimObjHdr_t*, AnimChannel_t*, void*, unsigned short, unsigned short, void*, float);
extern "C" void* AnimStGetStateUserMemory(AnimStInfo_t*, unsigned short);
extern "C" void AnimStSetStateFlags(AnimStInfo_t*, unsigned short, int);
extern "C" unsigned short AnimStGetCurrentState(AnimStInfo_t*);
int MathArcTan2(float, float);
extern "C" void AnimSeqScaleDuration(void*, float);

// Inferred: the per-state memory keeps the started channel.
struct PathingStateView {
    unsigned char unknown00[4];
    int channel;
};

// Inferred: the death callback's record (passed as the 7th argument; the
// fields are named from the warning message) and the death animations' plug-in
// records (AnimFilePluginData_t's head and nine words: bit masks of the
// bullets, locations, postures and intensities an animation suits, a result
// mask with its chance in percent, and a weight).
struct DeathInfoView {
    int intensity;
    unsigned char unknown04[4];
    int bullet;
    int location;
    int posture;
    int result;
};

struct AnimDeathPlugin_t {  // death_cb
    unsigned short version;
    unsigned short length;
    unsigned int locations;
    unsigned char unknown08[4];
    unsigned int postures[2];
    unsigned int intensities;
    unsigned int bullets;
    unsigned int results;
    unsigned int chance;
    unsigned int weight;
};

int CAnimCallbacks::death_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                             AnimChannel_t* channel, void* user, unsigned long event, void* data, float) {
    unsigned int i;
    unsigned int kept;
    int count;
    int pick;
    AnimDeathPlugin_t* chosen;
    unsigned int total;
    int index;
    DeathInfoView* death = (DeathInfoView*)data;
    int candidates[256];
    int weights[256];
    switch (event) {
    case 0: {
        switch (death->bullet) {
        case 2:
        case 6:
        case 18:
        case 19:
        case 20:
            for (i = 0, kept = 0; i < list->count; i++) {
                if (((AnimDeathPlugin_t*)list->entries[i].data)->bullets & 0x40)
                    candidates[kept++] = i;
            }
            break;
        case 3:
        case 24:
            for (i = 0, kept = 0; i < list->count; i++) {
                if (((AnimDeathPlugin_t*)list->entries[i].data)->bullets & 8)
                    candidates[kept++] = i;
            }
            break;
        default:
            for (i = 0, kept = 0; i < list->count; i++) {
                unsigned int bullets = ((AnimDeathPlugin_t*)list->entries[i].data)->bullets;
                if (!bullets || (bullets & (1 << death->bullet)))
                    candidates[kept++] = i;
            }
            break;
        }
        count = kept;
        for (i = 0, kept = 0; i < count; i++) {
            AnimDeathPlugin_t* info = (AnimDeathPlugin_t*)list->entries[candidates[i]].data;
            if ((!info->postures[0] && !info->postures[1]) || (info->postures[death->posture / 32] & (1 << death->posture % 32)))
                candidates[kept++] = candidates[i];
        }
        count = kept;
        for (i = 0, kept = 0; i < count; i++) {
            unsigned int locations = ((AnimDeathPlugin_t*)list->entries[candidates[i]].data)->locations;
            if (!locations || (locations & (1 << death->location)))
                candidates[kept++] = candidates[i];
        }
        count = kept;
        for (i = 0, kept = 0, total = 0; i < count; i++) {
            index = candidates[i];
            if (!((AnimDeathPlugin_t*)list->entries[candidates[i]].data)->intensities ||
                (((AnimDeathPlugin_t*)list->entries[index].data)->intensities & (1 << death->intensity))) {
                AnimDeathPlugin_t* info = (AnimDeathPlugin_t*)list->entries[candidates[i]].data;
                candidates[kept] = candidates[i];
                total += info->weight;
                weights[kept++] = info->weight;
            }
        }
        if (!kept || !total) {
            DebugMsg("ANIM WARNING***\nBullet: %d, Posture: %d, Location: %d, Intensity: %d\nEND OF WARNING***\n",
                     death->bullet, death->posture, death->location, death->intensity);
            kept = 1;
            candidates[0] = 0;
        }
        if (kept == 1) {
            pick = 0;
        } else {
            unsigned int r = rand() % total;
            unsigned int sum = 0;
            pick = 0;
            while (r >= sum + weights[pick])
                sum += weights[pick++];
        }
        chosen = (AnimDeathPlugin_t*)list->entries[candidates[pick]].data;
        death->result = 0;
        if (chosen->results && (unsigned int)(rand() % 100) < chosen->chance) {
            int bit = 0;
            while (!(chosen->results & (1 << bit)))
                bit++;
            death->result = bit + 1;
        }
        AnimChanStartAnim(header, channel, list->entries[candidates[pick]].file, list->entries[candidates[pick]].id, state, user, 1.0f);
        break;
    }
    case 1:
    case 2:
        break;
    }
    return 0;
}

// Inferred: the turn state's memory (the started channel, the frame step,
// the remaining and total move time, whether to face the target, whether a
// move is under way and the move's destination).
struct TurnStateView {
    unsigned char unknown00[4];
    int channel;
    int step;
    float remaining;
    float total;
    bool face;
    bool moving;
    unsigned char unknown16[2];
    CAIFilterRealPosition destination;
};

int CAnimCallbacks::turn_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                            AnimChannel_t* channel, void* user, unsigned long event, void* extra, float time) {
    CAnimSkinned* skinned = (CAnimSkinned*)user;
    CAnimated* animated = (CAnimated*)user;
    CAnimObject* owner = skinned->m_animObject;
    float duration;
    float speed;
    long frames;
    float unknownA = 0.0f;
    float unknownB = 0.0f;
    TurnStateView* memory = (TurnStateView*)AnimStGetStateUserMemory(&animated->m_stateMachine, state);
    switch (event) {
    case 0: {
        AnimStSetStateFlags(&animated->m_stateMachine, state, 1);
        unsigned short index = _TurnFindTurnAnimInfo(list, owner, state, &frames, &duration, &speed, &unknownA, &unknownB, *(float*)&extra);
        memory->channel = AnimChanStartAnim(header, channel, list->entries[index].file, list->entries[index].id, state, user, 1.0f);
        AnimSeqScaleDuration(&skinned->m_channels[memory->channel].seq, 1.0f / speed);
        memory->step = frames / duration;
        animated->m_flags &= ~0x10;
        if (*(float*)&extra == 0.0f)
            memory->face = 1;
        else
            memory->face = 0;
        if (owner->m_movePending) {
            memory->moving = 1;
            owner->m_movePending = 0;
            memory->destination.x = owner->m_moveTarget.d.v[0];
            memory->destination.y = owner->m_moveTarget.d.v[1];
            memory->destination.z = owner->m_moveTarget.d.v[2];
            float dx = memory->destination.x;
            float dy = memory->destination.y;
            float dz = memory->destination.z;
            dx -= owner->m_lastPosition.d.v[0];
            dy -= owner->m_lastPosition.d.v[1];
            dz -= owner->m_lastPosition.d.v[2];
            memory->total = duration;
            memory->remaining = duration;
            float step = time;
            if (time > memory->remaining)
                step = memory->remaining;
            float ratio = step / memory->remaining;
            memory->remaining -= step;
            float progress = memory->remaining / memory->total;
            owner->m_animScale = progress;
            float scale = (1.0f - progress) * ratio;
            owner->m_animDelta.d.v[0] = scale * dx;
            owner->m_animDelta.d.v[1] = scale * dy;
            owner->m_animDelta.d.v[2] = scale * dz;
        } else {
            memory->moving = 0;
        }
        break;
    }
    case 2:
        if (state == AnimStGetCurrentState(&animated->m_stateMachine)) {
            CVector3 target;
            CVector3 move;
            CVector3 position;
            CVector3 delta;
            if (memory->face) {
                CSoldierObject* soldier = owner->AsSoldierObject();
                if (!soldier)
                    return 0;
                CAIObject* ai = soldier->GetAIDoodad()->m_filter->m_aiObject;
                if (HasTarget(ai)) {
                    if (!ai->m_target) {
                        float x = ai->m_unknown150.x;
                        float z = ai->m_unknown150.z;
                        float y = ai->m_unknown150.y;
                        target.d.v[0] = x;
                        target.d.v[1] = y;
                        target.d.v[2] = z;
                        target.d.v[2] += 1.0f;
                    } else {
                        float x = ai->m_unknown0f0.x;
                        float z = ai->m_unknown0f0.z;
                        float y = ai->m_unknown0f0.y;
                        // The union's members through a reference: written directly (target.d.v[0] = x or
                        // target.d.c.x = x), the stores keep source order and both branches schedule differently.
                        CVector3XYZW& t = target.d.c;
                        t.x = x;
                        t.y = y;
                        t.z = z;
                    }
                    owner->m_moveTarget = target;
                    delta = owner->m_moveTarget;
                    position = owner->m_tm.pos;
                    delta -= position;
                    int yaw = MathArcTan2(-delta.d.v[0], delta.d.v[1]);
                    float angle = 360.0f * (int)(((yaw & 0xffffff) - owner->m_yaw) & 0xffffff) / 16777216.0f;
                    if (angle > 180.0f)
                        angle -= 360.0f;
                    if (angle > 6.0f * time)
                        angle = 6.0f * time;
                    else if (angle < -6.0f * time)
                        angle = -6.0f * time;
                    owner->m_turn += 0.017453292f * angle;
                    skinned->m_channels[memory->channel].angle = owner->m_yaw;
                    owner->m_noRotation = 1;
                }
            } else {
                owner->m_turn += 6.2831855f * memory->step / 16777216.0f * time;
                skinned->m_channels[memory->channel].angle =
                    (skinned->m_channels[memory->channel].angle + (int)(memory->step * time)) & 0xffffff;
                if (memory->moving) {
                    move.d.v[0] = memory->destination.x;
                    move.d.v[1] = memory->destination.y;
                    move.d.v[2] = memory->destination.z;
                    move.d.v[0] = move.d.v[0] - owner->m_lastPosition.d.v[0];
                    move.d.v[1] = move.d.v[1] - owner->m_lastPosition.d.v[1];
                    move.d.v[2] = move.d.v[2] - owner->m_lastPosition.d.v[2];
                    if (memory->remaining > 0.0f) {
                        float step = time;
                        if (time > memory->remaining)
                            step = memory->remaining;
                        float ratio = step / memory->remaining;
                        memory->remaining -= step;
                        float progress = memory->remaining / memory->total;
                        owner->m_animScale = progress;
                        float scale = (1.0f - progress) * ratio;
                        owner->m_animDelta.d.v[0] = scale * move.d.v[0];
                        owner->m_animDelta.d.v[1] = scale * move.d.v[1];
                        owner->m_animDelta.d.v[2] = scale * move.d.v[2];
                    } else {
                        owner->m_animScale = 0.0f;
                        owner->m_animDelta = move;
                    }
                }
            }
            if (animated->m_flags & 0x10) {
                memory->step = 0;
                memory->remaining = 0.0f;
            }
        }
        break;
    case 1:
        if (state == AnimStGetCurrentState(&animated->m_stateMachine))
            memory->step = 0;
        break;
    }
    return 0;
}

int CAnimCallbacks::pathing_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                               AnimChannel_t* channel, void* user, unsigned long event, void*, float time) {
    CAnimated* animated = (CAnimated*)user;
    CAnimSkinned* skinned = animated->AsAnimSkinned();
    CAnimObject* owner = skinned ? skinned->m_animObject : 0;
    PathingStateView* memory = (PathingStateView*)AnimStGetStateUserMemory(&animated->m_stateMachine, state);
    switch (event) {
    case 0:
        if (owner)
            AnimStSetStateFlags(&animated->m_stateMachine, state, 1);
        memory->channel = AnimChanStartAnim(header, channel, list->entries[0].file, list->entries[0].id, state, user, 1.0f);
        break;
    case 1:
        break;
    case 3:
        break;
    case 2:
        if (owner && state == AnimStGetCurrentState(&animated->m_stateMachine)) {
            if (owner->m_hasMoveTarget && !owner->m_noRotation && !owner->m_turn) {
                CVector3 position;
                CVector3 delta;
                delta = owner->m_moveTarget;
                position = owner->m_tm.pos;
                delta -= position;
                int yaw = MathArcTan2(-delta.d.v[0], delta.d.v[1]);
                float angle = 360.0f * (int)(((yaw & 0xffffff) - owner->m_yaw) & 0xffffff) / 16777216.0f;
                if (angle > 180.0f)
                    angle -= 360.0f;
                if (angle > 6.0f * time)
                    angle = 6.0f * time;
                else if (angle < -6.0f * time)
                    angle = -6.0f * time;
                owner->m_turn += 0.017453292f * angle;
                skinned->m_channels[memory->channel].angle = owner->m_yaw;
            }
            owner->m_hasMoveTarget = 0;
        }
        break;
    }
    return 0;
}

int CAnimCallbacks::random_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                              AnimChannel_t* channel, void* user, unsigned long event, void*, float) {
    switch (event) {
    case 0: {
        AnimRandomPlugin_t* info = (AnimRandomPlugin_t*)list->entries[0].data;
        unsigned int pick = rand() % info->totalWeight;
        int i = 0;
        unsigned int sum = 0;
        while (i < list->count - 1 && info->weight + sum <= pick) {
            sum += info->weight;
            info = (AnimRandomPlugin_t*)list->entries[++i].data;
        }
        AnimChanStartAnim(header, channel, list->entries[i].file, list->entries[i].id, state, user, 1.0f);
        break;
    }
    case 1:
    case 2:
        break;
    }
    return 0;
}

int CAnimCallbacks::face_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                            AnimChannel_t* channel, void* user, unsigned long event, void*, float) {
    switch (event) {
    case 0:
        AnimChanStartAnim(header, channel, list->entries[0].file, list->entries[0].id, state, user, 1.0f);
        break;
    case 1:
    case 2:
        break;
    }
    return 0;
}

void AnimCallback_Init() {
    _AnimObj_StateSelFuncArray[0].state = 1000;
    _AnimObj_StateSelFuncArray[0].callback = CAnimCallbacks::pathing_cb;
    _AnimObj_StateSelFuncArray[1].state = 1100;
    _AnimObj_StateSelFuncArray[1].callback = CAnimCallbacks::random_cb;
    _AnimObj_StateSelFuncArray[2].state = 1001;
    _AnimObj_StateSelFuncArray[2].callback = CAnimCallbacks::turn_cb;
    _AnimObj_StateSelFuncArray[3].state = 1200;
    _AnimObj_StateSelFuncArray[3].callback = CAnimCallbacks::death_cb;
    _AnimObj_StateSelFuncArray[4].state = 1300;
    _AnimObj_StateSelFuncArray[4].callback = CAnimCallbacks::weapon_cb;
    _AnimObj_StateSelFuncArray[5].state = 1002;
    _AnimObj_StateSelFuncArray[5].callback = CAnimCallbacks::aim_cb;
    _AnimObj_StateSelFuncArray[6].state = 1010;
    _AnimObj_StateSelFuncArray[6].callback = CAnimCallbacks::face_cb;
    _AnimObj_StateSelFuncArray[7].state = 1020;
    _AnimObj_StateSelFuncArray[7].callback = CAnimCallbacks::pathing_cb;
    _AnimObj_StateSelFuncArray[8].state = 1400;
    _AnimObj_StateSelFuncArray[8].callback = CAnimCallbacks::floco_cb;
    AnimStSetCallbackTable(&_AnimObj_StateDef);
    AnimStRegisterFinishCallback(CAnimCallbacks::animfinish_cb);
}
