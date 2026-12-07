// CAITankDoodad: the tank's AI doodad (CTankObject +0x740), shared by every file that uses it (PortReadiness step
// 3.3). See CAIDoodad.h for its base and where the members come from. AITankDoodad.cpp defines the functions; its
// CAIFilterTankObject lives in the tank's own memory (CTankObject +0x830).
#ifndef GAME_CAITANKDOODAD_H
#define GAME_CAITANKDOODAD_H

#include "game/CAIDoodad.h"

class CTankObject;

class CAITankDoodad : public CAIDoodad {
public:
    virtual ~CAITankDoodad();
    virtual ISceneNode* GetSceneNode() const;   // weak in the original: AITankDoodad.cpp defines it (decision (y))
    CAITankDoodad();
    void Update(float);
    void PreUpdate();
    void CleanUp();
    void Init(CTankObject*);

    CTankObject* m_tank;                        // +0x50
};

#endif
