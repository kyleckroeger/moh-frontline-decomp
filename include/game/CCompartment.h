// CCompartment: one streamed piece of the world (its compartment tree, its collision object and its texture-swap
// slot), a scene node owned by CWorldObject's list; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (ISceneNode), the member functions (mangled names) and the table
// (__vt__12CCompartment, 0x80183d58: the destructor, Draw, both bounding-volume getters, IsVisible and IsDrawEnabled
// overridden). Out of line in compartment.cpp: everything but the weak bounding-volume getters (0x80076f58,
// 0x80076f60, placed by compartment_weak.cpp, so declared only here, decision (y)) and DrawNode (weak, 0x80075024,
// placed by compartment_draw.cpp). The destructor is declared first, as the key function.
//
// Inferred, not in any mangled name: the data (the compartment_* fragments' views; names by decision (c): the
// majority of views where the definers use placeholders). The class is 8-aligned (its CCDBObject member), 0x68 bytes.
#ifndef GAME_CCOMPARTMENT_H
#define GAME_CCOMPARTMENT_H

#include "game/ISceneNode.h"
#include "game/CCDBObject.h"

class CPTHeader;
class CDB;
class CExplosion;
class CTexture;
class CCharacterShadow;
class CLight;
class CRenderList;
class CScreen;
struct CPTNode;

class CCompartment : public ISceneNode {
public:
    virtual ~CCompartment();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    CCompartment();
    CCompartment(const CCompartment&);
    void Init(int, char*, CPTHeader*, CDB*);
    void Init();
    void Reset();
    void DrawShadows(CDrawContext&);
    void DrawNodeShadows(CPTNode&, CCharacterShadow&);
    void DrawNode(CPTNode&, unsigned long, dwi::fast_vec<CLight*>&);
    void HandleExplosion(const CExplosion&);
    bool TextureSwapCollisionDisabled(int);
    void TextureSwap(int);
    static int GetSharedSize();
    static void LoadShared();
    static void GlobalReset();
    static void InitClass(CRenderList*, CScreen*);
    static void SetShadowTexture(CTexture&);
    // Inferred (the name is this project's), defined by world_object.cpp (z3): the collision object.
    inline CCDBObject* GetCDBObject();

    int unknown24;
    CCDBObject m_cdb;                           // +0x28: the compartment's collision object
    int m_index;                                // +0x50: its index (Init), also its texture-swap row; -1 unset
    char* m_buffer;                             // +0x54: the loaded compartment data (world_object streams it)
    CPTHeader* m_header;                        // +0x58: the compartment tree
    CDB* m_database;                            // +0x5c
    bool m_drawEnabled;                         // +0x60 (IsDrawEnabled)
    bool m_loaded;                              // +0x61
};

#endif
