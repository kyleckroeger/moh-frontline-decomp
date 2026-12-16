// CExplosion: one explosion; its constructor visits the scene's nodes in the sphere and pushes or damages them
// (explosion.cpp). A local variable in its users.
//
// From the original: the name, the functions and the virtual table. Inferred: the members (explosion.cpp).
#ifndef GAME_CEXPLOSION_H
#define GAME_CEXPLOSION_H

#include "game/CVector3.h"
#include "game/CVolSphere.h"
#include "game/ISceneNode.h"
#include "game/IVisitor.h"

class CScene;

#ifndef GAME_ESCRIPTBULLETTYPE
#define GAME_ESCRIPTBULLETTYPE
enum EScriptBulletType {};
#endif

class CExplosion : public dwi::IVisitor<ISceneNode> {
public:
    virtual bool Visit(ISceneNode&);
    virtual ~CExplosion();
    bool CheckForObstructions(ISceneNode&);
    CExplosion(CScene&, CVector3, float, float, float, EScriptBulletType, ISceneNode*, bool);

    unsigned char unknown04[12];
    CVolSphere m_sphere;
    float m_strength;
    float m_damage;
    EScriptBulletType m_type;
    ISceneNode* m_source;
    bool m_shakePlayer;
};

#endif
