#ifndef GAME_FILEHANDLE_H
#define GAME_FILEHANDLE_H

/* An open file, shared by EA's file system (filesys.cpp) and its device (filedev.cpp). HANDLE_def is named by the mangled symbols, its
   members are inferred. */
#ifdef GAME_HOST_LIBC
#include <cstdio>  // the host's FILE functions on PC (research/notes/sdk-views.md)
#else
namespace std {
struct _FILE;
typedef _FILE FILE;
}
#endif
#define GAME_SDK_NO_LIBC
#include <dolphin/os.h>
#include <dolphin/dvd.h>

struct BIGFILEVIEW;

struct HANDLE_def {
    int type;                        /* 1: an entry of a big file, 2: a disc file, 3: a host file */
    unsigned char used;
    char name[255];
    int size;
    union {
        struct {
            BIGFILEVIEW* file;
            int offset;
        } big;
        std::FILE* file;
        DVDFileInfo dvd;
    };
};

#endif
