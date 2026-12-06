// unassigned: its zero-initialised globals (0x1d1ba bytes), written by research/tools/bss_decls.py
// and checked by check_data.py. Views marked "view" hold the size only; real layouts come with the shared headers.

struct layer_data { unsigned char data[0xa48]; }; // view: size from the original
struct PATHSTATEVIEW { unsigned char data[0x1a8]; }; // view: size from the original
struct PADStatus { unsigned char data[0xc]; }; // view: size from the original
struct MEMCLASS;
struct SNDARAMVIEW { unsigned char data[0x10]; }; // view: size from the original
struct BSClass_struct;
struct CAIObject;
struct AnimSeqAnimInfo_t;
struct CBulletFactory;
struct CWeaponFactory;
typedef void (*UISErrorFnc_t)(); // view: the real signature is in the source that calls it
struct LibraryInfoView;
struct CStaticObject;
struct ISceneNode;
struct CSoundStream;
typedef void (*PADSamplingCallback)(); // view: the real signature is in the source that calls it
struct MIXFXHEADERVIEW;
struct SRCSTATE;
class CPerformanceCount {
public:
    static int m_ModeCounter0;
    static int m_ModeCounter1;
};

unsigned char g_scratch_pad[0x4000]; // no source names its type yet
PATHSTATEVIEW pfstates[4];
PADStatus vgPadStatus[4] __attribute__((aligned(32)));
PADStatus gPadStatus[4];
MEMCLASS* memclass[64];
char* g_pLevelBigFile;
char* g_pShellBriefingLogBigFile;
int g_LevelBigFileSize;
int g_ShellBriefingLogBigFileSize;
BSClass_struct* g_pcClassList;
int g_iGermanCreationQueueHeadIndex;
int g_iGermanCreationQueueTailIndex;
int g_iAIObjectCount;
UISErrorFnc_t RuntimeErrorFnc;
float g_fScriptExplosionVelocityScaleOnPlayer;
float g_fScriptExplosionHeightScaleOnPlayer;
CStaticObject* g_pStaticObjectGrenade;
CStaticObject* g_pStaticObjectBazooka;
CStaticObject* g_pStaticObjectStickGrenade;
CStaticObject* g_pStaticObjectKnife;
CStaticObject* g_pStaticObjectWrench;
CSoundStream* pSoundStream;
bool g_bIsRubberGrenadeCheatEnabled;
bool g_bInMultiplayerMode;
int CPerformanceCount::m_ModeCounter0;
int CPerformanceCount::m_ModeCounter1;
PATHSTATEVIEW* pfstate;
unsigned char songprogress[0x4]; // no source names its type yet
signed char inited;
signed char paused;
unsigned int pfactive;
int milliseconds;
unsigned char errno[0x4]; // no source names its type yet
int giPADStarted;
PADSamplingCallback OldCallBack;
int mb_default;
volatile int vblticks;
int TIMERhz;
volatile int ticks;
volatile int libticks;
void* MIXinitfn;
void* MIXrestorefn;
void* MIXaudioslicefn;
void* MIXplayinitfn;
void* MIXplayfn;
void* MIXstopfn;
void* MIXsetpitchfn;
void* modlist;
void* conlist;
int SNDMIXfxv2inited;
