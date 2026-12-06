// A fragment of bsbifunc.cpp (0x8002a3e4): BIFunc_SEDEvent only pops its arguments from the script stack (the
// built-in record view follows bsbifunc_grenade.cpp). The classes
// and functions are named by the symbols. The rest of the file is in other
// units.
#include "game/BIFFile.h"

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_SEDEvent(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}
