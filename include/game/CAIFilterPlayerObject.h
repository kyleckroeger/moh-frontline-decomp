// CAIFilterPlayerObject: the player's AI filter (CAIFilterObject subclass; it lets the AI see the human player),
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__21CAIFilterPlayerObject (0x801836bc) with the destructor and GetLookDirection
// overridden. The destructor is out of line (0x8005ace0), so it is the key function; GetLookDirection is weak
// (0x8005a410) and needs CAIPlayerDoodad/CPlayerObject complete, so it is declared only here: its weak copy is placed
// by its own fragment (AIFilter_queries.cpp, decision (y)), as CAIFilterSoldierObject.h does. Every other member is
// out of line in AIFilter.cpp. Member functions and parameter types from the mangled names.
//
// Inferred, not in any mangled name: the data. +0x14 m_nextCheck is the time of the next vision check (Update);
// the class is 0x18 bytes (AIPlayerDoodad.cpp's view).
#ifndef GAME_CAIFILTERPLAYEROBJECT_H
#define GAME_CAIFILTERPLAYEROBJECT_H

#include "game/CAIFilterObject.h"

class CAIFilterPlayerObject : public CAIFilterObject {
public:
    CAIFilterPlayerObject();
    virtual ~CAIFilterPlayerObject();
    virtual void GetLookDirection(CAIFilterRealVector3&, CAIFilterRealVector3&);
    void UpdateFromGameObject();
    void Update(float);
    void PreUpdate();
    void UpdateManualUpdateVars();
    void SetOneTimeVars();

    float m_nextCheck;                          // +0x14
};

#endif
