// CCharacterShadow: the blob shadow a character drops into the compartments under it (CSoldierObject +0x43d0),
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__16CCharacterShadow (destructor, Draw, IsDrawEnabled). Out of line: the constructor,
// destructor, Draw and InitClass (shadow.cpp). IsDrawEnabled is weak in the original (inline there) and only
// declared here: shadow.cpp places it __declspec(weak). GetBox is inline (compartment_nodeshadows places its weak
// copy).
//
// Inferred, not in any mangled name: the result types and the data, as shadow.cpp names it: the box the shadow
// covers (a CVolBox at +0x10), the draw flag (+0x60), the owner (+0x64; shadow.cpp asks it for its world bounding
// volume, ISceneNode's slot) and two floats. 0x70 bytes (Soldier_object_ctor's view; the jaw controller follows it
// in CSoldierObject).
#ifndef GAME_CCHARACTERSHADOW_H
#define GAME_CCHARACTERSHADOW_H

#include "game/CVolBox.h"

class CDrawContext;
class ISceneNode;

class CCharacterShadow {
public:
    CCharacterShadow();
    virtual ~CCharacterShadow();
    static void InitClass();
    virtual void Draw(CDrawContext&);
    virtual bool IsDrawEnabled() const;
    const CVolBox& GetBox() { return m_box; }

    unsigned char unknown04[12];
    CVolBox m_box;                              // +0x10
    bool m_drawEnabled;                         // +0x60
    unsigned char unknown61[3];
    ISceneNode* m_owner;                        // +0x64
    float m_alpha;                              // +0x68 the owner's fade (Soldier_object_draw)
    float m_value6C;
};

#endif
