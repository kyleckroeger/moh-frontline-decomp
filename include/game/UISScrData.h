// UIStudio screen data (UISScrData_t, a screen file loaded by ResLoadScreen in IStudioFuncs.cpp
// and relocated in place by PatchScrData, UIStudio.c): the records as the three readers see them
// (UIStudio.c, UISUtils.c, UISStack.c; research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing in the game swaps it.
//
// Stored offsets: every pointer field is a file offset until PatchScrData adds the file's address
// (GAME_PTR32); the *View records are the pre-relocation views PatchScrData reads. The unions in
// UISControl_t and UISScrData_t are the before/after views of one slot (anonymous: only these three
// files include the header).
//
// Names: UISScrData_t, UISControl_t, UISMap_t, UISMapAction_t, UISEventEntry_t, UISControlList_t
// and UISControlEntry_t from the mangled symbols; the fields and the *View records are inferred.
#ifndef GAME_UISSCRDATA_H
#define GAME_UISSCRDATA_H

#include "game/GamePtr32.h"

struct UISControlInfo_t;

/* a control's event entry: flags (the event/hint kind in the top bits), an
   id and a code address */
struct UISEventEntry_t {
    unsigned short flags;
    unsigned short id;
    GAME_PTR32(unsigned char) pc;
};

struct UISEventRefView {
    unsigned short id;
    short state;
    unsigned long pc;
};

struct UISSubControlView {
    unsigned long control;
    unsigned long eventCount;
    GAME_PTR32(UISEventRefView) events;
};

struct UISEventLinkView {
    unsigned short value00;
    unsigned short id;
    unsigned long pc;
};

/* inferred: an action or initialiser: its function (0xffff: a sub-control
   link), state and argument */
struct UISMapAction_t {
    unsigned short type;
    short state;
    unsigned long data;
};

struct UISMap_t {
    GAME_PTR32(unsigned long) condition;
    unsigned long count;
    GAME_PTR32(UISMapAction_t) actions;
};

/* a screen control: its state, its maps (or sub-control tables) and its
   events */
struct UISControl_t {
    GAME_PTR32(UISControlInfo_t) control;
    unsigned long count;
    union {
        GAME_PTR32(GAME_PTR32(UISMap_t)) maps;
        GAME_PTR32(GAME_PTR32(UISSubControlView)) subs;
    };
    unsigned long eventCount;
    union {
        GAME_PTR32(UISEventEntry_t) events;
        GAME_PTR32(UISEventLinkView) links;
    };
};
typedef UISControl_t UISControlEntry_t;

/* the screen data block before PatchScrData: offsets in place of pointers */
struct UISControlEntryView {
    unsigned long control;
    unsigned long subCount;
    GAME_PTR32(GAME_PTR32(UISSubControlView)) subs;
    unsigned long eventCount;
    GAME_PTR32(UISEventLinkView) events;
};

struct UISMapView {
    unsigned long value00;
    unsigned long value04;
    unsigned long data;
};

struct UISObjectView {
    unsigned long value00;
    unsigned long data;
};

/* inferred: an object record's plugin index */
struct UISObjectIndexView {
    unsigned short plugin;
    unsigned short value02;
    unsigned long data;
};

struct UISScrData_t {
    unsigned long controlCount;
    union {
        GAME_PTR32(UISControlEntryView) controls;
        GAME_PTR32(UISControl_t) entries;
    };
    unsigned long mapCount;
    GAME_PTR32(UISMapView) maps;
    unsigned long fixupCount;
    GAME_PTR32(unsigned long) fixups;
    unsigned long objectCount;
    GAME_PTR32(UISObjectView) objects;
};

/* the visibility and initialiser parsers' view of the screen data */
struct UISControlList_t {
    unsigned long count;
    GAME_PTR32(UISControlEntry_t) entries;
    char field08[16];
    unsigned long initCount;
    GAME_PTR32(UISMapAction_t) inits;
};

#endif
