// CBulletDecalManager: the bullet decals on the world (g_BulletDecalManager, mainloop.cpp; decal.cpp has its functions):
// a scene node that is also the render bin which links them, one texture bin per surface decal.
//
// From the original: the name, the functions, both bases (the RTTI record and the table) and the object's size, 0x5cc
// bytes. Inferred: the members (decal.cpp).
#ifndef GAME_CBULLETDECALMANAGER_H
#define GAME_CBULLETDECALMANAGER_H

#include "game/ISceneNode.h"
#include "game/CUcodeRenderBin.h"
#include "game/BulletDecal.h"
#include "game/CBulletDecalTextureBin.h"

class CRenderList;
class CScreen;
class CDrawContext;
class CDmaTag;
class CDmaPacket;
class CCollision;
class SClsnContact;
struct LevelFileContentsStruct_;

class CBulletDecalManager : public ISceneNode, private CUcodeRenderBin {
public:
    virtual ~CBulletDecalManager();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    virtual bool IsUsed();
    virtual void Link(CDmaTag*, CDmaPacket&);
    CBulletDecalManager();

    void InitBulletDecalFromCollision(BulletDecal*, const SClsnContact*, bool);
    void AddBulletDecal(const CCollision&, bool);
    void Reset();
    void Init__NotTheVirtualOne();
    static void InitClass(CRenderList*, CScreen*);

    CBulletDecalTextureBin m_bins[13];
    BulletDecal* m_decals;
    int m_active;
    LevelFileContentsStruct_* m_resource;
};

extern CBulletDecalManager g_BulletDecalManager;

#endif
