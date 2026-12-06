// CAISoldierDoodad: the soldier's AI doodad (CSoldierObject +0x30e0), shared by every file that uses it
// (PortReadiness step 3.3). See CAIDoodad.h for its base and where the members come from.
#ifndef GAME_CAISOLDIERDOODAD_H
#define GAME_CAISOLDIERDOODAD_H

#include "game/CAIDoodad.h"

class CSoldierObject;

class CAISoldierDoodad : public CAIDoodad {
public:
    virtual ~CAISoldierDoodad();
    virtual ISceneNode* GetSceneNode() const;
    CAISoldierDoodad();
    virtual void FireMMGAtCurrentTarget(CStaticObject*);
    virtual void FireAtCurrentTarget(float);
    void Update(float);
    void PreUpdate();
    void CleanUp();
    void Init(CSoldierObject*);

    CSoldierObject* m_soldier;                  // +0x50
};

#endif
