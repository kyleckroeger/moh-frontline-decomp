// A texture pack: a name table sorted for bsearch and a parallel table of
// textures, both stored as offsets from the pack and fixed up on construction.
class ShapeFile;

#include "game/CTexture.h"


#include "game/CTexturePack.h"

extern "C" {
void* bsearch(const void*, const void*, unsigned long, unsigned long, int (*)(const void*, const void*));
int stricmp(const char*, const char*);
}
void DebugMsg(const char*, ...);

template <class T> void offsetPtr(T*& pointer, int base) {
    if (pointer)
        pointer = reinterpret_cast<T*>(reinterpret_cast<int>(pointer) + base);
}

// The linked image keeps one copy of offsetPtr<void> (emitted with
// propdat.cpp); this file's own weak copy was dropped by the linker, so the
// instantiation is declared here rather than generated.
template <> void offsetPtr<void>(void*&, int);

static int _tex_compare(const char*, const char*);

CTexture* CTexturePack::FindTexture(char* name) {
    char (*entry)[16] = static_cast<char (*)[16]>(
        bsearch(name, names, count, 16, reinterpret_cast<int (*)(const void*, const void*)>(_tex_compare)));
    if (entry)
        return textures[entry - names];
    DebugMsg("WARNING! Could not find \"%s\" in texture pack.\n", name);
    return 0;
}

CTexturePack::CTexturePack() {
    offsetPtr(names, GAME_ADDR32(this));
    offsetPtr(textures, GAME_ADDR32(this));
    for (unsigned int i = 0; i < count; i++) {
        offsetPtr(textures[i], GAME_ADDR32(this));
        if (textures[i]->m_shape)
            offsetPtr(textures[i]->m_shape, GAME_ADDR32(this));
        textures[i]->Set(static_cast<ShapeFile*>(textures[i]->m_shape), false);
    }
}

static int _tex_compare(const char* a, const char* b) {
    return stricmp(a, b);
}
