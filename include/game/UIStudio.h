// UIStudio.h: the UI studio's run-time records (UIStudio.c, UISUtils.c, UISStack.c, UISEvent.c, UISActionProcess.c): the studio record, its
// loaded screens, controls' states, modal screens, rate functions, script stacks and thread actions. The loaded screen file is UISScrData.h.
//
// From the original: UISInfo_t, UISScreen_t, UISControlInfo_t, UISStackInfo_t, UISParam_t, UISThreadGroupInfoT, UISThreadActionT,
// UISTransformAction and UISTransform_t (mangled names), the callbacks' parameter types (the registered functions' names: ResLoadScreen,
// ResUnloadScreen, iSirenTransformfnc, GameMessage, TibTextProcessFnc), and the sizes of the studio's tables (UISGetMemSize: 172 + 12 a
// screen, 4 a plug-in, 52 a rate function, 40 a modal screen, 4 a stack slot).
// Inferred: the other type names and every member, from the five files together: each had its own partial view of UISInfo_t, and
// the offsets agree. A control's transform is the record iSirenTransformfnc gets (UIStudio.c passes the address), and its colour factors are
// the ones UIStudio.c multiplies and adds.
#ifndef GAME_UISTUDIO_H
#define GAME_UISTUDIO_H

#include "game/UISParam_t.h"
#include "game/UISScrData.h"

// A thread action is the case number of _UISDoThreadAction; the names are not known.
enum UISThreadActionT { UISThreadActionUnknown = 0 };
enum UISTransformAction {};

// Position, pivot, rotation in degrees, scale (iSirenTransformfnc).
struct UISTransform_t {
    float position[3];
    float pivot[3];
    float rotation[3];
    float scale[3];
};

// A control's state (UISControl_t::control).
struct UISControlInfo_t {
    unsigned long active;
    unsigned long enable;
    UISTransform_t transform;           // +0x08
    unsigned char unknown38[4];
    float multiply[4];                  // +0x3c: the colour's factors
    float add[4];                       // +0x4c: and offsets
    unsigned char unknown5c[4];
    unsigned long eventsEnabled;        // while this or enable is 0, only a few of the studio's own events run (_ParseMaps)
};

// A loaded screen (12 bytes): its group and id, those of the screen it was opened from, and its data.
struct UISScreen_t {
    unsigned short group;
    unsigned short id;
    unsigned short parentGroup;
    unsigned short parentId;
    union {
        UISScrData_t* data;
        UISControlList_t* controls;
    };
};

// The state of a script stack and its program counter.
struct UISStackInfo_t {
    UISParam_t* start;
    UISParam_t* base;
    UISParam_t* end;
    UISParam_t* sp;                     // +0x0c: grows upwards
    unsigned char* pc;
};

// A modal screen (40 bytes): the stack saved when it was opened, the control and screen that opened it, the parameters and
// stack to resume, its id and group.
struct UISModal_t {
    UISStackInfo_t saved;
    UISControlInfo_t* control;
    UISScreen_t* from;
    UISParam_t* param;
    UISStackInfo_t* stack;
    unsigned short id;
    unsigned short group;
};

// A rate function (52 bytes): script run every `period` ticks for a control; with an action, it moves that value of
// `actionControl` towards the target and runs donePc at the end.
struct UISRateFnc_t {
    unsigned long id;
    unsigned char* pc;
    long time;
    long last;
    unsigned long period;
    unsigned long state;                // 0 new, 1 to be removed, 2 running
    UISControlInfo_t* control;
    UISScreen_t* screen;
    unsigned long action;
    float target;
    float rate;
    unsigned char* donePc;
    UISControlInfo_t* actionControl;
};

// A queued thread action's 16-byte record, as the actions read it.
union UISThreadGroupInfoT {
    struct {                            // load, unload, activate and move a screen, run an event
        unsigned short group;
        unsigned short id;
        unsigned short parentGroup;
        unsigned short parentId;
        long value;
        unsigned short screenId;
        unsigned short screenGroup;
    } screen;
    struct {                            // activate a control (the screen's ids are the other view's last two)
        short index;
        short done;
        long list;                      // the screen's UISControlList_t; event 7's event number
        long control;                   // the UISControlInfo_t
        long steps;                     // action 8: how far to move the screen
    } control;
};

// The client's callbacks.
typedef void (*UISMessageFnc_t)(unsigned long, unsigned short, unsigned short, unsigned long, UISParam_t*, UISParam_t*);
typedef UISScrData_t* (*UISLoadFnc_t)(unsigned short, unsigned short);
typedef void (*UISUnloadFnc_t)(unsigned short, unsigned short, void*);
typedef void (*UISTransformFnc_t)(UISTransformAction, UISTransform_t*);
// object data, what to do (an event or hint number), parameter count, parameters, results
typedef void (*UISPluginFnc_t)(void*, unsigned long, unsigned long, UISParam_t*, UISParam_t*);

// The studio record (172 bytes, 'UIS_'), followed by its tables and the two stacks.
struct UISInfo_t {
    unsigned long magic;
    unsigned long flags;                // 2 while scripts run, 4 while rate functions do
    unsigned long frameRate;
    UISMessageFnc_t message;            // +0x0c
    UISLoadFnc_t load;
    UISUnloadFnc_t unload;
    UISTransformFnc_t transform;
    unsigned long unknown1c;            // only ever cleared
    unsigned long eventMask;            // +0x20: a bit for each event that is handled
    unsigned long currentScreen;        // index, or -1
    unsigned long screenCapacity;
    unsigned long screenCount;
    UISScreen_t* screens;
    unsigned long pluginCapacity;
    unsigned long pluginCount;
    UISPluginFnc_t* plugins;            // +0x3c
    unsigned long rateCapacity;
    unsigned long rateCount;
    UISRateFnc_t* rates;
    unsigned long modalCapacity;
    unsigned long modalCount;           // +0x50
    UISModal_t* modals;
    UISStackInfo_t stack;               // +0x58
    UISStackInfo_t rateStack;           // +0x6c: the rate functions' own
    unsigned char unknown80[32];
    UISParam_t* actionBase;             // +0xa0: the thread actions are queued downwards from the script stack's end
    UISParam_t* actionTop;
    UISParam_t** actionLimit;           // the script stack's base
};

#endif
