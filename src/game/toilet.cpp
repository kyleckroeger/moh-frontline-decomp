// toilet.cpp, the whole file (0x8001cca8..0x8001e090 without the weak hash
// map destructor, which toilet_hashmap.cpp places). The file loads the level's
// data. TLT_Init loads the level big file (its name built from the mission and
// stage, TLT_LoadFileNormal inlined), the level contents, re-adds the
// compartment big file and loads its header, then sizes the file's string
// repository for the level big file's entry count; TLT_Shutdown frees and
// clears all of it. The big-file loaders (level, shell, slides, shell-briefing
// log) drop anything up to a device colon with a DEBUG warning, then look the
// name (without its directories) up in their big file, or (slides) mount the
// slides big file around a sized load; the level loader falls back to
// TLT_LoadFileNormal (inlined). Their colon test is written with an else
// branch that re-assigns the name and a separate increment ('n = p; n++;'):
// the original keeps that empty block ('bne; b') and computes the stripped
// name before the warning call. The level-contents table is searched for the
// next resource of a type (optionally with a value in its data;
// TLT_FindNextResourceByTypeAndVal ignores its start argument and searches
// from the beginning); the compartment name and size functions look up the
// type-0 entries with the doubled index (plus one for the CPT entry).
// TLT_LoadLevelContentsFile loads levelfile.lfc through the level loader
// (inlined), swaps the header's four words and every entry's words to big
// endian, checks the version (1) and checksum (0x858cd), turns the offsets
// into pointers (pair values of type 0 or 4 too) and sets the table globals.
// TLT_LoadFromRepository loads through the level loader (inlined) and reports
// whether the data is already in the repository hash map, adding it when it
// is not (the test is a small inline helper with the iterator in it,
// InRepository, inferred). __sinit_toilet_cpp clears the repository and
// registers its weak destructor.
//
// The file is compiled with -inline deferred,auto: functions are emitted in
// reverse source order, so the source runs from the end of the image to its
// start, and functions inlined into earlier-emitted ones come later in the
// source. TLT_GetLevelFileName (inferred name) is a gap function (accepted
// form, docs/Remaining.md 2026-11-13), stripped at link as the original's
// was: the "data/%d/%d_%d/%s" format TLT_Init uses twice sits in the
// original's .rodata between TLT_LoadFromRepository's warning and
// TLT_LoadLevelContentsFile's messages, so it was created by a function
// emitted between those two, and its local label (@512) follows
// TLT_LoadFromRepository's records by a few labels. TLT_Init's two sprintf
// calls are that helper inlined. Function, type and global names come from
// the symbols; ChangeEndian is inferred. The file's header, entries and pairs
// are the shared on-disc structs of game/LevelFileContents.h (32-bit offset
// fields as GAME_PTR32/GAME_ADDR32; ChangeEndian is empty where the port
// defines GAME_LITTLE_ENDIAN).
// The .sbss globals are defined elsewhere in this project (the file-local
// ones are referenced as local externals).
// Header-defined hash-table primes; every unit that includes the header carries a copy.
#include "game/DwiHashMap.h"
#include "game/LevelFileContents.h"

extern "C" {
int sprintf(char*, const char*, ...);
char* strchr(const char*, int);
char* strcpy(char*, const char*);
int FILE_sizez(const char*);
char* FILE_loadz(const char*, int);
void* BIG_locateentryz(void*, const char*, int, int*, int*);
char* BIG_locate(void*, const char*);
void FILESYS_addbigsync(const char*, int, int, int*);
void FILESYS_delbigsync(int, int);
void* FILE_loadbigheader(const char*, int);
char* FILE_loadsize(const char*, int*, int);
int BIG_count(void*);
}
void DebugMsg(const char*, ...);

static char* szTLT_LevelContentsFileName = "levelfile.lfc";
static char* szTLT_LevelBigFileName = "level.viv";
static char* szTLT_CompartmentBigFileName = "comp.viv";
static char* szTLT_SlidesBigFileName = "slides.viv";

struct LevelFileContentsStruct_;
// The file's globals in the original's section order.
char* g_pLevelBigFile;
char* g_pShellBriefingLogBigFile;
int g_LevelBigFileSize;
int g_ShellBriefingLogBigFileSize;
static void* g_pCompartmentBigFileHeader;
static int g_CompartmentBigFile;
static LevelFileContentsStruct_* g_pLevelFileContentsArray;
static int* g_pNumLevelFileContents;
static LevelFileContentsStruct_* g_pLevelFileContentsEndMarker;
extern char* g_pLevelBigFile;
extern char* g_pShellBriefingLogBigFile;
extern int g_LevelBigFileSize;
extern int g_ShellBriefingLogBigFileSize;
extern void* g_pCompartmentBigFileHeader;
extern int g_CompartmentBigFile;
extern LevelFileContentsStruct_* g_pLevelFileContentsArray;
extern int* g_pNumLevelFileContents;
extern LevelFileContentsStruct_* g_pLevelFileContentsEndMarker;

static dwi::hash_map<char*, char*> g_Repository;

char* TLT_LoadFileNormal(const char*, int*, int);
void TLT_LoadLevelContentsFile(int, int);
void TLT_GetLevelFileName(char*, int, int, const char*);

void TLT_Init(int mission, int stage) {
    char name[128];
    char compartment[128];
    if (g_pLevelBigFile)
        MEM_free(g_pLevelBigFile);
    TLT_GetLevelFileName(name, mission, stage, szTLT_LevelBigFileName);
    g_pLevelBigFile = TLT_LoadFileNormal(name, &g_LevelBigFileSize, 0);
    TLT_LoadLevelContentsFile(mission, stage);
    if (g_CompartmentBigFile)
        FILESYS_delbigsync(g_CompartmentBigFile, 100);
    TLT_GetLevelFileName(compartment, mission, stage, szTLT_CompartmentBigFileName);
    FILESYS_addbigsync(compartment, 1024, 100, &g_CompartmentBigFile);
    g_pCompartmentBigFileHeader = FILE_loadbigheader(compartment, 1024);
    g_Repository.Resize(BIG_count(g_pLevelBigFile));
}

void TLT_Shutdown() {
    if (g_pLevelBigFile) {
        MEM_free(g_pLevelBigFile);
        g_pLevelBigFile = 0;
    }
    if (g_pCompartmentBigFileHeader) {
        MEM_free(g_pCompartmentBigFileHeader);
        g_pCompartmentBigFileHeader = 0;
    }
    if (g_CompartmentBigFile) {
        FILESYS_delbigsync(g_CompartmentBigFile, 100);
        g_CompartmentBigFile = 0;
    }
    g_pLevelFileContentsArray = 0;
    g_pLevelFileContentsEndMarker = 0;
    g_pNumLevelFileContents = 0;
    g_LevelBigFileSize = 0;
}

inline char* LoadFromBig(char* big, const char* name, int* size) {
    const char* q = strchr(name, '\\');
    while (q) {
        name = q + 1;
        q = strchr(name, '\\');
    }
    int offset;
    if (big) {
        if (BIG_locateentryz(big, name, 0, &offset, size))
            return BIG_locate(big, name);
    }
    return 0;
}

char* TLT_LoadFileFromLevelBigFile(const char* name, int* size) {
    const char* n;
    const char* p = strchr(name, ':');
    if (!p) {
        n = name;
    } else {
        n = p;
        n++;
        DebugMsg("WARNING: When loading from a big file, strip off the %s part.\nSince it's a DEBUG build, I'll do it for you\n", "");
    }
    char* file = LoadFromBig(g_pLevelBigFile, n, size);
    if (!file)
        file = TLT_LoadFileNormal(n, size, 0);
    return file;
}

char* TLT_LoadFileFromShellBigFile(const char* name, int* size) {
    const char* p = strchr(name, ':');
    {
        const char* n = name;
        if (!p) {
            n = name;
        } else {
            n = p;
            n++;
            DebugMsg("WARNING: When loading from a big file, strip off the %s part.\nSince it's a DEBUG build, I'll do it for you\n", "");
        }
        name = n;
    }
    return LoadFromBig(g_pLevelBigFile, name, size);
}

char* TLT_LoadFileFromSlidesBigFile(const char* name, int* size) {
    char path[140];
    int handle;
    const char* p = strchr(name, ':');
    {
        const char* n = name;
        if (!p) {
            n = name;
        } else {
            n = p;
            n++;
            DebugMsg("WARNING: When loading from a big file, strip off the %s part.\nSince it's a DEBUG build, I'll do it for you\n", "");
        }
        name = n;
    }
    sprintf(path, "data/shell/%s", szTLT_SlidesBigFileName);
    FILESYS_addbigsync(path, 1024, 100, &handle);
    g_pCompartmentBigFileHeader = FILE_loadbigheader(path, 1024);
    char* file = FILE_loadsize(name, size, 1024);
    FILESYS_delbigsync(handle, 100);
    MEM_free(g_pCompartmentBigFileHeader);
    g_pCompartmentBigFileHeader = 0;
    return file;
}

char* TLT_LoadFileFromShellBriefingLogBigFile(const char* name, int* size) {
    const char* p = strchr(name, ':');
    {
        const char* n = name;
        if (!p) {
            n = name;
        } else {
            n = p;
            n++;
            DebugMsg("WARNING: When loading from a big file, strip off the %s part.\nSince it's a DEBUG build, I'll do it for you\n", "");
        }
        name = n;
    }
    return LoadFromBig(g_pShellBriefingLogBigFile, name, size);
}

void TLT_LoadShellBriefingLogBigFile(int mission, int stage) {
    char name[128];
    sprintf(name, "data/shell/%d_%d_blog.viv", mission, stage);
    g_pShellBriefingLogBigFile = TLT_LoadFileNormal(name, &g_ShellBriefingLogBigFileSize, 0);
}

void TLT_UnLoadShellBriefingLogBigFile() {
    if (g_pShellBriefingLogBigFile) {
        MEM_free(g_pShellBriefingLogBigFile);
        g_pShellBriefingLogBigFile = 0;
        g_ShellBriefingLogBigFileSize = 0;
    }
}

LevelFileContentsStruct_* TLT_FindNextResourceByType(TLTResourceID type, LevelFileContentsStruct_* previous) {
    if (previous >= g_pLevelFileContentsEndMarker)
        return 0;
    LevelFileContentsStruct_* entry = previous ? previous + 1 : g_pLevelFileContentsArray;
    for (; entry < g_pLevelFileContentsEndMarker; entry++) {
        if (entry->type == type)
            return entry;
    }
    return 0;
}

LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID type, int index, int value, LevelFileContentsStruct_*) {
    LevelFileContentsStruct_* entry = 0;
    for (;;) {
        entry = TLT_FindNextResourceByType(type, entry);
        if (!entry)
            break;
        if (value == entry->data[index].value)
            return entry;
    }
    return 0;
}

void TLT_CloseFile(void* file) {
    if ((char*)file >= g_pLevelBigFile && (char*)file < g_pLevelBigFile + g_LevelBigFileSize)
        return;
    if ((char*)file >= g_pShellBriefingLogBigFile && (char*)file < g_pShellBriefingLogBigFile + g_ShellBriefingLogBigFileSize)
        return;
    MEM_free(file);
}



void GetCompartmentCDBNameFromIndex(int index, char* name, int) {
    LevelFileContentsStruct_* entry = TLT_FindNextResourceByTypeAndVal((TLTResourceID)0, 1, index * 2, 0);
    if (!entry)
        name[0] = 0;
    else
        sprintf(name, "%s", GAME_FROM_ADDR32(char, entry->data[0].value));
}

void GetCompartmentCPTNameFromIndex(int index, char* name, int) {
    LevelFileContentsStruct_* entry = TLT_FindNextResourceByTypeAndVal((TLTResourceID)0, 1, index * 2 + 1, 0);
    if (!entry)
        name[0] = 0;
    else
        sprintf(name, "%s", GAME_FROM_ADDR32(char, entry->data[0].value));
}

int GetCompartmentSizeFromIndex(int index) {
    if (!g_pCompartmentBigFileHeader)
        return -1;
    LevelFileContentsStruct_* cdb = TLT_FindNextResourceByTypeAndVal((TLTResourceID)0, 1, index * 2, 0);
    if (!cdb)
        return -1;
    char* cdbName = GAME_FROM_ADDR32(char, cdb->data[0].value);
    LevelFileContentsStruct_* cpt = TLT_FindNextResourceByTypeAndVal((TLTResourceID)0, 1, index * 2 + 1, 0);
    if (!cpt)
        return -1;
    char* cptName = GAME_FROM_ADDR32(char, cpt->data[0].value);
    int offset;
    int cdbSize;
    int cptSize;
    if (!BIG_locateentryz(g_pCompartmentBigFileHeader, cdbName, 0, &offset, &cdbSize))
        return -1;
    if (!BIG_locateentryz(g_pCompartmentBigFileHeader, cptName, 0, &offset, &cptSize))
        return -1;
    return cdbSize + cptSize;
}

void TLT_InitResourceType(void (*init)(LevelFileContentsStruct_*), TLTResourceID type) {
    for (LevelFileContentsStruct_* entry = TLT_FindNextResourceByType(type, 0); entry;
         entry = TLT_FindNextResourceByType(type, entry))
        init(entry);
}

char* TLT_LoadFileNormal(const char* name, int* size, int flags) {
    char path[256];
    const char* file = strchr(name, ':');
    if (file == 0)
        file = name;
    else
        file = file + 1;
    sprintf(path, "%s", file);
    if (size)
        *size = FILE_sizez(path);
    return FILE_loadz(path, flags | 1024);
}

inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

void TLT_LoadLevelContentsFile(int, int) {
    char name[256];
    int size;
    strcpy(name, szTLT_LevelContentsFileName);
    LevelFileContentsHeader* header = (LevelFileContentsHeader*)TLT_LoadFileFromLevelBigFile(name, &size);
    ChangeEndian(header->version);
    ChangeEndian(header->checksum);
    ChangeEndian(header->count);
    ChangeEndian(*(int*)&header->entries);
    if (header->version != 1) {
        DebugMsg("Error: version check failed on level contents file\n");
        DebugMsg("       Engine is version %d.  File is version %d.\n", 1, header->version);
    }
    if (header->checksum != 0x858cd) {
        DebugMsg("Error: checksum failed on level contents file\n");
        DebugMsg("       Engine checksum = %d.  File checksum = %d.\n", 0x858cd, header->checksum);
        DebugMsg("Use Toilet to generate a new tltheader.h for the engine or get a new definition.crd and reprocess your level\n");
    }
    header->entries = GAME_FROM_ADDR32(LevelFileContentsStruct_, GAME_ADDR32(header) + *(int*)&header->entries);
    g_pLevelFileContentsArray = header->entries;
    g_pNumLevelFileContents = (int*)header->count;
    for (int i = 0; i < header->count; i++) {
        LevelFileContentsStruct_* entry = &g_pLevelFileContentsArray[i];
        ChangeEndian(*(int*)&entry->type);
        ChangeEndian(entry->count);
        ChangeEndian(*(int*)&entry->data);
        entry->data = GAME_FROM_ADDR32(TLTPair, GAME_ADDR32(header) + *(int*)&entry->data);
        for (int j = 0; j < entry->count; j++) {
            ChangeEndian(entry->data[j].type);
            ChangeEndian(entry->data[j].value);
            TLTPair* pair = &entry->data[j];
            if ((pair->type == 0 || pair->type == 4) && *(unsigned int*)&pair->value)
                pair->value = GAME_ADDR32(header) + pair->value;
        }
    }
    g_pLevelFileContentsEndMarker = g_pLevelFileContentsArray + header->count;
}

/* inferred: gap function (see the file comment), stripped at link. */
void TLT_GetLevelFileName(char* name, int mission, int stage, const char* file) {
    sprintf(name, "data/%d/%d_%d/%s", mission, mission, stage, file);
}

static inline bool InRepository(char* data) {
    dwi::hash_map<char*, char*>::iterator it = g_Repository.find(data);
    return it != g_Repository.end();
}
char* TLT_LoadFromRepository(const char* name, int* size, bool* cached) {
    char* data = TLT_LoadFileFromLevelBigFile(name, size);
    *cached = false;
    if (data) {
        *cached = InRepository(data);
        if (!*cached)
            g_Repository.insert(data, data);
    }
    return data;
}
