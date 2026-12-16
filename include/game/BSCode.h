// BSCode.h: a behaviour script's class, code and states as BSFileReadClass (bsfile.cpp) lays them out in the loaded files, and the
// machine's threads and message registrations that run them (bsmachin.cpp, bsevents.cpp, bsmessage.cpp, bsobject.cpp, bsutil.cpp).
//
// From the original: BSClass_struct, BSCode_struct, BSCode_EventHandlerEntry_struct, BSCode_MessageHandlerEntry_struct, BSMachineThread_struct and
// BSMessageRegistration_struct (mangled names), and the globals g_ppsteStateEntries, g_piCodeBase, g_pcClassList and g_MessageList, whose names say what
// they hold. Inferred: the other two type names and every member, from the seven files together: each had its own partial view, and the
// offsets and strides agree (bsfile.cpp reads a class's "states", their "opcodes", "arguments" and "parameters": the machine's
// codes, states, event handlers and message handlers).
//
// The files are little-endian: BSFileReadClass swaps every field and turns the offsets into pointers in place, so on the PC these
// records need 32-bit pointers (bsfile.cpp, no 64-bit layout yet).
#ifndef GAME_BSCODE_H
#define GAME_BSCODE_H

#include "game/BSObject.h"

// What a state does on an event; a state's are sorted by event number. A code address is a code base's index in the top byte and a
// word offset below.
struct BSCode_EventHandlerEntry_struct {
    unsigned int code;
    unsigned short eventNumber;
    unsigned char bucket;               // +0x06: the event hash table's, for a queued event
    unsigned char flags;                // 1 handled, 2 also when the state has been left, 4 ends the search
};

// A message the state listens to (also the key a queued message is matched by).
struct BSCode_MessageHandlerEntry_struct {
    unsigned int code;
    unsigned int value;                 // what `kind` selects the sender by
    unsigned short message;
    signed char kind;                   // 0 anyone, 1 and 4 a relation to the sender or target, 2 a group, 3 a group category
    unsigned char flags;                // 1 registered, 2 also when the state has been left
};

// A state (20 bytes). Its machine code entry, its handlers and the state it is inside of (0xffff: none).
struct BSStateView {
    unsigned int code;
    BSCode_EventHandlerEntry_struct* events;
    BSCode_MessageHandlerEntry_struct* messages;
    unsigned short parent;
    unsigned char depth;
    unsigned char messageCount;
    unsigned char eventCount;
    unsigned char unknown11[3];
};

// One state machine of a class (28 bytes); each object runs a thread for it.
struct BSCode_struct {
    int** codeBases;                    // the code of each class in the line of inheritance, the own one last
    void* unknown04;                    // swapped, not used
    BSStateView** states;
    unsigned short stateCount;
    unsigned char unknown0e[6];
    unsigned short contextSize;         // +0x14: its variables, in words
    unsigned short initialState;
    unsigned char parentCount;          // +0x18: inherited code bases
    unsigned char unknown19[3];
};

// A script class (100 bytes, at +100 of the .sin file).
struct BSClass_struct {
    BSCode_struct* codes;
    BSClass_struct* next;
    char name[64];
    long unknown48;                     // swapped, not used
    void* codeFile;                     // +0x4c: the .sin file
    void* classFile;                    // the .cbs file
    long instanceSize;                  // +0x54: the threads and their variables, in bytes
    unsigned short codeCount;
    bool loaded;
    signed char debug;                  // -1 in a release build's script
    long stringCount;
    char** strings;                     // +0x60
};

struct BSMessageRegistration_struct;

// A thread's registered message (16 bytes): its registration, the one it replaced, the state that asked for it.
struct BSMessageListView {
    BSMessageRegistration_struct* handler;
    BSMessageRegistration_struct* registration;
    BSMessageListView* next;
    unsigned short depth;
    unsigned short stateId;
};

// A thread (32 bytes): a state machine of one object.
struct BSMachineThread_struct {
    int* frame;
    int* stackTop;
    void* context;
    int* instruction;
    BSStateView* state;
    BSCode_struct* level;               // +0x14: its code
    BSMessageListView* messages;
    unsigned short stateId;
    unsigned short flags;
};

// A registration: the object and thread that handle the entry, in its message's list.
struct BSMessageRegistration_struct {
    BSObject* object;
    BSMachineThread_struct* thread;
    BSCode_MessageHandlerEntry_struct* entry;
    BSMessageRegistration_struct* prev;
    BSMessageRegistration_struct* next;
    unsigned short value;               // the state
    unsigned short flags;               // 2: replaced
};

#endif
