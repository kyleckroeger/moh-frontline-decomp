// A fragment of animtran.cpp (0x800681b0, the start of the file):
// _AnimTranQuickScan checks whether an object's animation set has a
// transition for its current state (the database fills the transition list
// array): a direct match of from/to (a 0xFFFF from matches any entry whose
// from has no 0x8000 bit, otherwise the 0x8000 wildcard), then the wildcard
// from, each with the given state (or with any state, 0xFFFF) returns -1;
// otherwise every state 14250..14299 reachable from a wildcard entry is
// collected and the first one whose own list has a wildcard transition to the
// target is returned (-1 when none). _AnimTranDoTransition starts the
// transition of every state slot with the given trigger: it takes the
// heaviest running channel of the slot's state and of the new state, looks for
// a transition between their animations (then from any, then at any point of
// the old animation) and cuts, cross-fades or plays the transition's own
// animation; without one the slot fades out over 10 frames. CAnimDatabase, the
// globals, the list array type and the functions are named by the symbols; the
// entry/list layouts, AnimTranData_t, the inline helpers and the state range
// are inferred. The rest of the file is in other units.
#include "game/AnimRuntime.h"
#include "game/AnimFile.h"
#include "game/CAnimDatabase.h"

AnimTranTransListArray_t AnimTran_TransListArray;

// `file` is the number of the file `from` is in (_AnimTranQuickScan passes 0).
static inline void* FindTransition(AnimTranTransListArray_t* array, unsigned short from, unsigned short file,
                                   unsigned short to, unsigned short state, unsigned short frame) {
    unsigned short target;
    int i;
    void* found;
    unsigned short key;
    found = 0;
    target = from;
    if (from != 0xffff) {
        key = file | 0x8000;
    } else {
        target = to;
        key = 0xffff;
    }
    for (i = 0; i < array->count; i++) {
        AnimTransList_t* list = array->entries[i].transitions;
        for (int j = 0; j < list->count; j++) {
            AnimTransition_t* entry = &list->entries[j];
            if (entry->from == key || (key == 0xffff && !(entry->from & 0x8000))) {
                if (entry->to == target && entry->state == state) {
                    if (state != 0xffff) {
                        if (frame >= entry->low && frame <= entry->high)
                            found = entry->blob;
                    } else {
                        found = entry->blob;
                    }
                }
            }
        }
    }
    return found;
}

int _AnimTranQuickScan(AnimObjHdr_t* object, unsigned short to, unsigned short from, unsigned short current,
                       unsigned short state) {
    AnimTranTransListArray_t* array = &AnimTran_TransListArray;
    unsigned short candidates[68];
    unsigned short count;
    int i;

    g_AnimDB.GetTransList(object->set, current, array);
    if (array->count != 0) {
        if (FindTransition(array, from, 0, to, state, 0))
            return -1;
        if (FindTransition(array, 0xffff, 0, to, state, 0))
            return -1;
        if (FindTransition(array, from, 0, to, 0xffff, 0))
            return -1;
        if (FindTransition(array, 0xffff, 0, to, 0xffff, 0))
            return -1;
        for (i = 0, count = 0; i < array->count; i++) {
            AnimTransList_t* list = array->entries[i].transitions;
            for (int j = 0; j < list->count; j++) {
                AnimTransition_t* entry = &list->entries[j];
                if (entry->from == 0xffff || !(entry->from & 0x8000)) {
                    unsigned short id = entry->to;
                    if (id >= 14250 && id <= 14299)
                        candidates[count++] = id;
                }
            }
        }
        for (i = 0; i < count; i++) {
            g_AnimDB.GetTransList(object->set, candidates[i], &AnimTran_TransListArray);
            if (array->count != 0 && FindTransition(array, 0xffff, 0, to, 0xffff, 0))
                return candidates[i];
        }
    }
    return -1;
}

// A transition's data (an AnimTransBlob_t): what to do, and the animation to play.
struct AnimTranData_t {
    unsigned short version;
    unsigned short length;
    unsigned short type;
    unsigned short frames;
    float fraction;
    unsigned short fileNum;
    unsigned short anim;
};

extern "C" {
int AnimChanGetNumRunningOrDoneByState(AnimObjHdr_t*, AnimChannel_t*, unsigned short);
unsigned short AnimChanGetStateChannelByIndex(AnimObjHdr_t*, AnimChannel_t*, unsigned short, unsigned short);
unsigned int AnimChanStartAnim(AnimObjHdr_t*, AnimChannel_t*, void*, int, unsigned short, void*, float);
float AnimSeqGetLife(AnimSeqFrameList_t*);
void AnimWgtSet(AnimWgtInfo_t*, float, float, int, void*);
void AnimWgtSetLinear(AnimWgtInfo_t*, float, float, unsigned int);
void AnimWgtSetLinearInAndOut(AnimWgtInfo_t*, float, float, unsigned char, unsigned char);
void AnimStSetStateDelay(AnimStInfo_t*, unsigned short, float);
void AnimChanSetDelayByState(AnimObjHdr_t*, AnimChannel_t*, unsigned short, float);
}

// A transition at the point a channel has reached.
static inline void* FindChannelTransition(AnimTranTransListArray_t* array, unsigned short from, unsigned short file,
                                          unsigned short to, AnimChannel_t* channel) {
    return FindTransition(array, from, file, to, channel->anim, channel->seq.position);
}

static inline bool StartTransition(AnimStInfo_t* states, AnimObjHdr_t* object, AnimChannel_t* channels, unsigned short to,
                                   void* info, AnimTranData_t* transition, AnimStState_t* slot, int k) {
    void* file = g_AnimDB.GetFileFromFileNum(object->set, transition->fileNum);
    if (file) {
        unsigned int channel = AnimChanStartAnim(object, channels, file, transition->anim, 0xffff, info, 1.0f);
        if (channel != 0xffffffff) {
            float life = AnimSeqGetLife(channels[channel].seq.list);
            unsigned int hold;
            unsigned int frames = (unsigned int)(life * (1.0f - transition->fraction) / 2.0f);
            hold = (unsigned int)life - frames * 2;
            AnimWgtSetLinear(&slot->weight, -1.0f, 0.0f, frames);
            AnimWgtSetLinearInAndOut(&states->states[k + 1].weight, -1.0f, 1.0f, frames, hold);
            AnimWgtSetLinear(&states->states[k + 2].weight, 0.0f, states->states[k + 2].weight.target, frames);
            float delay = (float)hold + (float)frames;
            AnimStSetStateDelay(states, to, delay);
            AnimChanSetDelayByState(object, channels, to, delay);
            return false;
        } else {
            return true;
        }
    } else {
        return true;
    }
}

void _AnimTranDoTransition(AnimStInfo_t* states, AnimObjHdr_t* object, AnimChannel_t* channels, unsigned short to,
                           unsigned short current, unsigned long trigger, void* info) {
    AnimTranTransListArray_t* array = &AnimTran_TransListArray;
    bool failed = true;
    for (int k = 0; k < 4; k++) {
        AnimStState_t* slot = &states->states[k];
        if (slot->status == trigger && slot->state != 0xffff) {
            slot->status = 1;
            g_AnimDB.GetTransList(object->set, current, &AnimTran_TransListArray);
            if (array->count != 0) {
                unsigned short i;
                float weight;
                int count;
                unsigned short best;
                AnimTranData_t* transition;
                unsigned int fromChannel, toChannel;
                unsigned short state = slot->state;
                weight = 0.0f;
                best = 0xffff;
                count = AnimChanGetNumRunningOrDoneByState(object, channels, state);
                for (i = 0; i < (unsigned short)count; i++) {
                    unsigned short channel = AnimChanGetStateChannelByIndex(object, channels, state, i);
                    if (channel != 0xffff && weight < channels[channel].weight.weight) {
                        weight = channels[channel].weight.weight;
                        best = channel;
                    }
                }
                fromChannel = best;
                weight = 0.0f;
                best = 0xffff;
                count = AnimChanGetNumRunningOrDoneByState(object, channels, to);
                for (i = 0; i < (unsigned short)count; i++) {
                    unsigned short channel = AnimChanGetStateChannelByIndex(object, channels, to, i);
                    if (channel != 0xffff && weight < channels[channel].weight.weight) {
                        weight = channels[channel].weight.weight;
                        best = channel;
                    }
                }
                toChannel = best;
                if (fromChannel != 0xffff && toChannel != 0xffff) {
                    AnimChannel_t* next = &channels[toChannel];
                    transition =
                        (AnimTranData_t*)FindChannelTransition(array, next->anim, next->fileNum, to, &channels[fromChannel]);
                    if (!transition)
                        transition = (AnimTranData_t*)FindChannelTransition(array, 0xffff, 0, to, &channels[fromChannel]);
                    if (!transition)
                        transition = (AnimTranData_t*)FindTransition(array, next->anim, next->fileNum, to, 0xffff, 0);
                    if (!transition)
                        transition = (AnimTranData_t*)FindTransition(array, 0xffff, 0, to, 0xffff, 0);
                    if (transition) {
                        switch (transition->type) {
                        case 0:
                            AnimWgtSet(&slot->weight, 0.0f, 0.0f, 0, 0);
                            failed = false;
                            break;
                        case 1: {
                            unsigned int frames = (unsigned int)(transition->frames * channels[fromChannel].seq.rate);
                            AnimWgtSetLinear(&slot->weight, -1.0f, 0.0f, frames);
                            AnimWgtSetLinear(&states->states[k + 2].weight, 0.0f, states->states[k + 2].weight.target,
                                             frames);
                            failed = false;
                            break;
                        }
                        case 2:
                            AnimWgtSet(&slot->weight, 0.0f, 0.0f, 0, 0);
                            failed = false;
                            break;
                        case 3:
                            failed = StartTransition(states, object, channels, to, info, transition, slot, k);
                            break;
                        }
                    }
                }
            }
            if (failed == true)
                AnimWgtSetLinear(&slot->weight, -1.0f, 0.0f, 10);
        }
    }
}
