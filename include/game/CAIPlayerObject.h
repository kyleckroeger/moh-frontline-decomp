// CAIPlayerObject: the AI-side state of the player (AIPlayerObject.cpp).
//
// From the original: the name, the functions and the virtual table. Inferred: the members.
#ifndef GAME_CAIPLAYEROBJECT_H
#define GAME_CAIPLAYEROBJECT_H

#include "game/CAIObject.h"
#include "game/CAIFilterObject.h"

class CAIPlayerObject : public CAIObject {
public:
    CAIPlayerObject(void*);
    virtual ~CAIPlayerObject();
    virtual bool IsPlayer() const;
    virtual bool IsCrouching() const;
    virtual void Update(float);
    virtual void PreUpdate();
    void Init();

    float m_health;                         // +0x738
    float m_maxHealth;
};

#endif
