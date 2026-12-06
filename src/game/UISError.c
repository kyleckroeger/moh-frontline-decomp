// UISError.c (data only): the UI script runtime's error hook. The file record UISError.c
// opens the original's .sbss at 0x8034ea88 (RuntimeErrorFnc) and has no code; UIStudio.c
// clears it. The hook's signature is not known.

typedef void (*UISErrorFnc_t)();

UISErrorFnc_t RuntimeErrorFnc;
