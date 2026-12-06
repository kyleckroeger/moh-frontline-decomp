// filesysopts.cpp (data only): the file system options. The file record filesysopts.cpp
// opens the original's .data at 0x80190f38 (gFileSysOpts) and has no code. The first word
// is 12; the async file buffer allocator hooks start empty. View from src/ea/hlafile.cpp;
// the member names are inferred.

struct FILESYSOPTSVIEW {
    int unknown00;
    void* (*malloc)(const char*, int, int);
    int (*mfree)(void*);
};

FILESYSOPTSVIEW gFileSysOpts = {12, 0, 0};
