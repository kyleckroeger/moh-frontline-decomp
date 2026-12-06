// unassigned: initialised globals whose original file is not known (no file
// map range covers them, and their neighbours in the original don't settle it). Each
// comment names the neighbours. Checked by research/tools/check_data.py.

// .sdata2, between capsule.cpp's and collision.cpp's constants.
extern const float CONTACT_EPSILON;
extern const float CONTACT_EPSILON_SQRD;
const float CONTACT_EPSILON = 0.015625f;
const float CONTACT_EPSILON_SQRD = 0.000244140625f;

// .sdata2, between jaw_controller.cpp's and player.cpp's constants.
extern const float DEFAULT_FOV;
const float DEFAULT_FOV = 35.0f;

// .sdata2, between weaponfactory.cpp's and scene.cpp's constants.
extern const float TIME_STEP_EPSILON;
const float TIME_STEP_EPSILON = 0.015625f;

// .sdata, after destructor_queue.cpp's RTTI records and before ShellMenu.cpp's globals:
// the scratch pad's bounds, the controllers and the player count.
extern unsigned char g_scratch_pad[0x4000];
void* SPR_BEGIN = g_scratch_pad;
void* SPR_END = g_scratch_pad + 0x4000;
int g_PauseScreenLockedController = -1;
int g_FinalSinglePlayerController = -1;
int g_NumPlayers = 1;

// .sdata, after camera.cpp's RTTI records, before fader.cpp's.
int g_soundStreamRequest = -1;

// .sdata, after pumhandler.cpp's globals, before animated_volume.cpp's RTTI records.
// UserInterface_xfilestime.cpp reads it as a float.
float alpha = 128.0f;

// --- EA libraries ---------------------------------------------------------------

// Font: the current driver starts as the null driver (src/ea/fontnull.cpp). .sdata,
// between filedev.cpp's and memclass.cpp's data.
struct FONTDRIVER;
extern FONTDRIVER FONTnulldriver;

// .data, zero but initialised. The file map places it in hlafile.cpp, but only the font
// units use it. View from src/ea/fontdraw.cpp.
struct FONT;
struct FONTBATCH;
struct FONTDRIVEREXT {
    void* unknown00;
    void (*drawbatch)(FONT*, FONTBATCH*, int);
    void* unknown08;
    void (*drawbatchuser)(FONT*, FONTBATCH*, int, void*, int);
    unsigned char unknown10[12];
};

// .data, right after FONTcurrentdriverext: the built-in font, a whole "FNTG" font file
// (0x1cf0 bytes, no pointers). Read by src/ea/fontinit.cpp.

// File system options: the first word 12, no allocator hooks. .data; the file map places
// it in SISamplingRate.c, but only the file system units use it. View from src/ea/hlafile.cpp.
struct FILESYSOPTSVIEW {
    int unknown00;
    void* (*malloc)(const char*, int, int);
    int (*mfree)(void*);
};
FILESYSOPTSVIEW gFileSysOpts = {12, 0, 0};

// MPEG decoder tables (.data). The file map places them in hwvideodisplaylist.cpp, but
// only the EA MPEG decoder units (gethdr, getblk, getpic) use them. MPDscan holds the
// zig-zag and alternate scans, MPDdefault_intra_quantizer_matrix the MPEG-2 default intra
// matrix, MPDnon_linear_quantizer_scale the MPEG-2 non-linear quantiser scale.

// Sound library (.data, .sdata): between exit.cpp's and spantoaz.c's data. The author
// string, the AEMS component table (each component type's update function and record
// sizes; layout inferred), the async bank loader's state (priority 100) and sndcents (the
// pitch cents table, src/ea/scalcpitch.c).

struct AEMSCOMPDYNAMIC;
struct MODULE;
void AEMSI_updateinparam(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatetrigger(AEMSCOMPDYNAMIC*, MODULE*);
void SNDAEMSI_updateplayer(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updaterangetrig(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updateenvelope(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatecounter(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updaterandom(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatemux(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatedemux(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updateadd(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatesubtract(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatescale(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatemultiply(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatedivide(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatemodulo(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatetable(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatedelaytrig(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatedelayline(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatestatic(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updateoscillator(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatewarp(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatemax(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatemin(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatestategen(AEMSCOMPDYNAMIC*, MODULE*);
void SNDAEMSI_updatedestroy(AEMSCOMPDYNAMIC*, MODULE*);
void SNDAEMSI_updatesend(AEMSCOMPDYNAMIC*, MODULE*);
void AEMSI_updatetable2(AEMSCOMPDYNAMIC*, MODULE*);
void SNDAEMSI_updateramp(AEMSCOMPDYNAMIC*, MODULE*);
void SNDAEMSI_updatemerge(AEMSCOMPDYNAMIC*, MODULE*);

struct AEMSCOMPINFOVIEW { // inferred: src/ea/saems.c view
    void (*update)(AEMSCOMPDYNAMIC*, MODULE*);
    unsigned char definitionSize;
    unsigned char componentSize;
    unsigned short unknown06;
};


struct SndBankLoadView;
struct SndBankAsyncView { // view from src/ea/sbasync.c
    SndBankLoadView* load;
    int priority;
    int unknown08;
};


// .sdata, after saemsmbf.c's globals: the default envelope (stpparse.c).

// .sdata, after animplayer.cpp's RTTI records: the path player's volume scale and bank
// service flags (path_*.c).
signed char volscale = 100;
unsigned char bankservice = 0x20;

// --- MSL ----------------------------------------------------------------------------
// .sdata, after rand.c's data. MSL's float.c defines these (infinity and NaN bits).
unsigned long __float_nan[1] = {0x7fffffff};
unsigned long __float_huge[1] = {0x7f800000};
