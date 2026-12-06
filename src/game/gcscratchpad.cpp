// gcscratchpad.cpp (data only): the 16 KB scratch pad and its bounds. The file record
// gcscratchpad.cpp opens the original's .bss at 0x801f30e0 (g_scratch_pad) and its .sdata
// at 0x8034e2c0 (SPR_BEGIN, SPR_END), and has no code. Users take SPR_BEGIN as a work
// buffer (AIObject_visionseek's A* queue, scene_cmppairs' active list). The scratch pad's
// element type is not known; bytes.

unsigned char g_scratch_pad[0x4000];
void* SPR_BEGIN = g_scratch_pad;
void* SPR_END = g_scratch_pad + 0x4000;
