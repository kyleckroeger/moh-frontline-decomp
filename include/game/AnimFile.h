// game/AnimFile.h: the eMotion animation file (.emt), as loaded and relocated by
// AnimFileRelocate (animemot.cpp) and as copied into the anim-copy block by
// CopyAnimFileFormatStructureToDynMem. On the disc every pointer below is a
// file offset; AnimFileRelocate byte-swaps the file (little-endian on the disc)
// and adds the file's address. The copy's pointers point into game memory too,
// so every stored pointer is 32 bits (GAME_PTR32).
//
// AnimFileFormat_t, AnimEmotAnimation_t, AnimEmotStateDef_t and
// AnimFilePluginData_t are named by the mangled symbols; the other names and
// all field names are inferred. The count fields keep the types the code needs:
// the state and animation lists' counts are `long` (AnimFileRelocate swaps the
// state count through the long wrapper and loops over both with signed
// compares), the per-state lists' counts `int` (signed loops in the relocator;
// the copier and the queries loop with unsigned indexes).
#ifndef GAME_ANIMFILE_H
#define GAME_ANIMFILE_H

#include "game/GamePtr32.h"

// A plug-in record (a state's info, a state animation's data): version, length
// of the data after the head, then the selection callback's own layout
// (EndianSwapAnimPlugIn, anim_callback.cpp). Version >= 256 means the record
// is in the other byte order.
struct AnimFilePluginData_t {
    unsigned short version;
    unsigned short length;
    float words[9];
};

// The per-callback plug-in records (decision (h): the head plus one record per
// state selection callback; EndianSwapAnimPlugIn swaps each kind's words).
// death_cb's record is AnimFilePluginData_t's nine floats; pathing_cb and
// face_cb have none.
struct AnimRandomPlugin_t {  // random_cb (anim_callback.cpp)
    unsigned short version;
    unsigned short length;
    unsigned int weight;
    unsigned int totalWeight;
};

struct AnimTurnPlugin_t {  // turn_cb (anim_callback.cpp): angles in 24-bit units
    unsigned short version;
    unsigned short length;
    unsigned char unknown04[8];
    long centre;
    long minimum;
    long maximum;
    float duration;
    float value1c;
    float value20;
};

struct AnimWeaponPlugin_t {  // weapon_cb (anim_callback.cpp): the weapon it applies to
    unsigned short version;
    unsigned short length;
    unsigned int weapon;
};

struct AnimAimPlugin_t {  // aim_cb
    unsigned short version;
    unsigned short length;
    unsigned char unknown04[4];
    int pitch;                  // degrees
    int yaw;
};

struct AnimFlocoEntry_t {
    float a;
    float b;
    float c;
};

struct AnimFlocoPlugin_t {  // floco_cb
    unsigned short version;
    unsigned short length;
    unsigned int count;
    float words[3];
    AnimFlocoEntry_t entries[1];
};

// A transition's data: the same head (the copier copies length + 4 bytes).
struct AnimTransBlob_t {
    unsigned short version;
    unsigned short length;
    short data04;
    short data06;
    int data08;
    short data0c;
    short data0e;
};

// An animation's compressed ('SKEL') data and its two tables.
struct AnimCompEntry_t {
    short a;
    short b;
    short c;
};

struct AnimCompTable_t {
    unsigned short count;
    AnimCompEntry_t entries[1];
};

struct AnimCompPair_t {
    unsigned char a;
    unsigned char b;
};

struct AnimCompPairTable_t {
    unsigned short count;
    AnimCompPair_t entries[1];
};

struct AnimCompressedData_t {
    int magic;  // 'SKEL'
    GAME_PTR32(AnimCompTable_t) table;
    GAME_PTR32(AnimCompPairTable_t) pairs;
};

// An animation: header bytes, its compressed data (an AnimCompressedData_t, or
// 0; `unsigned char*` as CopyCompressedData's symbol takes it) and the frame
// numbers up to the data (or to the next animation).
struct AnimEmotAnimation_t {
    unsigned char header[4];
    GAME_PTR32(unsigned char) data;
    unsigned short frames[1];
};

struct AnimEmotAnimList_t {
    long count;
    GAME_PTR32(AnimEmotAnimation_t) items[1];
};

// A state's animation list (+8): animation id and its plug-in data.
struct AnimStateAnim_t {
    unsigned short id;
    unsigned short pad;
    GAME_PTR32(AnimFilePluginData_t) data;
};

struct AnimStateAnimList_t {
    int count;
    AnimStateAnim_t entries[1];
};

// A state's transition list (+16): from and to states (0x8000 marks a
// wildcard from), the state the transition applies in (0xFFFF any) and its
// frame range (animtran.cpp), and the transition's data.
struct AnimTransition_t {
    unsigned short from;
    unsigned short to;
    unsigned short state;
    unsigned short low;
    unsigned short high;
    GAME_PTR32(AnimTransBlob_t) blob;
};

struct AnimTransList_t {
    int count;
    AnimTransition_t entries[1];
};

struct AnimEmotStateDef_t {
    unsigned short id;
    unsigned short flags;
    int callback;  // the file's callback id; AnimFileRelocate turns it into an index
    GAME_PTR32(AnimStateAnimList_t) anims;
    GAME_PTR32(AnimFilePluginData_t) info;
    GAME_PTR32(AnimTransList_t) transitions;
};

struct AnimEmotStateList_t {
    long count;
    AnimEmotStateDef_t states[1];
};

struct AnimFileFormat_t {
    int magic;    // 'EMT\0'
    int version;  // 1
    unsigned short objecttype;
    unsigned short filenum;
    unsigned short numFrames;
    unsigned short field0E;
    GAME_PTR32(AnimEmotStateList_t) states;
    GAME_PTR32(AnimEmotAnimList_t) animations;
    // numFrames + 1 frame addresses (relocated); UploadFramesToARAM rewrites
    // them as ARAM addresses.
    GAME_PTR32(unsigned int) frames;
};

// The query results: run-time lists the animation database fills from every
// loaded file of an object type (CAnimDatabase::GetTransList, GetStateAnimList;
// AnimFileGetStateTransList, AnimFileGetStateAnimList append to them). Native
// pointers: these live only in game memory. Sizes from the instances
// (animtran.cpp AnimTran_TransListArray, animst.cpp's state list: max 8, 250).
struct AnimTranTransListEntry_t {
    AnimFileFormat_t* file;
    unsigned short filenum;
    unsigned short pad;
    AnimTransList_t* transitions;
};

struct AnimTranTransListArray_t {
    unsigned short count;
    unsigned short max;
    unsigned short state;
    unsigned short pad;
    AnimTranTransListEntry_t entries[8];
};

struct AnimFileStateAnimEntry_t {
    AnimFileFormat_t* file;
    unsigned short id;
    unsigned short pad;
    AnimFilePluginData_t* data;
};

struct AnimFileStateAnimList_t {
    unsigned short count;
    unsigned short max;
    AnimFileStateAnimEntry_t entries[250];
};

// animemot.cpp
extern "C" {
void AnimFileRelocate(AnimFileFormat_t* file, const char* name);
void AnimFileGetStateTransList(AnimFileFormat_t* file, unsigned long id, AnimTranTransListArray_t* list);
void AnimFileGetStateAnimList(AnimFileFormat_t* file, unsigned long id, AnimFileStateAnimList_t* list);
void* AnimFileGetStateInfo(AnimFileFormat_t* file, unsigned long id);
int AnimFileGetStateCallbackID(AnimFileFormat_t* file, unsigned long id);
unsigned short AnimFileGetObjectType(AnimFileFormat_t* file);
}
AnimFileFormat_t* CopyAnimFileFormatStructureToDynMem(AnimFileFormat_t* file);
void UploadFramesToARAM(AnimFileFormat_t* file, unsigned char* start, unsigned char* finish);

#endif
