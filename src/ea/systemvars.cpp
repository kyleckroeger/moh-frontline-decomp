// systemvars.cpp (data only): REAL's system globals. The file record systemvars.cpp opens
// the original's .data at 0x80193350 (the timer and vertical-blank callback slots,
// src/ea/inittmr.cpp, initvblt.cpp, all empty), its .sdata at 0x8034e658 (REALabortmessage,
// the abort hook, set to SYSTEM_abortmessage, src/ea/abortmsg.cpp) and its .sbss at
// 0x8034f3e0 (the tick counters and timer rate), and has no code.

extern "C" void SYSTEM_abortmessage(const char* format, ...);

void (*vbltmrsub[8])(void) = {0};
void (*tmrsub[8])(void) = {0};

void (*REALabortmessage)(const char*, ...) = SYSTEM_abortmessage;

volatile int vblticks;
int TIMERhz;
volatile int ticks;
volatile int libticks;
