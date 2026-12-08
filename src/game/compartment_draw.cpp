// A fragment of compartment.cpp (0x80074cc8): CCompartment::Draw, which sets
// up the file's per-draw state (camera position, near clip, the GameCube
// world-to-camera matrix, the clip and screen matrices, frustum, fog, planes
// and the mipmap bias and scale against the first field of view), then, unless
// world drawing is off, draws the node tree and renders the compartment's and
// the global compartment's simple and alpha material bins that hold vertices,
// marking the matching file-level bin used, with profile timers around it.
// The matrices, g_CamPos, g_GlobalCpt and the bins belong to the file's .bss
// block and are reached from its base register, so the block up to the bins
// is defined here with views that construct nothing and pooled; the
// compartment.cpp unit places it. The other file statics are declared extern.
// Classes and functions are named by the symbols; member names and the
// camera's virtual-table view are inferred.
// 0x80075024: CCompartment::DrawNode (weak in the original, so inline here,
// defined after Draw), which walks the portal tree: a node outside one of the
// frustum planes still to test is marked invisible and skipped; otherwise it
// keeps the planes it straddles for its children, collects the parent's lights
// whose sphere reaches its box (on the scratch-pad stack), sets its lit,
// clipped and fogged flags, links up to three lights from the light pool,
// links its chunks and texture swaps into their materials' draw lists and
// recurses. Matched in loop13 (research/notes/drawnode-row60.md): the inline
// helpers' fabs forms and IsOutside's reused locals are noted at the code.
#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/CDrawContext.h"
#include "game/CCamera.h"


class CRenderBin {
public:
    unsigned char unknown00[0x20];
};
/* view: the compartment's material bins */
class CCPTMatBin : public CRenderBin {
public:
    unsigned char unknown20[0x48];
    void* m_items; // +0x68: the chunks and swaps to draw (DrawNode links them in)
    unsigned char unknown6c[4];
};
/* view: the file-level simple and shadow bins */
class CCptSimpleBin : public CRenderBin {
public:
    bool m_used; // +0x20, a byte: the original writes it with stb
    unsigned char unknown21[3];
};
#include "game/CRenderList.h"

#include "game/CPTFile.h"

struct CProfileBin {
    unsigned char unknown00[8];
    unsigned int m_time;
    unsigned char unknown0c[8];
    unsigned int m_count;
};
extern CProfileBin g_ProfileBins[32];
extern "C" unsigned int OSGetTick();
namespace dwi {
/* view: the out-of-line weak members this file calls (compartment_weak.cpp, compartment_fastvec.cpp) */
template <class T>
class fast_vec {
public:
    fast_vec(int);
    void push_back(T);
    T* begin();
    T* end();
    int size() const;
    void reserve(T*, int);
    ~fast_vec();

    T* m_data;
    int m_unknown4;
    int m_size;
    int m_capacity;
    bool m_owned;
    int m_growth;
};
}
#include <math.h>
#include "game/CLight.h"
#include "game/CPlane.h"
#include "game/CLightPool.h"
class CScreen;

class CCompartment {
public:
    void Draw(CDrawContext&);
    inline void DrawNode(CPTNode&, unsigned long, dwi::fast_vec<CLight*>&);  // weak in the original
    static void InitClass(CRenderList*, CScreen*);
    unsigned char unknown00[0x58];
    CPTHeader* m_data;
    unsigned char unknown5c[0xc];
} __attribute__((aligned(8)));
struct CPTNode;
extern CRenderList* g_pRenderList;
extern CScreen* g_pScreen;
extern float g_NearClip;
extern CPlane* g_pFrustum;
extern void* g_pFog;
extern float g_NearPlane;
extern float g_FarPlane;
extern float g_MipMapBias;
extern bool g_bDisableMipMapBias;
extern bool g_bMipMapScale;
extern int g_TexturesCached;
extern int g_CurrState;
struct ConfigView {
    unsigned char m_noDraw;
    unsigned char m_noWorldDraw;
    unsigned char unknown02[0x12]; // g_config is 0x14 bytes, addressed absolutely
};
extern ConfigView g_config;

/* view (inferred): the file's .bss block in original order up to the bins
   with exact sizes; the matrices are CMatrix (the GameCube one 3x4) and
   g_CamPos a CVector3 in the original, viewed here without constructors so
   that no static initialiser is compiled; each object with a destructor
   follows its destructor-chain record (@537..@540) */
struct MatrixView {
    float m[16];
} __attribute__((aligned(16)));
struct CamPosView {
    float v[4];
};
struct DestructorChainView {
    unsigned char unknown00[12];
};
static MatrixView g_ModelToScreenMatrix;
static MatrixView g_ModelToClipMatrix;
static MatrixView g_ClipToScreenMatrix;
static float g_WorldToCameraGCMatrix[3][4];
static CamPosView g_CamPos;
static DestructorChainView s_globalCptChain;
static CCompartment g_GlobalCpt;
static DestructorChainView s_simpleBinChain;
static CCptSimpleBin g_CptSimpleBin;
static DestructorChainView s_simpleAlphaBinChain;
static CCptSimpleBin g_CptSimpleAlphaBin;
static DestructorChainView s_shadowBinChain;
static CCptSimpleBin g_CptShadowBin;

void CCompartment::Draw(CDrawContext& context) {
    context.m_camera->GetPosition((CVector3&)g_CamPos);
    g_NearClip = context.m_camera->m_near;
    context.m_worldToCamera->GetGAMECUBEMatrix34(g_WorldToCameraGCMatrix);
    ((CMatrix&)g_ModelToClipMatrix).Multiply(*context.m_worldToCamera, *context.m_cameraToClip);
    ((CMatrix&)g_ClipToScreenMatrix).Multiply(*context.m_clipToNDC, *context.m_NDCToScreen);
    ((CMatrix&)g_ModelToScreenMatrix).Multiply((CMatrix&)g_ModelToClipMatrix, (CMatrix&)g_ClipToScreenMatrix);
    g_pFrustum = context.m_camera->m_planes;
    g_pFog = context.m_fog;
    g_NearPlane = context.m_camera->m_near;
    g_FarPlane = context.m_camera->m_far;

    static float g_DefaultHW = context.m_camera->m_width;
    g_bMipMapScale = context.m_camera->m_width != g_DefaultHW;
    g_MipMapBias = 1.0f;
    if (g_bDisableMipMapBias) {
        g_bMipMapScale = false;
        g_MipMapBias = 0.0f;
    }
    g_TexturesCached = 0;

    if (!g_config.m_noWorldDraw) {
        g_ProfileBins[13].m_time -= OSGetTick();
        g_ProfileBins[14].m_time -= OSGetTick();
        DrawNode(*m_data->m_nodes, 0x3ff, *(dwi::fast_vec<CLight*>*)context.m_lights);
        g_ProfileBins[14].m_time += OSGetTick();
        g_ProfileBins[14].m_count++;
        CCPTMatBin* bin;
        unsigned int tick = OSGetTick();
        g_CurrState = 1;
        g_ProfileBins[15].m_time -= tick;
        bin = m_data->m_simple;
        for (int i = 0; i < m_data->m_numSimple; i++, bin++) {
            if (bin->m_items) {
                g_CptSimpleBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 2;
        bin = m_data->m_alpha;
        for (int i = 0; i < m_data->m_numAlpha; i++, bin++) {
            if (bin->m_items) {
                g_CptSimpleAlphaBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 1;
        bin = g_GlobalCpt.m_data->m_simple;
        for (int i = 0; i < g_GlobalCpt.m_data->m_numSimple; i++, bin++) {
            if (bin->m_items) {
                g_CptSimpleBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 2;
        bin = g_GlobalCpt.m_data->m_alpha;
        for (int i = 0; i < g_GlobalCpt.m_data->m_numAlpha; i++, bin++) {
            if (bin->m_items) {
                g_CptSimpleAlphaBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_ProfileBins[15].m_time += OSGetTick();
        g_ProfileBins[15].m_count++;
        g_ProfileBins[13].m_time += OSGetTick();
        g_ProfileBins[13].m_count++;
    }
}

/* file statics of compartment.cpp placed by other units */
extern CLightPool g_LightPool;
/* inferred inline: takes the light pool's first free entry onto its used list (0 when the pool is empty) */
static inline CLightPoolEntry* AllocLight(CLightPool& pool) {
    if (!pool.m_free)
        return 0;
    CLightPoolEntry* entry = pool.m_free;
    pool.m_free = entry->m_next;
    entry->m_next = pool.m_used;
    pool.m_used = entry;
    pool.m_count++;
    return entry;
}
/* view: the scratch-pad stack (compartment.cpp's CSPRStack) */
class CSPRStack {
public:
    char* Alloc(int size) {
        char* p = m_top;
        m_top += size;
        return p;
    }
    char* m_begin;
    char* m_end;
    char* m_top;
};
extern CSPRStack g_SPRStack;
extern bool g_bCPTFogDisabled;
extern bool g_bCPTForceClipped;
extern bool g_bCPTDisableLighting;

/* inferred inline: whether the light's sphere reaches the node's box
   (matching, bC 2026-12-05: the three dots as named locals before the fabs give the original's order and
   colours; IsOutside's center copy written after r numbers its loads after the expression temps) */
/* inferred inline: fabs returning double (loop13 mX, after mT row 32): `(float)ifabs(a)` keeps the fabs result and
   its frsp in separate virtual registers, as the original does for dx and dz; dy goes through the named double fy */
inline double ifabs(double x) { return __fabs(x); }
static inline bool Touches(CPTNode& node, CLight* light) {
    float ax;
    float ay;
    float az;
    float dx;
    float radius;
    float dz;
    float dy;
    float e1;
    float dist;
    float e0;
    double fy;
    float e2;
    CVector3 p;
    light->GetPosition(p);
    dist = 0.0f;
    p.d.v[0] -= node.center.d.v[0];
    p.d.v[1] -= node.center.d.v[1];
    p.d.v[2] -= node.center.d.v[2];
    ax = node.right.d.v[0] * p.d.v[0] + node.right.d.v[1] * p.d.v[1] + node.right.d.v[2] * p.d.v[2];
    az = node.up.d.v[0] * p.d.v[0] + node.up.d.v[1] * p.d.v[1] + node.up.d.v[2] * p.d.v[2];
    ay = node.forward.d.v[0] * p.d.v[0] + node.forward.d.v[1] * p.d.v[1] + node.forward.d.v[2] * p.d.v[2];
    dx = (float)ifabs(ax);
    dz = (float)ifabs(az);
    fy = fabs(ay);
    dy = (float)fy;
    e0 = node.right.d.v[3];
    e1 = node.forward.d.v[3];
    e2 = node.up.d.v[3];
    radius = light->m_range;
    if (dx > e0) {
        float t = dx - e0;
        dist += t * t;
    }
    if (dy > e1) {
        float t = dy - e1;
        dist += t * t;
    }
    if (dz > e2) {
        float t = dz - e2;
        dist += t * t;
    }
    return dist <= radius * radius;
}

/* inferred inline: the node's links to the lights touching it (at most three) */
static inline void LinkLights(CPTNode& node, dwi::fast_vec<CLight*>& lights) {
    if (!lights.size()) {
        node.m_lights = 0;
        node.m_numLights = 0;
        return;
    }
    node.m_numLights = lights.size();
    if (node.m_numLights > 3)
        node.m_numLights = 3;
    CLightPoolEntry* link = AllocLight(g_LightPool);
    node.m_lights = link;
    CLight** it = lights.begin();
    link->m_light = *it++;
    int n = 1;
    while (it != lights.end()) {
        if (n == 3)
            break;
        CLightPoolEntry* next = AllocLight(g_LightPool);
        link->m_link = next;
        link = next;
        n++;
        link->m_light = *it++;
    }
    link->m_link = 0;
}

/* inferred inline: the node's box against the frustum planes still to test
   (1 when outside one of them); the planes it straddles are added to clipped */
static inline bool IsOutside(CPTNode& node, unsigned long planes, unsigned long& clipped) {
    float nz;
    float nx;
    float d;
    float ny;
    float r;
    if (!planes)
        return false;
    {
        float e2;
        float e1;
        float e0;
        e2 = node.up.d.v[3];
        e1 = node.forward.d.v[3];
        e0 = node.right.d.v[3];
        int i;
        for (i = 0; i < 10; i++) {
            CPlane* plane;
            unsigned long bit = 1 << i;
            if (planes & bit) {
                plane = &g_pFrustum[i];
                nx = plane->m_normal.d.v[0];
                ny = plane->m_normal.d.v[1];
                nz = plane->m_normal.d.v[2];
                /* loop13 mX: the three |row . n| as named doubles, computed rows 2, 1, 0 (operand order of the
                   products and the schedule); declared 2, 1, 0. loop13 mX2: row 1's dot goes through r and
                   row 2's conversion through d, so both locals have two webs (row 1's dot in the named-local
                   band; the radius and the distance split off late, the distance last) */
                double f2, f1, f0;
                f2 = fabs(node.up.d.v[0] * nx + node.up.d.v[1] * ny + node.up.d.v[2] * nz);
                r = node.forward.d.v[0] * nx + node.forward.d.v[1] * ny + node.forward.d.v[2] * nz;
                f1 = fabs(r);
                f0 = fabs(node.right.d.v[0] * nx + node.right.d.v[1] * ny + node.right.d.v[2] * nz);
                d = (float)f2;
                r = (float)f0 * e0 + (float)f1 * e1 + d * e2;
                CVector3 center = node.center;
                d = nx * center.d.v[0] + ny * center.d.v[1] + nz * center.d.v[2] - plane->m_d;
                if (d > r)
                    return true;
                if (d >= -r)
                    clipped |= bit;
            }
        }
    }
    return false;
}

inline void CCompartment::DrawNode(CPTNode& node, unsigned long planes, dwi::fast_vec<CLight*>& parentLights) {
    unsigned long clipped = 0;
    node.m_flags = 0;
    node.m_lights = 0;
    node.m_numLights = 0;
    bool outside = IsOutside(node, planes, clipped);
    node.m_visible = !outside;
    if (!node.m_visible)
        return;
    dwi::fast_vec<CLight*> lights = 2;
    if (parentLights.size()) {
        CLight** buffer = (CLight**)g_SPRStack.Alloc(parentLights.size() * 4);
        lights.reserve(buffer, parentLights.size());
        CLight** it;
        for (it = parentLights.begin(); it != parentLights.end(); it++) {
            if (Touches(node, *it))
                lights.push_back(*it);
        }
    }
    if (lights.size())
        node.m_flags |= 2;
    if (clipped & 0x3c1)
        node.m_flags |= 4;
    node.m_flags |= 8;
    if (g_bCPTForceClipped)
        node.m_flags |= 4;
    if (g_bCPTFogDisabled)
        node.m_flags &= ~8;
    if (g_bCPTDisableLighting)
        node.m_flags &= ~2;
    if (node.m_swaps) {
        if (!node.m_lights)
            LinkLights(node, lights);
        int i;
        CPTTexSwap* item = node.m_swaps;
        for (i = 0; i < node.m_numSwaps; i++) {
            CCPTMatBin* material = item->m_bin;
            item->m_next = material->m_items;
            material->m_items = item;
            item++;
        }
    }
    if (node.m_chunks) {
        if (!node.m_lights)
            LinkLights(node, lights);
        int i;
        CPTChunk* item = node.m_chunks;
        for (i = 0; i < node.m_numChunks; i++) {
            CCPTMatBin* material = item->m_bin;
            item->m_next = material->m_items;
            material->m_items = item;
            item++;
        }
    }
    if (node.m_children[0])
        DrawNode(*node.m_children[0], clipped, lights);
    if (node.m_children[1])
        DrawNode(*node.m_children[1], clipped, lights);
    g_SPRStack.m_top -= parentLights.size() * 4;
}
