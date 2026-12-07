// CAnimCallbacks: the animation system's callbacks (state callbacks by kind, the finish callback, the interface
// opcodes), static only; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types (the definers).
#ifndef GAME_CANIMCALLBACKS_H
#define GAME_CANIMCALLBACKS_H

struct AnimFileStateAnimList_t;
struct AnimObjHdr_t;
struct AnimChannel_t;
class CAnimObject;

class CAnimCallbacks {
public:
    static int pathing_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int random_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int turn_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int death_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int weapon_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int aim_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int face_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int floco_cb(AnimFileStateAnimList_t*, unsigned short, AnimObjHdr_t*, AnimChannel_t*, void*, unsigned long, void*, float);
    static int animfinish_cb(unsigned short, void*);
    static unsigned short _TurnFindTurnAnimInfo(AnimFileStateAnimList_t*, CAnimObject*, unsigned short, long*, float*, float*, float*, float*, float);
    static int _AnimIntfOpcodeSkip(void*, unsigned short, unsigned long);
    static int _AnimIntfOpcodeProcess(void*, unsigned short, unsigned long);
};

#endif
