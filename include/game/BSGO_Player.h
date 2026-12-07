// BSGO_Player: the player's script game object (CPlayerObject +0x770, 0x40 bytes), shared by every file that uses
// it (PortReadiness step 3.3).
//
// From the original: BSGO_Player derives BSGO_Basic (__vt__11BSGO_Player) and overrides Destroy (out of line,
// objcreate_volumes), GetScriptData, GetSceneNode and GetProximityData (weak copies, placed by
// objcreate_bsgoplayer: declared here, defined __declspec(weak) there, decision (y)).
//
// Inferred: the data members, as the matched views use them: the script data at +0x10 (GetScriptData returns its
// address, as BSGO_Soldier's; its first word is the health CreatePlayer stores, and +0x1c is the handle CreateBSObject
// fills with the script object: bsobject.cpp's parameter name), the player at +0x2c (CPlayerObject* m_player in 4 views; GetSceneNode returns it, the constructor
// zeroes it (player_ctor), CreatePlayer stores the player there, Gameloop_Restart clears it), the proximity data from
// +0x30 (four words CreatePlayer clears; proxtrig_leafs' _ProximityData has four words too, which has no shared header).
//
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

    int m_health;                          // +0x10, the first word of the script data
    unsigned char unknown14[8];
    void* m_handle;                        // +0x1c
    unsigned char unknown20[12];
    CPlayerObject* m_player;               // +0x2c
    unsigned int m_proximityData[4];       // +0x30
};

#endif
