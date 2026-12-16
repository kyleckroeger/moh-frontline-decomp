// filesysopts.cpp (data only): the file system options. The file record filesysopts.cpp opens the
// original's .data at 0x80190f38 (gFileSysOpts) and has no code. The async file buffer allocator
// hooks start empty.
#include "game/FILESYS.h"

FILESYSOPTSVIEW gFileSysOpts = {12, 0, 0};
