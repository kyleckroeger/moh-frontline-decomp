// CWorldObject: the scene node that owns the world's compartments and streams them in, shared by
// the files that use it (PortReadiness step 3.3).
//
// Evidence:
// - __vt__12CWorldObject and the out-of-line members are world_object.cpp's (merged unit
//   world_object): the destructor (the table's key function), BeginUpdate, Draw,
//   GetLocalBoundingVolume, GetWorldBoundingVolume, IsVisible, IsDrawEnabled, GetCollisionId,
//   HandleBulletCollision, DrawShadows, ServiceDataStreamer, HandleExplosion, GetCompartment,
//   Acquire, the constructor and the statics. AsWorldObject's two overrides are weak in-class copies.
// - Nested SAcquireSet and SRequest: their mangled uses (Acquire__12CWorldObjectFRCQ212CWorldObject11SAcquireSetb,
//   dwi::list<CWorldObject::SRequest>).
// - Field offsets and the 0x170 size: world_object.cpp's view (the memory factory +0x24, the
//   compartment list +0x40, the request list +0xc8, the world volume +0x110, the draw flag +0x160,
//   the load progress +0x168, the pending count +0x16c) and mainloop's `new CWorldObject`.
//
// Inferred, not in any mangled name: the field names (world_object.cpp's), SAcquireSet's and
// SRequest's fields, SAcquireSet::Lacks and the two pushes.
#ifndef GAME_CWORLDOBJECT_H
#define GAME_CWORLDOBJECT_H

#include "game/ISceneNode.h"
#include "game/CWorldVolume.h"
#include "game/CMemFactory.h"
#include "game/CCompartment.h"

class CCompartment;
class CExplosion;
class CPTHeader;
class CDB;

class CWorldObject : public ISceneNode {
public:
    // the compartment indices to keep loaded (16 bytes; mainloop's g_idSet)
    struct SAcquireSet {
        // inferred: whether the set lacks the index
        bool Lacks(const int& index) const {
            int i;
            bool lacks;
            lacks = true;
            const int* p = m_indices;
            for (i = 0; i < 4 && lacks; p++, i++)
                lacks = *p != index;
            return lacks;
        }

        int m_indices[4];
    };

    // a compartment load request (40 bytes)
    struct SRequest {
        int m_index;
        int m_state;
        int m_file;
        int m_async;
        unsigned char m_reuse[4];
        char* m_buffer;
        char* m_cursor;
        int m_offset;
        CPTHeader* m_cpt;
        CDB* m_cdb;
    };

    CWorldObject();
    virtual ~CWorldObject();
    virtual void BeginUpdate(float);
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    virtual EClsnId GetCollisionId() const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CWorldObject* AsWorldObject() { return this; }
    virtual const CWorldObject* AsWorldObject() const { return this; }

    // Inferred (no symbols): both lists' push, an insert before pos; world_object.cpp defines and uses them.
    typedef dwi::list_node<CCompartment> CompartmentNode;
    typedef dwi::list_node<SRequest> RequestNode;
    inline void PushRequest(const SRequest& request, RequestNode* pos);
    inline void PushCompartment(CompartmentNode* pos, const CCompartment& value);

    void DrawShadows(CDrawContext&);
    void ServiceDataStreamer(float);
    void HandleExplosion(const CExplosion&);
    CCompartment* GetCompartment(int);
    void Acquire(const SAcquireSet&, bool);

    static int m_sCompartmentSize;
    static void (*GetCptFilename)(int, char*, int);
    static void (*GetCdbFilename)(int, char*, int);

    dwi::CMemFactory m_factory;          // +0x24
    unsigned char unknown3c[4];
    dwi::list<CCompartment> m_compartments; // +0x40
    dwi::list<SRequest> m_requests;      // +0xc8 (mainloop waits on its count)
    unsigned char unknown10c[4];
    CWorldVolume m_volume;               // +0x110
    bool m_drawEnabled;                  // +0x160
    int m_unknown164;
    float m_progress;                    // +0x168
    int m_pending;                       // +0x16c
};

#endif
