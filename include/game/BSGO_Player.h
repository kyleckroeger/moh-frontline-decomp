// BSGO_Player: the player's script game object (CPlayerObject +0x770, 0x40 bytes), shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: BSGO_Player derives BSGO_Basic (__vt__11BSGO_Player) and overrides Destroy (out of line,
// objcreate_volumes), GetScriptData, GetSceneNode and GetProximityData (weak copies, placed by
// objcreate_bsgoplayer: declared here, defined __declspec(weak) there, decision (y)).
//
// Inferred: the data members, as the matched views use them: the script data at +0x10 (objcreate_bsgoplayer
// m_scriptData), the player at +0x2c (CPlayerObject* m_player in 4 views; GetSceneNode returns it, the constructor
// zeroes it (player_ctor), CreatePlayer stores the player there, Gameloop_Restart clears it), the proximity data from
// +0x30.
//
// CPlayerObject.h keeps its member as 0x40 opaque bytes for now: objcreate_collvol/_german/_nonvis/_volumes and
// bsbifunc_random still define their own BSGO_Basic/BSGO_Player views and include CPlayerObject.h.
#ifndef GAME_BSGO_PLAYER_H
#define GAME_BSGO_PLAYER_H

#include "game/BSGO_Basic.h"

class CPlayerObject;

class BSGO_Player : public BSGO_Basic {
public:
    BSGO_Player() : m_player(0) {}
    virtual void Destroy();
    virtual void* GetScriptData();
    virtual ISceneNode* GetSceneNode();
    virtual _ProximityData* GetProximityData();

    unsigned char m_scriptData[28];        // +0x10
    CPlayerObject* m_player;               // +0x2c
    unsigned char m_proximityData[16];     // +0x30
};

#endif
