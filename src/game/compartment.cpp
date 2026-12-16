// compartment.cpp: CCompartment, one streamed piece of the world, and the render bins that draw it.
// - Init relocates a loaded compartment (offsetPtr turns file offsets into pointers), constructs its material bins in
//   place and builds the vertex-array setup in front of each display list.
// - DrawNode walks the node tree (frustum planes, the lights that touch a node) and queues each visible node's chunks
//   and texture swaps in their material bins; Draw renders the bins that got nodes; DrawNodeShadows queues the nodes a
//   character shadow's box touches.
// - HandleExplosion advances the texture swaps of the triangles an explosion touches.
// - CCPTMatBin draws one material's queue; CCptSimpleBin, CCptShadowBin and CCptShadowCleanUpBin hold the passes.
//
// The file was compiled with -inline auto,deferred, which emits the functions in reverse order: the source runs from the
// last address to the first. DrawNode is an inline function defined after its first caller, Draw, and
// CCPTMatBin::Load one defined after Init(): the first leaves the dwi::fast_vec<CLight*> members that DrawNode uses
// out of line, at the end of the file, and the second gives the order of the offsetPtr instances there.
// CCPTMatBin's and CCptShadowBin's constructors are out of line (the weak destructors of their bases follow the Render
// functions); every call was inlined and the original linker removed them.
//
// Named by the symbols: the classes, their members and the file's globals. Inferred: member names and layouts, the
// static inline helpers, the fog and configuration views, the texture cache's three words.
#include <dolphin/os.h>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <math.h>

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
#include "game/CLight.h"
#include "game/CPlane.h"
#include "game/CDrawContext.h"
#include "game/CCamera.h"
#include "game/SProfileBin.h"
#include "game/CCollision.h"
#include "game/CVolBox.h"
#include "game/CCharacterShadow.h"

inline bool CRenderBin::IsUsed() { return m_firstTag != 0; }

class CDB;
class CLight;
class CScreen;
class CVolSphere;

void* TLT_LoadFileFromLevelBigFile(const char*, int*);
// Turns a file offset into a pointer (0 stays 0).
template <class T> void offsetPtr(T*& pointer, int base) {
    if (pointer)
        pointer = GAME_FROM_ADDR32(T, GAME_ADDR32(pointer) + base);
}

/* Inferred: the explosion's sphere at +16. */
class CExplosion {
public:
    unsigned char unknown00[16];
    unsigned char m_sphere[1];
};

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

static CRenderList* g_pRenderList;
static CScreen* g_pScreen;
static float g_NearClip;
static CPlane* g_pFrustum;
static FogView* g_pFog;
static float g_MipMapBias;
static bool g_bMipMapScale;
static bool g_bShadowSet;
static CCharacterShadow* g_pCurrentShadow;
static int g_SharedCompartmentSize;
bool g_bCPTFogDisabled;
bool g_bCPTForceClipped;
bool g_bCPTDisableLighting;
bool g_bDisableMipMapBias;
int g_TexturesCached;
static int g_CurrState;             // the pass whose state the bins queue next: 1 simple, 2 alpha
static CCPTMatBin* g_CurrMaterial;  // the material last set up
static float g_NearPlane;
static float g_FarPlane;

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

void CCompartment::Init(int index, char* buffer, CPTHeader* header, CDB* database) {
    m_index = index;
    m_buffer = buffer;
    m_header = header;
    m_database = database;
    m_cdb.Init(m_database);
    Init();
}

void CCompartment::GlobalReset() {
    g_TextureSwapCache.Clear();
}

void CCompartment::Reset() {
    for (int i = 0; i < m_header->m_numSwaps; i++) {
        CPTTexSwap* item = m_header->m_swaps[i];
        item->m_countdown = 0;
        item->m_swap.m_bits.m_reverse = 0;
        item->m_bin = item->m_alternate[0];
    }
}

// The shape's palette record, when its type is known (as in staticmesh_init.cpp and
// texture_load.cpp).
static inline ShapePalette* GetPalette(Shape* header) {
    int offset = header->paletteOffset;
    if (!offset)
        return 0;
    ShapePalette* palette = (ShapePalette*)((char*)header + offset);
    if (palette->type == 0x20 || palette->type == 0x21 || palette->type == 0x30 || palette->type == 0x31 || palette->type == 0x32)
        return palette;
    return 0;
}

// Writes the vertex-array setup at the front of a chunk's display list. Each
// command is a 6-byte load (0x08, register, value): array base then stride.
static inline void WriteCP(char* p, char reg, unsigned long v) {
    p[0] = 8;
    p[1] = reg;
    *(unsigned long*)(p + 2) = v;
}
static inline void WriteVCD(CPTDisplayList* list, char* p) {
    WriteCP(p + 0, -96, GAME_ADDR32(list->m_positions) & 0x3fffffff);
    WriteCP(p + 6, -80, 12);
    WriteCP(p + 12, -95, GAME_ADDR32(list->m_normals) & 0x3fffffff);
    WriteCP(p + 18, -79, 3);
    WriteCP(p + 24, -94, GAME_ADDR32(list->m_colors) & 0x3fffffff);
    WriteCP(p + 30, -78, 4);
    WriteCP(p + 36, -92, GAME_ADDR32(list->m_uvs) & 0x3fffffff);
    WriteCP(p + 42, -76, 8);
}
static inline void FinishDL(CPTDisplayList* list, char* p, int stride) {
    p[48] = 0;
    { unsigned short v = list->m_count; p[49] = 0x98; *(unsigned short*)(p + 50) = v; }
    int size = list->m_count * stride + 52;
    if (size & 0x1f)
        size += 32 - (size & 0x1f);
    list->m_count = size;
}
// The texture-swap loop's copy of the writer (the original repeats the block).
static inline void WriteSwapVCD(CPTDisplayList* list, char* p) {
    WriteCP(p + 0, -96, GAME_ADDR32(list->m_positions) & 0x3fffffff);
    WriteCP(p + 6, -80, 12);
    {
        // Same command as in WriteVCD, but the address is masked in a pointer local.
        signed char* normals = list->m_normals;
        normals = GAME_FROM_ADDR32(signed char, GAME_ADDR32(normals) & 0x3fffffff);
        WriteCP(p + 12, -95, GAME_ADDR32(normals));
    }
    WriteCP(p + 18, -79, 3);
    WriteCP(p + 24, -94, GAME_ADDR32(list->m_colors) & 0x3fffffff);
    WriteCP(p + 30, -78, 4);
    WriteCP(p + 36, -92, GAME_ADDR32(list->m_uvs) & 0x3fffffff);
    WriteCP(p + 42, -76, 8);
}
static inline void BuildSwapDL(CPTDisplayList* list, int stride) {
    char* p = (char*)(unsigned char*)list->m_commands;
    WriteSwapVCD(list, p);
    FinishDL(list, p, stride);
}
static inline void BuildDL(CPTDisplayList* list, int stride) {
    char* p = (char*)(unsigned char*)list->m_commands;
    WriteVCD(list, p);
    FinishDL(list, p, stride);
}

void CCompartment::Init() {
    int base;
    CCPTMatBin* previous;
    CCPTMatBin* bin;
    int i;
    int n;
    CPTChunk* chunk;
    CPTNode* node;
    CPTTexSwap* swap;
    int j;
    unsigned int k;
    base = GAME_ADDR32(m_header);
    offsetPtr(m_header->m_simple, base);
    offsetPtr(m_header->m_alpha, base);
    offsetPtr(m_header->m_chunks, base);
    offsetPtr(m_header->m_nodes, base);
    offsetPtr(m_header->m_swaps, base);

    previous = 0;
    bin = m_header->m_simple;
    for (i = 0; i < m_header->m_numSimple; i++, bin++) {
        bin = new (bin) CCPTMatBin(base);
        if (previous)
            previous->m_next = bin;
        bin->m_prev = previous;
        previous = bin;
        if (bin->m_flags & 2)
            bin->m_global = g_GlobalCpt.m_header->m_simple + (int)bin->m_global;
    }
    previous = 0;
    bin = m_header->m_alpha;
    for (n = 0; n < m_header->m_numAlpha; n++, bin++) {
        bin = new (bin) CCPTMatBin(base);
        if (previous)
            previous->m_next = bin;
        bin->m_prev = previous;
        previous = bin;
        if (bin->m_flags & 2)
            bin->m_global = g_GlobalCpt.m_header->m_alpha + (int)bin->m_global;
    }

    chunk = m_header->m_chunks;
    for (i = 0; i < m_header->m_numChunks; i++, chunk++) {
        offsetPtr(chunk->m_node, base);
        offsetPtr(chunk->m_bin, base);
        offsetPtr(*(GAME_PTR32(void)*)&chunk->m_list, base);
        CPTDisplayList* list = chunk->m_list;
        if (list) {
            offsetPtr(list->m_positions, base);
            offsetPtr(list->m_normals, base);
            offsetPtr(list->m_uvs, base);
            offsetPtr(list->m_colors, base);
            offsetPtr(*(GAME_PTR32(gcVertex)*)&list->m_commands, base);
            int stride;
            switch (list->m_flags & 1) {
            default:
                stride = 4;
                break;
            case 1:
                stride = 8;
                break;
            }
            BuildDL(list, stride);
            DCFlushRange(list->m_commands, 52);
        }
        if (chunk->m_bin->m_flags & 2)
            chunk->m_bin = chunk->m_bin->m_global;
    }

    node = m_header->m_nodes;
    for (i = 0; i < m_header->m_numNodes; i++, node++) {
        offsetPtr(node->m_children[0], base);
        offsetPtr(node->m_children[1], base);
        offsetPtr(node->m_chunks, base);
        offsetPtr(node->m_swaps, base);
        swap = node->m_swaps;
        for (j = 0; j < node->m_numSwaps; j++, swap++) {
            offsetPtr(swap->m_node, base);
            offsetPtr(*(GAME_PTR32(void)*)&swap->m_list, base);
            offsetPtr(swap->m_bin, base);
            CPTDisplayList* list = swap->m_list;
            if (list) {
                offsetPtr(list->m_positions, base);
                offsetPtr(list->m_normals, base);
                offsetPtr(list->m_uvs, base);
                offsetPtr(list->m_colors, base);
                offsetPtr(*(GAME_PTR32(gcVertex)*)&list->m_commands, base);
                int stride;
                switch (list->m_flags & 1) {
                default:
                    stride = 4;
                    break;
                case 1:
                    stride = 8;
                    break;
                }
                BuildSwapDL(list, stride);
                DCFlushRange(list->m_commands, 52);
            }
            if (swap->m_bin->m_flags & 2)
                swap->m_bin = swap->m_bin->m_global;
            for (k = 0; k < swap->m_swap.m_bits.m_count; k++) {
                offsetPtr(swap->m_alternate[k], base);
                if (swap->m_alternate[k]->m_flags & 2)
                    swap->m_alternate[k] = swap->m_alternate[k]->m_global;
            }
        }
    }

    if (m_header->m_simple) {
        CRenderBin* last = &m_header->m_simple[m_header->m_numSimple - 1];
        CRenderBin* old = g_CptSimpleBin.m_children;
        g_CptSimpleBin.m_children = m_header->m_simple;
        last->m_next = old;
        if (old)
            old->m_prev = last;
    }
    if (m_header->m_alpha) {
        CRenderBin* last = &m_header->m_alpha[m_header->m_numAlpha - 1];
        CRenderBin* old = g_CptSimpleAlphaBin.m_children;
        g_CptSimpleAlphaBin.m_children = m_header->m_alpha;
        last->m_next = old;
        if (old)
            old->m_prev = last;
    }
    for (int n = 0; n < m_header->m_numSwaps;  n++)
        offsetPtr(m_header->m_swaps[n], base);

    // Restore cached texture swap state.
    if (m_index >= 0 && g_TextureSwapCache.m_rows[m_index]) {
        for (int m = 0; m < m_header->m_numSwaps;  m++) {
            CPTTexSwap* swap = m_header->m_swaps[m];
            swap->m_countdown = g_TextureSwapCache.m_entries[m_index][m].m_active;
            swap->m_swap.m_bits.m_reverse = g_TextureSwapCache.m_entries[m_index][m].m_active != 0;
        }
    }
}

inline void CCPTMatBin::Load(int base) {
    offsetPtr(m_shape, base);
    if (!m_shape)
        return;
    Shape* header = (Shape*)((char*)m_shape + m_shape->shapeOffset);
    if (((int)header & 0x10) != 0x10)
        return;
    ShapePalette* palette = GetPalette(header);
    m_hasPalette = palette != 0;
    unsigned int type = header->format;
    switch (type) {
    case 0x18:
    case 0x19: {
        GXCITexFmt format = type == 0x18 ? GX_TF_C4 : GX_TF_C8;
        GXInitTexObjCI((GXTexObj*)m_texture, header->data, header->width, header->height,
                       format, (m_flags & 8) ? GX_REPEAT : GX_CLAMP, (m_flags & 8) ? GX_REPEAT : GX_CLAMP, 0, 0);
        GXInitTlutObj((GXTlutObj*)m_tlut, palette->colors, GX_TL_RGB5A3, palette->count);
        break;
    }
    case 0x16:
    case 0x1e: {
        GXTexFmt format = type == 0x1e ? GX_TF_CMPR : GX_TF_RGBA8;
        GXInitTexObj((GXTexObj*)m_texture, header->data, header->width, header->height,
                     format, (m_flags & 8) ? GX_REPEAT : GX_CLAMP, (m_flags & 8) ? GX_REPEAT : GX_CLAMP, 0);
        break;
    }
    default:
        OSReport("Unknown shape type\n");
        break;
    }
}

CCompartment::CCompartment()
    : m_cdb(0), m_index(-1), m_buffer(0), m_header(0), m_database(0), m_drawEnabled(true), m_loaded(false) {
}

CCompartment::CCompartment(const CCompartment& other)
    : m_cdb(other.m_cdb), m_index(other.m_index), m_buffer(other.m_buffer), m_header(other.m_header), m_database(other.m_database),
      m_drawEnabled(other.m_drawEnabled), m_loaded(false) {
}

static inline void UnlinkBins(CRenderBin& list, CRenderBin* first, int count) {
    CRenderBin* last = &((CCPTMatBin*)first)[count - 1];
    if (list.m_children == first)
        list.m_children = last->m_next;
    if (first->m_prev)
        first->m_prev->m_next = last->m_next;
    if (last->m_next)
        last->m_next->m_prev = first->m_prev;
    last->m_next = 0;
    first->m_prev = 0;
}

CCompartment::~CCompartment() {
    if (m_header) {
        if (m_header->m_simple)
            UnlinkBins(g_CptSimpleBin, m_header->m_simple, m_header->m_numSimple);
        if (m_header->m_alpha)
            UnlinkBins(g_CptSimpleAlphaBin, m_header->m_alpha, m_header->m_numAlpha);
        g_TextureSwapCache.m_rows[m_index] = 1;
    }
}

void CCompartment::InitClass(CRenderList* list, CScreen* screen) {
    static bool bReady = false;
    if (!bReady) {
        g_pRenderList = list;
        g_pScreen = screen;
        list->Register(g_CptSimpleBin);
        list->Register(g_CptSimpleAlphaBin);
        list->Register(g_CptShadowBin);
        g_LightPool.Init(256);
    }
}

void CCompartment::LoadShared() {
    g_GlobalCpt.m_header = 0;
    LevelFileContentsStruct_* header = TLT_FindNextResourceByType((TLTResourceID)3, 0);
    if (!header)
        return;
    LevelFileContentsStruct_* database = TLT_FindNextResourceByType((TLTResourceID)2, 0);
    if (!database)
        return;
    const char* databaseName = TLT_RESOURCE_DATA(TLTFileResource, database)->file.value;
    g_GlobalCpt.m_header = (CPTHeader*)TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTFileResource, header)->file.value, &g_SharedCompartmentSize);
    g_GlobalCpt.m_database = (CDB*)TLT_LoadFileFromLevelBigFile(databaseName, 0);
    g_GlobalCpt.Init();
    g_GlobalCpt.m_cdb.Init(g_GlobalCpt.m_database);
    CSurfaceType::InitClass(g_GlobalCpt.m_database);
    GlobalReset();
}

int CCompartment::GetSharedSize() {
    return g_SharedCompartmentSize;
}

void CCompartment::TextureSwap(int index) {
    CPTTexSwap* tri = m_header->m_swaps[index];
    if (tri->m_countdown-- != 0)
        return;
    tri->m_countdown = tri->m_delay;
    int frame = g_TextureSwapCache.m_entries[m_index][index].m_frame;
    int count = tri->m_swap.m_bits.m_count;
    switch (tri->m_swap.m_bits.m_kind) {
    case 0:
        if (++frame >= count)
            frame = count - 1;
        break;
    case 1:
        if (++frame >= count)
            frame = 0;
        break;
    case 2:
        if (tri->m_swap.m_bits.m_reverse) {
            if (--frame <= 0) {
                frame = 0;
                tri->m_swap.m_bits.m_reverse = 0;
            }
        } else if (++frame >= count) {
            frame = count - 2;
            tri->m_swap.m_bits.m_reverse = 1;
        }
        break;
    }
    tri->m_bin = tri->m_alternate[frame];
    g_TextureSwapCache.m_entries[m_index][index].m_frame = frame;
}

bool CCompartment::TextureSwapCollisionDisabled(int index) {
    const CPTTexSwap* tri = m_header->m_swaps[index];
    if (((tri->m_swap.m_flags >> 3) & 3) == 0)
        return g_TextureSwapCache.m_entries[m_index][index].m_frame == (tri->m_swap.m_flags & 7) - 1;
    return false;
}

template <class It, class T> inline It Find(It first, It last, const T& value) {
    while (first != last) {
        if (*first == value)
            break;
        ++first;
    }
    return first;
}

void CCompartment::HandleExplosion(const CExplosion& explosion) {
    const CDBTri* storage[512];
    dwi::fast_vec<const CDBTri*> tris(storage, 512, -1);
    tris.clear();
    m_cdb.GetIntersectingTris(tris, *(const CVolSphere*)explosion.m_sphere);
    if (tris.m_size > 0) {
        int storage2[512];
        dwi::fast_vec<int> indices(storage2, 512, 1);
        indices.clear();
        for (int i = 0; i < tris.m_size; i++) {
            if (tris.m_data[i]->m_info.m_word.m_index >= 0) {
                int index = tris.m_data[i]->m_info.m_word.m_index;
                if (Find(indices.begin(), indices.end(), index) == indices.end())
                    indices.push_back(index);
            }
        }
        for (int j = 0; j < indices.m_size; j++) {
            if (!TextureSwapCollisionDisabled(indices.m_data[j]))
                TextureSwap(indices.m_data[j]);
        }
    }
}

inline IVolume* CCompartment::GetLocalBoundingVolume(ISceneNode::EVolumeType) const {
    return (IVolume*)&m_cdb;
}

inline IVolume* CCompartment::GetWorldBoundingVolume(ISceneNode::EVolumeType) const {
    return (IVolume*)&m_cdb;
}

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

/* inferred inline: fabs returning double. `(float)ifabs(a)` keeps the double and the rounded value in separate
   registers, as the original does for dx and dz; dy goes through the named double fy */
inline double ifabs(double x) { return __fabs(x); }
/* inferred inline: whether the light's sphere reaches the node's box */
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
                /* the node's extent along the normal; r and d hold an intermediate value first, which gives the
                   original's registers */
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
            item->m_next = material->m_nodes;
            material->m_nodes = (SPTNode*)item;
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
            item->m_next = material->m_nodes;
            material->m_nodes = (SPTNode*)item;
            item++;
        }
    }
    if (node.m_children[0])
        DrawNode(*node.m_children[0], clipped, lights);
    if (node.m_children[1])
        DrawNode(*node.m_children[1], clipped, lights);
    g_SPRStack.m_top -= parentLights.size() * 4;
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
