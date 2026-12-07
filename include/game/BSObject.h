// BSObject: a behaviour-script object (one per scripted level object), the current one g_pBSObject; shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: the name (BSObjectTriggerEvent__FP8BSObject... and the other mangled names). Inferred: the size
// (bsobject.cpp's allocator hands out 24-byte objects), the members and their names (bsobject.cpp, which creates and
// destroys them, decision (c)). Runtime memory, not a disc image: on the PC its pointers are native.
#ifndef GAME_BSOBJECT_H
#define GAME_BSOBJECT_H

struct BSClass_struct;
struct BSMachineThread_struct;
struct TriggerObject_struct;
class BSGO_Basic;

struct BSObject {
    BSClass_struct* scriptClass;            // +0x00
    BSMachineThread_struct* threads;        // +0x04: one per code block
    TriggerObject_struct* triggerObject;    // +0x08: the level object it scripts
    BSGO_Basic* basic;                      // +0x0c: its game-side object
    int uniqueID;                           // +0x10: -1 once destroyed
    bool initialised;                       // +0x14
    unsigned char unknown15[3];
};

extern BSObject* g_pBSObject;

#endif
