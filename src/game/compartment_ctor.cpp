// A fragment of compartment.cpp (0x80075ea8): the CCompartment destructor,
// copy constructor and default constructor. The destructor, when the
// compartment has a header, unlinks the header's simple and alpha render bin
// runs from g_CptSimpleBin's and g_CptSimpleAlphaBin's child lists (the run's
// first bin's previous link and its last bin's next link are joined, the
// list head moved past the run when it starts there) and marks the
// compartment's texture swap row (g_TextureSwapCache, row byte at +0x8000)
// as free, then the collision object and the scene-node bases are
// destroyed. The constructors run the scene-node base constructors (table
// pointers, eight cleared words) and set the compartment's table pointer;
// the copy then copies the collision object at +40 (CCDBObject's copy
// constructor), four words and a byte and clears the byte at +97, and the
// default one builds the collision object from no database and sets -1,
// three cleared words, 1 and 0. The file name is this project's; the
// original record is compartment.cpp. The classes, functions and globals are
// named by the mangled symbols; the members and their names, the bin record
// (112 bytes, links at +0/+4), the parent bin view (children at +8), the
// header's bin arrays (+8/+12, +16/+20) and the unlink inline are inferred
// views, and only the virtuals these functions need are declared. The bin
// lists and the cache are file-local in the original and declared extern
// here. CCompartment's destructor is its key function, so its table is
// compiled here too; the original's copy is elsewhere (a file duplicate). ISceneNode's destructor is inline and its table weak
// in the original, so the compiler's copies are weak duplicates, linked to
// the original copies.
class CDB;
class CDrawContext;
class CCollision;







#include "game/ISceneNode.h"


/* inferred: a 16-byte vector copied as two doubles (as in cdbobject_ctor.cpp) */
struct CVector3View {
    double pair[2];
};

#include "game/IVolume.h"


#include "game/CCDBObject.h"


/* inferred: a compartment render bin (112 bytes), chained through +0/+4 */
struct CCptBin {
    CCptBin* m_prev;
    CCptBin* m_next;
    unsigned char unknown08[104];
};

/* inferred: the parent render bin view (children list at +8) */
struct CCptBinList {
    int data00;
    CCptBin* m_next;
    CCptBin* m_children;
};

#include "game/CPTFile.h"

extern CCptBinList g_CptSimpleBin;
extern CCptBinList g_CptSimpleAlphaBin;
/* inferred: the texture swap cache (layout as in compartment_texswap.cpp) */
class CTextureSwapCache {
public:
    unsigned short m_entries[32][512];
    unsigned char m_rows[32];
};

extern CTextureSwapCache g_TextureSwapCache;

static inline void UnlinkBins(CCptBinList& list, CCptBin* first, int count) {
    CCptBin* last = &first[count - 1];
    if (list.m_children == first)
        list.m_children = last->m_next;
    if (first->m_prev)
        first->m_prev->m_next = last->m_next;
    if (last->m_next)
        last->m_next->m_prev = first->m_prev;
    last->m_next = 0;
    first->m_prev = 0;
}

#include "game/CCompartment.h"


CCompartment::~CCompartment() {
    if (m_header) {
        if (m_header->m_simple)
            UnlinkBins(g_CptSimpleBin, (CCptBin*)(CCPTMatBin*)m_header->m_simple, m_header->m_numSimple);
        if (m_header->m_alpha)
            UnlinkBins(g_CptSimpleAlphaBin, (CCptBin*)(CCPTMatBin*)m_header->m_alpha, m_header->m_numAlpha);
        g_TextureSwapCache.m_rows[m_index] = 1;
    }
}

CCompartment::CCompartment(const CCompartment& other)
    : m_cdb(other.m_cdb), m_index(other.m_index), m_buffer(other.m_buffer), m_header(other.m_header), m_database(other.m_database),
      m_drawEnabled(other.m_drawEnabled), m_loaded(false) {
}

CCompartment::CCompartment()
    : m_cdb(0), m_index(-1), m_buffer(0), m_header(0), m_database(0), m_drawEnabled(true), m_loaded(false) {
}
