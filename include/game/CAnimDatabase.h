// CAnimDatabase: the loaded animation files (g_AnimDB), two groups by object type, looked up for state callbacks,
// state info, animation and transition lists; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names), the size (176 bytes, g_AnimDB). Inferred: the result
// types and the members (animdb.cpp, which defines the functions).
#ifndef GAME_CANIMDATABASE_H
#define GAME_CANIMDATABASE_H

struct AnimFileFormat_t;
struct AnimFileStateAnimList_t;
struct AnimTranTransListArray_t;
class CAnimDebugFile;

// One object type's animation files.
struct AnimDatabaseGroup {
    unsigned short objecttype;
    unsigned long count;
    AnimFileFormat_t* files[20];
};

class CAnimDatabase {
public:
    CAnimDatabase();
    ~CAnimDatabase();
    void Init();
    void AddFile(AnimFileFormat_t*, CAnimDebugFile*);
    int GetStateCallbackID(unsigned long, unsigned short);
    void* GetStateInfo(unsigned long, unsigned short);
    void GetStateAnimList(unsigned long, unsigned long, AnimFileStateAnimList_t*);
    void GetTransList(unsigned long, unsigned long, AnimTranTransListArray_t*);
    AnimFileFormat_t* GetFileFromFileNum(unsigned long, unsigned short);
    // Inferred inline (no symbol), defined by animdb.cpp (z3): the group of an object type.
    inline AnimDatabaseGroup* FindGroup(unsigned long objecttype);

    AnimDatabaseGroup m_groups[2];
};

extern CAnimDatabase g_AnimDB;

#endif
