// A fragment of particlesystem.cpp (0x8007f7ec): CParticleSystem::IsVisible.
// An inactive system is not visible. Otherwise a box volume with the unit
// axes and the system's bounding corners is moved into the world by the
// system's local-to-world matrix and tested by the file-local IsBoxVisible;
// the system's centre is transformed into the world as well and its squared
// distance from the camera (the draw context's scene node at +212) is kept
// at +112. The file name is this project's; the original record is
// particlesystem.cpp. The classes and functions are named by the mangled
// symbols; the members, the draw-context view, the vector constructors and
// the result types are inferred, and the unit-axis constants are entries of
// the file's .sdata2 pool. The virtuals are declared in table order up to
// GetLocalToWorld (as in particlesystem_link.cpp); the destructor is declared
// first, so the table stays elsewhere.
#include <math.h>
#undef fabs
inline double fabs(double x) { return __fabs(x); }

class CDmaTag;
class CDmaPacket;

/* Inferred: vectors are copied as two doubles. */


#include "game/CVector3.h"


struct VECTOR3VIEW {
    float x;
    float y;
    float z;
} __attribute__((aligned(8)));

#include "game/CMatrix.h"


#include "game/IVolume.h"


#include "game/CVolBox.h"


/* Only GetPosition (table offset 64) of the camera node is used. */
#include "game/ISceneNode.h"


/* Inferred: the camera node at +212. */
#include "game/CDrawContext.h"


static bool IsBoxVisible(const CVolBox&, CDrawContext&);

#include "game/CRenderBin.h"


#include "game/CParticleSystem.h"
#include "game/CCamera.h"


bool CParticleSystem::IsVisible(CDrawContext& context) {
    if (!IsActive())
        return false;

    CVolBox box;
    CMatrix localToWorld;
    GetLocalToWorld(localToWorld);
    box.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    box.SetCorners(m_boundsMin, m_boundsMax);
    box.TransformedCopy(box, localToWorld);
    bool visible = IsBoxVisible(box, context);
    CVector3 center;
    localToWorld.TransformPoint(center, m_center);
    CVector3 camera;
    ((ISceneNode*)context.m_camera)->GetPosition(camera);
    float dx = center.d.v[0] - camera.d.v[0];
    float dy = center.d.v[1] - camera.d.v[1];
    float dz = center.d.v[2] - camera.d.v[2];
    m_cameraDistSq = dx * dx + dy * dy + dz * dz;
    return visible;
}

/* Inferred: a frustum plane (normal first, distance at +16, 32 bytes). */
struct FrustumPlaneView {
    CVector3 normal;
    float d;
    unsigned char unknown14[12];

    float Distance(CVector3 p) const { return normal.Dot(p) - d; }
};

static bool IsBoxVisible(const CVolBox& box, CDrawContext& context) {
    CVector3 c = *(const CVector3*)&box.m_center;
    CVector3 b0 = box.m_basisX;
    CVector3 b1 = box.m_basisY;
    CVector3 b2 = box.m_basisZ;
    const FrustumPlaneView* plane = (const FrustumPlaneView*)((char*)((ISceneNode*)context.m_camera) + 0x150);
    CVector3 a0;
    a0.d.v[0] = box.m_halfWidth * b0.d.v[0];
    a0.d.v[1] = box.m_halfWidth * b0.d.v[1];
    a0.d.v[2] = box.m_halfWidth * b0.d.v[2];
    CVector3 a1;
    a1.d.v[0] = box.m_halfDepth * b1.d.v[0];
    a1.d.v[1] = box.m_halfDepth * b1.d.v[1];
    a1.d.v[2] = box.m_halfDepth * b1.d.v[2];
    CVector3 a2;
    a2.d.v[0] = box.m_halfHeight * b2.d.v[0];
    a2.d.v[1] = box.m_halfHeight * b2.d.v[1];
    a2.d.v[2] = box.m_halfHeight * b2.d.v[2];
    for (int i = 0; i < 6; i++) {
        float r = (float)fabs(a0.Dot(plane->normal)) + (float)fabs(a1.Dot(plane->normal)) + (float)fabs(a2.Dot(plane->normal));
        if (plane->Distance(c) > r)
            return false;
        plane++;
    }
    return true;
}
