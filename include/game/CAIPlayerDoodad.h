// CAIPlayerDoodad: the player's AI doodad (CPlayerObject +0x24), shared by every file that uses it
// (PortReadiness step 3.3). See CAIDoodad.h for its base and where the members come from.
//
// Evidence: __vt__15CAIPlayerDoodad (0x80183644) has CAIDoodad's four slots, overriding the destructor
// and GetSceneNode (weak in the original; AIPlayerDoodad.cpp places it). Update, PreUpdate, CleanUp,
// Init(CPlayerObject*) and the constructor are out of line (AIPlayerDoodad.cpp). 0x54 bytes: the player
// at +0x50 (AIPlayerDoodad.cpp's view; CPlayerObject's next field is at +0x78). The filter at +0x4 is
// the player's CAIFilterPlayerObject, created by Init.
#ifndef GAME_CAIPLAYERDOODAD_H
#define GAME_CAIPLAYERDOODAD_H

#include "game/CAIDoodad.h"

class CPlayerObject;

class CAIPlayerDoodad : public CAIDoodad {
public:
    virtual ~CAIPlayerDoodad();
    virtual ISceneNode* GetSceneNode() const;
    CAIPlayerDoodad();
    void Update(float);
    void PreUpdate();
    void CleanUp();
    void Init(CPlayerObject*);

    CPlayerObject* m_player;                    // +0x50
};

#endif
