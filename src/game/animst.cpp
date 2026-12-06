// animst.cpp, the whole file (0x80066f9c..0x80068188). Animation states: each
// object carries four 104-byte state slots. The file starts with the slot
// accessors and AnimStProcess, which runs each active slot's delay, weight and
// callbacks, stops finished states and compacts the slots. The slot, owner and
// callback-table views are inferred from offsets; their names are not
// original. The unit defines the file's statics: the state animation list
// buffer (.bss, 0xbbc bytes), the finish callback and the callback table
// (.sbss, in that order).
/* inferred: an animation weight block (its current weight first) */
struct AnimWgtInfo_t {
    float weight;
    unsigned char field04[20];
};

struct AnimStateSlotView {
    unsigned char field00[4];
    unsigned short state;
    unsigned short status;
    unsigned short flags;
    unsigned char field0A[2];
    float delay;
    unsigned char userMemory[64];
    AnimWgtInfo_t weight;
};

struct AnimStateOwnerView {
    AnimStateSlotView slots[4];
};

struct AnimStCallbackEntryView {
    unsigned long id;
    void* callback;
};

struct AnimStCallbackTableView {
    unsigned long count;
    AnimStCallbackEntryView* entries;
};


struct AnimObjHdr_t {
    unsigned short field00;
    unsigned short id;
};

struct AnimChannel_t {
    unsigned char field00[14];
    unsigned short state;
    unsigned char field10[120];
};

/* inferred: the list's value read at +8 */
struct AnimFileStateAnimList_t {
    unsigned char field00[8];
    unsigned short value08;
    unsigned char field0A[0xbbc - 10];
};

class CAnimDatabase {
public:
    void GetStateAnimList(unsigned long, unsigned long, AnimFileStateAnimList_t*);
    int GetStateCallbackID(unsigned long, unsigned short);

    unsigned char unknown00[176];
};

extern CAnimDatabase g_AnimDB;
static AnimFileStateAnimList_t _AnimSt_pStatAnimList;

typedef int (*AnimStateSelFunc)(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
typedef void (*AnimStFinishFunc)(unsigned short, void*);

static AnimStFinishFunc _AnimSt_FinishCb;
static AnimStCallbackTableView* _AnimSt_CallbackTable;

extern "C" void AnimWgtProcess(AnimWgtInfo_t*, float);
extern "C" unsigned short AnimChanGetNumActiveByState(AnimObjHdr_t*, AnimChannel_t*, unsigned short);
extern "C" void AnimChanStopByStateIndex(AnimObjHdr_t*, AnimChannel_t*, unsigned short);
extern "C" void* memcpy(void*, const void*, unsigned long);

/* inferred: runs a state's selection callback (skipped for flagged states) */
inline void _AnimStCallStateCallback(unsigned short state, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, unsigned long event, void* extra, float frames) {
    unsigned short id = object->id;
    if (!(state & 0x8000)) {
        g_AnimDB.GetStateAnimList(id, state, &_AnimSt_pStatAnimList);
        int index = g_AnimDB.GetStateCallbackID(state, id);
        ((AnimStateSelFunc)_AnimSt_CallbackTable->entries[index].callback)(&_AnimSt_pStatAnimList, state, object, channel, user, event, extra, frames);
    }
}

extern "C" void AnimStSetStateDelay(AnimStateOwnerView* owner, unsigned short state, float delay) {
    for (int i = 0; i < 4; i++) {
        AnimStateSlotView* slot = &owner->slots[i];
        if (slot->status != 0 && slot->state == state)
            slot->delay = delay;
    }
}

extern "C" void AnimStSetStateFlags(AnimStateOwnerView* owner, unsigned short state, unsigned short flags) {
    for (int i = 0; i < 4; i++) {
        AnimStateSlotView* slot = &owner->slots[i];
        if (slot->status != 0 && slot->state == state)
            slot->flags |= flags;
    }
}

extern "C" unsigned short AnimStGetCurrentState(AnimStateOwnerView* owner) {
    unsigned short current = 0xFFFF;

    for (int i = 3; i >= 0; i--) {
        if (owner->slots[i].status == 3)
            current = owner->slots[i].state;
    }
    return current;
}

extern "C" void* AnimStGetStateUserMemory(AnimStateOwnerView* owner, unsigned short state) {
    for (int i = 0; i < 4; i++) {
        AnimStateSlotView* slot = &owner->slots[i];
        if (slot->status != 0 && slot->state == state)
            return owner->slots[i].userMemory;
    }
    return 0;
}

extern "C" float AnimStGetStateWeight(AnimStateOwnerView* owner, unsigned short state) {
    for (int i = 0; i < 4; i++) {
        AnimStateSlotView* slot = &owner->slots[i];
        if (slot->status != 0 && slot->state == state)
            return owner->slots[i].weight.weight;
    }
    return 0.0f;
}

extern "C" int AnimStGetCallbackIndexFromID(unsigned long id) {
    AnimStCallbackTableView* table = _AnimSt_CallbackTable;

    for (int i = 0; i < table->count; i++) {
        if (id == table->entries[i].id)
            return i;
    }
    return -1;
}

/* inferred: moves the used slots down over the free ones */
inline void _AnimStCompactSlots(AnimStateOwnerView* owner) {
    // The search for the last used slot is a loop (CW unrolls it into the
    // same compare chain); written as an if/else chain the allocator ranks
    // the slot pointer above owner in AnimStProcess.
    int last;
    for (last = 3; last >= 0; last--)
        if (owner->slots[last].status)
            break;
    if (last > 0) {
        int i = 0;
        while (i < last) {
            if (!owner->slots[i].status) {
                if (i != last) {
                    for (int k = i; k < last; k++) {
                        memcpy(&owner->slots[k].state, &owner->slots[k + 1].state, sizeof(AnimStateSlotView));
                        owner->slots[k + 1].status = 0;
                        owner->slots[k + 1].delay = 0.0f;
                    }
                }
                last--;
            } else {
                i++;
            }
        }
    }
}

/* inferred: runs a finished state's callback and the finish callback */
inline void _AnimStFinishState(unsigned short state, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, float frames) {
    unsigned short id = object->id;
    if (!(state & 0x8000)) {
        g_AnimDB.GetStateAnimList(id, state, &_AnimSt_pStatAnimList);
        int index = g_AnimDB.GetStateCallbackID(state, id);
        ((AnimStateSelFunc)_AnimSt_CallbackTable->entries[index].callback)(&_AnimSt_pStatAnimList, state, object, channel, user, 1, 0, frames);
        _AnimSt_FinishCb(state, user);
    }
}

/* inferred: ends the state in a slot */
inline void _AnimStStopSlot(AnimStateOwnerView* owner, unsigned int slot, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, float frames) {
    _AnimStCallStateCallback(owner->slots[slot].state, object, channel, user, 3, 0, frames);
    AnimChanStopByStateIndex(object, channel, owner->slots[slot].state);
    owner->slots[slot].status = 0;
}

inline void _AnimStProcessSlot(AnimStateOwnerView* owner, unsigned int i, AnimStateSlotView* slot, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, float frames) {
        if ((slot->delay -= frames) < 0.0f) {
            slot->delay = 0.0f;
            AnimWgtProcess(&slot->weight, frames);
            if (slot->weight.weight > 1e-07f) {
                if (slot->flags & 1)
                    _AnimStCallStateCallback(slot->state, object, channel, user, 2, 0, frames);
                if (AnimChanGetNumActiveByState(object, channel, slot->state) == 0) {
                    if (slot->status == 3) {
                        _AnimStFinishState(slot->state, object, channel, user, frames);
                    } else {
                        _AnimStStopSlot(owner, i, object, channel, user, frames);
                    }
                }
            } else {
                _AnimStStopSlot(owner, i, object, channel, user, frames);
            }
        }
}

extern "C" void AnimStProcess(AnimStateOwnerView* owner, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, float frames) {
    int i;
    AnimStateSlotView* slot = owner->slots;
    for (i = 0; i < 4; slot++, i++) {
        if (slot->status == 0)
            break;
        _AnimStProcessSlot(owner, i, slot, object, channel, user, frames);
    }
    _AnimStCompactSlots(owner);
}

// 0x800676d8: starting states, the init/shutdown entry points and the
// free-slot search.
int _AnimTranQuickScan(AnimObjHdr_t*, unsigned short, unsigned short, unsigned short, unsigned short);


struct AnimStInfo_t : AnimStateOwnerView {
};



typedef AnimStFinishFunc AnimStFinishCallback;
typedef AnimStCallbackTableView* AnimStCallbackTable;


static unsigned short _AnimStGetFreeSlotIndex(AnimStInfo_t*, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned short);
int _AnimTranDoTransition(AnimStInfo_t*, AnimObjHdr_t*, AnimChannel_t*, unsigned short, unsigned short, unsigned long, void*);
extern "C" void AnimWgtSetLinear(AnimWgtInfo_t*, float, float, unsigned int);
extern "C" void AnimWgtSet(AnimWgtInfo_t*, float, float, int, void*);
extern "C" unsigned short AnimChanGetStateChannelByIndex(AnimObjHdr_t*, AnimChannel_t*, unsigned short, int);
extern "C" void* memset(void*, int, unsigned long);

/* inferred: a state id no slot uses, counting down from 0xFFFE */
inline unsigned short _AnimStGetUnusedStateID(AnimStateOwnerView* owner) {
    unsigned int id = 0xFFFE;
    bool unique;
    do {
        unique = true;
        AnimStateSlotView* slot = owner->slots;
        for (int j = 0; j < 4; j++, slot++) {
            if (slot->state == (unsigned short)id) { unique = false; id--; break; }
        }
    } while (!unique);
    return id;
}

extern "C" int AnimStStartState(AnimStInfo_t* owner, AnimObjHdr_t* object, AnimChannel_t* channel, unsigned short state, void* user, unsigned long extra, float blend) {
    unsigned short current = AnimStGetCurrentState(owner);
    for (int i = 0; i < 4; i++) {
        if (owner->slots[i].status == 3) {
            AnimStateSlotView* slot = &owner->slots[i];
            slot->status = 2;
            if (slot->delay != 0.0f && i > 0) {
                int p = i - 1;
                if (owner->slots[p].state == 0xFFFF) {
                    owner->slots[p].state = _AnimStGetUnusedStateID(owner);
                    AnimWgtSetLinear(&owner->slots[p].weight, -1.0f, 0.0f, 10);
                    while (AnimChanGetNumActiveByState(object, channel, 0xFFFF)) {
                        unsigned short index = AnimChanGetStateChannelByIndex(object, channel, 0xFFFF, 0);
                        channel[index].state = owner->slots[p].state;
                    }
                }
            }
            break;
        }
    }
    for (int k = 0; k < 4; k++) {
        if (owner->slots[k].state == 0xFFFF)
            owner->slots[k].delay = 1.0f;
    }
    unsigned short blank = _AnimStGetFreeSlotIndex(owner, object, channel, user, 0xFFFF);
    for (int j = 0; j < 4; j++) {
        AnimStateSlotView* slot = &owner->slots[j];
        if (slot->status != 0 && slot->state == state) {
            slot->state = _AnimStGetUnusedStateID(owner);
            slot->flags &= ~1;
            while (AnimChanGetNumActiveByState(object, channel, state)) {
                unsigned short index = AnimChanGetStateChannelByIndex(object, channel, state, 0);
                channel[index].state = slot->state;
            }
        }
    }
    memset(&owner->slots[blank].state, 0, sizeof(AnimStateSlotView));
    owner->slots[blank].state = 0xFFFF;
    owner->slots[blank].status = 1;
    owner->slots[blank].delay = 0.0f;
    AnimWgtSet(&owner->slots[blank].weight, 0.0f, 0.0f, 0, 0);
    unsigned short index = _AnimStGetFreeSlotIndex(owner, object, channel, user, state);
    memset(&owner->slots[index].state, 0, sizeof(AnimStateSlotView));
    owner->slots[index].state = state;
    owner->slots[index].status = 3;
    owner->slots[index].delay = 0.0f;
    AnimWgtSetLinear(&owner->slots[index].weight, 0.0f, blend, 10);
    _AnimStCallStateCallback(state, object, channel, user, 0, (void*)extra, 1.0f);
    _AnimTranDoTransition(owner, object, channel, state, current, 2, user);
    return 0;
}

extern "C" int AnimStTransPreCheck(AnimStateOwnerView* owner, AnimObjHdr_t* object, unsigned short target) {
    unsigned short current = AnimStGetCurrentState(owner);
    if (current == 0xFFFF || current == target)
        return -1;
    g_AnimDB.GetStateAnimList(object->id, current, &_AnimSt_pStatAnimList);
    unsigned short currentCount = _AnimSt_pStatAnimList.value08;
    g_AnimDB.GetStateAnimList(object->id, target, &_AnimSt_pStatAnimList);
    return _AnimTranQuickScan(object, target, _AnimSt_pStatAnimList.value08, current, currentCount);
}

extern "C" void AnimStInitStructure(AnimStateOwnerView* owner) {
    owner->slots[0].state = 0;
    owner->slots[0].status = 0;
    owner->slots[1].state = 0;
    owner->slots[1].status = 0;
    owner->slots[2].state = 0;
    owner->slots[2].status = 0;
    owner->slots[3].state = 0;
    owner->slots[3].status = 0;
}

extern "C" void AnimStRegisterFinishCallback(AnimStFinishCallback callback) {
    _AnimSt_FinishCb = callback;
}

extern "C" void AnimStSetCallbackTable(AnimStCallbackTable table) {
    _AnimSt_CallbackTable = table;
}

extern "C" int AnimStShutdown() {
    if (_AnimSt_CallbackTable)
        _AnimSt_CallbackTable = 0;
    return 0;
}

extern "C" int AnimStInit() {
    return 0;
}



/* inferred: ends the state in a slot and compacts the slots (the compaction
   is AnimStProcess's, through the owner base) */
inline void _AnimStKillSlot(AnimStInfo_t* owner, int slot, AnimObjHdr_t* object, AnimChannel_t* channel, void* user) {
    _AnimStCallStateCallback(owner->slots[slot].state, object, channel, user, 3, 0, 1.0f);
    AnimChanStopByStateIndex(object, channel, owner->slots[slot].state);
    owner->slots[slot].status = 0;
    _AnimStCompactSlots(owner);
}

static unsigned short _AnimStGetFreeSlotIndex(AnimStInfo_t* owner, AnimObjHdr_t* object, AnimChannel_t* channel, void* user, unsigned short) {
    int result = -1;
    bool killed = false;
    int i;

    _AnimStCompactSlots(owner);
    i = 0;
    if (!owner->slots[0].status) {
        result = 0;
    } else {
        i = 1;
        if (!owner->slots[1].status) {
            result = 1;
        } else {
            i = 2;
            if (!owner->slots[2].status) {
                result = 2;
            } else {
                i = 3;
                if (!owner->slots[3].status)
                    result = 3;
                else
                    i = 4;
            }
        }
    }
    if (i == 4) {
        for (i = 0; i < 4; i++) {
            if (owner->slots[i].delay != 0.0f) {
                _AnimStKillSlot(owner, i, object, channel, user);
                killed = true;
                break;
            }
        }
        if (killed == true) {
            if (!owner->slots[0].status)
                result = 0;
            else if (!owner->slots[1].status)
                result = 1;
            else if (!owner->slots[2].status)
                result = 2;
            else if (!owner->slots[3].status)
                result = 3;
        }
    }
    if (result == -1) {
        _AnimStKillSlot(owner, 0, object, channel, user);
        result = 3;
    }
    return result;
}
