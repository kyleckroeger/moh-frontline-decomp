// DRAFT (row 4, __sinit_compartment_cpp, 1,128 B; mF2 2026-12-07): compartment.cpp's tail
// (0x800756cc..0x8007761c, HandleExplosion to the end) as one TU, merged from the 13 tail fragments
// (fastvec_tri, texswap, sharedsize, initclass, ctor, init, reset, bins, bindtors, weak, offsetptr,
// fastvec, sprstack_dtor) onto the shared headers, plus the file's static initialiser.
//
// Compile it AS compartment.cpp (the initialiser's name comes from the file name) with the original
// profile: -inline auto,deferred -RTTI on (scratch/loop11/mF2/comp.py). It also needs CLightPool's
// constructor (all five words after the storage cleared; scratch/loop11/mF2/lightpool.patch).
// State: every real tail function compiles exact (LoadShared differs only in an SDA21 relocation);
// the initialiser is exact except the four .data immediates (+584/+640/+696/+760 from ...data.0),
// which need the original .data layout. What is missing for that layout and for a landing:
//  1. .data order. Deferred mode emits a keyed table when its key function is compiled (CCPTMatBin's
//     first: its key function, here Render, is defined last, so compiled first) and every weak table
//     when compiled code first requests it; the rest at the end. The original order needs IVolume's
//     and CUcodeRenderBin's tables requested between ISceneNode's (the CCompartment destructor) and
//     CRenderBin's (Init's placement new). No tail function does that; a probe function
//     `{ CUcodeRenderBin u; CVolBox b; }` placed just before ~CCompartment gives the exact object
//     order and a byte-exact initialiser, so the requests came from code outside the tail.
//  2. IVolume's weak table is emitted in the original (the 0x4c of the 0x128 zero bytes at
//     0x80183b04 after ISceneNode's 0xdc table): IVolume::Create must be inline in this TU, against
//     IVolume.h's declared-only key function.
//  3. The original linker zero-filled those two weak duplicate tables in place (0x80183b04..0x80183c2c)
//     instead of removing them; data_strip can only remove a stripped object, so owning .data needs a
//     tools change (or the unit pools .data and only the immediates must match).
// Not in this TU: the weak fast_vec<CLight*> copies of the tail span (ctor, push_back, begin, end,
// size, reserve, dtor), which only head code (Draw/DrawNode) instantiates; `template class` emits none.
// mI2 2026-12-07 (decision (ch), scratch/loop11/mI2/x): with the real head code compiled in as unplaced
// file duplicates at the end of this TU (row 60's DrawNode draft on file-local node views, IntersectNode and
// DrawNodeShadows on the shared headers, the shadow bins' IsUsed/Link/Render/Init) plus a TU-local
// `inline IVolume* IVolume::Create() const { return 0; }` (cb), the .data order is the original's except
// one thing: CUcodeRenderBin's table (with its [CRenderBinData, CRenderBin] base list) comes after
// CCptShadowBin's instead of between IVolume's and CRenderBin's, so the sinit's four immediates stay off.
// Any function that constructs a CUcodeRenderBin compiled in the head fixes it (`{ CUcodeRenderBin u; }`
// anywhere after DrawNode in this file's source order), but that is the declined probe (cc), and no real
// head function constructs one. Tried without effect: the static objects defined at the shadow bins'
// position; ~CUcodeRenderBin defined out of class (inline or __declspec(weak)) there. In the original the
// weak ~CUcodeRenderBin is emitted right after CCptShadowBin::Render (0x80074304) and ~CPTMaterial /
// ~CRenderBin right after CCPTMatBin::Render, i.e. the original compiler generated the bases' weak tables
// when the bins' key functions were compiled; this TU (and every probe-free variant) generates them only
// where an inlined constructor needs their destructors for clean-up (CCompartment::Init, the sinit).
// Also: on DwiContainers.h's fast_vec, DrawNode inlines every fast_vec<CLight*> member (the original calls
// ctor/size/reserve/begin/push_back/end/dtor out of line), so DrawNode doesn't supply the tail's weak
// fast_vec copies either; a row-4 unit would place only the sinit and ~CSPRStack (0x80077178..0x8007761c)
// with every other tail function a file duplicate.
#define GAME_SDK_NO_LIBC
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
    CCPTMatBin(int base) { Load(base); }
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
    CCptShadowBin(CRenderBin* cleanUp) : m_field20(0) {
        m_children = cleanUp;
        m_priority = 5;
    }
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

// Key functions placed by the head of the file (compartment_render, compartment_shadowbins), compiled
// here as file duplicates so that this unit emits their classes' tables in the file's .data block
// (decision (bs)).
void CCptSimpleBin::Link(CDmaTag*, CDmaPacket&) {
}

void CCptShadowBin::Link(CDmaTag*, CDmaPacket&) {
}

void CCptShadowCleanUpBin::Link(CDmaTag*, CDmaPacket&) {
}

extern int g_CurrState;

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

