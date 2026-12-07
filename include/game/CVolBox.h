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
    virtual int TestCollision(const IVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3, CCollision&, bool) const;
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    virtual bool TestVisibility(CDrawContext&) const;
    virtual void GetExtents(CVector3&, CVector3&) const;
    virtual int TestCollision(const CCSGVolume&, CCollision&, bool) const;

    static void* operator new(unsigned long size) { return DWI_alloc(0, size, 1024); }
    // the placement form the volume allocator's users call (objcreate_*); inline, no symbol (CSprite.h precedent)
    static void* operator new(unsigned long, void* place) { return place; }

    CVolBox& operator=(const CVolBox&);
    float GetWidth() const;
    float GetDepth() const;
    // View-only inline accessors (no symbol in the original; ruling 11): names inferred from box_line,
    // box_sphere, box_testtriangle, box_visibility (GetAxis) and cdbgeom_triangle_line, box_linedist (GetCenter)
    CVector3 GetAxis(int i) const { return (&m_basisX)[i]; }
    CVector3 GetCenter() const { return m_center; }
    // names inferred from box_linedist: the half-extent along axis i (both forms; a switch, not an index)
    float Extent(int i) const {
        float extent;
        switch (i) {
        case 0:
            extent = m_halfWidth;
            break;
        case 1:
            extent = m_halfDepth;
            break;
        case 2:
            extent = m_halfHeight;
            break;
        }
        return extent;
    }
    void Extent(int i, float& extent) const {
        switch (i) {
        case 0:
            extent = m_halfWidth;
            break;
        case 1:
            extent = m_halfDepth;
            break;
        case 2:
            extent = m_halfHeight;
            break;
        }
    }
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
    // three members, not an array: `new (p) CVolBox` would construct an array (a weak CVector3 constructor copy and
    // its cleanup record) where the original's AllocateBoxVolume has none (hA6, objcreate_volumes)
    // 16-aligned in the original: a stack CVolBox realigns the frame to 16 (fiber, compartment_intersect)
    CVector3 m_basisX __attribute__((aligned(16)));  // +0x10
    CVector3 m_basisY;
    CVector3 m_basisZ;
    CVector3 m_center;                      // +0x40
};

#endif
