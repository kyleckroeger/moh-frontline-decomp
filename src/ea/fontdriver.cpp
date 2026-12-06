// FONT_installdriver: select the font driver. The driver's type is unknown.
struct FONT;
struct FONTBATCH;
/* inferred: the current driver's extension hooks (view from fontdraw.cpp); zero at start */
struct FONTDRIVEREXT {
    void* unknown00;
    void (*drawbatch)(FONT*, FONTBATCH*, int);
    void* unknown08;
    void (*drawbatchuser)(FONT*, FONTBATCH*, int, void*, int);
    unsigned char unknown10[12];
};

extern "C" {
extern char FONTnulldriver[];

/* The current driver starts as the null driver (fontnull.cpp). */
void* FONTcurrentdriver = FONTnulldriver;
FONTDRIVEREXT FONTcurrentdriverext = {0};

void FONT_installdriver(void* driver) {
    FONTcurrentdriver = driver;
}
}
