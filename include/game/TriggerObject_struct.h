// TriggerObject_struct: one entry of the level's trigger object table g_pTriggerObjects (built at load by propdat.cpp
// from the BPD property records); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (CreateRootHierObject__FP20TriggerObject_structi and the other mangled names) and the
// table's size (g_pTriggerObjects is 0x5dc0 bytes, 2000 entries of 12). Inferred: the members and their names (the
// majority of the views, decision (c)). The table is runtime memory, not a disc image: on the PC its pointers are
// native.
#ifndef GAME_TRIGGEROBJECT_STRUCT_H
#define GAME_TRIGGEROBJECT_STRUCT_H

struct MOH_core_Struct;
struct BSObject;

struct TriggerObject_struct {
    unsigned int flags;                     // +0x0
    MOH_core_Struct* core;                  // +0x4: the object's BPD core record
    BSObject* bsObject;                     // +0x8: its script object
};

extern unsigned int g_pNumTriggers;
extern TriggerObject_struct g_pTriggerObjects[2000];

#endif
