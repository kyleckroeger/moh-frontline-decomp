// CImpact: a melee or butt impact: its constructor visits the scene's nodes in the sphere and damages the closest one in
// front of the source (impact_dtor.cpp has the out-of-line functions, bsbifunc.cpp the one user). A local variable.
//
// From the original: the name, Visit, the destructor, DamageClosestObject and the virtual table. Inferred: the members and
// the inline constructor with its helper Apply (no symbols; the user defines Apply).
#ifndef GAME_CIMPACT_H
#define GAME_CIMPACT_H

#include "game/CVector3.h"
#include "game/CVolSphere.h"
#include "game/ISceneNode.h"
#include "game/IVisitor.h"

#ifndef GAME_ESCRIPTBULLETTYPE
#define GAME_ESCRIPTBULLETTYPE
enum EScriptBulletType {};
#endif

class CImpact : public dwi::IVisitor<ISceneNode> {
public:
    CImpact(CVector3 center, float radius, float strength, float damage, float unknown38, EScriptBulletType type,
            ISceneNode* source)
        : m_sphere(center, radius), m_strength(strength), m_damage(damage), m_unknown38(unknown38), m_type(type),
          m_source(source), m_closest(0), m_closestDistance(9999.0f) {
        Apply();
    }
    inline void Apply();
    virtual bool Visit(ISceneNode&);
    virtual ~CImpact();
    bool DamageClosestObject();

    unsigned char unknown04[12];
    CVolSphere m_sphere;                    // +0x10
    float m_strength;                       // +0x30
    float m_damage;
    float m_unknown38;
    EScriptBulletType m_type;
    ISceneNode* m_source;                   // +0x40
    ISceneNode* m_closest;
    float m_closestDistance;
    unsigned char unknown4c[4];
    CVector3 m_position;                    // +0x50: where the sound is played from
};

#endif
