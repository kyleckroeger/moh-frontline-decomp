// The data a script object's game object shares with its script: BSGO_Basic::GetScriptData returns the address of the object's
// m_health (BSGO_Player.h, BSGO_Soldier.h, BSGO_Tank.h, BSGO_Destructable.h), so these records are the members from there on.
//
// Inferred, all of it: the records and every name. What gave them: CreatePlayer and CreateBSObject (objcreate.cpp, bsobject.cpp) fill the
// health and the script object; CPlayerObject's weapon change stores the weapon and its type; the script functions named by g_pBuiltInFunctions
// (bsbifunc.cpp) use the rest: the disguise words (the disguise test and the noise of a disguised player), the move point,
// the grenade slot and SetupGrenadeShot's angle, and SetAIObjectSharedDataPropVars, which copies the soldier's property record.
#ifndef GAME_SCRIPTDATA_H
#define GAME_SCRIPTDATA_H

class CPlayerWeaponObject;

// What every object with script data starts with.
struct ScriptDataView {
    int health;
};

struct PlayerScriptDataView : ScriptDataView {
    int weaponType;                     // +0x04: the current weapon's, or -1
    CPlayerWeaponObject* weapon;
    void* script;                       // +0x0c
    int disguised;                      // +0x10: a disguise counts while both are set and no armed weapon is held
    int disguiseActive;
    int unknown18;
};

struct SoldierScriptDataView : ScriptDataView {
    void* script;                       // +0x04
    unsigned char unknown08[44];
    int field77;                        // +0x34..+0x60: the property record's (MOH_enemy_Struct), by its names
    int field78;
    unsigned char unknown3c[12];
    float field7e;                      // +0x48
    int field76;
    float sightDistance;                // +0x50: the larger of sightDistance and field88, 100 when not set
    float field8a;                      // +0x54: 50 when not set
    int weapon;                         // +0x58: the first weapon's id
    int state;                          // +0x5c: what buddy.cpp's messages print as the state
    int field7a;                        // +0x60
    unsigned char unknown64[28];
    int grenadeSlot;                    // +0x80
    unsigned char unknown84[40];        // +0x88: the hit-reaction record (BSGO_Soldier::m_hitReaction) starts
    float movePoint[3];                 // +0xac: a BS_STRUCT_Vector_struct
    float grenadeAngle;                 // +0xb8
};

#endif
