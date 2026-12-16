#ifndef GAME_REALTHREAD_H
#define GAME_REALTHREAD_H

/* EA's REAL library, threads (mutex2.cpp, signals.cpp, threads.cpp, inittmr.cpp, timerthread.cpp) on the SDK's. The names SIGNAL and
   MUTEX are inferred from the functions', TIMERMSG comes from the symbols. */
#include <dolphin/os.h>

struct MUTEX {
    int unknown00;                   /* only MUTEX_destroy writes it: 0xdeadbeef */
    OSMutex mutex;
};

struct SIGNAL {
    int unknown00;                   /* not used */
    OSMessageQueue queue;
    void* message[1];
};

/* to the timer thread: 0 runs the timers, 1 the vertical-retrace timers, 2 stops it */
enum TIMERMSG {};

#endif
