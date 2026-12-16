#ifndef GAME_FONTDRIVER_H
#define GAME_FONTDRIVER_H

/* EA's font library: what a font driver provides. FONTnulldriver, FONTcurrentdriver and FONTcurrentdriverext are named by their symbols,
   the types and members are inferred from the calls. */
struct FONT;
struct FONTCHAR;

struct FONTDRIVER {
    void (*draw)(FONT*, const FONTCHAR*, float, float);
    void (*begin)(FONT*);            /* around each text */
    void (*end)(FONT*);
    void (*create)(void*);           /* FONT_create's and FONT_destroy's */
    void (*destroy)(void*);
};

/* one queued glyph of a batched draw */
struct FONTBATCH {
    FONTCHAR* glyph;
    float x;
    float y;
};

/* batched draws, without and with user data */
struct FONTDRIVEREXT {
    void* unknown00;
    void (*drawbatch)(FONT*, FONTBATCH*, int);
    void* unknown08;
    void (*drawbatchuser)(FONT*, FONTBATCH*, int, void*, int);
    unsigned char unknown10[12];
};

extern "C" {
extern FONTDRIVER FONTnulldriver;
extern FONTDRIVER* FONTcurrentdriver;
extern FONTDRIVEREXT FONTcurrentdriverext;
}

#endif
