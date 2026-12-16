// SNDSTRM_createtap: create a stream on the caller's file stream (tap mode).
#include "game/SNDTypes.h"

int SNDSTRMI_create(SNDPLAYOPTS*, int, int, void*, int, int, int);

extern "C" int SNDSTRM_createtap(int handle, SNDPLAYOPTS* opts, int requests, int packets, void* buffer, int size) {
    return SNDSTRMI_create(opts, requests, packets, buffer, size, handle, 1);
}
