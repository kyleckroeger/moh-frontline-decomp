// CVolBox: an oriented box collision volume, shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__7CVolBox (destructor, Create, TransformedCopy, the 13 TestCollision overrides of
// IVolume, TestVisibility, GetExtents, then the CCSGVolume TestCollision IVolume doesn't declare, as
// CVolSphere.h); those and GetWidth, GetDepth, SetWidth, SetDepth, SetHeight, SetCorners, SetBasis, SetCenter
// and operator= are out of line (box_*.cpp). The constructor (an empty weak copy placed by compartment_volbox)
// is inline; EndianSwap is weak too and declared only (its body uses AnimObjFactory's file-private swap
// helpers; that fragment places it). The views' inline operator new (DWI_alloc, flags 1024; the original
// has no operator new symbol) is kept, as in CSprite.h.
//
// Inferred, not in any mangled name: the member names (most views': the half extents at +4/+8/+0xc, the
// three basis rows from +0x10, the centre at +0x40) and the result types (IVolume.h's; GetWidth/GetDepth
// float). 0x50 bytes.
#ifndef GAME_CVOLBOX_H
#define GAME_CVOLBOX_H

#include "game/IVolume.h"

class CCSGVolume;
void* DWI_alloc(const char*, int, int);

class CVolBox : public IVolume {
public:
    CVolBox() {}
    virtual ~CVolBox();
    virtual IVolume* Create() const;
    virtual void TransformedCopy(const IVolume&, const CMatrix&);
    virtual bool TestCollision(const IVolume&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual bool TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual bool TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual bool TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual bool TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual bool TestCollision(CVector3, CCollision&, bool) const;
    virtual bool TestCollision(const CLine3&, CCollision&, bool) const;
    virtual bool TestCollision(const CPlane&, CCollision&, bool) const;
    virtual bool TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual bool TestVisibility(CDrawContext&) const;
    virtual void GetExtents(CVector3&, CVector3&) const;
    virtual bool TestCollision(const CCSGVolume&, CCollision&, bool) const;

    static void* operator new(unsigned long size) { return DWI_alloc(0, size, 1024); }

    CVolBox& operator=(const CVolBox&);
    float GetWidth() const;
    float GetDepth() const;
    void SetWidth(float);
    void SetDepth(float);
    void SetHeight(float);
    void SetCorners(CVector3, CVector3);
    void SetBasis(CVector3, CVector3, CVector3);
    void SetCenter(CVector3);
    void EndianSwap();

    float m_halfWidth;                      // +0x4
    float m_halfDepth;
    float m_halfHeight;
    CVector3 m_basis[3];                    // +0x10
    CVector3 m_center;                      // +0x40
};

#endif
