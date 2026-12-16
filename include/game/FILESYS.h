#ifndef GAME_FILESYS_H
#define GAME_FILESYS_H

/* EA's file system (filesys.cpp, and hlafile.cpp on top of it): the options. gFileSysOpts is named by its symbol, the members are
   inferred. */
struct FILESYSOPTSVIEW {
    int size;                        /* 12, this structure's */
    void* (*malloc)(const char*, int, int);
    int (*mfree)(void*);
};

extern FILESYSOPTSVIEW gFileSysOpts;

#endif
