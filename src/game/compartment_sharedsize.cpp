// A fragment of compartment.cpp (0x80075b88): CCompartment::GetSharedSize
// returns the shared compartment size; CCompartment::LoadShared finds the
// level's shared compartment header (resource type 3) and collision
// database (type 2), loads both from the level big file into g_GlobalCpt
// (the header's size into g_SharedCompartmentSize), runs the compartment
// Init, initialises its collision object and the surface types from the
// database, and clears g_TextureSwapCache (the inline GlobalReset). The
// classes and functions are named by the symbols; g_SharedCompartmentSize,
// g_GlobalCpt and g_TextureSwapCache are file-local in the original and
// declared extern here (the size's type inferred).
// The resource views (the file record at +8, its name at +4) follow
// skybox_textures.cpp, the compartment members and cache layout follow
// compartment_reset.cpp; the resource type values and the loaded files'
// roles are inferred from the calls. The rest of the file is in other units.
#include "game/LevelFileContents.h"
class CDB;

void* TLT_LoadFileFromLevelBigFile(const char*, int*);

class CPTHeader;

#include "game/CTextureSwapCache.h"

extern CTextureSwapCache g_TextureSwapCache;


#include "game/CSurfaceType.h"


#include "game/CVector3.h"
#include "game/CCompartment.h"

// GlobalReset (out of line in compartment_reset.cpp) is auto-inlined into LoadShared in the original file.
inline void CCompartment::GlobalReset() { g_TextureSwapCache.Clear(); }

extern int g_SharedCompartmentSize; // file-local in the original
extern CCompartment g_GlobalCpt;

int CCompartment::GetSharedSize() {
    return g_SharedCompartmentSize;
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
