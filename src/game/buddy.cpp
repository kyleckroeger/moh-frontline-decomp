// The start of buddy.cpp (0x80056728..0x80057640): the built-in script
// functions SetBuddyPathGroup (stores a path base in g_buddy_path_base),
// UpdateBuddyCheckpoints (records the player's checkpoint, gives every active
// attached buddy its orders, then dumps the attached list through DebugMsg),
// UpdateBuddyProgress (moves an attached buddy on to a checkpoint, or
// updates the progress of the ready buddies of that soldier, then dumps the
// ready list) and BuddyDied (frees the dead soldier's attached slot and
// attaches the first ready buddy in its place, or drops the soldier from the
// ready list, then dumps both lists), with the weak dwi::vector<BuddyInfo>
// begin/end and vec_iter<BuddyInfo> destructor CW emits after their first user.
// The file's .rodata block starts with the dwi header's prime table, so it is
// defined here and the block is pooled (the functions address their strings
// from the block base). The globals are defined by buddy.cpp's unit, which
// holds the file's static initialiser. Views of the script objects, the
// soldier, the containers and the buddy records are inferred.
extern "C" void MEM_free(void*);
void* DWI_allocalign(const char*, int, int, int);

#include "game/BIFFile.h"

void DebugMsg(const char*, ...);

#include "game/DwiHashMap.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

/* inferred: a script object's placement (position +16, path index +56) */
struct BSPlacementView {
    unsigned char unknown00[16];
    float x;
    float y;
    float z;
    unsigned char unknown1c[28];
    short pathIndex;
};

struct BSNodeView {
    unsigned char unknown00[4];
    BSPlacementView* placement;
};

struct BSStateView {
    unsigned char unknown00[92];
    int state;
};

/* inferred: a script object's class (table pointer at +12, the state getter in its second slot) */
class BSClassView {
public:
    unsigned char unknown00[12];

    virtual void vf08();
    virtual BSStateView* GetState();
    virtual class BSOwnerView* GetOwner();
};

#include "game/BSObject.h"
#include "game/TriggerObject_struct.h"

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
extern BSObject* g_pBSObject;

/* inferred: the buddy soldier as seen here (its script object, virtual slot +96) */
class CBuddySoldier {
public:
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1c();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2c();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3c();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4c();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5c();
    virtual BSObject* GetScriptObject() const;
};

/* inferred: the owner of a script object's class; its +148 slot gives the soldier */
class BSOwnerView {
public:
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1c();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2c();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3c();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4c();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5c();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6c();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7c();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8c();
    virtual void vf90();
    virtual class CBuddySoldier* GetSoldier();
};

/* inferred: the state part of an attached buddy (path base, moving flag, in use). Its assignment
   copies the fields in layout order, as the original's element assignments do. */
struct BuddyState {
    int path;
    int moving;
    bool active;
    BuddyState& operator=(const BuddyState& o) {
        path = o.path;
        moving = o.moving;
        active = o.active;
        return *this;
    }
};

/* inferred: an empty check of a buddy state, taken by value (it reads like a compiled-out debug
   check). Called first in BuddyInfo's constructor: the whole-state read makes CW 1.3.2 keep only
   the state part of a BuddyInfo temporary or local in its stack slot and split soldier/progress
   into registers, as the original's list range constructor, push_back(BuddyInfo()) and
   BIFunc_AddBuddy show. */
inline void Check(BuddyState) {}

/* inferred: an attached buddy (soldier, checkpoint progress, state) */
struct BuddyInfo {
    BuddyInfo() : soldier(0), progress(0) {
        Check(state);
        state.moving = 0;
        state.active = false;
        state.path = 0;
    }
    BuddyInfo(const BuddyInfo& other) : soldier(other.soldier), progress(other.progress) {
        state.moving = other.state.moving;
        state.active = other.state.active;
        state.path = other.state.path;
    }

    CBuddySoldier* soldier;
    int progress;
    BuddyState state;
};

#include "game/DwiContainers.h"

/* inferred: a buddy path base entry */
struct BuddyPathInfo {
    BuddyPathInfo() : base(0) {}

    int base;
};

extern dwi::vector<BuddyInfo> g_attached_buddies;
extern dwi::list<BuddyInfo> g_ready_buddies;
extern dwi::vector<BuddyPathInfo> g_buddy_path_base;
extern bool g_bInitialized;
extern int g_player_checkpoint;

/* inferred inline: a script object's placement (none without a node) */
inline BSPlacementView* GetPlacement(BSObject* object) {
    return object->triggerObject ? (BSPlacementView*)object->triggerObject->core : 0;
}

/* inferred inline: start the buddy along its next path while the player is ahead */
void AddBuddy(BuddyInfo, bool);

inline void GiveBuddyOrders(BuddyInfo* const buddy) {
    DebugMsg("BUDDY_DEBUG: Attempting GiveBuddyOrders\n");
    if (buddy->progress < g_player_checkpoint) {
        if (!buddy->state.moving) {
            int path = buddy->progress + 1;
            BSObjectTriggerEvent(buddy->soldier->GetScriptObject(), 211, (void*)(buddy->state.path + path), g_pBSObject, false);
            buddy->state.moving = 1;
            BSObject* object = buddy->soldier->GetScriptObject();
            float z;
            float y;
            float x = 0.0f;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: GiveBuddyOrders advancing buddy %x[%3d @(%4d,%4d,%4d)] (current=%d player=%d) using path %d\n",
                     buddy->soldier, index, (int)x, (int)y, (int)z, buddy->progress, g_player_checkpoint,
                     buddy->state.path + path);
        } else {
            DebugMsg("BUDDY_DEBUG: Already moving GiveBuddyOrders\n");
        }
    } else {
        DebugMsg("BUDDY_DEBUG: Stopping buddy\n");
        buddy->state.moving = 0;
    }
}

inline void SetBuddyProgress(dwi::vec_iter<BuddyInfo>& it, int checkpoint) {
    it->progress = checkpoint;
    it->state.moving = 0;
    GiveBuddyOrders(it.operator->());
}

/* inferred: the attached-list dump body takes the vector as a parameter (the extra inline level
   gives BuddyDied's dump blocks their original FPR colouring) */
inline void DumpBuddyVector(dwi::vector<BuddyInfo>& buddies) {
    DebugMsg("BUDDY_DEBUG: Dumping attached list...\n");
    CBuddySoldier* soldier;
    for (int i = 0; i < buddies.m_size; i++) {
        if (buddies[i].state.active == true) {
            soldier = buddies[i].soldier;
            BSObject* object = soldier->GetScriptObject();
            float z;
            float y;
            float x = 0.0f;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            BSStateView* state = ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG:   Attached=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", soldier, index, (int)x, (int)y,
                     (int)z, state->state, i);
        }
    }
}

inline void DumpAttachedBuddies() {
    DumpBuddyVector(g_attached_buddies);
}

inline void DumpReadyBuddies() {
    dwi::list_iter<BuddyInfo> node(0);
    CBuddySoldier* soldier;
    BSObject* object;
    float x;
    float y;
    float z;
    int index;
    int i;
    BSStateView* state;
    DebugMsg("BUDDY_DEBUG: Dumping ready list...\n");
    i = 0;
    for (node = g_ready_buddies.begin(); node != g_ready_buddies.end(); ++node) {
        soldier = (*node).soldier;
        object = soldier->GetScriptObject();
        x = 0.0f;
        y = x;
        z = x;
        index = 0;
        if (object->triggerObject) {
            BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
            if (placement) {
                x = placement->x;
                y = placement->y;
                z = placement->z;
            }
            if (placement)
                index = placement->pathIndex;
        }
        state = ((BSClassView*)object->basic)->GetState();
        DebugMsg("BUDDY_DEBUG:   Ready=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", soldier, index, (int)x, (int)y, (int)z,
                 state->state, i);
        i++;
    }
}

void BIFunc_SetBuddyPathGroup(int** stack, void*) {
    int* args = *stack;
    short first = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int index = *(args - (first - 1));
    int base = *(args - (first - 2));
    DebugMsg("BUDDY_DEBUG: SetBuddyPathGroup Index=%d PathBase=%d\n", index, base);
    g_buddy_path_base[index].base = base;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_UpdateBuddyCheckpoints(int** stack, void*) {
    g_player_checkpoint = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    DebugMsg("BUDDY_DEBUG: UpdateBuddyCheckpoints Checkpoint=%d\n", g_player_checkpoint);
    dwi::vec_iter<BuddyInfo> it;
    for (it = g_attached_buddies.begin(); it != g_attached_buddies.end(); ++it) {
        if (it->state.active)
            GiveBuddyOrders(it.operator->());
    }
    DumpAttachedBuddies();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_UpdateBuddyProgress(int** stack, void*) {
    float z;
    float y;
    float x;
    short first = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* object = (BSObject*)*(*stack - (first - 1));
    int checkpoint = *(*stack - (first - 2));
    CBuddySoldier* soldier = ((BSClassView*)object->basic)->GetOwner()->GetSoldier();
    bool found = false;
    bool result = true;
    DebugMsg("BUDDY_DEBUG: Attempting UpdateBuddyProgress\n");
    dwi::vec_iter<BuddyInfo> it;
    for (it = g_attached_buddies.begin(); it != g_attached_buddies.end(); ++it) {
        if (it->soldier == soldier && it->state.active) {
            x = 0.0f;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            BSStateView* state = ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: UpdateBuddyProgress Buddy=%x[%3d @(%4d,%4d,%4d) %4d] Checkpoint=%d->%d\n", soldier,
                     index, (int)x, (int)y, (int)z, state->state, it->progress, checkpoint);
            if (it->progress >= checkpoint) {
                DebugMsg("BUDDY_DEBUG: Already past there\n");
            } else {
                DebugMsg("BUDDY_DEBUG: Haven't reached yet\n");
                SetBuddyProgress(it, checkpoint);
                result = it->state.moving;
            }
            found = true;
            break;
        }
    }
    if (!found) {
        for (dwi::list_iter<BuddyInfo> node = g_ready_buddies.begin(); node != g_ready_buddies.end(); ++node) {
            if ((*node).soldier == soldier && (*node).progress < checkpoint) {
                x = 0.0f;
                y = x;
                z = x;
                int index = 0;
                if (object->triggerObject) {
                    BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                    if (placement) {
                        x = placement->x;
                        y = placement->y;
                        z = placement->z;
                    }
                    if (placement)
                        index = placement->pathIndex;
                }
                ((BSClassView*)object->basic)->GetState();
                DebugMsg("BUDDY_DEBUG: Update Potential Buddy Progress Buddy=%x Checkpoint=%d\n", soldier, index, (int)x,
                         (int)y, (int)z, checkpoint);
                (*node).progress = checkpoint;
            }
        }
    }
    DumpReadyBuddies();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_BuddyDied(int** stack, void*) {
    BSObject* object = (BSObject*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CBuddySoldier* soldier = ((BSClassView*)object->basic)->GetOwner()->GetSoldier();
    if (soldier) {
        bool found = false;
        dwi::vec_iter<BuddyInfo> it;
        for (it = g_attached_buddies.begin(); it != g_attached_buddies.end(); ++it) {
            if (it->soldier == soldier) {
                it->state.active = false;
                it->soldier = 0;
                float z;
                float y;
                float x = 0.0f;
                y = x;
                z = x;
                int index = 0;
                if (object->triggerObject) {
                    BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                    if (placement) {
                        x = placement->x;
                        y = placement->y;
                        z = placement->z;
                    }
                    if (placement)
                        index = placement->pathIndex;
                }
                BSStateView* state = ((BSClassView*)object->basic)->GetState();
                DebugMsg("BUDDY_DEBUG: BuddyDied=%x[%3d @(%4d,%4d,%4d) %4d]\n", soldier, index, (int)x, (int)y, (int)z,
                         state->state);
                if (g_ready_buddies.m_count > 0) {
                    AddBuddy(g_ready_buddies.m_head.m_next->m_data, true);
                    g_ready_buddies.erase(g_ready_buddies.m_head.m_next);
                }
                found = true;
                break;
            }
        }
        if (!found) {
            for (dwi::list_node<BuddyInfo>* node = g_ready_buddies.m_head.m_next; node != &g_ready_buddies.m_head;
                 node = node->m_next) {
                if (node->m_data.soldier == soldier) {
                    g_ready_buddies.erase(node);
                    break;
                }
            }
        }
        DumpAttachedBuddies();
        DumpReadyBuddies();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

/* inferred inline, a second copy of GiveBuddyOrders (accepted form: two inline
   copies of a block when the original's copies compile differently). AddBuddy's copy declares
   the position floats x, y, z; the loop copies above declare z, y, x. */
inline void GiveAttachedBuddyOrders(BuddyInfo* buddy) {
    DebugMsg("BUDDY_DEBUG: Attempting GiveBuddyOrders\n");
    if (buddy->progress < g_player_checkpoint) {
        if (!buddy->state.moving) {
            int path = buddy->progress + 1;
            BSObjectTriggerEvent(buddy->soldier->GetScriptObject(), 211, (void*)(buddy->state.path + path), g_pBSObject, false);
            buddy->state.moving = 1;
            BSObject* object = buddy->soldier->GetScriptObject();
            float x = 0.0f;
            float y;
            float z;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: GiveBuddyOrders advancing buddy %x[%3d @(%4d,%4d,%4d)] (current=%d player=%d) using path %d\n",
                     buddy->soldier, index, (int)x, (int)y, (int)z, buddy->progress, g_player_checkpoint,
                     buddy->state.path + path);
        } else {
            DebugMsg("BUDDY_DEBUG: Already moving GiveBuddyOrders\n");
        }
    } else {
        DebugMsg("BUDDY_DEBUG: Stopping buddy\n");
        buddy->state.moving = 0;
    }
}
inline void GiveBuddyOrders(dwi::vec_iter<BuddyInfo>& it) {
    GiveBuddyOrders(it.operator->());
}
inline void GiveBuddyOrdersGI(BuddyInfo* const buddy) {
    DebugMsg("BUDDY_DEBUG: Attempting GiveBuddyOrders\n");
    if (buddy->progress < g_player_checkpoint) {
        if (!buddy->state.moving) {
            int path = buddy->progress + 1;
            BSObjectTriggerEvent(buddy->soldier->GetScriptObject(), 211, (void*)(buddy->state.path + path), g_pBSObject, false);
            buddy->state.moving = 1;
            BSObject* object = buddy->soldier->GetScriptObject();
            float x = 0.0f;
            float y;
            float z;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: GiveBuddyOrders advancing buddy %x[%3d @(%4d,%4d,%4d)] (current=%d player=%d) using path %d\n",
                     buddy->soldier, index, (int)x, (int)y, (int)z, buddy->progress, g_player_checkpoint,
                     buddy->state.path + path);
        } else {
            DebugMsg("BUDDY_DEBUG: Already moving GiveBuddyOrders\n");
        }
    } else {
        DebugMsg("BUDDY_DEBUG: Stopping buddy\n");
        buddy->state.moving = 0;
    }
}
inline void GiveBuddyOrdersGI(dwi::vec_iter<BuddyInfo>& it) {
    GiveBuddyOrdersGI(it.operator->());
}
inline void DumpReadyEntry(BuddyInfo& info, int i) {
    float z;
    float y;
    float x;
    int index;
    BSObject* object;
    CBuddySoldier* soldier = info.soldier;
    BSStateView* state;
    object = soldier->GetScriptObject();
    x = 0.0f;
    y = x;
    z = x;
    index = 0;
    if (object->triggerObject) {
        BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
        if (placement) {
            x = placement->x;
            y = placement->y;
            z = placement->z;
        }
        if (placement)
            index = placement->pathIndex;
    }
    state = ((BSClassView*)object->basic)->GetState();
    DebugMsg("BUDDY_DEBUG:   Ready=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", soldier, index, (int)x, (int)y, (int)z,
             state->state, i);
}
inline void DumpReadyGI() {
    dwi::list_iter<BuddyInfo> node(0);
    int i;
    DebugMsg("BUDDY_DEBUG: Dumping ready list...\n");
    i = 0;
    for (node = g_ready_buddies.begin(); node != g_ready_buddies.end(); ++node) {
        DumpReadyEntry(*node, i);
        i++;
    }
}

void BIFunc_GetInitialBuddyOrders(int** stack, void* caller) {
    CBuddySoldier* soldier = ((BSOwnerView*)caller)->GetSoldier();
    dwi::vec_iter<BuddyInfo> it;
    for (it = g_attached_buddies.begin(); it != g_attached_buddies.end(); ++it) {
        if (it->soldier == soldier) {
            BSObject* object = soldier->GetScriptObject();
            float z;
            float y;
            float x = 0.0f;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            BSStateView* state = ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: GetInitialBuddyOrders=%x[%3d @(%4d,%4d,%4d) %4d]\n", soldier, index, (int)x, (int)y,
                     (int)z, state->state);
            GiveBuddyOrdersGI(it);
            break;
        }
    }
    DumpAttachedBuddies();
    DumpReadyGI();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

/* inferred inline, BIFunc_AddBuddy's copies of the two list dumps (accepted form: inline copies of a
   block whose original copies compile differently). Each reads the entry's soldier through a BuddyInfo
   copy ('b'): CW splits the copy into register fields numbered after every inline-expanded local, so the
   soldier ranks below the caller's info fields (as in the original) while i and index keep their rank. */
inline void DumpBuddyVectorBA(dwi::vector<BuddyInfo>& buddies) {
    BSObject* object;
    CBuddySoldier* soldier;
    int i;
    BSStateView* state;
    int index;
    DebugMsg("BUDDY_DEBUG: Dumping attached list...\n");
    for (i = 0; i < buddies.m_size; i++) {
        if (buddies[i].state.active == true) {
            float x; float y; float z;
            BuddyInfo b = buddies[i];
            soldier = b.soldier;
            object = soldier->GetScriptObject();
            x = 0.0f;
            y = x;
            z = x;
            index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            state = ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG:   Attached=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", soldier, index, (int)x, (int)y,
                     (int)z, state->state, i);
        }
    }
}
inline void DumpReadyBuddiesBA() {
    BuddyInfo b;
    dwi::list_iter<BuddyInfo> node(0);
    int index;
    int i;
    BSObject* object;
    CBuddySoldier* soldier;
    BSStateView* state;
    DebugMsg("BUDDY_DEBUG: Dumping ready list...\n");
    i = 0;
    for (node = g_ready_buddies.begin(); node != g_ready_buddies.end(); ++node) {
        float z;
        float y;
        float x;
        b = *node;
        soldier = b.soldier;
        object = soldier->GetScriptObject();
        x = 0.0f;
        y = x;
        z = x;
        index = 0;
        if (object->triggerObject) {
            BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
            if (placement) {
                x = placement->x;
                y = placement->y;
                z = placement->z;
            }
            if (placement)
                index = placement->pathIndex;
        }
        state = ((BSClassView*)object->basic)->GetState();
        DebugMsg("BUDDY_DEBUG:   Ready=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", soldier, index, (int)x, (int)y, (int)z,
                 state->state, i);
        i++;
    }
}
void BIFunc_AddBuddy(int** stack, void* caller) {
    BuddyInfo info;
    short first = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    info.soldier = ((BSOwnerView*)caller)->GetSoldier();
    info.progress = *(*stack - (first - 1));
    info.state.moving = 0;
    info.state.active = true;
    {
        BSObject* object = g_pBSObject;
        float z;
        float y;
        float x = 0.0f;
        y = x;
        z = x;
        int index = 0;
        if (object->triggerObject) {
            BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
            if (placement) {
                x = placement->x;
                y = placement->y;
                z = placement->z;
            }
            if (placement)
                index = placement->pathIndex;
        }
        BSStateView* state = ((BSClassView*)object->basic)->GetState();
        DebugMsg("BUDDY_DEBUG: AddBuddy buddy=%x[%3d @(%4d,%4d,%4d) %4d] progress=%d\n", info.soldier, index, (int)x,
                 (int)y, (int)z, state->state, info.progress);
    }
    AddBuddy(info, false);
    DumpBuddyVectorBA(g_attached_buddies);
    DumpReadyBuddiesBA();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

/* The original defines the containers here: the functions above reach them through their symbols,
   the ones below through the .bss section (its relocations). */
dwi::vector<BuddyInfo> g_attached_buddies;
dwi::list<BuddyInfo> g_ready_buddies;
dwi::vector<BuddyPathInfo> g_buddy_path_base;
bool g_bInitialized;
int g_player_checkpoint;


void AddBuddy(BuddyInfo info, bool giveOrders) {
    for (int i = 0; i < g_attached_buddies.m_size; i++) {
        if (!g_attached_buddies[i].state.active) {
            BSObject* object = info.soldier->GetScriptObject();
            float z;
            float y;
            float x = 0.0f;
            y = x;
            z = x;
            int index = 0;
            if (object->triggerObject) {
                BSPlacementView* placement = (BSPlacementView*)object->triggerObject->core;
                if (placement) {
                    x = placement->x;
                    y = placement->y;
                    z = placement->z;
                }
                if (placement)
                    index = placement->pathIndex;
            }
            BSStateView* state = ((BSClassView*)object->basic)->GetState();
            DebugMsg("BUDDY_DEBUG: UsingBuddy=%x[%3d @(%4d,%4d,%4d) %4d] In Slot %d\n", info.soldier, index, (int)x, (int)y,
                     (int)z, state->state, i);
            g_attached_buddies[i] = info;
            g_attached_buddies[i].state.active = true;
            g_attached_buddies[i].state.path = g_buddy_path_base[i].base;
            if (giveOrders)
                GiveAttachedBuddyOrders(&g_attached_buddies[i]);
            BSObjectTriggerEvent(info.soldier->GetScriptObject(), 214, 0, g_pBSObject, false);
            return;
        }
    }
    g_ready_buddies.push_front(info);
}

/* vector::reserve and copy, defined inline here so CW emits their weak instances after their first
   user (CreateBuddyDataStructures), in the original's order. */
namespace dwi {
template <class I, class O>
static inline O copy(I first, I last, O result) {
    while (first != last) {
        *result = *first;
        ++result;
        ++first;
    }
    return result;
}

template <class T> inline void vector<T>::reserve(int capacity, char* name) {
    if (capacity > m_capacity) {
        T* data = (T*)DWI_allocalign(name, capacity * sizeof(T), 16, 1024);
        copy(begin(), end(), vec_iter<T>(data));
        clear();
        if (m_owned)
            MEM_free(m_data);
        m_data = data;
        m_capacity = capacity;
        m_owned = true;
    }
}
}

void BIFunc_CreateBuddyDataStructures(int** stack, void*) {
    int first = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int count = *(*stack - (first - 1));
    int ready = *(*stack - (first - 2));
    if (!g_bInitialized) {
        g_attached_buddies.reserve(count, "Buddy Attach List");
        g_ready_buddies.reserve(ready, "Buddy Read List");
        g_buddy_path_base.reserve(count, "Buddy Path List");
    } else {
        g_attached_buddies.clear();
        g_ready_buddies.clear();
        g_buddy_path_base.clear();
    }
    for (int i = 0; i < count; i++) {
        g_attached_buddies.push_back(BuddyInfo());
        g_buddy_path_base.push_back(BuddyPathInfo());
    }
    g_bInitialized = true;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void DestroyBuddyDataStructures() {
    g_bInitialized = false;
    g_player_checkpoint = 0;
    g_attached_buddies.clear();
    g_ready_buddies.clear();
    g_buddy_path_base.clear();
}
