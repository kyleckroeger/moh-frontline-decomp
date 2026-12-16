// MEM_size: the size recorded in an allocation's block header.
#include "game/REALMemory.h"

extern "C" int MEM_size(void* address) {
    return ((MEMBLOCK*)((char*)address - 16))->size;
}
