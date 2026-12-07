// compartment.cpp's static initialiser (__sinit_compartment_cpp, 1,128 B) and the file's .data block (the
// tables of CCompartment and its render bins, their RTTI records, the fog types). The TU is the file's tail
// (HandleExplosion to the end, merged from the 13 tail fragments, research/drafts/compartment_tail.cpp) plus
// the real head code (row 60's DrawNode draft on file-local node views, IntersectNode, DrawNodeShadows, the
// shadow bins' members, CCPTMatBin::Render); every function but the initialiser is a file duplicate of the
// unit that places it (decision (ch)). Compiled as the original was: -inline auto,deferred, RTTI on, so
// functions are written in reverse image order.
// Named by the symbols: the classes, their members and the file's globals. Inferred: member names and
// layouts, the node/light views, the texture cache's three words and the light pool's constructor.
// The .data object order is codegen order (research/notes/matching-rules.md, Loop 11): the constructors of
// CCPTMatBin and CCptShadowBin are out of line, as the image shows (their bases' weak destructors sit right
// after CCPTMatBin::Render and CCptShadowBin::Render): the compiler inlines them and the original linker
// stripped the copies, but their exception clean-ups request ~CPTMaterial/~CRenderBin and ~CUcodeRenderBin
// there, which orders the weak tables. IVolume::Create is inline in this TU (IVolume's table is emitted;
// the linker zero-filled it and ISceneNode's in place).
#include <dolphin/os.h>
#include <dolphin/gx.h>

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

/* defined inline in the head of the file (compartment_renderbin places its weak copy) */
inline bool CRenderBin::IsUsed() { return m_firstTag != 0; }

class CDB;
class CLight;
class CScreen;
class CVolSphere;

void* TLT_LoadFileFromLevelBigFile(const char*, int*);
template <class T> void offsetPtr(T*&, int);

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

    int m_field20;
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

/* Pointer variables in .sdata holding the scratch area's bounds (as in scene_cmppairs.cpp). */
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

__declspec(weak) IVolume* CCompartment::GetLocalBoundingVolume(ISceneNode::EVolumeType) const {
    return (IVolume*)&m_cdb;
}

__declspec(weak) IVolume* CCompartment::GetWorldBoundingVolume(ISceneNode::EVolumeType) const {
    return (IVolume*)&m_cdb;
}

template <class T> __declspec(weak) void offsetPtr(T*& pointer, int base) {
    if (pointer)
        pointer = GAME_FROM_ADDR32(T, GAME_ADDR32(pointer) + base);
}

template class dwi::fast_vec<CLight*>;

// Row 60's draft (research/drafts/DrawNode.80075024.cpp), compiled here as a stripped file duplicate (decision (ch)):
// the original copy at 0x80075024 stays unmatched and unclaimed; the body is here only for the file's
// table/.data order and the weak fast_vec<CLight*> copies it instantiates.
#include <math.h>
#include "game/CLight.h"
extern bool g_bCPTFogDisabled;
extern bool g_bCPTForceClipped;
extern bool g_bCPTDisableLighting;
struct DNFrustumPlane {
    float n[3];
    unsigned char unknown0c[4];
    float d;
    unsigned char unknown14[12];
};
extern DNFrustumPlane* g_pFrustum;
struct DNMaterial {
    unsigned char unknown00[104];
    void* m_items;
};
struct DNItem20 {
    unsigned char unknown00[4];
    void* m_next;
    DNMaterial* m_material;
    unsigned char unknown0c[8];
};
struct DNItem44 {
    unsigned char unknown00[4];
    void* m_next;
    DNMaterial* m_material;
    unsigned char unknown0c[32];
};
struct DNLightLink {
    DNLightLink* m_next;
    CLight* m_light;
    DNLightLink* m_poolNext;
};
struct DNLightPool {
    DNLightLink* Alloc() {
        if (!m_free)
            return 0;
        DNLightLink* link = m_free;
        m_free = link->m_poolNext;
        link->m_poolNext = m_used;
        m_used = link;
        m_count++;
        return link;
    }
    unsigned char unknown000[3076];
    DNLightLink* m_used;
    DNLightLink* m_free;
    unsigned char unknownc08[4];
    int m_count;
};
struct DNNode {
    float m_axes[3][4];
    CVector3 m_center;
    DNNode* m_children[2];
    DNItem20* m_items20;
    int m_count20;
    DNItem44* m_items44;
    int m_count44;
    short m_flags;
    signed char m_visible : 1;
    signed char m_bits : 7;
    unsigned char unknown5b;
    DNLightLink* m_lights;
    int m_lightCount;
};
typedef dwi::fast_vec<CLight*> LightVec;
static inline bool Touches(DNNode& node, CLight* light) {
    float ax; float ay; float az; float radius; float dx; float dz; float dy; float e1; float dist; float e0; float e2;
    CVector3 p;
    light->GetPosition(p);
    dist = 0.0f;
    p.d.v[0] -= node.m_center.d.v[0];
    p.d.v[1] -= node.m_center.d.v[1];
    p.d.v[2] -= node.m_center.d.v[2];
    ax = node.m_axes[0][0] * p.d.v[0] + node.m_axes[0][1] * p.d.v[1] + node.m_axes[0][2] * p.d.v[2];
    az = node.m_axes[2][0] * p.d.v[0] + node.m_axes[2][1] * p.d.v[1] + node.m_axes[2][2] * p.d.v[2];
    ay = node.m_axes[1][0] * p.d.v[0] + node.m_axes[1][1] * p.d.v[1] + node.m_axes[1][2] * p.d.v[2];
    dx = (float)fabs(ax);
    dz = (float)fabs(az);
    dy = (float)fabs(ay);
    e0 = node.m_axes[0][3];
    e1 = node.m_axes[1][3];
    e2 = node.m_axes[2][3];
    radius = ((float*)light)[0xc4 / 4];
    if (dx > e0) { float t = dx - e0; dist += t * t; }
    if (dy > e1) { float t = dy - e1; dist += t * t; }
    if (dz > e2) { float t = dz - e2; dist += t * t; }
    return dist <= radius * radius;
}
static inline void LinkLights(DNNode& node, LightVec& lights) {
    if (!lights.size()) {
        node.m_lights = 0;
        node.m_lightCount = 0;
        return;
    }
    node.m_lightCount = lights.size();
    if (node.m_lightCount > 3)
        node.m_lightCount = 3;
    DNLightLink* link = ((DNLightPool&)g_LightPool).Alloc();
    node.m_lights = link;
    CLight** it = lights.begin();
    link->m_light = *it++;
    int n = 1;
    while (it != lights.end()) {
        if (n == 3)
            break;
        DNLightLink* next = ((DNLightPool&)g_LightPool).Alloc();
        link->m_next = next;
        link = next;
        n++;
        link->m_light = *it++;
    }
    link->m_next = 0;
}
static inline bool IsOutside(DNNode& node, unsigned long planes, unsigned long& clipped) {
    float nz; float nx; float d; float ny; float r;
    if (!planes)
        return false;
    {
        float e2; float e1; float e0;
        e2 = node.m_axes[2][3];
        e1 = node.m_axes[1][3];
        e0 = node.m_axes[0][3];
        int i;
        for (i = 0; i < 10; i++) {
            DNFrustumPlane* plane;
            unsigned long bit = 1 << i;
            if (planes & bit) {
                plane = &g_pFrustum[i];
                nx = plane->n[0];
                ny = plane->n[1];
                nz = plane->n[2];
                r = (float)fabs(node.m_axes[0][0] * nx + node.m_axes[0][1] * ny + node.m_axes[0][2] * nz) * e0 +
                    (float)fabs(node.m_axes[1][0] * nx + node.m_axes[1][1] * ny + node.m_axes[1][2] * nz) * e1 +
                    (float)fabs(node.m_axes[2][0] * nx + node.m_axes[2][1] * ny + node.m_axes[2][2] * nz) * e2;
                CVector3 center = node.m_center;
                d = nx * center.d.v[0] + ny * center.d.v[1] + nz * center.d.v[2] - plane->d;
                if (d > r)
                    return true;
                if (d >= -r)
                    clipped |= bit;
            }
        }
    }
    return false;
}
 void CCompartment::DrawNode(CPTNode& node0, unsigned long planes, LightVec& parentLights) {
    DNNode& node = (DNNode&)node0;
    unsigned long clipped = 0;
    node.m_flags = 0;
    node.m_lights = 0;
    node.m_lightCount = 0;
    bool outside = IsOutside(node, planes, clipped);
    node.m_visible = !outside;
    if (!node.m_visible)
        return;
    LightVec lights = 2;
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
    if (node.m_items44) {
        if (!node.m_lights)
            LinkLights(node, lights);
        int i;
        DNItem44* item = node.m_items44;
        for (i = 0; i < node.m_count44; i++) {
            DNMaterial* material = item->m_material;
            item->m_next = material->m_items;
            material->m_items = item;
            item++;
        }
    }
    if (node.m_items20) {
        if (!node.m_lights)
            LinkLights(node, lights);
        int i;
        DNItem20* item = node.m_items20;
        for (i = 0; i < node.m_count20; i++) {
            DNMaterial* material = item->m_material;
            item->m_next = material->m_items;
            material->m_items = item;
            item++;
        }
    }
    if (node.m_children[0])
        DrawNode(*(CPTNode*)node.m_children[0], clipped, lights);
    if (node.m_children[1])
        DrawNode(*(CPTNode*)node.m_children[1], clipped, lights);
    g_SPRStack.m_top -= parentLights.size() * 4;
}

#include "game/CCollision.h"
#include "game/CVolBox.h"
#include "game/CCharacterShadow.h"
extern CCptShadowBin g_CptShadowBin;
static bool IntersectNode(CPTNode& node, CCharacterShadow* shadow) {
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

// Key functions placed by the head of the file (compartment_render, compartment_shadowbins), compiled
// here as file duplicates so that this unit emits their classes' tables in the file's .data block
// (decision (bs)).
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

CCptShadowBin::CCptShadowBin(CRenderBin* cleanUp) : m_field20(0) {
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

extern int g_CurrState;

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

