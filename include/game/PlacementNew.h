// The global placement operator new (inline, no symbol in the original), shared by every file that constructs an
// object in place (DwiContainers.h, the object factories and pools). On PC it comes from the host's C++ library.
#ifndef GAME_PLACEMENTNEW_H
#define GAME_PLACEMENTNEW_H

#ifdef GAME_HOST_LIBC
#include <new>  // placement new, from the host's C++ library on PC
#else
inline void* operator new(unsigned long, void* p) { return p; }
#endif

#endif
