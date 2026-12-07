// CTextureSwapCache: per compartment (32 rows) and per texture-swap triangle (512 entries), the swap state that
// survives a compartment being unloaded, and each row's in-use byte; shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the name and the out-of-line destructor (__dt__17CTextureSwapCacheFv, compartment.cpp, which
// has nothing to destroy); the cache itself is compartment.cpp's file-local g_TextureSwapCache (0x8020 bytes), which the
// fragments declare extern. Inferred: the entry record (16 bits: the frame in the top three bits, an active bit and a
// 12-bit index; compartment_init/_reset/_sharedsize), the row bytes at +0x8000, the inline constructor (inlined into
// compartment.cpp's __sinit) and the inline Clear (GlobalReset's body; compartment_reset, compartment_sharedsize).
#ifndef GAME_CTEXTURESWAPCACHE_H
#define GAME_CTEXTURESWAPCACHE_H

struct STextureSwapEntry {
    unsigned short m_frame : 3;
    unsigned short m_active : 1;
    unsigned short m_index : 12;
};

class CTextureSwapCache {
public:
    CTextureSwapCache() {
        for (int i = 0; i < 32; i++) {
            m_rows[i] = 0;
            for (int j = 0; j < 512; j++) {
                m_entries[i][j].m_frame = 0;
                m_entries[i][j].m_index = 0;
                m_entries[i][j].m_active = 0;
            }
        }
    }
    ~CTextureSwapCache();
    void Clear() {
        for (int i = 0; i < 32; i++) {
            m_rows[i] = 0;
            for (int j = 0; j < 512; j++) {
                m_entries[i][j].m_frame = 0;
                m_entries[i][j].m_index = 0;
                m_entries[i][j].m_active = 0;
            }
        }
    }

    STextureSwapEntry m_entries[32][512];
    unsigned char m_rows[32];                   // +0x8000
};

#endif
