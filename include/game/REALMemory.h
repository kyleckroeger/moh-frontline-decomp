#ifndef GAME_REALMEMORY_H
#define GAME_REALMEMORY_H

/* EA's REAL library, memory: blocks and classes (mem*.cpp, resize.cpp) and pools of fixed-size elements (bmem.cpp). The type names
   come from the mangled symbols (but BNode), the members are inferred. */

/* a block's header (16 bytes, then its data); a free block continues with its links in the free list, which is in address order */
struct MEMBLOCK {
    unsigned short magic;            /* 'BM' allocated, 'BF' free, 'BO' taken off the free list, 'BS' the end of a list */
    unsigned short flags;            /* MB_..., and the class in the low six bits */
    int size;                        /* as asked for; a free block's whole length */
    MEMBLOCK* next;                  /* the neighbours in memory */
    MEMBLOCK* prev;
    MEMBLOCK* freenext;
    MEMBLOCK* freeprev;
};

/* The flags. mb_default shows the prefix, the names are inferred. */
static const int MB_FROMTOP = 0x100;
static const int MB_LARGEST = 0x200;
static const int MB_ALIGN2 = 0x400;              /* use the class's second alignment */
static const int MB_NAME = 0x1000;
static const int MB_SENTINEL = 0x2000;
static const int MB_FREE = 0x4000;
static const int MB_FIXED = 0x8000;

/* a memory class (92 bytes, in its first block) */
struct MEMCLASS {
    char name[8];
    MEMBLOCK* low;
    MEMBLOCK* high;
    MEMBLOCK free;                   /* the free list's ends */
    int align;                       /* a block's least alignment */
    int align2;                      /* with MB_ALIGN2 */
    int tailsize;                    /* bytes kept after each block's data (MEM_tailsize) */
    int flags;
    unsigned char locked;            /* it uses the mutex */
    int mutex[7];                    /* a MUTEX */
    void* osblock;                   /* what MEM_init allocated from the OS, or 0 */
};

extern MEMCLASS* memclass[64];

/* an element that is free */
struct BNode {
    BNode* next;
};

struct BList {
    BNode* head;
    BNode* tail;
};

struct BPool {
    BPool* next;
    unsigned int count;
};

/* elements of one size, in a ring of pools */
struct BPoolMan {
    BPool* next;
    BPool* tail;
    BList free;                      /* a ring too: its own address ends it */
    unsigned int size;
};

#endif
