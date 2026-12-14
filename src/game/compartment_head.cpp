// compartment.cpp, first part (0x80073ac0-0x80075024): the render bins of a compartment (CCPTMatBin, which draws the
// queued portal-tree nodes of one material with their lights, fog and vertex descriptors; the shadow, clean-up and
// simple bins), CCompartment::DrawNodeShadows (queues the nodes a character shadow's box touches) and
// CCompartment::Draw (sets up the matrices, frustum, fog and planes, walks the node tree and renders the material bins
// that got nodes). DrawNode follows in compartment_draw.cpp, the rest of the file in its other units.
// The functions are in reverse order of their addresses (the file was compiled with deferred inlining).
// The file's statics are declared here as in compartment.cpp, which places them: the code reaches them from the
// block's base. The constructors of CCPTMatBin and CCptShadowBin are out of line because the weak destructors of their
// bases follow Render in the original; the linker removed the constructors themselves.
// Named by the symbols: the classes, their members and the file's globals. Inferred: member names and layouts, the fog
// and configuration views.
#include <dolphin/os.h>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>

extern "C" void MEM_free(void*);
extern "C" void DCFlushRange(void*, unsigned long);

#include "game/PlacementNew.h"
#include "game/GamePtr32.h"
#include "game/DwiContainers.h"
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/ShapeFile.h"
#include "game/CRenderBin.h"
#include "game/CUcodeRenderBin.h"
#include "game/CRenderList.h"
#include "game/ISceneNode.h"
#include "game/CCDBObject.h"
#include "game/CPTFile.h"
#include "game/CDBFile.h"
#include "game/CTextureSwapCache.h"
#include "game/CLightPool.h"
#include "game/CCompartment.h"
#include "game/LevelFileContents.h"
#include "game/CSurfaceType.h"
#include "game/CDmaPacket.h"
#include "game/CDmaTag.h"

inline bool CRenderBin::IsUsed() { return m_firstTag != 0; }

class CDB;
class CLight;
class CScreen;
class CVolSphere;

void* TLT_LoadFileFromLevelBigFile(const char*, int*);
template <class T> void offsetPtr(T*&, int);

/* Inferred: a queued node and its link at +4. */
struct SPTNode {
    unsigned char unknown00[4];
    SPTNode* m_next;
};

class CPTMaterial : public CRenderBin {
public:
    CPTMaterial() {}
    virtual ~CPTMaterial() {}
};

class CCPTMatBin : public CPTMaterial {
public:
    CCPTMatBin(int base);
    virtual ~CCPTMatBin() {}
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);
    void Load(int base);

    unsigned char unknown20[8];
    unsigned char m_texture[0x20]; // +0x28
    unsigned char m_tlut[0xc];     // +0x48
    int m_hasPalette;              // +0x54
    unsigned char unknown58[8];
    ShapeFile* m_shape;            // +0x60
    int m_flags;                   // +0x64: 8 wraps the texture, 2 redirects to a global bin
    SPTNode* m_nodes;              // +0x68: the queued draw nodes
    CCPTMatBin* m_global;          // +0x6c: an index, until it's fixed up
};

class CCptShadowCleanUpBin : public CRenderBin {
public:
    CCptShadowCleanUpBin() {}
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual ~CCptShadowCleanUpBin() {}
    virtual bool IsUsed();
};

class CCptShadowBin : public CUcodeRenderBin {
public:
    CCptShadowBin(CRenderBin* cleanUp);
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual ~CCptShadowBin() {}
    virtual int Render(CDmaPacket&, void*);

    CTexture* m_texture;  // +0x20: the shadow texture (SetShadowTexture)
};

class CCptSimpleBin : public CUcodeRenderBin {
public:
    CCptSimpleBin(int priority) : m_used(false) { m_priority = priority; }
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual ~CCptSimpleBin() {}
    virtual void Init();
    virtual bool IsUsed();

    bool m_used;
};

/* Inferred: the texture cache's three words. */
struct CTextureCache {
    CTextureCache() { m_second = 0; m_first = 0; m_third = 0; }
    int m_first;
    int m_second;
    int m_third;
};

/* Pointer variables in .sdata holding the scratch area's bounds (as in scene.cpp). */
extern void* SPR_BEGIN;
extern void* SPR_END;
class CSPRStack {
public:
    CSPRStack() : m_begin((char*)SPR_BEGIN), m_end((char*)SPR_END), m_top((char*)SPR_BEGIN) {}
    ~CSPRStack() {}
    char* Alloc(int size) {
        char* p = m_top;
        m_top += size;
        return p;
    }
    char* m_begin;
    char* m_end;
    char* m_top;
};

extern CRenderList* g_pRenderList;
extern CScreen* g_pScreen;
extern int g_SharedCompartmentSize;

/* Inferred: the fog colour, range and type. */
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

/* Inferred: the configuration flags that turn world drawing and character shadows off (g_config is 0x14 bytes). */
struct ConfigView {
    unsigned char m_noDraw;
    unsigned char m_noWorldDraw;
    bool m_noShadows;
    unsigned char unknown03[17];
};
extern ConfigView g_config;
extern CCPTMatBin* g_CurrMaterial;
extern int g_CurrState;

static GXFogType g_GCFogType[4] = {GX_FOG_NONE, GX_FOG_LIN, GX_FOG_EXP, GX_FOG_EXP2};

static CMatrix g_ModelToScreenMatrix;
static CMatrix g_ModelToClipMatrix;
static CMatrix g_ClipToScreenMatrix;
static float g_WorldToCameraGCMatrix[3][4];
static CVector3 g_CamPos;
static CCompartment g_GlobalCpt;
static CCptSimpleBin g_CptSimpleBin(2);
static CCptSimpleBin g_CptSimpleAlphaBin(4);
extern CCptShadowCleanUpBin g_CptShadowCleanUpBin;
static CCptShadowBin g_CptShadowBin(&g_CptShadowCleanUpBin);
static CCptShadowCleanUpBin g_CptShadowCleanUpBin;
static CTextureSwapCache g_TextureSwapCache;
static CTextureCache g_TextureCache;
static CLightPool g_LightPool;
static CSPRStack g_SPRStack;

inline IVolume* IVolume::Create() const { return 0; }

// The functions follow in reverse image order (deferred inlining emits them in reverse).

#include <math.h>
#include "game/CLight.h"
#include "game/CPlane.h"
extern bool g_bCPTFogDisabled;
extern bool g_bCPTForceClipped;
extern bool g_bCPTDisableLighting;
extern CPlane* g_pFrustum;
#include "game/CDrawContext.h"
#include "game/CCamera.h"
#include "game/SProfileBin.h"
extern float g_NearClip;
extern FogView* g_pFog;
extern float g_NearPlane;
extern float g_FarPlane;
extern float g_MipMapBias;
extern bool g_bDisableMipMapBias;
extern bool g_bMipMapScale;
extern int g_TexturesCached;
extern bool g_bShadowSet;
extern CCharacterShadow* g_pCurrentShadow;

void CCompartment::Draw(CDrawContext& context) {
    context.m_camera->GetPosition(g_CamPos);
    g_NearClip = context.m_camera->m_near;
    context.m_worldToCamera->GetGAMECUBEMatrix34(g_WorldToCameraGCMatrix);
    g_ModelToClipMatrix.Multiply(*context.m_worldToCamera, *context.m_cameraToClip);
    g_ClipToScreenMatrix.Multiply(*context.m_clipToNDC, *context.m_NDCToScreen);
    g_ModelToScreenMatrix.Multiply(g_ModelToClipMatrix, g_ClipToScreenMatrix);
    g_pFrustum = context.m_camera->m_planes;
    g_pFog = (FogView*)context.m_fog;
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
        DrawNode(*m_header->m_nodes, 0x3ff, *context.m_lights);
        g_ProfileBins[14].m_time += OSGetTick();
        g_ProfileBins[14].m_count++;
        CCPTMatBin* bin;
        unsigned int tick = OSGetTick();
        g_CurrState = 1;
        g_ProfileBins[15].m_time -= tick;
        bin = m_header->m_simple;
        for (int i = 0; i < m_header->m_numSimple; i++, bin++) {
            if (bin->m_nodes) {
                g_CptSimpleBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 2;
        bin = m_header->m_alpha;
        for (int i = 0; i < m_header->m_numAlpha; i++, bin++) {
            if (bin->m_nodes) {
                g_CptSimpleAlphaBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 1;
        bin = g_GlobalCpt.m_header->m_simple;
        for (int i = 0; i < g_GlobalCpt.m_header->m_numSimple; i++, bin++) {
            if (bin->m_nodes) {
                g_CptSimpleBin.m_used = 1;
                g_pRenderList->Render(*bin, 0);
            }
        }
        g_CurrState = 2;
        bin = g_GlobalCpt.m_header->m_alpha;
        for (int i = 0; i < g_GlobalCpt.m_header->m_numAlpha; i++, bin++) {
            if (bin->m_nodes) {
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

void CCompartment::DrawShadows(CDrawContext& context) {
    if (!g_config.m_noShadows) {
        dwi::fast_vec<CCharacterShadow*>* shadows = context.m_shadows;
        for (CCharacterShadow** it = shadows->m_data; it != shadows->m_data + shadows->m_size; it++) {
            g_bShadowSet = false;
            g_pCurrentShadow = *it;
            DrawNodeShadows(*m_header->m_nodes, **it);
        }
    }
}

void CCompartment::SetShadowTexture(CTexture& texture) {
    g_CptShadowBin.m_texture = &texture;
}

bool CCompartment::IsDrawEnabled() const {
    return m_drawEnabled;
}

bool CCompartment::IsVisible(CDrawContext&) const {
    return true;
}

#include "game/CCollision.h"
#include "game/CVolBox.h"
#include "game/CCharacterShadow.h"
extern CCptShadowBin g_CptShadowBin;
static inline bool IntersectNode(CPTNode& node, CCharacterShadow* shadow) {
    CVolBox box;
    box.SetBasis(node.right, node.forward, node.up);
    box.SetCenter(node.center);
    box.SetWidth(2.0f * node.right.d.v[3]);
    box.SetDepth(2.0f * node.forward.d.v[3]);
    box.SetHeight(2.0f * node.up.d.v[3]);
    const CVolBox& other = shadow->GetBox(); /* read before the collision is built */
    CCollision collision;
    if (box.TestCollision(other, collision, false) == 1)
        return false;
    return true;
}

void CCompartment::DrawNodeShadows(CPTNode& node, CCharacterShadow& shadow) {
    if (node.m_visible && IntersectNode(node, &shadow)) {
        if (node.m_chunks)
            g_pRenderList->Render(g_CptShadowBin, &node);
        if (node.m_children[0])
            DrawNodeShadows(*node.m_children[0], shadow);
        if (node.m_children[1])
            DrawNodeShadows(*node.m_children[1], shadow);
    }
}

void CCptSimpleBin::Link(CDmaTag*, CDmaPacket&) {
}

bool CCptSimpleBin::IsUsed() {
    return m_used;
}

void CCptSimpleBin::Init() {
    if (m_priority == 2)
        g_LightPool.Reset();
    m_used = false;
    CRenderBin::Init();
}

CCptShadowBin::CCptShadowBin(CRenderBin* cleanUp) : m_texture(0) {
    m_children = cleanUp;
    m_priority = 5;
}

int CCptShadowBin::Render(CDmaPacket&, void*) {
    return 0;
}

void CCptShadowBin::Link(CDmaTag*, CDmaPacket&) {
}

void CCptShadowCleanUpBin::Link(CDmaTag*, CDmaPacket&) {
}

bool CCptShadowCleanUpBin::IsUsed() {
    return g_CptShadowBin.IsUsed();
}


CCPTMatBin::CCPTMatBin(int base) {
    Load(base);
}

int CCPTMatBin::Render(CDmaPacket& packet, void*) {
    while (m_nodes) {
        if (g_CurrState) {
            packet.Add(g_CurrState);
            g_CurrState = 0;
        }
        packet.Add(m_nodes);
        SPTNode* node = m_nodes;
        m_nodes = node->m_next;
        node->m_next = 0;
    }
    packet.Add(0);
    return 0;
}

void CCPTMatBin::Link(CDmaTag* tag, CDmaPacket&) {
    int index = 0;
    CDmaTag* t = tag;
    while (t) {
        unsigned long next = ((unsigned long*)t->m_data)[0];
        index++;
        while (next) {
            int command = next;
            if (command == 1 || command == 2) {
                GXLoadPosMtxImm(g_WorldToCameraGCMatrix, GX_PNMTX0);
                GXClearVtxDesc();
                GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
                GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
                GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
                GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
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
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
                } else {
                    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
                    GXSetZCompLoc(GX_TRUE);
                    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
                }
                g_CurrMaterial = 0;
                next = ((unsigned long*)t->m_data)[index++];
            }
            CPTChunk* node = (CPTChunk*)next;
            int i = 0;
            int mask = 0;
            for (CLightPoolEntry* l = ((CPTNode*)node->m_node)->m_lights; l; l = l->m_link) {
                CLight* light = l->m_light;
                GXColor color;
                color.r = (u8)light->m_color[0];
                color.g = (u8)light->m_color[1];
                color.b = (u8)light->m_color[2];
                color.a = (u8)light->m_color[3];
                GXInitLightColor(&light->m_light, color);
                CVector3 position;
                light->GetPosition(position);
                CVector3 eye;
                PSMTXMultVec(g_WorldToCameraGCMatrix, (Vec*)&position, (Vec*)&eye);
                GXLoadNrmMtxImm(g_WorldToCameraGCMatrix, i * 3);
                GXInitLightPos(&light->m_light, eye.d.v[0], eye.d.v[1], eye.d.v[2]);
                GXInitLightDistAttn(&light->m_light, 0.5f * light->m_range, 0.4f, GX_DA_STEEP);
                GXLightID id = (GXLightID)(1 << i);
                GXLoadLightObjImm(&light->m_light, id);
                mask |= id;
                i++;
            }
            GXColor ambient = {128, 128, 128, 255};
            GXSetChanAmbColor(GX_COLOR0A0, ambient);
            GXColor material = {255, 255, 255, 255};
            GXSetChanMatColor(GX_COLOR0A0, material);
            if (mask) {
                GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_VTX, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_SPOT);
            } else {
                GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
            }
            CPTDisplayList* list = node->m_list;
            CCPTMatBin* mat = node->m_bin;
            if (list) {
                if (mat != g_CurrMaterial) {
                    g_CurrMaterial = mat;
                    if (mat->m_shape) {
                        GXSetNumTexGens(1);
                        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
                        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                        GXSetCullMode((GXCullMode)((mat->m_flags & 1) ^ 1));
                        if (mat->m_hasPalette)
                            GXLoadTlut((GXTlutObj*)mat->m_tlut, GX_TLUT0);
                        GXLoadTexObj((GXTexObj*)mat->m_texture, GX_TEXMAP0);
                    } else {
                        GXSetNumTexGens(0);
                        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
                        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
                        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_DIVIDE_2, GX_TRUE, GX_TEVPREV);
                    }
                }
                static int prevVertFormat = 0;
                int format = list->m_flags & 1;
                if (format != prevVertFormat) {
                    if (format != 1) {
                        GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
                        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
                    } else {
                        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
                        GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
                        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
                        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
                    }
                    prevVertFormat = format;
                }
                GXCallDisplayList(list->m_commands, list->m_count);
            }
            Mtx identity;
            PSMTXIdentity(identity);
            for (int j = 0; j < i * 3; j += 3)
                GXLoadNrmMtxImm(identity, j);
            next = ((unsigned long*)t->m_data)[index++];
        }
        t = t->m_next;
        index = 0;
    }
}

CTextureSwapCache::~CTextureSwapCache() {
}
