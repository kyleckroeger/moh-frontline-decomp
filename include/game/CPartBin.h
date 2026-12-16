// CPartBin: one part of a display mesh, a render bin built in place over its record in the mesh file (CDMesh.h's
// CPartBinRecord, 0x38 bytes; dmesh.cpp).
//
// From the original: the names, the functions and the virtual tables. Inferred: the members (the record's words).
#ifndef GAME_CPARTBIN_H
#define GAME_CPARTBIN_H

#include "game/CRenderBin.h"
#include "game/CDMesh.h"
#include "game/GamePtr32.h"

class CPart : public CRenderBin {
public:
    virtual ~CPart() {}
    virtual int Render(CDmaPacket&, void*);
    virtual const char* GetName() { return "DMESH Part"; }
};

class CPartBin : public CPart {
public:
    virtual ~CPartBin() {}
    virtual void Init();
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);

    int m_value20;
    unsigned long m_flags;
    unsigned long m_texture;
    unsigned long m_listCount;
    GAME_PTR32(CDMeshListRecord) m_lists;
    void* m_unknown34;                      // rebased when set (CPartBinRecord field34)
};

#endif
