#ifndef GAME_AEMS_H
#define GAME_AEMS_H

/* The AEMS (audio event module system) run-time state: saems.c owns sndaems, and saemsbnk.c and saemsstr.c play a player component's
   sound from a bank or a stream. sndaems, AEMSCOMPDYNAMICPLAYER and AEMSSTREAMSTATUS are named by the symbols; the other types and all
   members are inferred. */
#include "game/AEMSModuleBank.h"

struct AEMSSYSTEMVIEW;
struct AEMSCOMPDYNAMICPLAYER;

/* a connection: after each update the component's output is copied to another's input */
struct AEMSLINKVIEW {
    int* from;
    int* to;
};

/* a stream's pending request */
struct AEMSSTREAMREQUESTVIEW {
    AEMSCOMPDYNAMICPLAYER* player;
    int id;
    char* file;
    int start;
    int loop;                        /* the loop part's offset in the file, or -1 */
    unsigned char state;             /* 0: none, 1: to be queued, 2: likewise, and looping, 3: looping and queued */
};

/* A player component (kind 4). Its inputs: pitch, time, volume, azimuth, elevation, effect level, the sound's index, play (0 stop,
   1 play), low-pass, high-pass and (bank version 9+) dry level; the members from pitch on are the values last applied. */
struct AEMSCOMPDYNAMICPLAYER {
    AEMSPLAYERDEFVIEW* def;
    signed char connected;
    signed char placed;
    unsigned short linkCount;
    AEMSLINKVIEW* links;
    int* in;
    int out;                         /* 1 while it plays */
    int remaining;                   /* ms, 0x7fffffff if not known */
    int position;                    /* ms */
    int handle;                      /* the voice's or the stream request's */
    int queued;                      /* a looping stream's first request */
    int stream;                      /* or -1 */
    AEMSSTREAMREQUESTVIEW* request;  /* a looping stream's */
    unsigned short sound;            /* 0x4000 +: in the patch bank, 0x8000 +: the MIDI bank, 0xc000 +: a stream */
    unsigned char playing;           /* the play input last seen */
    unsigned char unknown2f;
    unsigned short pitch;
    unsigned short time;
    unsigned short azimuth;
    short elevation;
    unsigned short volume;
    unsigned short fx;
    unsigned short lowpass;
    unsigned short highpass;
    unsigned short dry;
};

/* a stream of the pool */
struct AEMSSTREAMSTATUS {
    char* buffer;
    int handle;
    int priority;
    AEMSCOMPDYNAMICPLAYER* player;
    AEMSSTREAMREQUESTVIEW request;
};

struct AEMSSTREAMPOOLVIEW {
    char* memory;
    int size;
    int count;
    int requests;                    /* each stream's request slots */
    AEMSSTREAMSTATUS** statuses;
};

struct SNDAEMSVIEW {
    int nextEvent;                   /* the next event's id */
    int period;                      /* ms between updates */
    AEMSSYSTEMVIEW* system;
    MODULEBANK** banks;              /* 16 */
    AEMSSTREAMPOOLVIEW* streams;
    int* globalState;
    void (*updatePlayerMidi)(AEMSCOMPDYNAMICPLAYER*);   /* the two MIDI hooks: no file in the game sets them */
    void (*stopPlayerMidi)(AEMSCOMPDYNAMICPLAYER*);
    void (*updatePlayerBank)(AEMSCOMPDYNAMICPLAYER*);
    void (*updatePlayerStream)(AEMSCOMPDYNAMICPLAYER*);
    unsigned char loading;           /* a module bank is (saemsmbf.c) */
    unsigned char unknown29[2];
    unsigned char handlerCount;
    void (*handlers[6])(int, int*);  /* called with the instance and the event that a send component makes */
};

extern SNDAEMSVIEW sndaems;

#endif
