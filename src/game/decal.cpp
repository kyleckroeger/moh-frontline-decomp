// CBulletDecalManager and CBulletDecalTextureBin: bullet decals on the world's surfaces. The manager is a
// scene node and a render bin with 13 texture bins; 512 decals are recycled.
//
// Init__NotTheVirtualOne gives the decals their texture coordinates and a white colour, keeps the level's
// decal resource (type 20) and warns when it lists more or fewer than the 13 bins, loads each bin's shape
// file (the first entry's when the resource is short), sets its texture, links the bin under the manager's
// render bin and converts the bin's angle from degrees, then adds the manager to the scene with render
// priority 6 and registers the global manager's render bin. Reset empties every bin. AddBulletDecal recycles
// the oldest decal past 512 and links the new one into the bin of the surface's type;
// InitBulletDecalFromCollision builds a frame on the contact normal (flipped when asked) with a random spin
// about it and transforms the corners of a randomly scaled quad, 0.005 above the surface, into the world.
// The manager's Draw renders each bin holding decals through the render list, its Link sets the GX state the
// bins share (position, colour and texture coordinates in direct format, alpha and depth compare after
// texturing, one textured stage modulated by the vertex colour, alpha blending, no culling), and a bin's Link
// loads its texture and draws its decals as quads without depth update.
//
// The classes, functions and globals are named by the symbols; the members, the resource layout and the
// inline helpers (AddChild, SetXYZ, SendVertex, InitDecalList) are inferred. The render bin is a private base
// of the manager: its type record's base list marks the render-bin bases with the non-public flag
// (0x80000000). In Init__NotTheVirtualOne the copy into m_resource is made inside the first test, and the
// bin's angle index is written '(unsigned int)(i * 6) + 5' and the name index '(unsigned int)(i * 6 + 1)':
// these spellings give the original's registers and its two offset induction variables.
//
// This is the whole of decal.cpp, from the last function to the first: the original was compiled with
// deferred inlining, which emits functions in reverse source order.
#include <dolphin/gx.h>
#include "game/LevelFileContents.h"
class CDmaTag;
class CDmaPacket;
class CBullet;
class CCollision;
class CDrawContext;
class CLight;
class CMatrix;
class CVector3;

#include "game/ISceneNode.h"

#include "game/CUcodeRenderBin.h"

inline void CRenderBinData::AddChild(CRenderBin* child) {
    CRenderBin* first = m_children;
    if (first) {
        child->m_next = first->m_next;
        if (first->m_next)
            first->m_next->m_prev = child;
        child->m_prev = first;
        first->m_next = child;
    } else {
        m_children = child;
    }
}

#include "game/CRenderList.h"

class CScreen;
struct ShapeFile;

void DebugMsg(const char*, ...);
void* TLT_LoadFileFromLevelBigFile(const char*, int*);

#include "game/CTexture.h"

#include "game/CScene.h"

extern CScene g_scene;

#include "game/BulletDecal.h"

#include "game/CMatrix.h"

#include "game/CBulletDecalTextureBin.h"
#include "game/CCollision.h"
#include "game/CSurfaceType.h"
#include "game/CVector3.h"
#include "game/SClsnContact.h"

#undef fabs
inline double fabs(double x) { return __fabs(x); }

float MathFunRandomReal(float, float);
float MathFunRandomRealSigned(float, float);

/* inferred: a collision triangle's surface type */
struct SurfaceInfo {
    unsigned char unknown00[12];
    short m_type : 11;
    short unknown0c : 5;
};

/* inferred: writes one vertex to the pipe */
inline void SendVertex(const SDecalVertex& v) {
    GXPosition3f32(v.x, v.y, v.z);
    GXColor4u8(v.color.r, v.color.g, v.color.b, v.color.a);
    GXTexCoord2f32(v.u, v.v);
}

inline void SetXYZ(SDecalVertex& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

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

#include "game/DwiHashMap.h"

static BulletDecal g_DecalList[512];
static CMatrix g_Ident(true);
static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static CDrawContext* g_pContext;

CBulletDecalTextureBin::CBulletDecalTextureBin() {
    m_decals = 0;
}

CBulletDecalTextureBin::~CBulletDecalTextureBin() {
}

CBulletDecalManager::CBulletDecalManager() {
}

CBulletDecalManager::~CBulletDecalManager() {
}

void CBulletDecalManager::InitClass(CRenderList* list, CScreen* screen) {
    g_pRenderList = list;
    g_pScreen = screen;
}

static inline void InitDecalList() {
    int i;
    for (i = 0; i < 512; i++) {
        BulletDecal& d = g_DecalList[i];
        d.m_vertices[0].u = 0.0f;
        d.m_vertices[0].v = 0.0f;
        d.m_vertices[0].color.Set(255, 255, 255, 255);
        d.m_vertices[1].u = 1.0f;
        d.m_vertices[1].v = 0.0f;
        d.m_vertices[1].color.Set(255, 255, 255, 255);
        d.m_vertices[2].u = 1.0f;
        d.m_vertices[2].v = 1.0f;
        d.m_vertices[2].color.Set(255, 255, 255, 255);
        d.m_vertices[3].u = 0.0f;
        d.m_vertices[3].v = 1.0f;
        d.m_vertices[3].color.Set(255, 255, 255, 255);
    }
}

void CBulletDecalManager::Init__NotTheVirtualOne() {
    LevelFileContentsStruct_* resource;
    int i;

    m_decals = g_DecalList;
    InitDecalList();
    resource = TLT_FindNextResourceByType((TLTResourceID)20, 0);
    if (TLT_RESOURCE_DATA(TLTDecalResource, (m_resource = resource))->count.value > 13) {
        DebugMsg("WARNING:  WARNING:  WARNING:  WARNING:  WARNING:  WARNING:  \n");
        DebugMsg("WARNING:  The engine is only aware of %d number of decals while\n", 13);
        DebugMsg("decal.crp is specifying %d.  That's wasting memory\n", TLT_RESOURCE_DATA(TLTDecalResource, resource)->count.value);
    } else if (TLT_RESOURCE_DATA(TLTDecalResource, resource)->count.value < 13) {
        DebugMsg("WARNING:  WARNING:  WARNING:  WARNING:  WARNING:  WARNING:  \n");
        DebugMsg("WARNING:  The engine is aware of %d number of decals while\n", 13);
        DebugMsg("decal.crp is specifying %d.\n", TLT_RESOURCE_DATA(TLTDecalResource, resource)->count.value);
        DebugMsg("Either specify more in decal.crp or reduce the engine number\n");
    }
    for (i = 0; i < 13; i++) {
        int size;
        const char* name;
        if (i < TLT_RESOURCE_DATA(TLTDecalResource, resource)->count.value)
            name = TLT_RESOURCE_DATA(TLTStringPair, resource)[(unsigned int)(i * 6 + 1)].value;
        else
            name = TLT_RESOURCE_DATA(TLTStringPair, resource)[1].value;
        m_bins[i].Init((ShapeFile*)TLT_LoadFileFromLevelBigFile(name, &size));
        AddChild(&m_bins[i]);
        TLT_RESOURCE_DATA(TLTDecalResource, resource)->params[(unsigned int)(i * 6) + 5].value *= 3.14159265f / 180.0;
    }
    m_active = 0;
    g_scene.Add(*this);
    m_priority = 6;
    g_pRenderList->Register(g_BulletDecalManager);
}

void CBulletDecalManager::Reset() {
    m_sceneNext = 0;
    m_scenePrev = 0;
    g_scene.Add(*this);
    m_active = 0;
    for (CBulletDecalTextureBin* bin = (CBulletDecalTextureBin*)m_children; bin; bin = (CBulletDecalTextureBin*)bin->m_next) {
        bin->m_decals = 0;
        bin->m_count = 0;
    }
}

void CBulletDecalManager::AddBulletDecal(const CCollision& collision, bool flag) {
    SClsnContact* contact = collision.m_contacts;
    if (contact) {
        BulletDecal* decal;
        if (m_active >= 512) {
            decal = &m_decals[m_active & 511];
            CBulletDecalTextureBin& bin = m_bins[decal->m_bin];
            decal = &m_decals[m_active & 511];
            bin.m_count--;
            BulletDecal* d = bin.m_decals;
            if (decal == d) {
                bin.m_decals = 0;
            } else {
                for (; d;) {
                    BulletDecal* next = d->m_next;
                    if (next == decal) {
                        d->m_next = next->m_next;
                        break;
                    }
                    d = next;
                }
            }
        } else {
            decal = &m_decals[m_active];
        }
        m_active++;
        InitBulletDecalFromCollision(decal, contact, flag);
        int index = CSurfaceType::GetDecalIndex(((SurfaceInfo*)contact->m_tri)->m_type);
        decal->m_next = m_bins[index].m_decals;
        m_bins[index].m_decals = decal;
        m_bins[index].m_count++;
    }
}

void CBulletDecalManager::InitBulletDecalFromCollision(BulletDecal* decal, const SClsnContact* contact, bool flag) {
    decal->m_bin = CSurfaceType::GetDecalIndex(((SurfaceInfo*)contact->m_tri)->m_type);
    CVector3 normal = contact->m_normal;
    int first = decal->m_bin * 6;
    float width = TLT_RESOURCE_DATA(TLTDecalResource, m_resource)->params[first + 1].value;
    float height = TLT_RESOURCE_DATA(TLTDecalResource, m_resource)->params[first + 2].value;
    float minScale = TLT_RESOURCE_DATA(TLTDecalResource, m_resource)->params[first + 3].value;
    float maxScale = TLT_RESOURCE_DATA(TLTDecalResource, m_resource)->params[first + 4].value;
    float angle = TLT_RESOURCE_DATA(TLTDecalResource, m_resource)->params[first + 5].value;
    if (flag)
        normal *= -1.0f;
    CVector3 right;
    CVector3 front;
    CVector3 p;
    CVector3 out;
    if (fabs(normal.d.v[2]) < fabs(normal.d.v[0])) {
        front.Cross(normal, CVector3(0.0f, 0.0f, -1.0f));
        right.Cross(front, normal);
    } else {
        front.Cross(normal, CVector3(-1.0f, 0.0f, 0.0f));
        right.Cross(front, normal);
    }
    CMatrix matrix;
    CMatrix rotation;
    matrix.SetRight(right);
    matrix.SetFront(front);
    matrix.SetUp(normal);
    matrix.SetPos(contact->m_position);
    rotation.BuildRotZ(MathFunRandomRealSigned(-angle, angle));
    matrix.Multiply(rotation, matrix);
    float scale = MathFunRandomReal(minScale, maxScale);
    float x = width * scale;
    float y = height * scale;
    SDecalVertex* v = decal->m_vertices;
    v[0].x = -x;
    v[0].y = y;
    v[0].z = 0.005f;
    v[1].x = x;
    v[1].y = y;
    v[1].z = 0.005f;
    v[2].x = x;
    v[2].y = -y;
    v[2].z = 0.005f;
    v[3].x = -x;
    v[3].y = -y;
    v[3].z = 0.005f;
    p.d.v[0] = v[0].x;
    p.d.v[1] = v[0].y;
    p.d.v[2] = v[0].z;
    matrix.TransformPoint(out, p);
    SetXYZ(v[0], out.d.v[0], out.d.v[1], out.d.v[2]);
    p.d.v[0] = v[1].x;
    p.d.v[1] = v[1].y;
    p.d.v[2] = v[1].z;
    matrix.TransformPoint(out, p);
    SetXYZ(v[1], out.d.v[0], out.d.v[1], out.d.v[2]);
    p.d.v[0] = v[2].x;
    p.d.v[1] = v[2].y;
    p.d.v[2] = v[2].z;
    matrix.TransformPoint(out, p);
    SetXYZ(v[2], out.d.v[0], out.d.v[1], out.d.v[2]);
    p.d.v[0] = v[3].x;
    p.d.v[1] = v[3].y;
    p.d.v[2] = v[3].z;
    matrix.TransformPoint(out, p);
    SetXYZ(v[3], out.d.v[0], out.d.v[1], out.d.v[2]);
}

bool CBulletDecalManager::IsVisible(CDrawContext&) const {
    return 1;
}

bool CBulletDecalManager::IsDrawEnabled() const {
    return 1;
}

bool CBulletDecalManager::IsUsed() {
    return m_active > 0;
}

void CBulletDecalManager::Draw(CDrawContext& context) {
    g_pContext = &context;
    for (int i = 0; i < 13; i++) {
        if (m_bins[i].m_count > 0)
            g_pRenderList->Render(m_bins[i], 0);
    }
}

int CBulletDecalTextureBin::Render(CDmaPacket&, void*) {
    return 0;
}

void CBulletDecalTextureBin::Link(CDmaTag*, CDmaPacket& packet) {
    m_texture.Load(packet, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    BulletDecal* decal = m_decals;
    int count = 0;
    for (BulletDecal* d = decal; d; d = d->m_next)
        count++;
    GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
    for (; decal; decal = decal->m_next) {
        SendVertex(decal->m_vertices[0]);
        SendVertex(decal->m_vertices[1]);
        SendVertex(decal->m_vertices[2]);
        SendVertex(decal->m_vertices[3]);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

bool CBulletDecalTextureBin::IsUsed() {
    return m_decals != 0;
}

void CBulletDecalManager::Link(CDmaTag*, CDmaPacket&) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_GEQUAL, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 60, GX_FALSE, 125);
    GXSetNumTevStages(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}
