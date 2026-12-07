// A fragment of compartment.cpp (0x800756cc): CCompartment::HandleExplosion
// and the weak dwi::fast_vec<const CDBTri*> destructor after it. The
// explosion collects the compartment triangles its sphere touches, gathers
// their distinct texture-swap indices and advances each swap whose collision
// is not disabled. HandleExplosion inlines TextureSwapCollisionDisabled and
// TextureSwap, which the original defines after it (compartment_texswap.cpp
// holds their own copies); their bodies are repeated here as inline helpers.
// The int vector's weak destructor is compiled too but has no reference; the
// original linker removed it (linker_stripped). The classes come from the
// shared headers (the explosion's view excepted); each vector is cleared right
// after its construction, as the original stores the size twice. The rest of
// the file is not part of this unit.
struct CDBTri;
class CVolSphere;

extern "C" void MEM_free(void*);

#include "game/DwiContainers.h"
#include "game/CVector3.h"
#include "game/CCDBObject.h"

/* Inferred: the explosion's sphere at +16. */
class CExplosion {
public:
    unsigned char unknown00[16];
    unsigned char m_sphere[1];
};

#include "game/CPTFile.h"
#include "game/CDBFile.h"

#include "game/CTextureSwapCache.h"

extern CTextureSwapCache g_TextureSwapCache;

#include "game/CCompartment.h"

/* Inferred: the bodies of TextureSwapCollisionDisabled and TextureSwap, shared
   with HandleExplosion. */
inline bool CCompartment::TextureSwapCollisionDisabled(int index) {
    const CPTTexSwap* tri = m_header->m_swaps[index];
    if (((tri->m_swap.m_flags >> 3) & 3) == 0)
        return g_TextureSwapCache.m_entries[m_index][index].m_frame == (tri->m_swap.m_flags & 7) - 1;
    return false;
}

inline void CCompartment::TextureSwap(int index) {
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

