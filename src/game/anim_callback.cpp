// anim_callback.cpp, the whole file (0x8005de58..0x800609a0): CAnimCallbacks' state-selection callbacks and their set-up.
// Compiled with -inline auto,deferred: functions are emitted in reverse source order, so the source runs from the end of
// the image to its start.
//
// A callback gets the state's animation list, the object's header and channels, the animated object, an event (0 the
// state starts, 2 a frame, 1 it ends) and the time; AnimCallback_Init registers them by state id. The names come from
// the mangled symbols; the record views, the events' meaning and the result types are inferred.
#include "game/AnimFile.h"
#include "game/CAnimCallbacks.h"
#include "game/CVector3.h"
#include "game/CAnimObject.h"
#include "game/CAnimated.h"
#include "game/AnimRuntime.h"
#include "game/CAnimatedPlayer.h"
#include "game/CSoldierObject.h"
#include "game/CAIFilterObject.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CPlayerObject.h"
#include "game/CAnimDatabase.h"

inline void ChangeEndian(short& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
#endif
}

inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline void ChangeEndian(unsigned short& value) {
    ChangeEndian(*reinterpret_cast<short*>(&value));
}

template <class T> inline void ChangeEndian(T& value) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

typedef int (*AnimStateSelFunc)(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);

// Inferred inlines: the 2D cross product, and the barycentric weights of
// (x, y) in the triangle of the origin and the corners (bx, by) and (cx, cy)
// (the doubled area is -2). Written with the differences as call arguments.
inline float Cross2(float ax, float ay, float bx, float by) { return ax * by - bx * ay; }
static inline void TriangleBlend(float x, float y, float bx, float by, float cx, float cy,
                                 float& wa, float& wb, float& wc) {
    float k = -0.5f;
    wa = k * Cross2(bx - x, by - y, cx - x, cy - y);
    wb = k * Cross2(cx - x, cy - y, -x, -y);
    wc = k * Cross2(-x, -y, bx - x, by - y);
}

/* inferred: a second copy of TriangleBlend for the (-1, 1), (1, 1) triangle, whose
   original computes -y before bx - x (two inline copies that compile differently) */
inline float Neg(float v) { return -v; }
static inline void TriangleBlendB(float x, float y, float bx, float by, float cx, float cy,
                                  float& wa, float& wb, float& wc) {
    float k = -0.5f;
    wa = k * Cross2(bx - x, by - y, cx - x, cy - y);
    wb = k * Cross2(cx - x, cy - y, Neg(x), Neg(y));
    wc = k * Cross2(Neg(x), Neg(y), bx - x, by - y);
}

long MathArcTan2(float, float);
void DebugMsg(const char*, ...);

extern "C" double tan(double);
extern "C" double sin(double);
extern "C" double cos(double);
extern "C" int AnimChanStartAnim(AnimObjHdr_t*, AnimChannel_t*, void*, unsigned short, unsigned short, void*, float);
extern "C" void* AnimStGetStateUserMemory(AnimStInfo_t*, unsigned short);
extern "C" void AnimStSetStateFlags(AnimStInfo_t*, unsigned short, int);
extern "C" unsigned short AnimStGetCurrentState(AnimStInfo_t*);
extern "C" void AnimWgtSet(void*, int, int, float, float);
void _find_aim_blend_values(float, float, float*);

#define X(a) (a).d.v[0]
#define Y(a) (a).d.v[1]
#define Z(a) (a).d.v[2]

// Inferred: the AI object the soldier's doodad filter points at (members by offset; no shared header yet).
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
    unsigned char unknown160[80];
    unsigned int m_flags;
};

// Inferred: the aim state's memory: the target last aimed at, and the five blended animations' channels and weights.
struct AimSlotView {
    float weight;
    int channel;
};

struct AimStateView {
    unsigned char unknown00[4];
    struct { float x, y, z; } target;
    AimSlotView slots[5];
};

static inline unsigned short FindAim(AnimFileStateAnimList_t* list, long yaw, long pitch) {
    for (unsigned int i = 0; i < list->count; i++) {
        AnimAimPlugin_t* info = (AnimAimPlugin_t*)list->entries[i].data;
        if (info->yaw == yaw && info->pitch == pitch)
            return i;
    }
    return 0;
}

static inline unsigned short FindCentre(AnimFileStateAnimList_t* list) {
    for (unsigned int i = 0; i < list->count; i++) {
        if (((AnimAimPlugin_t*)list->entries[i].data)->yaw == 0)
            return i;
    }
    return 0;
}

// Inferred: forward and up pitched by an angle given as its cosine, sine and tangent, one inline for aim_cb's two
// copies; the tangent as an argument gives the original's registers.
static inline void PitchRotate(CVector3& forward, CVector3& up, float c, float s, float t) {
    CVector3 cf;
    cf.d.v[0] = c;
    cf.d.v[1] = c;
    cf.d.v[2] = c;
    cf.d.v[0] *= forward.d.v[0];
    cf.d.v[1] *= forward.d.v[1];
    cf.d.v[2] *= forward.d.v[2];
    CVector3 su;
    su.Scale(up, s);
    forward.d.v[0] = cf.d.v[0] + su.d.v[0];
    forward.d.v[1] = cf.d.v[1] + su.d.v[1];
    forward.d.v[2] = cf.d.v[2] + su.d.v[2];
    up *= c;
    CVector3 b;
    b.Sub(forward, su);
    b *= t;
    up -= b;
}

static inline void PitchA(CVector3& forward, CVector3& up, float a) {
    float c = cos(a);
    float s = sin(a);
    PitchRotate(forward, up, c, s, tan(a));
}

extern "C" void AnimChanSwitchAnimByDuration(AnimObjHdr_t*, AnimChannel_t*, int, void*, int, unsigned short, void*);

struct FlocoStepView {
    unsigned char unknown00[8];
    float duration;
};

struct FlocoStateInfoView {
    float StepDuration(int index) { return ((float*)this)[index * 3 + 6]; }

    unsigned char unknown00[16];
    FlocoStepView steps[1];
};

// floco_cb's entry ranges: type and type + 1 bound a range, 4 further on when crouching; [8] is the jump.
static const signed char _floco_anim_ranges[10] = {0, 3, 6, 9, 12, 14, 16, 18, 20, 25};

struct FlocoStateView {
    unsigned char unknown00[4];
    CAnimatedPlayer* player;
    long type;
    int first;
    int last;
    float low;
    float high;
    float speed0;
    float speed1;
    unsigned char channel0;
    unsigned char channel1;
    unsigned char index0;
    unsigned char index1;
    unsigned char unknown28[2];
    bool crouching;
};

static inline void SelectFlocoStep(FlocoStateView* memory, FlocoStateInfoView* info, int first, int last, long& type,
                                  float time, float& speed, float* durations, int& k, int& i) {
    int count = last - first;
    float* d = &durations[1];
    durations[0] = info->steps[first].duration * time;
    for (i = 1; i < count; d++, i++) {
        *d = info->steps[first + i].duration * time;
        if (speed < *d)
            break;
    }
    if (speed < durations[i - 1])
        speed = durations[i - 1];
    if (i >= count) {
        i = count - 1;
        speed = durations[i];
    }
    int j = first + i;
    memory->low = info->steps[j - 1].duration;
    memory->high = info->steps[j].duration;
    memory->index0 = j - 1;
    memory->index1 = j;
    memory->first = first;
    memory->last = last;
    memory->type = type;
    k = j;
}

inline bool HasTarget(CAIObject* ai) {
    return ai && (ai->m_targetStored || ai->m_target);
}

// Inferred: a state id and its selection callback (8 bytes each, nine
// entries); the 8-byte state definition passed to the animation system.
struct AnimStateSelView {
    int state;
    AnimStateSelFunc callback;
};

struct AnimStateDefView {
    int count;
    AnimStateSelView* states;
};

static AnimStateSelView _AnimObj_StateSelFuncArray[9];
static AnimStateDefView _AnimObj_StateDef = {9, _AnimObj_StateSelFuncArray};

extern "C" void AnimStSetCallbackTable(AnimStateDefView*);
extern "C" void AnimStRegisterFinishCallback(int (*)(unsigned short, void*));

extern "C" int rand();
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

static void TurnTowardTarget(CAnimObject* owner, float time);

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

// Event 0 starts an entry picked at random by weight, against the first entry's total.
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

// Event 0 starts the first entry and flags the state when the animated object has an owner; event 2 turns the owner
// toward its target while a turn is pending and none is under way. The empty cases here and below are inferred from the
// switches' comparison trees.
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
                TurnTowardTarget(owner, time);
                skinned->m_channels[memory->channel].angle = owner->m_yaw;
            }
            owner->m_hasMoveTarget = 0;
        }
        break;
    }
    return 0;
}

// Event 0 starts the turn animation, scales its sequence by the returned speed and keeps the yaw step per frame; a
// pending move is spread over the turn. Event 2 turns the owner toward its AI target, or applies the step and the move.
// The 7th argument is read as a float, the turn's angle (0: toward the target).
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
                    TurnTowardTarget(owner, time);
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

// Event 0 gathers the entries that suit the bullet, keeps those for the posture, location and intensity (one pass each),
// picks one by weight (the first, with a warning, when none is left) and sets the result bit by its chance in percent.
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

// Event 0 starts the entry whose record names the weapon in the 7th argument, else the first.
int CAnimCallbacks::weapon_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                              AnimChannel_t* channel, void* user, unsigned long event, void* weapon, float) {
    switch (event) {
    case 0: {
        unsigned int i;
        for (i = 0; i < list->count; i++) {
            if ((unsigned int)weapon == ((AnimWeaponPlugin_t*)list->entries[i].data)->weapon)
                break;
        }
        if (i >= list->count)
            i = 0;
        AnimChanStartAnim(header, channel, list->entries[i].file, list->entries[i].id, state, user, 1.0f);
        break;
    }
    case 1:
    case 2:
        break;
    }
    return 0;
}

// The player's locomotion blend: two neighbouring step animations of the range for the type and posture, weighted by the
// speed's place between their durations. Event 0 starts the pair (or the jump); event 2 steps the pair up or down as the
// speed leaves it, or picks the range again. Step durations are read once as floats (StepDuration) and otherwise through
// the records, as the original's two addressing forms require.
int CAnimCallbacks::floco_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                             AnimChannel_t* channel, void* user, unsigned long event, void* extra, float time) {
    FlocoStateInfoView* info = (FlocoStateInfoView*)(g_AnimDB.GetStateInfo(state, header->kind));
    FlocoStateView* memory = (FlocoStateView*)AnimStGetStateUserMemory(&((CAnimated*)user)->m_stateMachine, state);
    float durations[6];
    long type;
    float speed;
    switch (event) {
    case 0: {
        memory->player = (CAnimatedPlayer*)extra;
        memory->player->GetFlocoParams(speed, type);
        memory->player->SetFlocoParams(0.0f, 0);
        CPlayerObject* player = memory->player->GetPlayer();
        memory->crouching = player->IsPlayerCrouching();
        speed *= time;
        if (player->IsPlayerJumping() && !memory->crouching) {
            int jump;
            int offset;
            player->m_jumping = offset = 0;
            jump = _floco_anim_ranges[8];
            if (speed > 0.1f)
                offset = type + 1;
            int index = jump + offset;
            AnimChanStartAnim(header, channel, list->entries[index].file, list->entries[index].id, state, user, 1.0f);
            break;
        }
        int first;
        int last;
        CAnimated* animated = (CAnimated*)user;
        if (memory->crouching) {
            first = _floco_anim_ranges[type + 4];
            last = _floco_anim_ranges[type + 5];
        } else {
            first = _floco_anim_ranges[type];
            last = _floco_anim_ranges[type + 1];
        }
        AnimStSetStateFlags(&animated->m_stateMachine, state, 1);
        int k;
        int i;
        SelectFlocoStep(memory, info, first, last, type, time, speed, durations, k, i);
        float low = durations[i - 1];
        float high = durations[i];
        float w0;
        float w1;
        if (high <= low) {
            w0 = 0.0f;
            w1 = 1.0f;
        } else {
            w1 = (speed - low) / (high - low);
            w0 = 1.0f - w1;
        }
        memory->channel0 = AnimChanStartAnim(header, channel, list->entries[k - 1].file, list->entries[k - 1].id, state, user, w0);
        memory->channel1 = AnimChanStartAnim(header, channel, list->entries[k].file, list->entries[k].id, state, user, w1);
        memory->speed0 = 1.0f + w0;
        memory->speed1 = 0.5f * w1 + 0.5f;
        animated->SetAnimSpeed(memory->channel0, memory->speed0);
        animated->SetAnimSpeed(memory->channel1, memory->speed1);
        break;
    }
    case 2: {
        float w0;
        float w1;
        CAnimated* animated = (CAnimated*)user;
        memory->player->GetFlocoParams(speed, type);
        memory->player->SetFlocoParams(0.0f, 0);
        speed *= time;
        float low = memory->low * time;
        float high = memory->high * time;
        CPlayerObject* player = memory->player->GetPlayer();
        if (memory->type != type || memory->crouching != player->IsPlayerCrouching()) {
            memory->crouching = player->IsPlayerCrouching();
            int first;
            int last;
            if (memory->crouching) {
                first = _floco_anim_ranges[type + 4];
                last = _floco_anim_ranges[type + 5];
            } else {
                first = _floco_anim_ranges[type];
                last = _floco_anim_ranges[type + 1];
            }
            int k;
            int i;
            SelectFlocoStep(memory, info, first, last, type, time, speed, durations, k, i);
            low = memory->low * time;
            high = memory->high * time;
            AnimChanSwitchAnimByDuration(header, channel, memory->channel0, list->entries[memory->index0].file, list->entries[memory->index0].id, state, user);
            AnimChanSwitchAnimByDuration(header, channel, memory->channel1, list->entries[memory->index1].file, list->entries[memory->index1].id, state, user);
                } else {
            if (speed < low) {
                if (memory->index0 == memory->first) {
                    speed = low;
                } else {
                    memory->index0--;
                    memory->index1--;
                    memory->low = info->StepDuration(memory->index0);
                    memory->high = info->StepDuration(memory->index1);
                    low = memory->low * time;
                    high = memory->high * time;
                    if (speed < low)
                        speed = low;
                    AnimChanSwitchAnimByDuration(header, channel, memory->channel0, list->entries[memory->index0].file, list->entries[memory->index0].id, state, user);
                    AnimChanSwitchAnimByDuration(header, channel, memory->channel1, list->entries[memory->index1].file, list->entries[memory->index1].id, state, user);
                }
            } else if (speed > high) {
                if (memory->index1 == memory->last - 1) {
                    speed = high;
                } else {
                    memory->index0++;
                    memory->index1++;
                    memory->low = info->StepDuration(memory->index0);
                    memory->high = info->StepDuration(memory->index1);
                    high = memory->high * time;
                    low = memory->low * time;
                    if (speed > high)
                        speed = high;
                    AnimChanSwitchAnimByDuration(header, channel, memory->channel0, list->entries[memory->index0].file, list->entries[memory->index0].id, state, user);
                    AnimChanSwitchAnimByDuration(header, channel, memory->channel1, list->entries[memory->index1].file, list->entries[memory->index1].id, state, user);
                }
            }
        }
        if (high <= low) {
            w0 = 0.0f;
            w1 = 1.0f;
        } else {
            w1 = (speed - low) / (high - low);
            w0 = 1.0f - w1;
        }
        AnimWgtSet(&channel[memory->channel0].weight, 0, 0, w0, w0);
        AnimWgtSet(&channel[memory->channel1].weight, 0, 0, w1, w1);
        memory->speed0 = 1.0f + w0;
        memory->speed1 = 0.5f * w1 + 0.5f;
        animated->SetAnimSpeed(memory->channel0, memory->speed0);
        animated->SetAnimSpeed(memory->channel1, memory->speed1);
        break;
    }
    case 3:
        break;
    }
    return 0;
}

// Event 0 starts the five aim animations (the +-45 degree corners and the centre) with weights from
// _find_aim_blend_values for the AI target's offset in the owner's matrix; event 2 sets new weights when the target moved.
// The rows are read as const CVector3 references: CMatrix's by-value getters change the code
// (research/notes/aim-cb-row59.md).
int CAnimCallbacks::aim_cb(AnimFileStateAnimList_t* list, unsigned short state, AnimObjHdr_t* header,
                           AnimChannel_t* channel, void* user, unsigned long event, void* extra, float time) {
    CAIFilterObject* filter;
    CAnimated* animated = (CAnimated*)user;
    CAnimObject* owner = ((CAnimSkinned*)user)->m_animObject;
    CSoldierObject* soldier = owner->AsSoldierObject();
    if (!soldier)
        return 0;
    filter = soldier->GetAIDoodad()->m_filter;
    filter->m_aiObject->m_flags |= 0x10;
    CVector3 target;
    CVector3& tr = target;
    if (!filter->m_aiObject->m_target) {
        float x = filter->m_aiObject->m_unknown150.x;
        float z = filter->m_aiObject->m_unknown150.z;
        float y = filter->m_aiObject->m_unknown150.y;
        X(tr) = x;
        Y(tr) = y;
        Z(tr) = z;
        Z(tr) += 1.0f;
    } else {
        float x = filter->m_aiObject->m_unknown0f0.x;
        float z = filter->m_aiObject->m_unknown0f0.z;
        float y = filter->m_aiObject->m_unknown0f0.y;
        X(tr) = x;
        Y(tr) = y;
        Z(tr) = z;
    }
    float tanHalf = tan(0.5235987901687622);
    float* v;
    AimStateView* memory = (AimStateView*)AnimStGetStateUserMemory(&animated->m_stateMachine, state);
    float weights[5];
    float* w;
    int i;
    switch (event) {
    case 0: {
        AnimStSetStateFlags(&animated->m_stateMachine, state, 1);
        CMatrix m;
        m = owner->m_tm;
        unsigned short index[5];
        memory->target.x = X(target);
        memory->target.y = Y(target);
        memory->target.z = Z(target);
        CVector3 diff = target;
        diff -= m.GetPos();
        CVector3 forward;
        forward = (const CVector3&)m.front;
        CVector3 right;
        right = (const CVector3&)m.right;
        CVector3 up;
        up = (const CVector3&)m.up;
        index[0] = FindAim(list, -45, 45);
        index[1] = FindAim(list, 45, 45);
        index[2] = FindAim(list, 45, -45);
        index[3] = FindAim(list, -45, -45);
        index[4] = FindCentre(list);
        long pitch = ((AnimAimPlugin_t*)list->entries[index[4]].data)->pitch;
        if (pitch != 0) {
            float c;
            float s;
            float a = 0.017453 * pitch;
            c = cos(a);
            s = sin(a);
            PitchRotate(forward, up, c, s, tan(a));
        }
        float distance = X(forward) * X(diff) + Y(forward) * Y(diff) + Z(forward) * Z(diff);
        float vertical = X(up) * X(diff) + Y(up) * Y(diff) + Z(up) * Z(diff);
        float horizontal = X(right) * X(diff) + Y(right) * Y(diff) + Z(right) * Z(diff);
        float d = distance;
        if (distance < 1.0f)
            d = 1.0f;
        float scale = 1.0f / (tanHalf * d);
        _find_aim_blend_values(scale * (horizontal - 0.2f), scale * (vertical - 1.15f), weights);
        for (i = 0, w = weights; i < 5; i++, w++) {
            unsigned short k = index[i];
            AimSlotView* slot = &memory->slots[i];
            slot->channel = AnimChanStartAnim(header, channel, list->entries[k].file, list->entries[k].id, state, user, *w);
            slot->weight = *w;
        }
        animated->m_flags &= ~0x10;
        break;
    }
    case 2:
        if (state == AnimStGetCurrentState(&animated->m_stateMachine)) {
            if (memory->target.x != X(target) || memory->target.y != Y(target) || memory->target.z != Z(target)) {
                CMatrix m;
                m = owner->m_tm;
                CVector3 diff = target;
                diff -= m.GetPos();
                CVector3 forward;
                forward = (const CVector3&)m.front;
                CVector3 right;
                right = (const CVector3&)m.right;
                CVector3 up;
                up = (const CVector3&)m.up;
                unsigned short centre = FindCentre(list);
                long pitch = ((AnimAimPlugin_t*)list->entries[centre].data)->pitch;
                if (pitch != 0) {
float a = 0.017453 * pitch;
 PitchA(forward, up, a);
                }
                float distance = X(forward) * X(diff) + Y(forward) * Y(diff) + Z(forward) * Z(diff);
                float vertical = X(up) * X(diff) + Y(up) * Y(diff) + Z(up) * Z(diff);
                float horizontal = X(right) * X(diff) + Y(right) * Y(diff) + Z(right) * Z(diff);
                float d = distance;
                if (distance < 1.0f)
                    d = 1.0f;
                float scale = 1.0f / (tanHalf * d);
                _find_aim_blend_values(scale * (horizontal - 0.2f), scale * (vertical - 1.15f), weights);
                for (i = 0, v = weights; i < 5; i++, v++) {
                    AnimWgtSet(&channel[memory->slots[i].channel].weight, 0, 0, *v, *v);
                    memory->slots[i].weight = *v;
                }
            }
        }
        break;
    case 1:
        filter->m_aiObject->m_flags &= ~0x10;
        break;
    }
    return 0;
}

// Turns the owner toward its move target: the yaw difference in degrees, wrapped to +-180 and clamped to 6 degrees times
// the time argument. Inferred, name included: turn_cb and pathing_cb inline it, and its constants come before aim_cb's in
// the original's pool, so its out-of-line copy was compiled here and dropped by the linker.
static void TurnTowardTarget(CAnimObject* owner, float time) {
    CVector3 delta = owner->m_moveTarget;
    delta -= owner->m_tm.pos;
    int yaw = MathArcTan2(-delta.d.v[0], delta.d.v[1]);
    float angle = 360.0f * (int)(((yaw & 0xffffff) - owner->m_yaw) & 0xffffff) / 16777216.0f;
    if (angle > 180.0f)
        angle -= 360.0f;
    if (angle > 6.0f * time)
        angle = 6.0f * time;
    else if (angle < -6.0f * time)
        angle = -6.0f * time;
    owner->m_turn += 0.017453292f * angle;
}

// The finish callback: passes the finished state to the animated object.
int CAnimCallbacks::animfinish_cb(unsigned short state, void* user) {
    ((CAnimated*)user)->FinishAnimationState(state);
    return 0;
}

// Picks the entry whose turn range covers the angle (0: the heading from the object to its target, relative to its yaw)
// and returns its index, frames of turn left, duration and speed; with no match it reports the ranges and returns 0.
unsigned short CAnimCallbacks::_TurnFindTurnAnimInfo(AnimFileStateAnimList_t* list, CAnimObject* object, unsigned short state, long* frames, float* duration, float* speed, float* value1, float* value2, float angle) {
    *frames = 0;
    *duration = 1.0f;
    *speed = 1.0f;
    long minimum;
    long wrapped;
    AnimTurnPlugin_t* found = 0;
    unsigned int index = 0;
    long turn;
    long maximum;
    AnimTurnPlugin_t* info;
    unsigned int i;
    if (angle == 0.0) {
        CVector3 target = object->m_moveTarget;
        CVector3 position = object->m_tm.pos;
        target.d.v[0] -= position.d.v[0];
        target.d.v[1] -= position.d.v[1];
        target.d.v[2] -= position.d.v[2];
        turn = ((MathArcTan2(-target.d.v[0], target.d.v[1]) & 0xffffff) - (object->m_yaw & 0xffffff)) & 0xffffff;
    } else {
        turn = 2670176.75f * angle;
    }
    for (i = 0; i < list->count; i++) {
        info = (AnimTurnPlugin_t*)list->entries[i].data;
        wrapped = turn;
        minimum = info->minimum;
        maximum = info->maximum;
        if (minimum > maximum)
            maximum += 0x1000000;
        if (turn < minimum)
            wrapped += 0x1000000;
        if (wrapped >= minimum && wrapped <= maximum) {
            found = info;
            index = i;
            break;
        }
    }
    if (!found) {
        DebugMsg("Can't find turn Animation for %f!!\n", 360.0f * turn / 16777216.0f);
        for (int i = 0; i < list->count; i++) {
            AnimTurnPlugin_t* info = (AnimTurnPlugin_t*)list->entries[i].data;
            DebugMsg("Anim %d (%x) min %f max %f\n", i, info, 360.0f * info->minimum / 16777216.0f, 360.0f * info->maximum / 16777216.0f);
        }
    }
    if (found && index < list->count) {
        long centre = found->centre;
        if (centre < minimum)
            centre += 0x1000000;
        *frames = wrapped - centre;
        if (*frames > 0x800000)
            *frames -= 0x1000000;
        else if (*frames < -0x800000)
            *frames += 0x1000000;
        *value1 = -found->value1c;
        *value2 = found->value20;
        *duration = found->duration;
        *duration = *duration / *speed;
    } else {
        index = 0;
    }
    return index;
}

// The five aim weights of an (x, y) offset: the centre alone at the origin, two neighbouring corners outside the unit
// square, else barycentric weights in the quarter triangle (x, y) falls in.
void _find_aim_blend_values(float x, float y, float* blend) {
    blend[4] = 0.0f;
    blend[3] = 0.0f;
    blend[2] = 0.0f;
    blend[1] = 0.0f;
    blend[0] = 0.0f;
    if (x == 0.0f && y == 0.0f) {
        blend[4] = 1.0f;
        return;
    }
    if (x > y) {
        if (x > -y) {
            if (x > 1.0f) {
                blend[1] = 0.5f * (1.0f + y / x);
                blend[2] = 1.0f - blend[1];
                return;
            }
            TriangleBlend(x, y, 1.0f, 1.0f, 1.0f, -1.0f, blend[4], blend[1], blend[2]);
        } else {
            if (y < -1.0f) {
                blend[2] = 0.5f * (1.0f + x / -y);
                blend[3] = 1.0f - blend[2];
                return;
            }
            TriangleBlend(x, y, 1.0f, -1.0f, -1.0f, -1.0f, blend[4], blend[2], blend[3]);
        }
    } else {
        if (-x < y) {
            if (y > 1.0f) {
                blend[1] = 0.5f * (1.0f + x / y);
                blend[0] = 1.0f - blend[1];
                return;
            }
            TriangleBlendB(x, y, -1.0f, 1.0f, 1.0f, 1.0f, blend[4], blend[0], blend[1]);
        } else {
            if (x < -1.0f) {
                blend[0] = 0.5f * (1.0f + -y / x);
                blend[3] = 1.0f - blend[0];
                return;
            }
            TriangleBlend(x, y, -1.0f, -1.0f, -1.0f, 1.0f, blend[4], blend[3], blend[0]);
        }
    }
}

// Swaps a plug-in record in place when its version shows the other byte order; the state's callback gives its layout.
void EndianSwapAnimPlugIn(AnimFilePluginData_t& data, int state) {
    if (data.version < 256)
        return;
    ChangeEndian(data.version);
    ChangeEndian(data.length);
    if (data.length == 0)
        return;
    AnimStateSelFunc callback = _AnimObj_StateSelFuncArray[state].callback;
    if (callback == CAnimCallbacks::pathing_cb)
        return;
    if (callback == CAnimCallbacks::random_cb) {
        ChangeEndian(data.words[0]);
        ChangeEndian(data.words[1]);
    } else if (callback == CAnimCallbacks::turn_cb) {
        ChangeEndian(data.words[2]);
        ChangeEndian(data.words[3]);
        ChangeEndian(data.words[4]);
        ChangeEndian(data.words[5]);
        ChangeEndian(data.words[6]);
        ChangeEndian(data.words[7]);
    } else if (callback == CAnimCallbacks::death_cb) {
        ChangeEndian(data.words[0]);
        ChangeEndian(data.words[1]);
        ChangeEndian(data.words[2]);
        ChangeEndian(data.words[3]);
        ChangeEndian(data.words[4]);
        ChangeEndian(data.words[5]);
        ChangeEndian(data.words[6]);
        ChangeEndian(data.words[7]);
        ChangeEndian(data.words[8]);
    } else if (callback == CAnimCallbacks::weapon_cb) {
        ChangeEndian(data.words[0]);
    } else if (callback == CAnimCallbacks::aim_cb) {
        AnimAimPlugin_t& aim = (AnimAimPlugin_t&)data;
        ChangeEndian(aim.pitch);
        ChangeEndian(aim.yaw);
    } else if (callback == CAnimCallbacks::face_cb) {
        return;
    } else if (callback == CAnimCallbacks::floco_cb) {
        AnimFlocoPlugin_t& floco = (AnimFlocoPlugin_t&)data;
        ChangeEndian(floco.count);
        ChangeEndian(floco.words[0]);
        ChangeEndian(floco.words[1]);
        ChangeEndian(floco.words[2]);
        for (unsigned int i = 0; i < floco.count; i++) {
            ChangeEndian(floco.entries[i].a);
            ChangeEndian(floco.entries[i].b);
            ChangeEndian(floco.entries[i].c);
        }
    }
}
