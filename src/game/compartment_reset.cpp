// A fragment of compartment.cpp (0x80076c0c): CCompartment::Reset clears
// each of the header's items (a byte at +41 and a flag bit of +43, and +20
// copied back to +8); CCompartment::GlobalReset clears the file-local
// g_TextureSwapCache (every entry's fields and each row's trailing byte);
// CCompartment::Init(int, char*, CPTHeader*, CDB*) stores its arguments,
// initialises the collision object (+40) from the database and runs the
// other Init. CCompartment, CPTHeader, CDB and CCDBObject are named by the
// mangled symbols; the header's item list (+40, count +44), the item fields,
// the cache entry's bitfields (3, 1 and 12 bits) and the members are inferred
// from offsets; the cache layout follows compartment_texswap.cpp (declared
// extern here). The rest of the file is in other units.
class CDB;

#include "game/CPTFile.h"

#include "game/CTextureSwapCache.h"

extern CTextureSwapCache g_TextureSwapCache;

#include "game/CCDBObject.h"


#include "game/CCompartment.h"


void CCompartment::Reset() {
    for (int i = 0; i < m_header->m_numSwaps; i++) {
        CPTTexSwap* item = m_header->m_swaps[i];
        item->m_countdown = 0;
        item->m_swap.m_bits.m_reverse = 0;
        item->m_bin = item->m_alternate[0];
    }
}

void CCompartment::GlobalReset() {
    g_TextureSwapCache.Clear();
}

void CCompartment::Init(int index, char* buffer, CPTHeader* header, CDB* database) {
    m_index = index;
    m_buffer = buffer;
    m_header = header;
    m_database = database;
    m_cdb.Init(m_database);
    Init();
}
