// RCMP_SYSTEM::SetREALDefaults: route RCMP's allocation through the REAL memory manager.
#include "game/RCMP.h"

extern "C" {
void* MEM_allocalign(const char*, int, int, int, int);
int MEM_free(void*);
}

namespace RCMP {
void RCMP_SYSTEM::SetREALDefaults() {
    m_alloc = MEM_allocalign;
    m_free = MEM_free;
    m_allocFlags = 0;
}
}
