// staticmesh.cpp: CStaticMesh, the drawable mesh of the static, hierarchy and animated objects;
// CStaticAnimMesh, a mesh with one frame per animation step; and the mesh's render bins (CMSHMatBin,
// the file's materials, and CMshSimpleBin, the two file-level simple bins they are linked under).
// The whole file as one unit (merged from 15 fragments, 2026-12-06): it owns the file's virtual
// tables and RTTI records, its file statics and its literal pools.
//
// CStaticMesh::Draw sets up the per-draw state (context, camera position in model space, near and
// far planes, the model, camera, clip and screen matrices, frustum and fog), walks the node tree
// (DrawNode: each node's box against the frustum planes still to test; a visible leaf queues its
// chunks on their materials) and then renders the materials holding chunks through the two simple
// bins. CMSHMatBin::Render writes each queued chunk's record into the DMA packet (the world-to-
// camera matrix, the lighting block of UpdateLightingParams and the chunk); Link replays the
// records: pass state for commands 1 (opaque) and 2 (alpha), matrix, lights, texture, vertex
// descriptors and display list. CStaticMesh::Init relocates a mesh file in place: pointers,
// materials constructed over their records, display-list headers, node links, and links the
// material lists under the simple bins.
//
// Named by the symbols: the classes, their members and the file's globals and function statics.
// Inferred: member names and layouts (see the headers), the views of the camera, draw context,
// light volume, fog, DMA tag/packet and dynamic lights, and the inline helpers.
//
// Compiled as the original was: RTTI on and deferred inlining (-inline auto,deferred), so the
// functions are written in reverse image order (deferred emission reverses them; the function
// statics' numbers, bReady$594 before CurIndexType$720, and the template copies' order show the
// original's parse order). The constructors of CMSHMatBin and CMshSimpleBin are out of line, as
// their placement shows: the compiler inlines them (into CStaticMesh::Init and the static
// initialiser) and the original linker stripped their unused copies, but CMSHMatBin's places
// MSHMaterial's weak destructor (its exception clean-up) after Render, and the order in which
// the three reach the virtual tables sets the order of the file's RTTI records.
#define GAME_SDK_NO_LIBC
#include <dolphin/os.h>
#include <dolphin/gx.h>
#include <math.h>

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CPlane.h"
#include "game/CRenderBin.h"
#include "game/CUcodeRenderBin.h"
#include "game/CMSHMatBin.h"
#include "game/CStaticMesh.h"
#include "game/StaticMeshFile.h"
/* inferred: a shape record (format and palette offset in the first word) */
struct Shape {
    unsigned int format : 8;
    int paletteOffset : 24;
    short width;
    short height;
    unsigned char unknown08[8];
    unsigned char data[1];
};
#include "game/ShapeFile.h"
#include "game/GamePtr32.h"

extern "C" void* memset(void*, int, unsigned long);

/* Inferred: a render tag: the next tag and its command words. */
class CDmaTag {
public:
    CDmaTag* m_next;
    unsigned long* m_data;
};

/* Inferred: the packet's write cursor at +8 and its templated append. */
class CDmaPacket {
public:
    template <class T> void Add(const T& value) {
        *(T*)m_cur = value;
        m_cur += sizeof(T);
    }

    unsigned char unknown00[8];
    unsigned char* m_cur;
};

class CRenderList {
public:
    void Register(CRenderBin&);
    void Render(CRenderBin&, void*);
};

class CScreen;

class CMshSimpleBin : public CUcodeRenderBin {
public:
    CMshSimpleBin();
    CMshSimpleBin(int priority);
    virtual ~CMshSimpleBin() {}
    virtual void Init();
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual bool IsUsed();

    bool m_used;
};

/* Inferred: the animated mesh data: the frame meshes at +8, their count and the ticks per frame. */
struct SAnimMeshData {
    unsigned char unknown00[8];
    GAME_PTR32(StaticMesh*) m_meshes;
    int m_count;
    int m_ticksPerFrame;
};

template <class T> __declspec(weak) void offsetPtr(T*& pointer, int base) {
    if (pointer)
        pointer = GAME_FROM_ADDR32(T, GAME_ADDR32(pointer) + base);
}

/* The base is private: the original's RTTI record for CStaticAnimMesh lists no base class
   (__RTTI__15CStaticAnimMesh = name, 0), which CW writes for a private base (tried: a public base gives a base list). */
class CStaticAnimMesh : private CStaticMesh {
public:
    virtual ~CStaticAnimMesh();
    virtual void Draw(CDrawContext&, int);

    int ticksPerFrame() const;
    int numFrames() const;
    void Init(void*, bool);
    void Relocate(int base);

    SAnimMeshData* m_data;
};

/* view: the camera through its ISceneNode virtual table (slot 0x40 is GetPosition) */
class CameraView {
public:
    virtual void unknown08();
    virtual void unknown0c();
    virtual void unknown10();
    virtual void unknown14();
    virtual void unknown18();
    virtual void unknown1c();
    virtual void unknown20();
    virtual void unknown24();
    virtual void unknown28();
    virtual void unknown2c();
    virtual void unknown30();
    virtual void unknown34();
    virtual void unknown38();
    virtual void unknown3c();
    virtual void GetPosition(CVector3&) const;
    unsigned char unknown04[0x20];
    float m_near;
    float m_far;
    unsigned char unknownData2c[0x124];
    CPlane m_frustum[10]; // +0x150
};

/* inferred: a dynamic light object (position through slot +64) */
class DynamicLightView {
public:
    virtual void unknown08();
    virtual void unknown0c();
    virtual void unknown10();
    virtual void unknown14();
    virtual void unknown18();
    virtual void unknown1c();
    virtual void unknown20();
    virtual void unknown24();
    virtual void unknown28();
    virtual void unknown2c();
    virtual void unknown30();
    virtual void unknown34();
    virtual void unknown38();
    virtual void unknown3c();
    virtual void GetPosition(CVector3&) const;

    unsigned char unknown04[172];
    float r;
    float g;
    float b;
    unsigned char unknown0bc[8];
    float radius;
};

struct DynamicLightListView {
    DynamicLightView** begin;
    unsigned char unknown04[4];
    int count;
};

/* inferred: the fog (colour at +64, start, end, type) */
struct FogView {
    unsigned char unknown00[64];
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char unknown43;
    float start;
    float end;
    int type;
};

/* inferred: the draw context's matrices (+0xc0), camera, fog and dynamic lights (+0xf0) */
class CDrawContext {
public:
    unsigned char unknown00[0xc0];
    CMatrix* m_modelToWorld;
    CMatrix* m_worldToCamera;
    CMatrix* m_cameraToClip;
    CMatrix* m_clipToNDC;
    CMatrix* m_NDCToScreen;
    CameraView* m_camera;
    FogView* m_fog;
    unsigned char unknown0dc[20];
    DynamicLightListView* m_lights;
};

/* inferred: a light of the light volume (48 bytes) */
struct LightView {
    int type;
    unsigned char unknown04[12];
    float x;
    float y;
    float z;
    float r;
    float g;
    float b;
    float intensity;
    unsigned char unknown2c[4];
};

struct BPDLightVolume {
    unsigned char unknown00[32];
    int count;
    GAME_PTR32(LightView) lights;
};

/* inferred: the lighting block sent with each mesh (three directions, their colours, the ambient
   colour) */
struct SLightParam {
    float dir[3][3];
    float color[3][3];
    float ambient[3];
    unsigned char unknown54[12];
};

/* inferred: the configuration's switches */
struct ConfigView {
    unsigned char m_noDraw;
    unsigned char unknown01[0x13]; // g_config is 0x14 bytes, addressed absolutely
};
extern ConfigView g_config;

static GXFogType g_GCFogType[4] = {GX_FOG_NONE, GX_FOG_LIN, GX_FOG_EXP, GX_FOG_EXP2};

static CMatrix g_ActualWorldToCameraMatrix;
static CMatrix g_WorldToCameraMatrix;
static CMatrix g_ModelToScreenMatrix;
static CMatrix g_ModelToClipMatrix;
static CMatrix g_ClipToScreenMatrix;
static CVector3 g_CamPos;
SLightParam g_LightParam;
static CMshSimpleBin g_MshSimpleBin;
static CMshSimpleBin g_MshSimpleAlphaBin(7);

static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static BPDLightVolume* g_pLightVolume;
static unsigned char g_bAllowLighting;
static CDrawContext* g_pContext;
static CPlane* g_pFrustum;
static FogView* g_pFog;
static CMatrix* g_pModelToWorld;
bool g_bCacheLightParam;
static int g_CurrState;
static CMSHMatBin* g_CurrMaterial;
static float g_NearPlane;
static float g_FarPlane;

void UpdateLightingParams(CDmaPacket&);

/* Inferred: the lighting part of a record: three light positions, their colours and the ambient
   colour. */
struct MSHLightingView {
    float m_pos[3][3];
    float m_color[3][3];
    float m_ambient[3];

    CVector3 GetLightPos(int i) const { return *(const CVector3*)m_pos[i]; }
};


static inline float PlaneDistance(const CPlane* plane, CVector3 p) { return plane->m_normal.Dot(p) - plane->m_d; }
/* inferred inline: applies fabs in place to one double (accepted 2026-12-05,
   docs/Remaining.md "Rulings (maintainer, 2026-12-05)", row 71) */
static inline void AbsInPlace(double& x) { x = fabs(x); }
/* inferred inline: the node's world box against the frustum planes still to
   test (true when outside one of them); the planes it straddles are added to
   clipped */
static inline bool IsOutside(MSHNode& world, unsigned long planes, unsigned long& clipped) {
    if (!planes)
        return false;
    clipped = 0;
    CPlane* plane;
    for (int i = 0; i < 10; i++) {
        unsigned long bit = 1 << i;
        if (planes & bit) {
            plane = &g_pFrustum[i];
            const CVector3& n = plane->m_normal;
            /* f1's dead initialiser compiles to nothing; it makes f1 the first
               variable defined, so its second (in-place) web is numbered before
               f2's (maintainer ruling 4, 2026-12-06, research/plans/port-first.md). */
            double f0, f1 = 0.0, f2;
            f2 = world.axis2.Dot(n);
            AbsInPlace(f2);
            f1 = world.axis1.Dot(n);
            AbsInPlace(f1);
            f0 = fabs(world.axis0.Dot(n));
            float r = (float)f0 + (float)f1 + (float)f2;
            float d = PlaneDistance(plane, world.center);
            if (d > r)
                return true;
            if (d >= -r)
                clipped |= bit;
        }
    }
    return false;
}

static inline unsigned char* GetPalette(Shape* shape) {
    if (!shape->paletteOffset)
        return 0;
    unsigned char* palette = (unsigned char*)shape + shape->paletteOffset;
    if ((unsigned)*palette == ' ' || (unsigned)*palette == '!' || (unsigned char)(*palette - '0') <= 1 || (unsigned)*palette == '2')
        return palette;
    return 0;
}

inline void* operator new(unsigned long, void* p) { return p; }

static inline int IsWrapped(unsigned int f) { unsigned int x = f & 8; return (-x | x) >> 31; }
static inline void WriteCP(char* p, char reg, unsigned long v) {
    p[0] = 8;
    p[1] = reg;
    *(unsigned long*)(p + 2) = v;
}

static inline void WriteVCD(MSHDisplayList* list, char* p) {
    WriteCP(p + 0, -96, GAME_ADDR32(list->position) & 0x3fffffff);
    WriteCP(p + 6, -80, 12);
    WriteCP(p + 12, -95, GAME_ADDR32(list->color) & 0x3fffffff);
    WriteCP(p + 18, -79, 3);
    WriteCP(p + 24, -94, GAME_ADDR32(list->index) & 0x3fffffff);
    WriteCP(p + 30, -78, 4);
    WriteCP(p + 36, -92, GAME_ADDR32(list->texcoord) & 0x3fffffff);
    WriteCP(p + 42, -76, 8);
}

static inline void FinishDL(MSHDisplayList* list, char* p) {
            p[48] = 0;
            if (list->flags & 4) {
                unsigned int c = list->count;
                p[49] = -104;
                *(short*)(p + 50) = c;
            } else {
                unsigned int c = list->count;
                p[49] = -112;
                *(short*)(p + 50) = c;
            }
            unsigned int size = list->count;
            int stride = 8;
            if (list->flags & 1)
                stride = 4;
            size = size * stride + 52;
            if (size & 31)
                size += 32 - (size & 31);
            list->count = size;
}

static inline void BuildDL(MSHDisplayList* list) {
    char* p = (char*)(MSHVertex_GC*)list->commands;
    WriteVCD(list, p);
    FinishDL(list, p);
}



// The functions follow in reverse image order (deferred inlining emits them in reverse).

void UpdateLightingParams(CDmaPacket& packet) {
    if (g_pLightVolume && g_bAllowLighting) {
        if (!g_bCacheLightParam) {
            g_bCacheLightParam = true;
            CMatrix inverse;
            inverse.FastInverse(*g_pModelToWorld);
            float* dir;
            int count;
            LightView* light;
            int i;
            SLightParam* param;
            light = g_pLightVolume->lights;
            param = &g_LightParam;
            count = 0;
            dir = g_LightParam.dir[0];
            for (i = 0; i < g_pLightVolume->count; i++, light++) {
                switch (light->type) {
                case 0:
                    break;
                case 1:
                    param->ambient[0] = 255.0f * (2.0f * light->r) * light->intensity;
                    param->ambient[1] = 255.0f * (2.0f * light->g) * light->intensity;
                    param->ambient[2] = 255.0f * (2.0f * light->b) * light->intensity;
                    break;
                case 2: {
                    CVector3 in(light->x, light->y, light->z);
                    CVector3 out;
                    inverse.TransformVector(out, in);
                    count++;
                    dir[0] = out.x;
                    dir[1] = out.y;
                    dir[2] = out.z;
                    dir[9] = 255.0f * light->r * light->intensity;
                    dir[10] = 255.0f * light->g * light->intensity;
                    dir[11] = 255.0f * light->b * light->intensity;
                    dir += 3;
                    break;
                }
                }
            }
            DynamicLightListView* lights = g_pContext->m_lights;
            if (lights && lights->count) {
                DynamicLightView* best = 0;
                float bestValue = 0.0f;
                CVector3 eye(g_pContext->m_modelToWorld->pos);
                DynamicLightView** it;
                for (it = lights->begin; it != g_pContext->m_lights->begin + g_pContext->m_lights->count; it++) {
                    CVector3 p;
                    (*it)->GetPosition(p);
                    p.x -= eye.x;
                    p.y -= eye.y;
                    p.z -= eye.z;
                    float distance = p.LengthSquared();
                    float radius = (*it)->radius * (*it)->radius;
                    if (distance < radius) {
                        float value = 1.0f - distance / radius;
                        if (value > bestValue) {
                            bestValue = value;
                            best = *it;
                        }
                    }
                }
                if (best) {
                    if (count >= 3)
                        count = 2;
                    CVector3 d;
                    best->GetPosition(d);
                    d.x -= eye.x;
                    d.y -= eye.y;
                    d.z -= eye.z;
                    float length = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                    if (length != 0.0f) {
                        float scale = 1.0f / length;
                        d.x *= scale;
                        d.y *= scale;
                        d.z *= scale;
                    }
                    float r = best->r;
                    float g = best->g;
                    float b = best->b;
                    g_LightParam.dir[count][0] = d.x;
                    g_LightParam.dir[count][1] = d.y;
                    g_LightParam.dir[count][2] = d.z;
                    g_LightParam.color[count][0] = bestValue * r;
                    g_LightParam.color[count][1] = bestValue * g;
                    g_LightParam.color[count][2] = bestValue * b;
                }
            }
        }
        long* dst = (long*)packet.m_cur;
        long* src = (long*)&g_LightParam;
        int i = 24;
        while (i--)
            *dst++ = *src++;
        packet.m_cur += sizeof(SLightParam);
    } else {
        long* p = (long*)packet.m_cur;
        int i = 24;
        while (i--)
            *p++ = 0;
        packet.m_cur += sizeof(SLightParam);
    }
}

void CStaticMesh::Init(void* data, bool init) {
    m_mesh = (StaticMesh*)data;
    if (init)
        Init();
}

void CStaticMesh::Init() {
    int base;
    CMSHMatBin* prev2;
    MSHDisplayList* list;
    CMSHMatBin* mat;
    CMSHMatBin* prev;
    int j;
    CMSHMatBin* mat2;
    int i;
    int n;
    MSHChunk* chunk;
    MSHNode* node;
    int k;
    CMSHMatBin* bin;
    base = GAME_ADDR32(m_mesh);
    offsetPtr(m_mesh->materials, base);
    offsetPtr(m_mesh->alphaMaterials, base);
    offsetPtr(m_mesh->chunks, base);
    offsetPtr(m_mesh->nodes, base);
    offsetPtr(m_mesh->attachNodes, base);
    prev = 0;
    mat = m_mesh->materials;
    for (i = 0; i < m_mesh->materialCount; i++, mat = bin + 1) {
        bin = new (mat) CMSHMatBin(base);
        if (prev)
            prev->m_next = bin;
        bin->m_prev = prev;
        prev = bin;
    }
    mat2 = m_mesh->alphaMaterials;
    prev2 = 0;
    for (n = 0; n < m_mesh->alphaMaterialCount; n++, mat2++) {
        new (mat2) CMSHMatBin(base);
        if (prev2)
            prev2->m_next = mat2;
        mat2->m_prev = prev2;
        prev2 = mat2;
    }
    chunk = m_mesh->chunks;
    for (j = 0; j < m_mesh->chunkCount; j++, chunk++) {
        offsetPtr(chunk->node, base);
        offsetPtr(chunk->material, base);
        offsetPtr(*(GAME_PTR32(void)*)&chunk->list, base);
        list = (MSHDisplayList*)chunk->list;
        if (list) {
            offsetPtr(list->position, base);
            offsetPtr(list->color, base);
            offsetPtr(list->texcoord, base);
            offsetPtr(list->index, base);
            offsetPtr(list->commands, base);
            BuildDL(list);
            DCFlushRange(list->commands, 52);
        }
    }
    node = m_mesh->nodes;
    for (k = 0; k < m_mesh->nodeCount; k++, node++) {
        offsetPtr(node->first, base);
        offsetPtr(node->second, base);
        offsetPtr(node->chunk, base);
    }
    if (CMSHMatBin* first = m_mesh->materials) {
        CRenderBin* old = g_MshSimpleBin.m_children;
        g_MshSimpleBin.m_children = first;
        first[m_mesh->materialCount - 1].m_next = old;
    }
    if (CMSHMatBin* first = m_mesh->alphaMaterials) {
        CRenderBin* old = g_MshSimpleAlphaBin.m_children;
        g_MshSimpleAlphaBin.m_children = first;
        first[m_mesh->alphaMaterialCount - 1].m_next = old;
    }
}

CStaticMesh::CStaticMesh(StaticMesh* mesh, bool init) {
    m_mesh = mesh;
    m_lighting = 1;
    m_fogging = 1;
    if (init)
        Init();
}

CStaticMesh::~CStaticMesh() {
}

void CStaticMesh::InitClass(CRenderList* list, CScreen* screen) {
    static bool bReady = false;
    if (!bReady) {
        g_pScreen = screen;
        g_pRenderList = list;
        list->Register(g_MshSimpleBin);
        list->Register(g_MshSimpleAlphaBin);
        g_pLightVolume = 0;
        memset(&g_LightParam, 0, sizeof(g_LightParam));
    }
}

void CStaticMesh::SetLightVolume(BPDLightVolume* volume) {
    g_pLightVolume = volume;
    g_bCacheLightParam = false;
    if (volume)
        memset(&g_LightParam, 0, sizeof(g_LightParam));
}

/* not inlined into DrawNode (the original calls its weak copy; deferred inlining would) */
#pragma dont_inline on
__declspec(weak) MSHNode::MSHNode(const MSHNode& other)
    : chunk(other.chunk), chunkCount(other.chunkCount), first(other.first), second(other.second) {
    axis0 = other.axis0;
    axis1 = other.axis1;
    axis2 = other.axis2;
    center = other.center;
    flags = other.flags;
    word54 = other.word54;
    word58 = other.word58;
    word5c = other.word5c;
}
#pragma dont_inline reset

__declspec(weak) void CStaticMesh::DrawNode(MSHNode& node, unsigned long planes) {
    int j;
    int i;
    unsigned long clipped;
    CMSHMatBin* material;
    CMSHMatBin* m2;
    MSHChunk* item;
    MSHNode world = node;
    g_pModelToWorld->TransformVector(world.axis0, node.axis0);
    g_pModelToWorld->TransformVector(world.axis1, node.axis1);
    g_pModelToWorld->TransformVector(world.axis2, node.axis2);
    g_pModelToWorld->TransformPoint(world.center, node.center);
    if (IsOutside(world, planes, clipped))
        return;
    node.flags = 0;
    if (clipped & 0x3c1)
        node.flags |= 4;
    if (m_fogging)
        node.flags |= 8;
    if (m_lighting)
        node.flags |= 2;
    if (!m_lighting) {
        material = m_mesh->materials;
        for (i = 0; i < m_mesh->materialCount; i++) {
            material->m_flags |= 0x10;
            material++;
        }
        material = m_mesh->alphaMaterials;
        for (i = 0; i < m_mesh->alphaMaterialCount; i++) {
            material->m_flags |= 0x10;
            material++;
        }
    }
    item = node.chunk;
    if (item) {
        if (!g_config.m_noDraw) {
            for (j = 0; j < node.chunkCount; j++) {
                m2 = item->material;
                item->next = m2->m_chunks;
                m2->m_chunks = item;
                item++;
            }
        }
    } else {
        if (node.first)
            DrawNode(*node.first, clipped);
        if (node.second)
            DrawNode(*node.second, clipped);
    }
}

void CStaticMesh::Draw(CDrawContext& context, int) {
    if (g_config.m_noDraw)
        return;
    g_pContext = &context;
    g_bCacheLightParam = false;
    g_bAllowLighting = m_lighting;
    context.m_camera->GetPosition(g_CamPos);
    CVector3 local = context.m_modelToWorld->TransformToLocal(g_CamPos);
    g_CamPos.Set(local.x, local.y, local.z); // x, y and z only: g_CamPos's w is left alone
    g_NearPlane = context.m_camera->m_near;
    g_FarPlane = context.m_camera->m_far;
    g_pModelToWorld = context.m_modelToWorld;

    CMatrix modelToCamera;
    modelToCamera.Multiply(*g_pModelToWorld, *context.m_worldToCamera);
    g_WorldToCameraMatrix = modelToCamera;
    g_ActualWorldToCameraMatrix = *context.m_worldToCamera;
    g_ModelToClipMatrix.Multiply(modelToCamera, *context.m_cameraToClip);
    g_ClipToScreenMatrix.Multiply(*context.m_clipToNDC, *context.m_NDCToScreen);
    g_ModelToScreenMatrix.Multiply(g_ModelToClipMatrix, g_ClipToScreenMatrix);
    g_pFrustum = context.m_camera->m_frustum;
    g_pFog = context.m_fog;
    DrawNode(*m_mesh->nodes, 0x3ff);

    CMSHMatBin* bin = m_mesh->materials;
    g_CurrState = 1;
    for (int i = 0; i < m_mesh->materialCount; i++, bin++) {
        if (bin->m_chunks) {
            g_MshSimpleBin.m_used = 1;
            g_pRenderList->Render(*bin, 0);
        }
    }
    g_CurrState = 2;
    bin = m_mesh->alphaMaterials;
    for (int i = 0; i < m_mesh->alphaMaterialCount; i++, bin++) {
        if (bin->m_chunks) {
            g_MshSimpleAlphaBin.m_used = 1;
            g_pRenderList->Render(*bin, 0);
        }
    }
}

void CMshSimpleBin::Link(CDmaTag*, CDmaPacket&) {
}

bool CMshSimpleBin::IsUsed() {
    return m_used;
}

void CMshSimpleBin::Init() {
    m_used = false;
    CRenderBin::Init();
}

/* Out of line, inlined into the static initialiser; the copies were stripped (see the top). */
CMshSimpleBin::CMshSimpleBin(int priority) {
    m_priority = priority;
}

CMshSimpleBin::CMshSimpleBin() {
}

/* Out of line, inlined into CStaticMesh::Init; the copy was stripped (see the top). The material
   record's shape offset is rebased and, for a shape in the file, the texture (and palette) object
   is set up from it. */
CMSHMatBin::CMSHMatBin(int base) {
    offsetPtr(m_shape, base);
    if (m_shape) {
        Shape* shape = (Shape*)((char*)m_shape + m_shape->shapeOffset);
        if (((int)shape & 0x10) == 16) {
            unsigned char* palette = GetPalette(shape);
            m_hasTlut = palette != 0;
            switch (shape->format) {
            case 24:
            case 25: {
                int format = 9;
                if (shape->format == 24)
                    format = 8;
                GXInitTexObjCI(&m_texObj, shape->data, shape->width, shape->height, (GXCITexFmt)format, (GXTexWrapMode)IsWrapped(m_flags), (GXTexWrapMode)(bool)((m_flags >> 3) & 1), 0, 0);
                GXInitTlutObj(&m_tlutObj, palette + 16, (GXTlutFmt)2, *(short*)(palette + 4));
                break;
            }
            case 22:
            case 30: {
                int format = 6;
                if (shape->format == 30)
                    format = 14;
                unsigned int flags = m_flags;
                GXInitTexObj(&m_texObj, shape->data, shape->width, shape->height, (GXTexFmt)format, (GXTexWrapMode)IsWrapped(flags), (GXTexWrapMode)(bool)((flags >> 3) & 1), 0);
                break;
            }
            default:
                OSReport("Unknown shape type\n");
            }
        }
    }
}

int CMSHMatBin::Render(CDmaPacket& packet, void*) {
    while (m_chunks) {
        if (g_CurrState) {
            packet.Add(g_CurrState);
            g_CurrState = 0;
        }
        float matrix[3][4];
        g_WorldToCameraMatrix.GetGAMECUBEMatrix34(matrix);
        float (*dst)[4] = (float (*)[4])packet.m_cur;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 4; j++)
                dst[i][j] = matrix[i][j];
        packet.m_cur += sizeof(matrix);
        UpdateLightingParams(packet);
        packet.Add(m_chunks);
        MSHChunk* chunk = m_chunks;
        m_chunks = chunk->next;
        chunk->next = 0;
    }
    packet.Add(0);
    return 0;
}

void CMSHMatBin::Link(CDmaTag* tag, CDmaPacket&) {
    static int CurIndexType = 0;
    static GXLightObj light[3];
    int index = 0;
    CDmaTag* t = tag;
    while (t) {
        unsigned long next = t->m_data[0];
        while (next) {
            int command = next;
            if (command == 1 || command == 2) {
                GXClearVtxDesc();
                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
                GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
                GXSetNumChans(1);
                GXSetNumTexGens(1);
                GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
                GXSetColorUpdate(GX_TRUE);
                GXSetNumTevStages(1);
                GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                GXColor fogColor;
                fogColor.a = 255;
                fogColor.r = g_pFog->r;
                fogColor.g = g_pFog->g;
                fogColor.b = g_pFog->b;
                GXSetFog(g_GCFogType[g_pFog->type], g_pFog->start, g_pFog->end, g_NearPlane, g_FarPlane, fogColor);
                if (command == 1) {
                    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
                    GXSetZCompLoc(GX_FALSE);
                    GXSetAlphaCompare(GX_GREATER, 160, GX_AOP_AND, GX_ALWAYS, 0);
                } else {
                    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                    GXSetZCompLoc(GX_TRUE);
                    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
                }
                GXSetZMode(GX_TRUE, GX_LEQUAL, command == 1 ? GX_TRUE : GX_FALSE);
                index++;
                g_CurrMaterial = 0;
                CurIndexType = 0;
            }
            GXLoadPosMtxImm((float(*)[4])&t->m_data[index], GX_PNMTX0);
            MSHLightingView* lighting = (MSHLightingView*)&t->m_data[index + 12];
            if (!(m_flags & 0x10)) {
                int mask = 0;
                for (int i = 0; i < 3; i++) {
                    float red = lighting->m_color[i][0];
                    if (red != 0.0f || lighting->m_color[i][1] != 0.0f || lighting->m_color[i][2] != 0.0f) {
                        GXColor color;
                        CVector3 lightPos = lighting->GetLightPos(i);
                        color.r = (int)red;
                        color.g = (int)lighting->m_color[i][1];
                        color.b = (int)lighting->m_color[i][2];
                        color.a = 255;
                        CVector3 position;
                        position = lightPos;
                        GXInitLightColor(&light[i], color);
                        GXInitLightPos(&light[i], position.x, position.y, position.z);
                        GXLightID id = (GXLightID)(1 << i);
                        GXLoadLightObjImm(&light[i], id);
                        mask |= id;
                    }
                }
                GXColor ambient;
                ambient.a = 255;
                ambient.r = (int)lighting->m_ambient[0];
                ambient.g = (int)lighting->m_ambient[1];
                ambient.b = (int)lighting->m_ambient[2];
                GXSetChanAmbColor(GX_COLOR0A0, ambient);
                GXColor material = {172, 172, 172, 255};
                GXSetChanMatColor(GX_COLOR0A0, material);
                if (mask) {
                    GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_NONE);
                } else {
                    GXSetChanMatColor(GX_COLOR0A0, ambient);
                    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
                }
            } else {
                GXColor ambient = {255, 255, 255, 255};
                GXSetChanAmbColor(GX_COLOR0A0, ambient);
                GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
            }
            MSHChunk* chunk = *(MSHChunk**)&t->m_data[index + 36];
            CMSHMatBin* mat = chunk->material;
            MSHDisplayList* list = chunk->list;
            if (list) {
                if (mat->m_shape && mat != g_CurrMaterial) {
                    g_CurrMaterial = mat;
                    GXSetCullMode((GXCullMode)((mat->m_flags & 1) ^ 1));
                    if (mat->m_hasTlut)
                        GXLoadTlut(&mat->m_tlutObj, GX_TLUT0);
                    GXLoadTexObj(&mat->m_texObj, GX_TEXMAP0);
                }
                if (list->flags & 1) {
                    if (CurIndexType != 1) {
                        GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
                        CurIndexType = 1;
                    }
                } else if (CurIndexType != 2) {
                    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
                    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
                    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
                    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
                    CurIndexType = 2;
                }
                GXCallDisplayList(list->commands, list->count);
            }
            next = *(unsigned long*)&t->m_data[index + 37];
            index += 38;
        }
        t = t->m_next;
        index = 0;
    }
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    float matrix[3][4];
    g_ActualWorldToCameraMatrix.GetGAMECUBEMatrix34(matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
}

CStaticAnimMesh::~CStaticAnimMesh() {
}

void CStaticAnimMesh::Draw(CDrawContext& context, int frame) {
    m_mesh = m_data->m_meshes[frame];
    CStaticMesh::Draw(context, frame);
    m_mesh = m_data->m_meshes[0];
}

void CStaticAnimMesh::Init(void* data, bool relocate) {
    m_data = (SAnimMeshData*)data;
    if (relocate) {
        Relocate((int)m_data);
        m_mesh = m_data->m_meshes[0];
    } else {
        m_mesh = m_data->m_meshes[0];
    }
}

int CStaticAnimMesh::numFrames() const {
    return m_data->m_count;
}

int CStaticAnimMesh::ticksPerFrame() const {
    return m_data->m_ticksPerFrame;
}

/* Defined last: the original's offsetPtr<StaticMesh*> and <StaticMesh> copies come first in the
   file's template block, which deferred instantiation fills from the last use back. */
inline void CStaticAnimMesh::Relocate(int base) {
    offsetPtr(m_data->m_meshes, base);
    for (int i = 0; i < m_data->m_count; i++) {
        offsetPtr(m_data->m_meshes[i], base);
        m_mesh = m_data->m_meshes[i];
        CStaticMesh::Init();
    }
}
