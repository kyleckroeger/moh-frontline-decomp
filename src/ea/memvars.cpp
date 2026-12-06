// memvars.cpp (data only): REAL's memory class table, one MEMCLASS pointer per class id
// (the low six bits of an allocation's flags; src/ea/resize.cpp, memclass.cpp). The file
// record memvars.cpp opens the original's .bss at 0x8033ee20 and has no code.

struct MEMCLASS;

MEMCLASS* memclass[64];
