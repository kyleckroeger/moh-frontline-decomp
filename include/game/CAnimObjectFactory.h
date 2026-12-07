// CAnimObjectFactory: the pool the level's animated objects are allocated from, with their definitions (meshes,
// textures) sorted by crc (g_AnimObjFactory); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the functions and EObjectClass (mangled names), the size (28 bytes, g_AnimObjFactory).
// Inferred: the result types and the members and their names (AnimObjFactory.cpp, which defines the functions; its
// second names for +0x0c and +0x14 were anonymous unions, which renumber the labels of every includer, so the header
// keeps one name each).
#ifndef GAME_CANIMOBJECTFACTORY_H
#define GAME_CANIMOBJECTFACTORY_H

class CAnimObject;
class CAnimObjDef;
class CTexturePack;
struct LevelFileContentsStruct_;

#ifndef GAME_EOBJECTCLASS
#define GAME_EOBJECTCLASS
enum EObjectClass {};
#endif

class CAnimObjectFactory {
public:
    CAnimObjectFactory();
    void Init(unsigned long, char*);
    void Shutdown();
    void Reset();
    void SetLargestObjectSize(int size);
    void ReleaseObject(CAnimObject* object);
    CAnimObject* AllocateObject(unsigned long, EObjectClass);
    void InitPlayerWeaponFromLevelContentsStruct(LevelFileContentsStruct_*, int);
    void InitAnimObjectFromLevelContentsStruct(LevelFileContentsStruct_*, int);

    CAnimObjDef* m_entries;                 // +0x00: the definitions, sorted by crc
    char* m_pool;
    CAnimObject* m_free;                    // +0x08: the free list
    CTexturePack* m_texturePack;
    int m_objectSize;                       // +0x10
    unsigned int m_numDefs;
    int m_maxObjects;                       // +0x18
};

extern CAnimObjectFactory g_AnimObjFactory;

#endif
