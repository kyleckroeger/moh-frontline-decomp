// dmesh.cpp, the whole file (0x800f5860..0x800f6db8): CDMesh, the skinned mesh, and the render bins that draw it. The
// file is compiled with -inline auto,deferred and RTTI: functions are emitted in reverse source order, so the source
// runs from the end of the image to its start.
//
// CDMesh::Init relocates a loaded mesh's offsets, constructs its part bins in place and links them into the world or
// weapon mesh bin. BindTextures looks each material up in a texture pack, BindSkeleton maps the mesh's joints to the
// skeleton's. Draw queues the object's listed parts, through a remap bin when a part's texture is replaced per object;
// CPartBin::Render copies the render record into the packet and CPartBin::Link draws every record that was queued.
//
// The classes, functions and globals are named by the symbols, CRenderBinData and the bin hierarchy by the RTTI
// records. Members, views and the bin constructors' parameters are inferred. Each class's first declared virtual that
// is not inline decides when its table is emitted: CPartBin declares Init before Render, which gives the original's
// order of the tables, type names and weak destructors.
#include <string.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/mtx.h>
#include "game/CMatrix.h"
#include "game/CharSkel.h"
#include "game/CDmaPacket.h"
#include "game/CDmaTag.h"
#include "game/CRenderBin.h"
#include "game/CUcodeRenderBin.h"
#include "game/CRenderList.h"
#include "game/CTexture.h"
#include "game/CTexturePack.h"
#include "game/CDrawContext.h"
#include "game/CCamera.h"
#include "game/CScreen.h"
#include "game/CDMesh.h"
#include "game/DMRender.h"
#include "game/PlacementNew.h"

extern "C" void PPCSync(void);
extern "C" int stricmp(const char*, const char*);
int CharSkelGetJointByName(CharSkel_t*, char*);
void DebugMsg(const char*, ...);
extern bool g_bInMultiplayerMode;

/* Inferred: a DMRenderObject_T from viewProj (+0x40) on, as CPartBin::Link reads it through one pointer. */
struct DMeshLightingView {
    CMatrix m_viewProj;
    CMatrix m_localToCamera;
    float (*m_matrices)[3][4];
    unsigned char unknown84[20];
    CVector3 m_lightPos[3];
    float m_lightColor[3][4];
    float m_ambient[3];
    float m_alpha;

    const CVector3& GetLightPos(int i) const { return m_lightPos[i]; }
};

/* Inferred: what CPartBin::Render puts in the packet for each drawn part. */
struct DMeshPacketView {
    DMRenderObject_T object;
    float projection[4][4];
};

/* Inferred: the CFog members the bins use. */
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

extern CScreenFieldMode g_screen;

/* As in compartment.cpp: the class has no key function in the original, so this file compiles its table too. */
inline bool CRenderBin::IsUsed() {
    return m_firstTag != 0;
}

class CDMRenderBin : public CUcodeRenderBin {
public:
    CDMRenderBin(int priority) {
        m_priority = priority;
        m_used = false;
    }
    virtual ~CDMRenderBin() {}
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual bool IsUsed();

    bool m_used;
};

class CFinishPartBin : public CRenderBin {
public:
    CFinishPartBin() {}
    virtual ~CFinishPartBin() {}
};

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
    void* m_unknown34;
};

class CRemapBin : public CRenderBin {
public:
    CRemapBin() {}
    virtual ~CRemapBin() {}
    virtual int Render(CDmaPacket&, void*);
    virtual void Link(CDmaTag*, CDmaPacket&);

    CPartBin* m_bin;
    unsigned long m_remapData;
};

/* the joint record a skeleton joint's relocated offset points to */
struct CharJointView {
    unsigned char unknown00[4];
    GAME_PTR32(unsigned char) data;
};

static GXFogType g_GCFogType[] = {GX_FOG_NONE, GX_FOG_LIN, GX_FOG_EXP, GX_FOG_EXP2};
static bool _finish_draw = true;
static bool _finish_draw_weapon = true;
static CRenderList* _renderList;
// The world meshes' bin and the weapon meshes'; priority 8 also tells CDMRenderBin::Link which of them it is.
static CDMRenderBin _DMRenderBin(3);
static CDMRenderBin _DMRenderBinWeapon(8);
static CFinishPartBin _finish_bin;
static CFinishPartBin _finish_bin_weapon;
static CRemapBin _remap_pool[32];
static int _remap_next;
static FogView* g_pFog;
static float g_NearPlane;
static float g_FarPlane;
static CMatrix g_PerspectiveMatrix;

void CDMesh::InitClass(CRenderList* list) {
    _renderList = list;
    _renderList->Register(_DMRenderBin);
    _renderList->Register(_DMRenderBinWeapon);
    _DMRenderBin.m_children = &_finish_bin;
    _DMRenderBinWeapon.m_children = &_finish_bin_weapon;
    _remap_next = 0;
}

void CDMesh::Init(bool weapon) {
    CPartBin* previous = 0;
    m_flags |= weapon ? 0x10 : 0;
    if (!(m_flags & 1)) {
        if (m_refs)
            m_refs = GAME_FROM_ADDR32(unsigned char, GAME_ADDR32(m_refs) + GAME_ADDR32(this));
        if (m_parts)
            m_parts = GAME_FROM_ADDR32(CPartBin, GAME_ADDR32(m_parts) + GAME_ADDR32(this));
        if (m_textureNames)
            m_textureNames = GAME_FROM_ADDR32(char, GAME_ADDR32(m_textureNames) + GAME_ADDR32(this));
        if (m_nodes)
            m_nodes = GAME_FROM_ADDR32(DMNodeView, GAME_ADDR32(m_nodes) + GAME_ADDR32(this));
        if (m_variants)
            m_variants = GAME_FROM_ADDR32(DMNodeView, GAME_ADDR32(m_variants) + GAME_ADDR32(this));
        if (m_partIndices)
            m_partIndices = GAME_FROM_ADDR32(unsigned short, GAME_ADDR32(m_partIndices) + GAME_ADDR32(this));
        if (m_jointNames)
            m_jointNames = GAME_FROM_ADDR32(char, GAME_ADDR32(m_jointNames) + GAME_ADDR32(this));
        if (m_jointPositions)
            m_jointPositions = GAME_FROM_ADDR32(short, GAME_ADDR32(m_jointPositions) + GAME_ADDR32(this));
        if (m_data60)
            m_data60 = GAME_FROM_ADDR32(char, GAME_ADDR32(m_data60) + GAME_ADDR32(this));
        if (m_data68)
            m_data68 = GAME_FROM_ADDR32(char, GAME_ADDR32(m_data68) + GAME_ADDR32(this));
        if (m_data70)
            m_data70 = GAME_FROM_ADDR32(char, GAME_ADDR32(m_data70) + GAME_ADDR32(this));
        DCStoreRange(m_data60, m_count5c * 6);
        DCStoreRange(m_data68, m_count64 * 6);
        DCStoreRange(m_data70, m_count6c * 4);
        if (m_partCount > 1 && (m_parts[1].m_flags & 0x100))
            m_flags |= 8;
        for (unsigned long i = 0; i < m_partCount; i++) {
            CPartBin* bin = new (&m_parts[i]) CPartBin;
            CPartBin* part = (CPartBin*)(void*)bin;
            if (bin->m_unknown34)
                bin->m_unknown34 = (void*)((int)bin->m_unknown34 + (int)this);
            if (part->m_lists)
                part->m_lists = (CDMeshListRecord*)((int)part->m_lists + (int)this);
            for (unsigned long j = 0; j < part->m_listCount; j++) {
                unsigned long* list = (unsigned long*)&part->m_lists[j].list;
                if (*list)
                    *list += (unsigned long)this;
            }
            if (!(m_flags & 8)) {
                if (previous)
                    previous->m_next = part;
                part->m_prev = previous;
                previous = part;
            }
            if (m_flags & 0x10)
                part->m_flags |= 0x10;
        }
        if (m_partCount) {
            CPartBin* old;
            if (weapon) {
                old = (CPartBin*)_DMRenderBinWeapon.m_children;
                _DMRenderBinWeapon.m_children = m_parts;
            } else {
                old = (CPartBin*)_DMRenderBin.m_children;
                _DMRenderBin.m_children = m_parts;
            }
            if (m_flags & 8) {
                m_parts[0].m_next = old;
                if (old)
                    old->m_prev = m_parts;
            } else {
                m_parts[m_partCount - 1].m_next = old;
                if (old)
                    old->m_prev = &m_parts[m_partCount - 1];
            }
        }
        m_flags |= 1;
    }
}

void CDMesh::BindSkeleton(CharSkel_t* skeleton) {
    char map[128];
    short positions[384];
    if (!(m_flags & 2)) {
        char* remap = map;
        for (unsigned long i = 0; i < m_jointCount; i++) {
            int index = CharSkelGetJointByName(skeleton, m_jointNames + i * 16);
            if (index >= 0)
                map[i] = index;
            else
                map[i] = -1;
        }
        for (unsigned long i = 0; i < m_refCount; i++) {
            int index = m_refs[i * 4];
            if (map[index] == -1)
                DebugMsg("ERROR: Skeleton node '%s' not found in skeleton for model '%s'\n", m_jointNames + index * 16, m_name);
            m_refs[i * 4] = map[m_refs[i * 4]];
            unsigned char* ref = &m_refs[i * 4];
            ref[1] = GAME_FROM_ADDR32(CharJointView, skeleton->joints[ref[0]].offset)->data[2];
        }
        if (m_version == 1) {
            memcpy(positions, m_jointPositions, m_jointCount * 6);
            short* position = positions;
            for (unsigned long i = 0; i < m_jointCount; i++) {
                if (*remap != -1) {
                    m_jointPositions[*remap * 3] = position[0] >> 4;
                    m_jointPositions[*remap * 3 + 1] = position[1] >> 4;
                    m_jointPositions[*remap * 3 + 2] = position[2] >> 4;
                }
                remap++;
                position += 3;
            }
        }
        m_flags |= 2;
    }
}

void CDMesh::BindTextures(CTexturePack* pack, char*) {
    for (unsigned long i = 0; i < m_partCount; i++) {
        bool other;
        char* name;
        bool body;
        bool head;
        name = m_textureNames + m_parts[i].m_texture * 16;
        body = stricmp(name, "mohf_body") == 0;
        head = stricmp(name, "mohf_head") == 0;
        other = false;
        if (g_bInMultiplayerMode && stricmp(name, "gi_256") == 0)
            other = true;
        if (!body && !head && !other) {
            m_parts[i].m_texture = pack ? GAME_ADDR32(pack->FindTexture(name)) : 0;
            m_parts[i].m_flags &= ~0x200;
        } else {
            m_parts[i].m_flags |= 0x200;
            if (other)
                m_parts[i].m_flags |= 0x200;
        }
    }
    m_flags |= 4;
}

void CDMesh::Draw(CDrawContext& context, DMRenderObject_T* object) {
    g_pFog = (FogView*)context.m_fog;
    g_NearPlane = context.m_camera->m_near;
    g_FarPlane = context.m_camera->m_far;
    g_PerspectiveMatrix = *context.m_cameraToClip;
    if (!(m_flags & 0x10)) {
        _DMRenderBin.m_used = true;
        if (_finish_draw) {
            _finish_draw = false;
            _renderList->Render(_finish_bin, 0);
        }
    } else {
        _DMRenderBinWeapon.m_used = true;
        if (_finish_draw_weapon) {
            _finish_draw_weapon = false;
            _renderList->Render(_finish_bin_weapon, 0);
        }
    }
    DMGeomPartData_T* entry = object->partData;
    for (unsigned long i = 0; i < object->partCount; i++) {
        CPartBin* part = &m_parts[entry->part];
        if (part->m_flags & 0x200) {
            CRemapBin* remap = (CRemapBin*)part->m_children;
            while (remap) {
                if (remap->m_remapData == part->m_texture)
                    break;
                remap = (CRemapBin*)remap->m_next;
            }
            if (!remap) {
                remap = &_remap_pool[_remap_next++];
                remap->m_lastTag = 0;
                remap->m_firstTag = 0;
                remap->m_bin = part;
                remap->m_remapData = part->m_texture;
                remap->m_prev = 0;
                remap->m_next = part->m_children;
                if (part->m_children)
                    part->m_children->m_prev = remap;
                part->m_children = remap;
            }
            _renderList->Render(*remap, object);
        } else {
            _renderList->Render(*part, object);
        }
        entry++;
    }
}

void CPartBin::Init() {
    m_lastTag = 0;
    m_firstTag = 0;
    _remap_next = 0;
    m_children = 0;
}

int CRemapBin::Render(CDmaPacket& packet, void* data) {
    m_bin->Render(packet, data);
    return 0;
}

void CRemapBin::Link(CDmaTag* tag, CDmaPacket& packet) {
    CRenderBin saved;
    m_bin->m_texture = m_remapData;
    CRenderBin& bin = *m_bin;
    saved = bin;
    bin = *this;
    m_bin->Link(tag, packet);
    *(CRenderBin*)this = bin;
    bin = saved;
}

int CPart::Render(CDmaPacket&, void*) {
    return 0;
}

void CDMRenderBin::Link(CDmaTag*, CDmaPacket&) {
    m_used = false;
    if (m_priority == 8)
        _finish_draw_weapon = true;
    if (m_priority != 8)
        _finish_draw = true;
    if (m_priority == 8) {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        GXSetColorUpdate(GX_FALSE);
        GXColor clear = {0, 0, 0, 0};
        GXSetCopyClear(clear, 0xFFFFFF);
        GXCopyDisp(g_screen.m_copyBuffer, GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
    }
}

bool CDMRenderBin::IsUsed() {
    return m_used;
}

void CPartBin::Link(CDmaTag* tag, CDmaPacket& packet) {
    GXColor fogColor;
    DMeshLightingView* lighting;
    DMeshPacketView* record;
    int mask = 0;
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_S16, 14);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 15);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_S16, 14);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    if (this->m_flags & 0x10) {
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, fogColor);
    } else {
        fogColor.a = 255;
        fogColor.r = g_pFog->r;
        fogColor.g = g_pFog->g;
        fogColor.b = g_pFog->b;
        GXSetFog(g_GCFogType[g_pFog->type], g_pFog->start, g_pFog->end, g_NearPlane, g_FarPlane, fogColor);
    }
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_NONE);
    while (tag) {
        f32 projection[7];
        GXLightObj lights[3];
        Mtx normal;
        GXGetProjectionv(projection);
        record = (DMeshPacketView*)tag->m_data;
        lighting = (DMeshLightingView*)&record->object.viewProj;
        CDMesh* geometry = record->object.mesh;
        DMClusterObject_T* cluster = record->object.cluster;
        float (*matrices)[3][4] = lighting->m_matrices;
        GXSetProjection(record->projection, GX_PERSPECTIVE);
        bool blended = record->object.partData[0].list != 0;
        DCStoreRangeNoSync(matrices, cluster->count * 48);
        if (blended)
            DCStoreRangeNoSync(record->object.partData[0].list, record->object.partData[0].listSize);
        if (blended) {
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
        } else {
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
            GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
        }
        GXSetArray(GX_VA_POS, geometry->m_data60, 6);
        GXSetArray(GX_VA_NRM, geometry->m_data68, 6);
        GXSetArray(GX_VA_TEX0, geometry->m_data70, 4);
        GXSetArray(GX_POS_MTX_ARRAY, matrices, 48);
        GXInvalidateVtxCache();
        mask = 0;
        int i;
        for (i = 0; i < 3; i++) {
            float red = lighting->m_lightColor[i][0];
            if (red != 0.0f || lighting->m_lightColor[i][1] != 0.0f || lighting->m_lightColor[i][2] != 0.0f) {
                GXColor color;
                CVector3 position;
                color.r = (u8)red;
                // The light position passes through three copies (the original stores them to
                // 72, 56, 88): the named temp chain form, accepted for this function (question
                // 16, 2026-12-07).
                CVector3 lightPos;
                lightPos = lighting->GetLightPos(i);
                color.g = (u8)lighting->m_lightColor[i][1];
                color.b = (u8)lighting->m_lightColor[i][2];
                color.a = (u8)lighting->m_alpha;
                CVector3 t = lightPos;
                position = t;
                GXInitLightColor(&lights[i], color);
                GXInitLightPos(&lights[i], position.d.v[0], position.d.v[1], position.d.v[2]);
                GXLightID id = (GXLightID)(1 << i);
                GXLoadLightObjImm(&lights[i], id);
                mask |= id;
            }
        }
        GXColor ambient;
        ambient.r = (u8)lighting->m_ambient[0];
        ambient.g = (u8)lighting->m_ambient[1];
        ambient.b = (u8)lighting->m_ambient[2];
        ambient.a = (u8)lighting->m_alpha;
        GXSetChanAmbColor(GX_COLOR0A0, ambient);
        GXColor material = {255, 255, 255, 0};
        material.a = (u8)lighting->m_alpha;
        GXSetChanMatColor(GX_COLOR0A0, material);
        if (mask) {
            GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_NONE);
        } else {
            GXSetChanMatColor(GX_COLOR0A0, ambient);
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        }
        if (this->m_texture)
            ((CTexture*)this->m_texture)->Load(packet, 0);
        PPCSync();
        u32 p;
        for (p = 0; p < this->m_listCount; p++) {
            CDMeshListRecord* part = &this->m_lists[p];
            int j;
            for (j = 0; j < part->matrixCount; j++) {
                u8 index = part->matrices[j];
                // The matrix slot is j * 3 (strength-reduced; a separate slot += 3 counter
                // colours this/tag/packet and the count/p registers one off).
                GXLoadPosMtxIndx(index, j * 3);
                PSMTXInvXpose(matrices[index], normal);
                GXLoadNrmMtxImm(normal, j * 3);
            }
            void* list;
            u32 size;
            if (blended) {
                list = record->object.partData[0].list;
                size = record->object.partData[0].listSize;
            } else {
                list = part->list;
                size = part->size << 5;
            }
            GXCallDisplayList(list, size);
        }
        tag = tag->m_next;
        GXSetProjectionv(projection);
    }
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, mask, GX_DF_NONE, GX_AF_NONE);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, fogColor);
    Mtx identity;
    PSMTXIdentity(identity);
    int k;
    for (k = 0; k < 30; k += 3)
        GXLoadNrmMtxImm(identity, k);
}

int CPartBin::Render(CDmaPacket& packet, void* data) {
    memcpy(packet.m_cur, data, 608);
    packet.m_cur += 608;
    *(CMatrix*)packet.m_cur = g_PerspectiveMatrix;
    packet.m_cur += sizeof(CMatrix);
    return 0;
}
