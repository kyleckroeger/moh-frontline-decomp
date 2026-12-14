// bsbifunc.cpp: the functions scripts call (the BIFunc_ built-ins) and their table.
// A built-in reads its arguments from the script stack, pops them (BIFEntry::argumentCount) and leaves its result there.
// They cover the player, soldiers and their AI (targets, cover points, paths, move points), weapons and ammunition,
// pick-ups and prompts, objectives and hints, sound, music and noise, particles, fog, the attachment of models, timers,
// and multiplayer. The rest of the file is the scheduled checks the built-ins register (DoTargetCheck and the like),
// the prompt text (appendMessageToPrompt, displayPromptBuffer, DisplayHintText), MakeNoise, and BSInitBIFuncs,
// which loads the script function table, checks its version and links each entry to its function by CRC.
// The functions are in reverse order of their addresses (the file was compiled with deferred inlining).
// Functions and globals are named by symbols; views, members and the inline helpers are inferred.
#include "game/CVector3.h"
#include "game/ISceneNode.h"
#include "game/CAIFilterObject.h"
#include "game/CAIDoodad.h"
#include "game/BSGO_Basic.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/BSObject.h"
#include "game/BSSchedule.h"
#include "game/msl_sqrtf.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAnimatedPlayer.h"
#include "game/CPlayerObject.h"
#include "game/CSoldierObject.h"
#include "game/BIFFile.h"
#include "game/CUserMessageTable.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/IMovingSceneNode.h"
#include "game/CHierObject.h"
#include "game/CStaticObject.h"
#include "game/CTankObject.h"
#include "game/LevelFileContents.h"
#include "game/CColor.h"
#include "game/CAnimObject.h"
#include "game/CThrownBullet.h"
#include "game/CInputManager.h"
#include "game/CScene.h"
#include "game/CShellMenu.h"
#include <math.h>
#include "game/CWeapon.h"
#include "game/StaticMeshFile.h"
#include "game/CStaticMesh.h"
#include "game/WeaponProperties.h"
#include "game/CWeaponFactory.h"
#include "game/CBulletFactory.h"
#include "game/CAISplinePathSegment.h"
#include "game/CAISplinePath.h"
#include "game/CAISplinePathManager.h"
#include "game/CAIFilterGlobal.h"
#include "game/IVisitor.h"
#include "game/IVolume.h"
#include "game/CVolSphere.h"
#include "game/CJawController.h"
#include "game/CAttachableObject.h"
#include "game/Cheats.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CVolBox.h"
#include "game/CLight.h"
#include "game/CRenderBin.h"
#include "game/CParticleSystem.h"
#include "game/SoundSchedule.h"
#include "game/GamePtr32.h"
#include "game/CSoundTable.h"
#include "game/_ProximityData.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CBullet.h"
#include "game/CThrownObject.h"
#include "game/UserInterface.h"
#include "game/CFader.h"
#include "game/CFaderControl.h"
#include "game/PopUpMessage.h"
#include "game/CAISplinePathTraversal.h"
#include "game/CCamera.h"
#include "game/PopUpMessageHandler.h"
#include "game/CScreen.h"
// BIFunc_GetObjInfo: its argument n, and the line check it uses
#define ARG(n) (*stack - (count - (n)))
#define CheckVisionLine CAIFilterGlobal::CheckVisionLineToEnvironment
#include "game/DwiHashMap.h"

struct aistatus_match;
struct BSObject;
struct BS_STRUCT_Vector_struct;
class CAISplinePath;
class CCoverPoint;
enum EMovePointType {};
enum ECollisionTestDirection {};

class CScreenFlash : public CFaderControl {
public:
    CScreenFlash() : CFaderControl(CColor(128, 128, 128, 255), CColor(128, 128, 128, 0), 10.0f) {}
};

extern CUserMessageTable umTable;
extern CScreenFieldMode g_screen;

BIFEntry* g_pBuiltInFunctions;
int g_iCurrentBIFIndex;
int g_pNumBuiltInFunctions; /* type not known */
static BSSchedule g_DistanceToTargetSchedule;
static BSSchedule g_TargetSearchSchedule;
static BSSchedule g_TargetCheckSchedule;
static BSSchedule g_CorpseSearchSchedule;
static BSSchedule g_BuddyPlayerCheckSchedule;
static BSSchedule g_MMGPointCheckSchedule;
SoundSchedule g_SoundSchedule;
PopUpMessageHandler* g_pPopUpMessageHandler[4];
static char g_szHintBuffer[8][80];
static int g_iHintBufferIndex;
static int g_prompt;
static int g_promptstart = 19;
static char g_promptBuffer[20][80];
static char* g_promptCursor = g_promptBuffer[0];
static int g_promptLineWidth = 40;
static int g_promptMaxSize = 48;
static int g_promptColumn;
static PopUpMessage g_popUpMessage;
unsigned long g_pGenericSoundMemory[20];
CScreenFlash g_screenflash;
int g_CurrentMission = -1;
int g_CurrentLevel = -1;
int g_CurrentSoundBank = -1;
const char* g_HintTextArray[20][3];
int g_iHighestObjectiveNumber;
struct MPWeaponSetView;
static MPWeaponSetView* g_pMPWeaponSet;
int g_levelWeaponSetID = 1;

union BSValueView {
    int i;
    float f;
    void* p;
};

class CAIObject {
public:
    bool IsObjectInLineOfSight(CAIFilterRealPosition&, float, bool);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);
    bool IsObjectReachable(const CAIFilterRealPosition&);
    CAIObject* CheckFieldOfViewCorpse();
    CAIObject* CheckFieldOfViewModeObject();
    CAIObject* CheckLineOfSightModeObject();
    CAIObject* CheckVisionSeekingMode();
    CAIObject* CheckFieldOfViewModeList();
    CAIObject* CheckLineOfSightModeList();
    void SetupLineOfSightModeObject(CAIObject*, float);
    void SetupFieldOfViewModeObject(CAIObject*, float, float);
    void SetupVisionSeekingMode(CAIObject*, CAIFilterRealPosition&, float);
    void SetupFieldOfViewCorpse(float, float);
    void SetupFieldOfViewModeList(aistatus_match*, int, float, float);
    void SetupLineOfSightModeList(aistatus_match*, int, float);
    CVector3 GetVelocity() const { return m_velocity; }
    float TestGrenadeShot(float);
    void StartWalkToArbitraryPoint(CAIFilterRealPosition&);
    void SetupArbitraryPointUpdate(EMovePointType, BS_STRUCT_Vector_struct*, float);
    void EngageObstacleAvoidance(bool, float, float, float);
    float PerformCollisionTest(ECollisionTestDirection, float);
    void SetCoverPoint(int, bool);
    CCoverPoint* ChooseCoverPoint(ECoverPointSelectionType, const ISceneNode*, float, float);
    CCoverPoint* StoreClosestCoverPoint();
    void CommitCoverPointWalkToStored();
    bool StartCoverPointWalkToStored(bool);
    bool StartAStarPathWalk();
    bool StartAStarPathWalk(CAIObject*);
    void CleanupAStarPathWalk();
    float GetDistanceSquaredXYZReal();
    float GetDistanceSquaredXYZReal(CAIObject*);
    float GetDistanceSquaredXYReal(CAIObject*);
    void StartSplinePathWalkForward(CAISplinePath*);
    void SetTarget(CAIObject*);
    void SetNonAITarget(BSObject*);

    unsigned char unknown000[8];
    CAIFilterObject* m_filter;              // +0x008
    unsigned char unknown00c[12];
    CAIFilterRealPosition m_position;       // +0x018
    unsigned char unknown028[16];
    CAIFilterRealVector3 m_coverTarget;     // +0x038: also the snap position
    float m_coverValue;                     // +0x048: also the snap angle
    bool m_coverOption;                     // +0x04c: also "snap to angle"
    unsigned char unknown04d[3];
    CAIFilterRealPosition m_moveTarget;     // +0x050
    unsigned char unknown060[72];
    CVector3 m_velocity;                    // +0x0a8
    unsigned char unknown0b8[8];
    bool m_targetStored;                    // +0x0c0
    unsigned char unknown0c1[3];
    CAIObject* m_target;                    // +0x0c4
    unsigned char unknown0c8[136];
    CVector3 m_lookPoint;                   // +0x150
    unsigned char unknown160[72];
    unsigned int m_flags;                   // +0x1a8
    unsigned char unknown1ac[4];
    unsigned int m_statusFlags;             // +0x1b0
    int m_status[23];                       // +0x1b4: the AI status variables the script reads and writes by number
    float m_hearingRadius;                  // +0x210
    unsigned char unknown214[4];
    int m_walkState;                        // +0x218
    unsigned char unknown21c[4];
    float m_moveTargetDistance;             // +0x220
    bool m_flag224;
    bool m_flag225;
    unsigned char unknown226[10];
    CAISplinePathTraversal m_traversal;     // +0x230
    unsigned char unknown258[12];
    int m_path264;
    int m_path268;
    int m_path26c;
    unsigned char unknown270[32];
    CCoverPoint* m_coverPoint;              // +0x290
    COVERPOINT_TYPE m_coverType;
    unsigned char unknown298[40];
    bool m_coverFlag;                       // +0x2c0
    unsigned char unknown2c1[7];
    CAIFilterRealPosition m_storedPosition; // +0x2c8
    unsigned char unknown2d8[1112];
    bool m_inShadow;                        // +0x730
    bool m_lookPointSet;                    // +0x731
};

struct AIDoodadView;
struct BSScheduleRegistrationRecord_struct;
struct BS_STRUCT_Vector_struct;
class CAIObject;
class CCollision;
class CDmaPacket;
class CDmaTag;
class CDrawContext;
class CWeaponView;
class ShapeFile;
struct _PropBSPLeaf;
struct aistatus_match;

struct AEMSEventView {
    int values[10];
};

struct AIDoodadView {
    void* unknown00;
    CAIFilterObject* filter;
};

/* inferred: the script object (its class at +4 of the data at +8, the class CRC
   at +0x48; the game object at +0xc) */
struct ScriptClassView {
    unsigned char unknown00[0x48];
    int m_crc;
};

struct PlayerClassView {
    unsigned char unknown00[4];
    ScriptClassView* m_class;
};

struct MPWeaponSlotView {
    int crc;
    int unknown04;
};

struct MPWeaponSetDataView {
    unsigned char unknown000[12];
    int count;
    unsigned char unknown010[140];
    MPWeaponSlotView slots[40];
};

struct MPWeaponSetView {
    unsigned char unknown00[8];
    MPWeaponSetDataView* data;
};

struct HitInfoView {
    unsigned char unknown00[4];
    int damage;
    unsigned char unknown08[4];
    int bodyClass;
    int location;
};

struct SharedDataView {
    unsigned char unknown00[52];
    int unknown34;
    int unknown38;
    unsigned char unknown3c[12];
    float unknown48;
    int unknown4c;
    float unknown50;
    float unknown54;
    int unknown58;
    int unknown5c;
    int unknown60;
};

struct CAIObjectTeamView {
    unsigned char unknown000[20];
    signed char teamByte;
    unsigned char unknown015[435];
    int team;
};

struct CAIFilterView {
    unsigned char unknown00[8];
    CAIObjectTeamView* object;
};

enum EScriptBulletType {};

class CGrenadeSourceView {
public:
    virtual void Function008();
    virtual void Function00c();
    virtual void Function010();
    virtual void Function014();
    virtual void Function018();
    virtual void Function01c();
    virtual void Function020();
    virtual void Function024();
    virtual void Function028();
    virtual void Function02c();
    virtual void Function030();
    virtual void Function034();
    virtual void Function038();
    virtual void Function03c();
    virtual void Function040();
    virtual void Function044();
    virtual void Function048();
    virtual void Function04c();
    virtual void Function050();
    virtual void Function054();
    virtual void Function058();
    virtual void Function05c();
    virtual void Function060();
    virtual void Function064();
    virtual void Function068();
    virtual void Function06c();
    virtual void Function070();
    virtual void Function074();
    virtual void Function078();
    virtual void Function07c();
    virtual void Function080();
    virtual void Function084();
    virtual void Function088();
    virtual void Function08c();
    virtual void Function090();
    virtual void Function094();
    virtual void Function098();
    virtual void Function09c();
    virtual void Function0a0();
    virtual void Function0a4();
    virtual void Function0a8();
    virtual void Function0ac();
    virtual void Function0b0();
    virtual void Function0b4();
    virtual void Function0b8();
    virtual void Function0bc();
    virtual void Function0c0();
    virtual void Function0c4();
    virtual void Function0c8();
    virtual void Function0cc();
    virtual void Function0d0();
    virtual void Function0d4();
    virtual void Function0d8();
    virtual void Function0dc();
    virtual void Function0e0();
    virtual void Function0e4();
    virtual void Function0e8();
    virtual void Function0ec();
    virtual void Function0f0();
    virtual void Function0f4();
    virtual void Function0f8();
    virtual void Function0fc();
    virtual void Function100();
    virtual void Function104();
    virtual void Function108();
    virtual void Function10c();
    virtual void Function110();
    virtual void Function114();
    virtual void Function118();
    virtual void Function11c();
    virtual void Function120();
    virtual void Function124();
    virtual void Function128();
    virtual void Function12c();
    virtual void Function130();
    virtual int GetGrenadeType();
};

class CImpact : public dwi::IVisitor<ISceneNode> {
public:
    CImpact(CVector3 center, float radius, float damage, float unknown34, float unknown38, EScriptBulletType type,
            ISceneNode* source)
        : m_sphere(center, radius), m_damage(damage), m_unknown34(unknown34), m_unknown38(unknown38), m_type(type),
          m_source(source), m_closest(0), m_closestDistance(9999.0f) {
        Apply();
    }
    void Apply();
    virtual bool Visit(ISceneNode&);
    virtual ~CImpact();
    void DamageClosestObject();

    unsigned char unknown04[12];
    CVolSphere m_sphere;
    float m_damage;
    float m_unknown34;
    float m_unknown38;
    EScriptBulletType m_type;
    ISceneNode* m_source;
    ISceneNode* m_closest;
    float m_closestDistance;
    unsigned char unknown4c[8];
} __attribute__((aligned(16)));

class CExplosion {
public:
    CExplosion(CScene&, CVector3, float, float, float, EScriptBulletType, ISceneNode*, bool);
    ~CExplosion();

    unsigned char unknown00[80];
} __attribute__((aligned(16)));

class CWeaponView {
public:
    unsigned char unknown000[704];
    unsigned char m_flags2c0a : 2;
    unsigned char m_dropped : 1;
    unsigned char m_flags2c0b : 5;
};

struct ScriptObjectView {
    unsigned char unknown00[12];
    BSGO_Basic* user;
};

struct GrenadeTimerView {
    unsigned char unknown00[144];
    float timer;
};

struct PlayerGrenadeView {
    unsigned char unknown00[128];
    int grenadeSlot;
};

class CAIFilterRealEulerDirection {
public:
    void CalculateAngleDiff(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float*, float*) const;
};

typedef SoundSchedule::ESoundScheduleObjectType SoundObjectType;

struct WaypointView {
    unsigned char unknown00[8];
    int id;
};

/* inferred: the script data's two values at +16 and +20 */
struct PlayerHiddenView {
    unsigned char unknown00[16];
    int m_value10;
    int m_value14;
};

/* inferred layout */
struct CAIFilterSoundInfo {
    void* m_source;
    CAIFilterObject* m_filter;
    CAIFilterRealPosition m_position;
    short m_type;
    unsigned char unknown1a[2];
    void* m_object;
    float m_radius;
    float m_loudness;
    bool m_flag;
    int m_value;
};

enum ENoiseType { NOISE_TYPE_51 = 51, NOISE_TYPE_52 = 52 };

enum EDumpType {};

struct ObjectInfoView {
    int value;
    unsigned char unknown04[168];
    float x;
    float y;
    float z;
};

struct MatchListView {
    aistatus_match* list;
};

enum DWI_ATTACHMENT_CRC_ENUM {};

enum ETimerReplaceMethod {};

struct NonVisDestructView {
    unsigned char unknown0000[12640];
    bool nonVisDestruct;
};

// The object at BSObject+12: 12 bytes of members, then its virtual table
// pointer; the second virtual function returns the instance data.
class BSObjectUserView {
    unsigned char unknown00[12];

public:
    virtual void unknownVirtual0();
    virtual int GetInstanceData();
};

struct PlayerScriptDataView {
    int m_value00;
};

struct DisguiseView {
    unsigned char unknown00[16];
    int disguised;
    int active;
};

class CCoverPoint {
public:
    int GetAvailablePeekPosition() const;
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
};

struct ScriptDataView {
    unsigned char unknown00[184];
    float m_unknown0b8;
};

struct MovePointInstanceView {
    unsigned char unknown00[172];
    float x;
    float y;
    float z;
};

struct PlacementView {
    unsigned char unknown00[16];
    float x;
    float y;
    float z;
    CQuaternion orientation;
};

struct BSObjectDataView {
    unsigned char unknown00[4];
    PlacementView* placement;
};

struct PathNodeView {
    float x;
    float y;
    float z;
};

struct BSVectorView {
    float x;
    float y;
    float z;
};

class CPathNodeList {
public:
    PathNodeView* GetClosestNode(const CAIFilterRealPosition&, bool) const;
};

// Inferred: the script data's move point at +172.
struct ScriptMovePointView {
    unsigned char unknown00[172];
    float x;
    float y;
    float z;
};

struct HintText {
    int a;
    int b;
    int c;
};

// The built-in function table is loaded from the level's "bif" file, whose fields
// are little endian. Each entry's CRC names one of the engine's built-ins.
struct BIFCRCEntry {
    int m_crc;
    int (*m_function)(int**, void*);
};

extern "C" {
unsigned long strlen(const char*);
char* strchr(const char*, int);
char* strncpy(char*, const char*, unsigned long);
char* strcpy(char*, const char*);
int rand();
int sprintf(char*, const char*, ...);
int printf(const char*, ...);
}

bool GetObjectiveStatus(unsigned int);
void DisplayHintText(const char*);
long long MathFunRandomI64(long long, long long);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
bool DoMMGPointCheck(BSObject* checker, int other, int, int, int*, int* result);
void PromptUserMessage(char*, PopUpMessageHandler*, PopUpMessage*);
int* CreateObject(TriggerObject_struct*, int, void*);
float MathFunGetPanAngleDiffNoRoll(CVector3*, CVector3*, CVector3*);
float MathFunGetTiltAngleDiffNoRoll(CVector3*, CVector3*, CVector3*, CVector3*);
void SetFog(CColor&, float, float);
void ForceUpdateProximityTriggerStatus(BSGO_Basic*, bool);
float MathFunRandomReal(float, float);
void BIFunc_GetBSObject(int** stack, void*);
void DestroyBuddyDataStructures();
void DebugMsg(const char*, ...);
int GetMPWeaponPrompt(EScriptBulletType);
void AmbientTrack_SetLocation(const CVector3*);
void SetMuzzleStatusForPlayer(bool);
void AmbientTrack_Volume(float);
void AmbientTrack_Select(int);
void AEMS_SetVolume(float);
void DelayDestroyObject(BSGO_Basic*);
void CreateDumpObject(const CVector3&, const CQuaternion&, int, int);
static void AdjustAim(CVector3& dir, float accuracy);
unsigned short GetAzimuth(CVector3, const CPlayerObject*);
bool IsMGUsed(TriggerObject_struct*);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
void SetObjectiveStatus(unsigned int, bool);
void AddObjective(unsigned int, unsigned int);
void* BSEventGetEventMemoryBlock(unsigned int);
bool MUSIC_SetLatency(int);
void MUSIC_Fade(float, int);
void MUSIC_SendEvent(int);
void MUSIC_SetLevel(int);
void AEMS_SetObject(CSoldierObject*);
int AEMS_SendEvent(void*);
int AEMS_BeginEvent(void*);
int AEMS_UpdateEvent(void*, int);
int AEMS_EndEvent(void*, int);
void GetAEMSStructureValues(int, int*, int*, int*, int*);
int PlaySoundFromTriggerOrObject(TriggerObject_struct*, BSObject*, void*, int, int, CVector3&);
int PlayScriptedSound(ISceneNode*, CVector3, const CSoundTable::SSoundParms&, int, BSObject*);
void PromptUserMessage(unsigned int, PopUpMessageHandler*);
void LoadOneShotSound(int, int, int);
void EnableDumpCollisionsByType(EDumpType, int, bool);
void MathFunRotateAboutZ(float*, float*, float);
CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);
void DestroySubHierObject(CHierObject*, int);
void SwapHierObject(CHierObject*, int, int);
void CreateSubHierObject(CHierObject*, int, int, DWI_ATTACHMENT_CRC_ENUM);
int* CreateRootHierObject(TriggerObject_struct*, int);
void BSRegisterTimerEvent(int, unsigned short, BSObject*, void*, ETimerReplaceMethod);
void BIFunc_PlayerCanCookGrenades(int** stack, void* object);
void BIFunc_PlayerHasMeleeWeapon(int** stack, void* object);
void BIFunc_EnableNonVisDestruct(int** stack, void* object);
void BIFunc_RegisterTimerEvent(int** stack, void*);
void BIFunc_PlayFacialAnimation(int** stack, void* object);
void BIFunc_CreateChildRootHierObject(int** stack, void*);
void BIFunc_GetMyInstanceData(int** stack, void*);
void BIFunc_GetRandomFloat(int** stack, void*);
void BIFunc_GetRandomInteger(int** stack, void*);
void BIFunc_PlayerSwitchWeapons(int** stack, void* object);
void BIFunc_PlayerCanSwitchWeapon(int** stack, void* object);
void BSSendMessage(unsigned short, BSObject*, TriggerObject_struct*, BSObject*, void*);
// BSGO_Basic, the m_aiObject at BSObject+12: 12 bytes of members, then its
// virtual table pointer; the virtual functions it needs, in the order of
// __vt__10BSGO_Basic.
void BIFunc_AISnapToMovePoint(int** stack, void* m_aiObject);
void BIFunc_AIStartCoverPointWalkToStored(int** stack, void* object);
void BIFunc_AIStartCoverPointWalk(int** stack, void* object);
void BIFunc_AIContinueAStarPathWalk(int** stack, void* object);
void BIFunc_AIStopAStarPathWalk(int** stack, void* object);
void BIFunc_AIStartAStarPathWalkToMovePoint(int** stack, void* object);
void BIFunc_AIStartAStarPathWalkWithCurrentTarget(int** stack, void* object);
void BIFunc_AIStopCoverPointWalk(int** stack, void* object);
void BIFunc_AICommitCoverPointWalkToStored(int** stack, void* object);
void BIFunc_AISetupTargetMatchList(int** stack, void* object);
bool DoDistanceToTarget(BSObject*, int, int, int, int*, int*);
bool DoTargetSearch(BSObject*, int, int, int, int*, int*);
bool DoTargetCheck(BSObject*, int, int, int, int*, int*);
bool DoCorpseSearch(BSObject*, int, int, int, int*, int*);
bool DoBuddyPlayerCheck(BSObject*, int, int, int, int*, int*);
bool DoMMGPointCheck(BSObject*, int, int, int, int*, int*);
void* TLT_LoadFileFromLevelBigFile(const char*, int*);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);

extern bool g_bInMultiplayerMode;
extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;
extern BSObject* g_pBSObject;
extern CScene g_scene;
extern CInputManager g_inputMgr;
extern unsigned int g_uiGameState;
extern int g_iNumberOfEnemiesSpawned;
extern int g_iGermanCreationQueueHeadIndex;
extern int g_iGermanCreationQueueTailIndex;
extern int g_numActiveSoldiers;
extern int g_maxActiveSoldiers;
extern CCamera g_camera;
extern BIFCRCEntry g_BIFCRCArray[288];
extern int g_NumPlayers;

void BSBifuncInvalid(int** stack, void*);
static inline const char* GetString(int index) {
    if (umTable.m_count > index)
        return umTable.m_messages[index].m_text;
    return 0;
}

inline BSObject* GetScript(CAIObject* ai) {
    if (ai)
        return ai->m_filter->m_script;
    return 0;
}

/* inferred: single-use helper that converts the other node's position into the AI filter's position type; the
   position is written through a float pointer, so the local stays in memory */
inline void ToFilterPosition(CAIFilterRealPosition& out, CVector3 v) {
    ((float*)&out)[0] = v.d.v[0];
    ((float*)&out)[1] = v.d.v[1];
    ((float*)&out)[2] = v.d.v[2];
}

static inline void SetUpMessage(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    g_popUpMessage.Set_placement(4);
    g_popUpMessage.Set_screenLocs(320, (unsigned short)(12.0f * g_screen.m_heightScale));
    g_popUpMessage.Set_property(1);
    g_popUpMessage.Set_onScreenTime(5.0f);
    g_popUpMessage.Set_textSize(22);
    g_popUpMessage.Set_rgba(r, g, b, a);
}

static inline void NextPromptLine() {
    g_prompt = (g_prompt + 1) % 20;
    g_promptCursor = g_promptBuffer[g_prompt];
    g_promptColumn = 0;
}

inline int BSArgInt(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index));
}

inline ISceneNode* FindMMGNode(TriggerObject_struct* trigger) {
    BSGO_Basic* user;
    ISceneNode* node;
    BSObject* script;
    for (user = g_pBoxList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsStaticObject() && (script = node->GetScriptObject()) && script->triggerObject == trigger)
            return node;
    }
    for (user = g_pTankList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsHierObject() && (script = node->GetScriptObject()) && script->triggerObject == trigger)
            return node;
    }
    return 0;
}

inline int BSArgBool(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index)) != 0;
}

inline ISceneNode* FindNode(TriggerObject_struct* trigger) {
    BSGO_Basic* user;
    ISceneNode* node;
    BSObject* script;
    for (user = g_pBoxList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsStaticObject() && (script = node->GetScriptObject()) && script->triggerObject == trigger)
            return node;
    }
    for (user = g_pTankList; user; user = user->m_next) {
        node = user->GetSceneNode();
        if (node && node->AsHierObject() && (script = node->GetScriptObject()) && script->triggerObject == trigger)
            return node;
    }
    return 0;
}

/* The flag2 argument is read through a typed helper (it is not a named local in the original:
   its bool is computed straight into the argument register). */
inline bool BoolArg(int* arg) { return *arg; }

inline float BSArgFloat(int** stack, int index) {
    return *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index));
}

inline void CAISplinePath::Expand(float position, CVector3& point) {
    float t = position * m_lastIndex;
    int segment = (int)t;
    t -= segment;
    m_segments[segment].Expand(t, point);
}

inline CAISplinePath* CAISplinePathManager::GetPath(unsigned long id) {
    unsigned long i;
    for (i = 0; i < m_count; i++) {
        if (id == m_paths[i].m_id)
            break;
    }
    return &m_paths[i];
}

// Inferred: the impact is applied by its constructor: it visits every scene
// node in its sphere and damages the closest one found (the original's EH
// table only destroys the sphere member and the visitor base, i.e. the calls
// run while the object is being constructed).
inline void CImpact::Apply() {
    g_scene.VisitAllNodesInVolume(*this, m_sphere, (ISceneNode::EVolumeType)0, true);
    if (m_closest)
        DamageClosestObject();
}

inline int GetWeaponInfo(CWeapon* weapon, int info) {
    switch (info) {
    case 0:
        return weapon->m_loaded;
    case 1:
        return weapon->m_properties->maxReserve;
    }
    return -1;
}

static inline float GetAngleDiff(CAIObject* filter) {
    float diff;
    float unused;
    ((CAIFilterRealEulerDirection*)((char*)filter + 96))->CalculateAngleDiff(filter->m_position, *(CAIFilterRealPosition*)((char*)filter + 664), &diff, &unused);
    return diff;
}

static inline void NextHintLine() {
    g_iHintBufferIndex = g_iHintBufferIndex == 7 ? 0 : g_iHintBufferIndex + 1;
}

static inline CAIFilterObject* GetFilter(ISceneNode* node) {
    CAIFilterObject* filter = 0;
    if (node)
        filter = node->GetAIDoodad()->m_filter;
    return filter;
}

static inline BSObject* ReadObject(int* p) {
    return *(BSObject**)p;
}

inline CAIObject* GetAIObject(void* object) {
    return ((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject;
}

/* Inferred: a script object's scene node (through its user's GetSceneNode)
   and that node's AI filter, or null. */
inline CAIFilterObject* GetScriptFilter(BSObject* script) {
    ISceneNode* node;
    CAIDoodad* doodad;
    if (script && script->basic && (node = script->basic->GetSceneNode()) && (doodad = node->GetAIDoodad()))
        return doodad->m_filter;
    return 0;
}

inline CAIObject* GetScriptAIObject(BSObject* script) {
    CAIObject* object = 0;
    CAIFilterObject* filter = GetScriptFilter(script);
    if (filter)
        object = filter->m_aiObject;
    return object;
}

inline bool HasTarget(CAIObject* ai) {
    return ai && (ai->m_targetStored || ai->m_target);
}

inline float MathFunRandom(float low, float high) {
    if (low == high)
        return low;
    return MathFunRandomReal(low, high);
}

inline int MathFunRandom(int low, int high) {
    if (low == high)
        return low;
    return MathFunRandomI64(low, high);
}

inline int GetWeaponType(CPlayerObject* player) {
    CWeapon* weapon = player->GetCurrentWeapon();
    int type = -1;
    if (weapon)
        type = weapon->m_type;
    return type;
}

inline bool HasArmedWeapon(CPlayerObject* player) {
    int type = GetWeaponType(player);
    if (type == 37 || type == -1)
        return false;
    return true;
}

inline int ChooseGrenadeShot(CAIObject* ai, int flags, float& angle) {
    if (ai->m_target) {
        if ((flags & 1) && (angle = ai->TestGrenadeShot(0.34906584f)) != -1.0f)
            return 1;
        if ((flags & 2) && (angle = ai->TestGrenadeShot(0.7853982f)) != -1.0f)
            return 2;
        if ((flags & 4) && (angle = ai->TestGrenadeShot(0.08726646f)) != -1.0f)
            return 4;
    }
    return 0;
}

inline int GetCoverPointIndex(CCoverPoint* point) {
    if (point)
        return g_aigAIFilterGlobalObject.GetCoverPointIndex(point);
    return -1;
}

// Inferred: an argument read at an offset from the stack top as a 0/1 int.
inline int BSTopArgBool(int** stack, int index) {
    return (*stack)[index] != 0;
}

inline int BSTopBool(int** stack) {
    return **stack != 0;
}

inline CAIFilterObject* GetAIFilter(BSObject* script) {
    if (script && script->basic) {
        ISceneNode* node = script->basic->GetSceneNode();
        if (node) {
            CAIDoodad* doodad = node->GetAIDoodad();
            if (doodad)
                return doodad->m_filter;
        }
    }
    return 0;
}

static inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

static inline void ChangeEndian(unsigned int& value) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

template <class T> inline void ChangeEndian(T& value) {
    ChangeEndian(*reinterpret_cast<unsigned int*>(&value));
}

static inline void ChangeEndian(short& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
#endif
}

static inline void SwapEntry(BIFEntry& entry) {
    ChangeEndian(entry.crc);
    ChangeEndian(entry.field08);
    ChangeEndian(entry.argumentCount);
    ChangeEndian(entry.parameterCount);
}

void MakeNoise(void* source, CAIFilterObject* filter, const CVector3& position, int type, float loudness, bool flag, int value);
/* inferred inline helper: MakeNoise with the position as the AI filter's type, as the script functions pass it */
static inline void MakeNoiseAt(void* source, CAIFilterObject* filter, const CAIFilterRealPosition& position, int type, float loudness, bool flag,
               int value) {
    if (type == 51) {
        PlayerHiddenView* data = (PlayerHiddenView*)g_scene.GetPlayer(0)->GetScriptObject()->basic->GetScriptData();
        if (data->m_value10 != 0 && data->m_value14 != 0)
            return;
    }
    if (loudness < 0.0f)
        loudness = 0.0f;
    if (loudness > 6.0f)
        loudness = 6.0f;
    CAIFilterSoundInfo info;
    info.m_source = source;
    info.m_filter = filter;
    info.m_type = type;
    // copied through CAIFilterRealPosition's operator= (the original's float-by-float copy order; the shared
    // CVector3 copies its union): x, y, z at the same offsets in both classes
    CVector3 p;
    *(CAIFilterRealPosition*)&p = position;
    info.m_position = *(CAIFilterRealPosition*)&p;
    if (filter && filter->m_script)
        info.m_object = filter->m_script;
    else
        info.m_object = 0;
    info.m_loudness = loudness;
    info.m_radius = 10.0f;
    info.m_flag = flag;
    info.m_value = value;
    CAIFilterGlobal::PropagateSoundToAllObjects(info);
}
int BSInitBIFuncs() {
    TLT_FindNextResourceByType((TLTResourceID)11, 0);
    LevelFileContentsStruct_* resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    BIFFile* file = (BIFFile*)TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTFileResource, resource)->file.value, 0);
    ChangeEndian(file->version);
    ChangeEndian(file->checksum);
    ChangeEndian(file->count);
    ChangeEndian(file->entries);
    if (file->version != 29) {
        DebugMsg("Version error on bif data file\n");
        DebugMsg("  engine version = %d.  file version = %d\n", 29, file->version);
        DebugMsg("  The script compiler and/or the engine needs to be updated\n");
    }
    if (file->checksum != 0x3352b) {
        DebugMsg("Checksum error on bif data file\n");
        DebugMsg("  engine checksum = %d.  file checksum = %d\n", 0x3352b, file->checksum);
        DebugMsg("  Scripts need to be rebuilt or the engine needs to be built with a new bsstruct.h\n");
    }
    file->entries = GAME_FROM_ADDR32(BIFEntry, GAME_ADDR32(file) + GAME_ADDR32(file->entries));
    g_pBuiltInFunctions = file->entries;
    g_pNumBuiltInFunctions = file->count;

    for (int i = 0; i < file->count; i++) {
        SwapEntry(g_pBuiltInFunctions[i]);
        GAME_SET_BIF_FUNCTION(g_pBuiltInFunctions[i], BSBifuncInvalid);
    }
    for (int i2 = 0; i2 < file->count; i2++) {
        for (int j = 0; j < 288; j++) {
            if (g_BIFCRCArray[j].m_crc == g_pBuiltInFunctions[i2].crc) {
                GAME_SET_BIF_FUNCTION(g_pBuiltInFunctions[i2], g_BIFCRCArray[j].m_function);
                break;
            }
        }
    }

    g_SoundSchedule.Init();
    g_DistanceToTargetSchedule.Init(DoDistanceToTarget, 5, 1);
    g_TargetSearchSchedule.Init(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Init(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Init(DoCorpseSearch, 5, 29);
    g_BuddyPlayerCheckSchedule.Init(DoBuddyPlayerCheck, 1, 120);
    g_MMGPointCheckSchedule.Init(DoMMGPointCheck, 5, 7);
    for (int k = 0; k < 4; k++)
        g_pPopUpMessageHandler[k] = new PopUpMessageHandler("data/chars.bum", "data/binum.bum");
    g_pGenericSoundMemory[19] = 0xaeaeaeae;
    g_iHighestObjectiveNumber = 0;
    HintText* h = (HintText*)g_HintTextArray;
    for (int n = 0; n < 20; n++, h++) {
        h->c = 0;
        h->a = 0;
        h->b = 0;
    }
    g_iHintBufferIndex = 0;
    if (g_bInMultiplayerMode) {
        g_pMPWeaponSet = (MPWeaponSetView*)TLT_FindNextResourceByTypeAndVal((TLTResourceID)22, 0, g_levelWeaponSetID, 0);
        if (g_NumPlayers <= 2) {
            g_promptLineWidth = 36;
            g_promptMaxSize = 48;
        } else {
            g_promptLineWidth = 24;
            g_promptMaxSize = 24;
        }
    } else {
        g_pMPWeaponSet = 0;
    }
    return 0;
}

int BSResetBIFuncs() {
    TLT_FindNextResourceByType((TLTResourceID)11, 0);
    LevelFileContentsStruct_* resource = TLT_FindNextResourceByType((TLTResourceID)1, 0);
    int* file = (int*)TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTFileResource, resource)->file.value, 0);
    ChangeEndian(file[1]);
    ChangeEndian(file[2]);
    ChangeEndian(file[3]);
    ChangeEndian(file[4]);
    g_SoundSchedule.Init();
    g_DistanceToTargetSchedule.Reset(DoDistanceToTarget, 5, 1);
    g_TargetSearchSchedule.Reset(DoTargetSearch, 5, 1);
    g_TargetCheckSchedule.Reset(DoTargetCheck, 5, 7);
    g_CorpseSearchSchedule.Reset(DoCorpseSearch, 5, 29);
    g_BuddyPlayerCheckSchedule.Reset(DoBuddyPlayerCheck, 1, 120);
    g_MMGPointCheckSchedule.Reset(DoMMGPointCheck, 5, 7);
    g_pGenericSoundMemory[19] = 0xaeaeaeae;
    g_iHighestObjectiveNumber = 0;
    HintText* h = (HintText*)g_HintTextArray;
    for (int i = 0; i < 20; i++, h++) {
        h->c = 0;
        h->a = 0;
        h->b = 0;
    }
    g_iHintBufferIndex = 0;
    return 0;
}

int BSCleanUpBIFuncs() {
    g_DistanceToTargetSchedule.Shutdown();
    g_TargetSearchSchedule.Shutdown();
    g_TargetCheckSchedule.Shutdown();
    g_SoundSchedule.Shutdown();
    g_CorpseSearchSchedule.Shutdown();
    g_BuddyPlayerCheckSchedule.Shutdown();
    g_MMGPointCheckSchedule.Shutdown();
    for (int i = 0; i < 4; i++) {
        if (g_pPopUpMessageHandler[i])
            delete g_pPopUpMessageHandler[i];
    }
    return 0;
}

int BSUpdateBIFuncs() {
    g_DistanceToTargetSchedule.Update();
    g_TargetSearchSchedule.Update();
    g_TargetCheckSchedule.Update();
    g_SoundSchedule.Update(1);
    g_CorpseSearchSchedule.Update();
    g_BuddyPlayerCheckSchedule.Update();
    g_MMGPointCheckSchedule.Update();
    return 0;
}

void BSBifuncInvalid(int** stack, void*) {
    DebugMsg("WARNING: Your engine has no implementation for BIF CRC 0x%x\n...ignoring\n", g_pBuiltInFunctions[g_iCurrentBIFIndex].crc);
    DebugMsg("  look in source\\ai_script\\bsbifunc.h for string name of BIF CRC\n");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DoSomethingInteresting(int** stack, void* object) {
    CVector3 position;
    g_camera.GetPosition(position);
    ((CAnimObject*)object)->SetMoveTarget(position);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetTargetMode(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad()->m_filter->SetTargetMode((aifilter_target_mode)**stack);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIResetTargetMatchList(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad()->m_filter->ResetTargetMatchList((aifilter_target_mode)**stack);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetupTargetMatchList(int** stack, void* object) {
    CAIDoodad* doodad = ((ISceneNode*)object)->GetAIDoodad();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    doodad->m_filter->SetupTargetMatchList((aifilter_target_mode)*(*stack - (count - 1)),
                                 *(aistatus_match**)*(*stack - (count - 2)), *(*stack - (count - 3)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIChooseTarget(int** stack, void* object) {
    BSValueView value;
    float time = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    value.p = ((ISceneNode*)object)->GetAIDoodad()->m_filter->ChooseTarget(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIChooseTargetByID(int** stack, void* object) {
    CAIObject* ai;
    CAIObject* other;
    BSObject* target;
    CAIDoodad* doodad = ((ISceneNode*)object)->GetAIDoodad();
    target = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ai = doodad->m_filter->m_aiObject;
    bool result;
    if (!target || target == (BSObject*)0xffffffff) {
        ai->SetTarget(0);
        result = false;
    } else {
        other = 0;
        CAIFilterObject* filter = GetAIFilter(target);
        if (filter)
            other = filter->m_aiObject;
        if (other)
            ai->SetTarget(other);
        else
            ai->SetNonAITarget(target);
        result = true;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AISetHearingRadius(int** stack, void* object) {
    CAIDoodad* doodad = ((ISceneNode*)object)->GetAIDoodad();
    CAIFilterObject* filter = doodad->m_filter;
    float radius = BSArgFloat(stack, 1);
    CAIObject* ai = filter->m_aiObject;
    if (radius <= 0.001f) {
        printf("Warning: Hearing Radius is zero, changing to default\n");
        radius = 20.0f;
    }
    ai->m_hearingRadius = 0.0625f * (short)(16.0f * radius);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIGetSoldierMatchListStruct(int** stack, void* object) {
    BSValueView value;
    value.i = (int)&((ISceneNode*)object)->GetAIDoodad()->data10;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIGetSoldierPointer(int** stack, void* object) {
    BSValueView value;
    value.p = ((ISceneNode*)object)->GetScriptObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIStartSplinePathWalk(int** stack, void* object) {
    bool forward;
    CAIFilterObject* filter;
    unsigned long id;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    id = *(*stack - (count - 1));
    forward = *(*stack - (count - 2)) != 0;
    filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    filter->m_aiObject->StartSplinePathWalkForward(g_aigAIFilterGlobalObject.GetSplinePath(id, forward));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStopSplinePathWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueSplinePathWalk(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    switch (ai->m_traversal.m_state) {
    case 1:
    case 3:
    case 5:
        ai->m_walkState = 1;
        break;
    case 2:
    case 4:
    case 6:
        ai->m_traversal.ContinueTraversalForwardAStar(ai->m_filter);
        ai->m_walkState = 1;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIGetDistanceToTargetXY(int** stack, void* object) {
    BSValueView value;
    CAIObject* ai = GetAIObject(object);
    value.f = ai->GetDistanceSquaredXYReal(ai->m_target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIGetDistanceToTargetXYZ(int** stack, void* object) {
    BSValueView value;
    CAIObject* ai = GetAIObject(object);
    if (ai->m_targetStored)
        value.f = ai->GetDistanceSquaredXYZReal();
    else
        value.f = ai->GetDistanceSquaredXYZReal(ai->m_target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIEnableTargetAim(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIIsItAGoodTimeToFire(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = 1;
}

void BIFunc_AIStartAStarPathWalk(int** stack, void* object) {
    CAIObject* ai;
    CAIObject* target;
    BSObject* script;
    script = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ai = GetAIObject(object);
    target = 0;
    CAIFilterObject* filter = GetAIFilter(script);
    if (filter)
        target = filter->m_aiObject;
    bool result;
    if (target)
        result = ai->StartAStarPathWalk(target);
    else
        result = false;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AIStartAStarPathWalkWithCurrentTarget(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    bool result = ai->StartAStarPathWalk(ai->m_target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AIStartAStarPathWalkToMovePoint(int** stack, void* object) {
    bool result = GetAIObject(object)->StartAStarPathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AIStopAStarPathWalk(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    ai->m_path264 = 0;
    ai->m_path268 = 0;
    ai->m_path26c = 0;
    float z = ai->m_storedPosition.z;
    float y = ai->m_storedPosition.y;
    float x = ai->m_storedPosition.x;
    ai->m_moveTarget.x = x;
    ai->m_moveTarget.y = y;
    ai->m_moveTarget.z = z;
    ai->m_moveTargetDistance = ai->m_position.GetDistanceSquaredXYZReal(ai->m_moveTarget);
    ai->m_flag224 = false;
    ai->m_flag225 = false;
    ai->m_walkState = 0;
    ai->CleanupAStarPathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueAStarPathWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 2;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStartCoverPointWalk(int** stack, void* object) {
    bool result = GetAIObject(object)->StartCoverPointWalkToStored(true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

// The doodad is kept in the object parameter (one virtual register for the
// node and the doodad), which leaves the stack pointer the original's r30.
void BIFunc_AIStartCoverPointWalkToStored(int** stack, void* object) {
    bool flag = **stack;
    object = ((ISceneNode*)object)->GetAIDoodad();
    bool result = ((CAIDoodad*)object)->m_filter->m_aiObject->StartCoverPointWalkToStored(flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AICommitCoverPointWalkToStored(int** stack, void* object) {
    GetAIObject(object)->CommitCoverPointWalkToStored();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// Stops a cover-point walk: walk state 5 when the cover flag is set, else 0.
void BIFunc_AIStopCoverPointWalk(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    if (ai->m_coverFlag)
        ai->m_walkState = 5;
    else
        ai->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISnapToCoverPointPosition(int** stack, void* object) {
    bool option = BSTopArgBool(stack, -1);
    float value = *(float*)*stack;
    CAIObject* ai = GetAIObject(object);
    if (ai->m_coverFlag) {
        ai->m_coverPoint->GetModifiedPosition(ai->m_coverTarget, ai->m_coverType);
        ai->m_coverOption = option;
        ai->m_coverValue = value;
        if (ai->m_position.GetDistanceXYReal(ai->m_coverTarget) > 0.6f)
            BSObjectTriggerEvent(ai->m_filter->m_script, 66, 0, 0, false);
        else
            ai->m_flags |= 2;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIInvalidateCoverPointByID(int** stack, void*) {
    int id = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (id != 0)
        g_aigAIFilterGlobalObject.InvalidateCoverPointByID(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueCoverPointWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 9;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIArrivedAtCoverpoint(int** stack, void* object) {
    CAIFilterObject* filter;
    int index = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    CCoverPoint* point = g_aigAIFilterGlobalObject.GetCoverPointByIndex(index);
    CAIObject* ai = filter->m_aiObject;
    bool arrived = false;
    if (point == ai->m_coverPoint && ai->m_coverFlag)
        arrived = true;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = arrived;
}

void BIFunc_AIStartOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStopOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStoreBestCoverPoint(int** stack, void* object) {
    int value = GetCoverPointIndex(((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject->StoreClosestCoverPoint());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_AILeaveCoverPoint(int** stack, void* object) {
    CAIObject* ai = ((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject;
    ai->m_flags &= ~2;
    if (ai->m_coverPoint) {
        ai->m_coverPoint->FlagAsUnoccupied(ai->m_coverType);
        ai->m_coverPoint = 0;
        ai->m_walkState = 0;
        ai->m_coverFlag = false;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIChooseCoverPoint(int** stack, void* object) {
    int value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    ECoverPointSelectionType type = (ECoverPointSelectionType)BSArgInt(stack, 1);
    bool useNode = BSArgBool(stack, 2);
    float a = BSArgFloat(stack, 4);
    float b = BSArgFloat(stack, 5);
    CAIFilterObject* filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    if (useNode)
        value = GetCoverPointIndex(filter->m_aiObject->ChooseCoverPoint(type, *(const ISceneNode**)(*stack - (count - 3)), a, b));
    else
        value = GetCoverPointIndex(filter->m_aiObject->ChooseCoverPoint(type, 0, a, b));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_AISetCoverPoint(int** stack, void* object) {
    int index = BSArgInt(stack, 1);
    bool flag = BSArgBool(stack, 2);
    GetAIObject(object)->SetCoverPoint(index, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetRunAwayMovepoint(int** stack, void* object) {
    float distance;
    CAIDoodad* doodad;
    CAIFilterObject* filter;
    ISceneNode* from;
    bool found;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    from = (ISceneNode*)*(*stack - (count - 1));
    distance = *(float*)(*stack - (count - 2));
    doodad = ((ISceneNode*)object)->GetAIDoodad();
    found = false;
    if (from) {
        filter = doodad->m_filter;
        CAIFilterRealPosition point;
        found = filter->FindRunAwayPoint(from, distance, &point);
        if (found) {
            ScriptMovePointView* data = (ScriptMovePointView*)((ISceneNode*)object)->GetScriptObject()->basic->GetScriptData();
            data->x = point.x;
            data->y = point.y;
            data->z = point.z;
            filter->m_aiObject->SetupArbitraryPointUpdate((EMovePointType)3, (BS_STRUCT_Vector_struct*)&data->x, 0.8f);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = found;
}

__declspec(weak) void CAIDoodad::FireAtCurrentTarget(float) {
}

void BIFunc_AIFireAtCurrentTarget(int** stack, void* object) {
    float time = BSArgFloat(stack, 1);
    ((ISceneNode*)object)->GetAIDoodad()->FireAtCurrentTarget(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) CAIDoodad* CSoldierObject::GetAIDoodad() {
    return &m_doodad;
}

__declspec(weak) void CAIDoodad::FireMMGAtCurrentTarget(CStaticObject*) {
}

void BIFunc_AIFireMMGAtCurrentTarget(int** stack, void* object) {
    BSObject* gun = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (gun) {
        TriggerObject_struct* trigger;
        ISceneNode* self = (ISceneNode*)object;
        trigger = gun->triggerObject;
        ISceneNode* node = FindMMGNode(trigger);
        if (node)
            self->GetAIDoodad()->FireMMGAtCurrentTarget((CStaticObject*)node);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AICollisionTest(int** stack, void* object) {
    float distance;
    ECollisionTestDirection direction = (ECollisionTestDirection)BSArgInt(stack, 1);
    distance = BSArgFloat(stack, 2);
    distance = GetAIObject(object)->PerformCollisionTest(direction, distance);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&distance;
}

void BIFunc_AIEngageObstacleAvoidance(int** stack, void* object) {
    bool engage = BSArgBool(stack, 1);
    float a = BSArgFloat(stack, 2);
    float b = BSArgFloat(stack, 3);
    float c = BSArgFloat(stack, 4);
    GetAIObject(object)->EngageObstacleAvoidance(engage, a, b, c);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetMovePoint(int** stack, void* m_aiObject) {
    CAIFilterObject* filter;
    bool found = false;
    filter = ((ISceneNode*)m_aiObject)->GetAIDoodad()->m_filter;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    EMovePointType type = (EMovePointType)*(*stack - (count - 1));
    CVector3 pos;

    switch (type) {
    case 1:
    case 2:
        filter->GetTargetGuessPosition((CAIFilterRealPosition&)pos);
        found = true;
        break;
    case 3: {
        BSObject* target = (BSObject*)*(*stack - (count - 2));
        if (target) {
            target->basic->GetSceneNode()->GetPosition(pos);
            found = true;
        }
        break;
    }
    case 4:
    case 5: {
        BSObject* target = (BSObject*)*(*stack - (count - 2));
        if (target) {
            PlacementView* placement;
            found = true;
            placement = ((PlacementView*)target->triggerObject->core);
            pos.Set(placement->x, placement->y, placement->z);
        }
        break;
    }
    case 6: {
        PlacementView* placement = ((PlacementView*)((BSObject*)*(*stack - (count - 2)))->triggerObject->core);
        CMatrix matrix;
        placement->orientation.GetMatrix(matrix);
        found = true;
        pos = matrix.GetFront();
        pos.d.v[0] -= placement->x;
        pos.d.v[1] -= placement->y;
        pos.d.v[2] -= placement->z;
        break;
    }
    case 7:
        ((ISceneNode*)*(*stack - (count - 2)))->GetPosition(pos);
        found = true;
        break;
    case 8: {
        BSVectorView* vector = (BSVectorView*)*(*stack - (count - 2));
        PathNodeView* node;
        pos.d.v[0] = vector->x;
        pos.d.v[1] = vector->y;
        pos.d.v[2] = vector->z;
        node = g_aigAIFilterGlobalObject.m_pathNodes->GetClosestNode((CAIFilterRealPosition&)pos, true);
        if (node) {
            found = true;
            pos.Set(node->x, node->y, node->z);
        } else {
            found = false;
        }
        break;
    }
    case 10: {
        BSObject* target = (BSObject*)*(*stack - (count - 2));
        if (target) {
            PlacementView* placement = ((PlacementView*)target->triggerObject->core);
            pos.Set(placement->x, placement->y, placement->z);
            CQuaternion orientation(placement->orientation.x, placement->orientation.y, placement->orientation.z,
                                    placement->orientation.w);
            CVector3 direction;
            direction.Set(0.0f, -1.0f, 0.0f);
            orientation.Rotate(direction);
            found = true;
            direction.d.v[0] *= 1.5f;
            direction.d.v[1] *= 1.5f;
            direction.d.v[2] *= 1.5f;
            pos.d.v[0] += direction.d.v[0];
            pos.d.v[1] += direction.d.v[1];
            pos.d.v[2] += direction.d.v[2];
        }
        break;
    }
    }
    float speed = *(float*)(*stack - (count - 3));
    MovePointInstanceView* data = (MovePointInstanceView*)((ISceneNode*)m_aiObject)->GetScriptObject()->basic->GetScriptData();
    data->x = pos.d.v[0];
    data->y = pos.d.v[1];
    data->z = pos.d.v[2];
    filter->m_aiObject->SetupArbitraryPointUpdate(type, (BS_STRUCT_Vector_struct*)&data->x, speed);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = found;
}

void BIFunc_AIStartMovePointWalk(int** stack, void* m_aiObject) {
    CAIFilterObject* filter = ((ISceneNode*)m_aiObject)->GetAIDoodad()->m_filter;
    MovePointInstanceView* data = (MovePointInstanceView*)((ISceneNode*)m_aiObject)->GetScriptObject()->basic->GetScriptData();
    CAIFilterRealPosition point(data->x, data->y, data->z);
    filter->m_aiObject->StartWalkToArbitraryPoint(point);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStopMovePointWalk(int** stack, void* m_aiObject) {
    GetAIObject(m_aiObject)->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueMovePointWalk(int** stack, void* m_aiObject) {
    GetAIObject(m_aiObject)->m_walkState = 8;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISnapToMovePoint(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    ai->m_coverOption = false;
    float z = ai->m_storedPosition.z;
    float y = ai->m_storedPosition.y;
    float x = ai->m_storedPosition.x;
    ai->m_coverTarget.x = x;
    ai->m_coverTarget.y = y;
    ai->m_coverTarget.z = z;
    ai->m_flags |= 2;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISnapToMovePointAndAngle(int** stack, void* object) {
    float angle = BSArgFloat(stack, 1);
    CAIObject* ai = GetAIObject(object);
    ai->m_coverOption = true;
    ai->m_coverValue = angle;
    float z = ai->m_storedPosition.z;
    float y = ai->m_storedPosition.y;
    float x = ai->m_storedPosition.x;
    ai->m_coverTarget.x = x;
    ai->m_coverTarget.y = y;
    ai->m_coverTarget.z = z;
    ai->m_flags |= 2;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIGetDistanceToMovePoint(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    float distance = ai->m_position.GetDistanceXYReal(ai->m_storedPosition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&distance;
}

void BIFunc_AISendFlag(int** stack, void* object) {
    CAIFilterObject* filter;
    int flag;
    int* top;
    int count;
    filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    top = *stack;
    count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    flag = *(top - (count - 1));
    switch (flag) {
    default:
        filter->m_aiObject->m_statusFlags |= flag;
        break;
    case 1:
        filter->m_aiObject->m_statusFlags |= 1;
        break;
    case 2: {
        CAIObject* ai = filter->m_aiObject;
        if (*(top - (count - 2))) {
            ai->m_statusFlags |= 2;
        } else {
            ai->m_statusFlags &= ~2;
            ai->m_flags &= ~1;
        }
        break;
    }
    case 4:
        filter->m_aiObject->m_statusFlags |= 4;
        break;
    case 8:
        if (*(top - (count - 2)))
            filter->m_aiObject->m_statusFlags |= 8;
        else
            filter->m_aiObject->m_statusFlags &= ~8;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetStatusVar(int** stack, void* object) {
    int var = BSArgInt(stack, 1);
    int value = BSArgInt(stack, 2);
    CAIObject* ai = GetAIObject(object);
    if (var == 13 && value == 15)
        ai->m_status[0] = 0;
    ai->m_status[var] = value;
    if (var == 13 && value == 15) {
        ISceneNode* anim = (ISceneNode*)(((ISceneNode*)object)->AsAnimObject());
        if (anim && (anim->GetCollisionId() == 13 || anim->GetCollisionId() == 2))
            anim->SetCollisionId((EClsnId)25);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetupGrenadeShot(int** stack, void* object) {
    BSValueView value;
    float angle;
    int flags = BSArgInt(stack, 1);
    value.i = ChooseGrenadeShot(GetAIObject(object), flags, angle);
((ScriptDataView*)    ((ISceneNode*)object)->GetScriptObject()->basic->GetScriptData())->m_unknown0b8 = angle;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_SetGravity(int** stack, void* object) {
    int enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsAnimObject()->m_keepZ = enable != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetGroundCheck(int** stack, void* object) {
    int enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsAnimObject()->m_detectGround = enable != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_InduceGroundCheck(int** stack, void* object) {
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier->m_onGround)
        BSObjectTriggerEvent(soldier->m_script, 0x85, 0, 0, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetHDCollision(int** stack, void* object) {
    bool enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CAnimObject* anim = ((ISceneNode*)object)->AsAnimObject();
    if (((ISceneNode*)anim)->GetCollisionId() == 13 || ((ISceneNode*)anim)->GetCollisionId() == 2) {
        if (enable)
            ((ISceneNode*)anim)->SetCollisionId((EClsnId)13);
        else
            ((ISceneNode*)anim)->SetCollisionId((EClsnId)2);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetCollisionToPlayer(int** stack, void* object) {
    bool player = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CAnimObject* anim = ((ISceneNode*)object)->AsAnimObject();
    if (player)
        ((ISceneNode*)anim)->SetCollisionId((EClsnId)2);
    else
        ((ISceneNode*)anim)->SetCollisionId((EClsnId)25);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetCanBePushed(int** stack, void* object) {
    bool canBePushed = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    if (object) {
        CAnimObject* anim = ((ISceneNode*)object)->AsAnimObject();
        if (anim)
            anim->m_flag2451 = canBePushed;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetInShadow(int** stack, void* object) {
    bool inShadow = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    if (object) {
        CAIFilterObject* filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
        if (filter)
            filter->m_aiObject->m_inShadow = inShadow;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisableCollision(int** stack, void* object) {
    ((ISceneNode*)((ISceneNode*)object)->AsAnimObject())->SetCollisionId((EClsnId)-1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetMechanicCollision(int** stack, void* object) {
    ISceneNode* node;
    ISceneNode* self = node = (ISceneNode*)object;
    int mode = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    switch (g_pBSObject->triggerObject->core->type) {
    case 8:
        node = self;
        break;
    default:
        node = (ISceneNode*)node->AsStaticObject();
        break;
    }
    int id;
    int none = id = -1;
    switch (mode) {
    case 0:
        id = 0;
        break;
    case 1:
        id = none;
        break;
    case 2:
        id = 15;
        break;
    case 3:
        id = 17;
        break;
    case 4:
        id = 16;
        break;
    case 5:
        id = 19;
        break;
    case 6:
        id = 18;
        break;
    case 7:
        id = 20;
        break;
    case 8:
        id = 24;
        break;
    case 9:
        id = 26;
        break;
    case 10:
        id = 27;
        break;
    case 11:
        id = 1;
        break;
    }
    node->SetCollisionId((EClsnId)id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PathMechAllowCollisionDamage(int** stack, void* object) {
    int allow = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsStaticObject()->m_damageable = allow != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetHeadAsRoot(int** stack, void* object) {
    ((CSoldierObject*)object)->SetHeadTrans(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetPlayerCollision(int** stack, void*) {
    int mode = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (player) {
        int id;
        int none = id = -1;
        switch (mode) {
        case 0:
            id = 1;
            break;
        case 1:
            id = none;
            break;
        case 2:
            id = 21;
            break;
        }
        player->SetCollisionId((EClsnId)id);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventSelf(int** stack, void*) {
    BSObjectTriggerEvent((BSObject*)g_pBSObject, (*stack)[-1], (void*)(*stack)[0], (BSObject*)g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventParent(int** stack, void*) {
    BSObjectTriggerEvent(g_pBSObject->triggerObject->bsObject, (*stack)[-1], (void*)(*stack)[0], (BSObject*)g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEvent(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* target = (BSObject*)*(*stack - (count - 1));
    int event = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    if (target && target != (BSObject*)-1)
        BSObjectTriggerEvent(target, event, data, (BSObject*)g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventImmediate(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectTriggerEvent((BSObject*)*(*stack - (count - 1)), *(*stack - (count - 2)), (void*)*(*stack - (count - 3)),
                         (BSObject*)g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventDelayed(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSRegisterTimerEvent(*(*stack - (count - 1)), *(*stack - (count - 3)), (BSObject*)*(*stack - (count - 2)),
                         (void*)*(*stack - (count - 4)), (ETimerReplaceMethod)1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendMessage(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSSendMessage(*(*stack - (count - 1)), (BSObject*)g_pBSObject, g_pBSObject->triggerObject, (BSObject*)g_pBSObject,
                  (void*)*(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerIsMyWeaponAProjectile(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = player->GetCurrentWeapon()->m_properties->projectile != 0;
}

void BIFunc_SetPlayerWielding(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    player->m_wielding = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerFireMyWeapon(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->FireMyWeapon(*(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->StartReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerReloadSingle(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->ReloadSingle();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerClearReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->ClearReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerFinishedReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->DoneReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartCameraShake(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float strength = *(float*)(*stack - (count - 1));
    float time = *(float*)(*stack - (count - 2));
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->basic && g_pBSObject->basic->GetSceneNode() && g_pBSObject->basic->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
    if (player)
        player->StartCameraShake(strength, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStopCameraShake(int** stack, void*) {
    float time = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (g_bInMultiplayerMode && g_pBSObject && g_pBSObject->basic && g_pBSObject->basic->GetSceneNode() && g_pBSObject->basic->GetSceneNode()->AsPlayerObject())
        player = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
    if (player)
        player->StopCameraShake(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerCanCrouch(int** stack, void*) {
    bool canCrouch = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (player)
        player->m_canCrouch = canCrouch;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerMotionShake(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float strength = *(float*)(*stack - (count - 1));
    float time = *(float*)(*stack - (count - 2));
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (player)
        player->DoMotionShake(strength, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerScreenFlash(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int fromR = *(*stack - (count - 1));
    int fromG = *(*stack - (count - 2));
    int fromB = *(*stack - (count - 3));
    int fromA = *(*stack - (count - 4));
    int toR = *(*stack - (count - 5));
    int toG = *(*stack - (count - 6));
    int toB = *(*stack - (count - 7));
    int toA = *(*stack - (count - 8));
    float duration = *(float*)(*stack - (count - 9));
    g_screenflash.m_time = 0.0f;
    g_screenflash.SetFrom(CColor(fromR, fromG, fromB, fromA));
    g_screenflash.SetTo(CColor(toR, toG, toB, toA));
    g_screenflash.m_duration = duration;
    CFader::SetControl(&g_screenflash);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartPath(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int first = *(*stack - (count - 1));
    int second = *(*stack - (count - 2));
    float speed = *(float*)(*stack - (count - 3));
    CAISplinePath* firstPath;
    CAISplinePath* secondPath;
    if (first)
        firstPath = g_aigAIFilterGlobalObject.m_splines->GetPath(first);
    else
        firstPath = 0;
    if (second)
        secondPath = g_aigAIFilterGlobalObject.m_splines->GetPath(second);
    else
        secondPath = 0;
    g_scene.GetPlayer(0)->MoveOnPath(firstPath, secondPath, speed);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStopPath(int** stack, void*) {
    g_scene.GetPlayer(0)->StopPath();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerDeath(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (g_bInMultiplayerMode) {
        player->StartDeathSequence();
        player->DropMPDumpObject();
    } else {
        g_scene.GetPlayer(0)->StartDeathSequence();
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerGetWeaponRefireRate(int** stack, void* object) {
    CWeapon* weapon = ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon();
    int rate = 0;
    if (weapon)
        rate = weapon->m_properties->fireDelay;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = rate;
}

void BIFunc_PlayerAddHitDirection(int** stack, void* object) {
    int direction = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (direction == 0)
        player->m_ui.AddHitDirection(1);
    else if (direction == 1)
        player->m_ui.AddHitDirection(3);
    else if (direction == 2)
        player->m_ui.AddHitDirection(4);
    else if (direction == 3)
        player->m_ui.AddHitDirection(2);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_IsPlayerAiming(int** stack, void* object) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = ((ISceneNode*)object)->AsPlayerObject()->m_aiming;
}

void BIFunc_IsPlayerDisguised(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    // through ISceneNode*: the original emitted ISceneNode's weak copy here
    DisguiseView* disguise = (DisguiseView*)((ISceneNode*)g_scene.GetPlayer(0))->GetScriptObject()->basic->GetScriptData();
    bool disguised = false;
    if (disguise->disguised && disguise->active && !HasArmedWeapon(g_scene.GetPlayer(0)))
        disguised = true;
    **stack = disguised;
}

void BIFunc_IsPlayerCrouching(int** stack, void*) {
    CPlayerObject* player;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    if (g_bInMultiplayerMode)
        player = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
    else
        player = g_scene.GetPlayer(0);
    **stack = player->IsPlayerCrouching();
}

void BIFunc_SetPlayerFallingDamage(int** stack, void*) {
    bool enable = BSArgBool(stack, 1);
    g_scene.GetPlayer(0)->SetFallingDamageState(enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerRespawn(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->Respawn();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayAnimation(int** stack, void* user) {
    CAnimObject* object;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = false;
    ((CAnimObject*)user)->m_useTranslation = true;
    object = (CAnimObject*)user;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)object->GetScriptObject()->basic->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayLocomotion(int** stack, void* user) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = true;
    ((CAnimObject*)user)->m_useTranslation = true;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)((CAnimObject*)user)->GetScriptObject()->basic->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayAnimationNoTranslation(int** stack, void* user) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    ((CAnimObject*)user)->m_movePending = false;
    ((CAnimObject*)user)->m_useTranslation = false;
    if (((CAnimObject*)user)->SetAnimationState(state, 1.0f, value, data) == -65536 &&
        ((PlayerScriptDataView*)((CAnimObject*)user)->GetScriptObject()->basic->GetScriptData())->m_value00 <= 0)
        ((CAnimObject*)user)->QueueAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayAnimationOnOther(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    unsigned short state = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    void* data = (void*)*(*stack - (count - 3));
    CAnimObject* object = (CAnimObject*)*(*stack - (count - 4));
    object->SetAnimationState(state, 1.0f, value, data);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayFacialAnimation(int** stack, void* object) {
    ((CSoldierObject*)object)->SetFaceAnimationState(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)), -1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_RegisterTimerEvent(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSRegisterTimerEvent(*(*stack - (count - 1)), *(*stack - (count - 2)), (BSObject*)g_pBSObject,
                         (void*)*(*stack - (count - 3)), (ETimerReplaceMethod)0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_EnableNonVisDestruct(int** stack, void* object) {
    ((NonVisDestructView*)object)->nonVisDestruct = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) == 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerHasMeleeWeapon(int** stack, void* object) {
    bool melee = false;
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (player->GetCurrentWeapon()) {
        switch (player->GetCurrentWeapon()->m_type) {
        case 33:
        case 34:
        case 37:
            melee = false;
            break;
        default:
            melee = true;
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = melee;
}

void BIFunc_PlayerCanCookGrenades(int** stack, void* object) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    bool canCook;
    if (g_bInMultiplayerMode) {
        int player = ((ISceneNode*)object)->AsPlayerObject()->m_controller;
        canCook = g_Shell.m_mp.players[player].cookGrenades != 0;
    }
    else
        canCook = (unsigned char)g_Shell.m_options.m_settings[3] != 0;
    **stack = canCook;
}

void BIFunc_PlayerCanSwitchWeapon(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = player->CanPlayerSwitchWeapon();
}

void BIFunc_PlayerSwitchWeapons(int** stack, void* object) {
    int direction = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsPlayerObject()->CycleWeapon(direction, -1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetRandomInteger(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int low = *(*stack - (count - 1));
    int high = *(*stack - (count - 2));
    int value = MathFunRandom(low, high);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = value;
}

void BIFunc_GetRandomFloat(int** stack, void*) {
    BSValueView value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float low = *(float*)(*stack - (count - 1));
    float high = *(float*)(*stack - (count - 2));
    value.f = MathFunRandom(low, high);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_GetMyInstanceData(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = (int)g_pBSObject->basic->GetScriptData(); // a pointer in a 32-bit script stack slot (PC truncation hazard)
}

void BIFunc_CreateChildRootHierObject(int** stack, void*) {
    int object = 0;
    object = *CreateRootHierObject(g_pBSObject->triggerObject, *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&object;
}

void BIFunc_CreateChildSubHierObject(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int parent = *(*stack - (count - 1));
    int child = *(*stack - (count - 2));
    int attachment = *(*stack - (count - 3));
    CHierObject* hier = ((ISceneNode*)object)->AsHierObject();
    CreateSubHierObject(hier, parent, child, (DWI_ATTACHMENT_CRC_ENUM)attachment);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SwapHierObject(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int first = *(*stack - (count - 1));
    int second = *(*stack - (count - 2));
    CHierObject* hier = ((ISceneNode*)object)->AsHierObject();
    SwapHierObject(hier, first, second);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DestroySubHierObject(int** stack, void* object) {
    int id = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CHierObject* hier = ((ISceneNode*)object)->AsHierObject();
    if (id == 0)
        DelayDestroyObject(g_pBSObject->basic);
    else
        DestroySubHierObject(hier, id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateChild(int** stack, void*) {
    int value = 0;
    int argument = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    switch (g_pBSObject->triggerObject->core->type) {
    case 9:
    case 14:
        value = (int)CreateObject(g_pBSObject->triggerObject, argument, 0);
        break;
    case 3: {
        int* created = CreateObject(g_pBSObject->triggerObject, argument, 0);
        if (created)
            value = *created;
        break;
    }
    default:
        value = *CreateObject(g_pBSObject->triggerObject, argument, 0);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_DestroyObject(int** stack, void*) {
    int target = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    switch (g_pBSObject->triggerObject->core->type) {
    case 14:
        ((ISceneNode*)target)->MarkForDestruction(0);
        break;
    case 9:
        ((CParticleSystem*)target)->DeActivate();
        break;
    default: {
        BSObject* script = (BSObject*)target;
        if (!script)
            script = g_pBSObject;
        if (script->basic)
            DelayDestroyObject(script->basic);
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CanICreateChild(int** stack, void*) {
    bool can = false;
    if (g_iGermanCreationQueueHeadIndex == g_iGermanCreationQueueTailIndex && g_numActiveSoldiers < g_maxActiveSoldiers)
        can = true;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = can;
}

void BIFunc_CreateChildThrownObject(int** stack, void* object) {
    CThrownObject* thrown;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float speed = *(float*)(*stack - (count - 2));
    float dx = *(float*)(*stack - (count - 3));
    float dy = *(float*)(*stack - (count - 4));
    float dz = *(float*)(*stack - (count - 5));
    int type = *(*stack - (count - 6));
    thrown = CreateSpecialThrownObject(g_pBSObject->triggerObject, g_pBSObject->triggerObject->core->crc, *(*stack - (count - 1)));
    CMatrix matrix;
    if (object) {
        ((ISceneNode*)object)->GetTMLocalToWorld(matrix);
        thrown->SetTMLocalToWorld(matrix);
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        core->rotation.GetMatrix(matrix);
        matrix.SetPos(position);
        thrown->SetTMLocalToWorld(matrix);
    }
    CVector3 velocity(dx, dy, dz);
    velocity.Normalize();
    velocity *= speed;
    thrown->SetVelocity(velocity);
    thrown->BeginUpdate(1.0f);
    int id;
    int none = id = -1;
    switch (type) {
    case 0:
        id = 0;
        break;
    case 1:
        id = none;
        break;
    case 2:
        id = 15;
        break;
    case 3:
        id = 17;
        break;
    case 4:
        id = 16;
        break;
    case 5:
        id = 19;
        break;
    case 6:
        id = 18;
        break;
    case 7:
        id = 20;
        break;
    case 8:
        id = 24;
        break;
    case 9:
        id = 26;
        break;
    case 10:
        id = 27;
        break;
    case 11:
        id = 1;
        break;
    }
    thrown->SetCollisionId((EClsnId)id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateChildFallingObject(int** stack, void* object) {
    CThrownObject* thrown;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int type = *(*stack - (count - 2));
    thrown = CreateSpecialThrownObject(g_pBSObject->triggerObject, g_pBSObject->triggerObject->core->crc, *(*stack - (count - 1)));
    CMatrix matrix;
    if (object) {
        ((ISceneNode*)object)->GetTMLocalToWorld(matrix);
        thrown->SetTMLocalToWorld(matrix);
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        core->rotation.GetMatrix(matrix);
        matrix.SetPos(position);
        thrown->SetTMLocalToWorld(matrix);
    }
    thrown->m_drop = 0;
    CVector3 velocity(0.0f, 0.0f, 0.0f);
    thrown->SetVelocity(velocity);
    thrown->BeginUpdate(1.0f);
    int id;
    int none = id = -1;
    switch (type) {
    case 0:
        id = 0;
        break;
    case 1:
        id = none;
        break;
    case 2:
        id = 15;
        break;
    case 3:
        id = 17;
        break;
    case 4:
        id = 16;
        break;
    case 5:
        id = 19;
        break;
    case 6:
        id = 18;
        break;
    case 7:
        id = 20;
        break;
    case 8:
        id = 24;
        break;
    case 9:
        id = 26;
        break;
    case 10:
        id = 27;
        break;
    case 11:
        id = 1;
        break;
    }
    thrown->SetCollisionId((EClsnId)id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DropFallingObject(int**, void* object) {
    CThrownObject* thrown = ((ISceneNode*)object)->AsStaticObject()->AsThrownObject();
    thrown->m_drop = 1;
}

void BIFunc_DestroyThrownObject(int** stack, void* object) {
    ((ISceneNode*)object)->AsStaticObject()->AsThrownObject()->MarkForDestruction(2);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_RegisterDistanceToTarget(int** stack, void* object) {
    int result = 0;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    unsigned short time = *(*stack - (count - 1));
    int nearDistance = *(*stack - (count - 2));
    int nearSquared = nearDistance * nearDistance;
    int farDistance = *(*stack - (count - 3));
    int farSquared = farDistance * farDistance;
    int repeat = *(*stack - (count - 4));
    CAIObject* ai = ((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject;
    if (HasTarget(ai))
        result = (int)g_DistanceToTargetSchedule.Register(g_pBSObject, time, (bool)repeat, nearSquared, farSquared, 0);
    else
        BSObjectTriggerEvent(g_pBSObject, 69, 0, g_pBSObject, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_RegisterTargetSearch(int** stack, void* object) {
    CAIFilterObject* filter;
    MatchListView* list;
    int params;
    float range;
    float angle;
    int mode;
    int count;
    unsigned short time;
    int repeat;
    filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    params = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    mode = *(*stack - (params - 1));
    range = *(float*)(*stack - (params - 2));
    angle = *(float*)(*stack - (params - 3));
    list = (MatchListView*)*(*stack - (params - 4));
    count = *(*stack - (params - 5));
    time = *(*stack - (params - 6));
    repeat = *(*stack - (params - 7)) != 0;
    filter->SetTargetMode((aifilter_target_mode)0);
    switch (mode) {
    case 2:
        filter->m_aiObject->SetupFieldOfViewModeList(list->list, count, range, angle);
        break;
    case 3:
        filter->m_aiObject->SetupLineOfSightModeList(list->list, count, range);
        break;
    }
    int result = (int)g_TargetSearchSchedule.Register(g_pBSObject, time, repeat, mode, 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_RegisterCorpseSearch(int** stack, void* object) {
    CAIDoodad* doodad = ((ISceneNode*)object)->GetAIDoodad();
    unsigned short time = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 3));
    doodad->m_filter->m_aiObject->SetupFieldOfViewCorpse(*(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)), *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2)));
    int result = (int)g_CorpseSearchSchedule.Register(g_pBSObject, time, true, 0, 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_RegisterTargetCheck(int** stack, void* object) {
    int* args;
    int count;
    CAIFilterObject* filter;
    int result;
    int mode;
    float range;
    float angle;
    int target;
    unsigned short time;
    int flag;
    result = 0;
    filter = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
    count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    args = *stack;
    mode = *(args - (count - 1));
    range = *(float*)(args - (count - 2));
    angle = *(float*)(args - (count - 3));
    target = *(args - (count - 4));
    time = *(args - (count - 5));
    flag = *(args - (count - 6));
    if (target && GetScriptFilter((BSObject*)target)) {
        filter->SetTargetMode((aifilter_target_mode)0);
        switch (mode) {
        case 1:
            break;
        case 2:
            filter->m_aiObject->SetupFieldOfViewModeObject(GetScriptAIObject((BSObject*)target), range, angle);
            break;
        case 3:
            filter->m_aiObject->SetupLineOfSightModeObject(GetScriptAIObject((BSObject*)target), range);
            break;
        case 4: {
            CAIObject* other = GetScriptAIObject((BSObject*)target);
            CAIObject* self = filter->m_aiObject;
            if (other == self->m_target) {
                self->SetupVisionSeekingMode(other, *(CAIFilterRealPosition*)((char*)self + 336), range);
            } else {
                // the header's (fff) constructor; z and y are read first, as the original loads them
                float z = ((CAIFilterRealPosition*)((char*)other + 24))->z;
                float y = ((CAIFilterRealPosition*)((char*)other + 24))->y;
                CAIFilterRealPosition point(((CAIFilterRealPosition*)((char*)other + 24))->x, y, z);
                point.z += 0.8f;
                self->SetupVisionSeekingMode(other, point, range);
            }
            break;
        }
        case 5:
            filter->m_aiObject->SetupLineOfSightModeObject(GetScriptAIObject((BSObject*)target), range);
            break;
        }
        result = (int)g_TargetCheckSchedule.Register(g_pBSObject, time, (bool)flag, mode, (int)range, target);
    } else {
        BSObjectTriggerEvent(g_pBSObject, 69, 0, g_pBSObject, true);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_RegisterBuddyPlayerCheck(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad();
    int result = (int)g_BuddyPlayerCheckSchedule.Register(g_pBSObject, BSArgInt(stack, 4), BSArgBool(stack, 5), BSArgBool(stack, 1), BSArgFloat(stack, 2), BSArgInt(stack, 3));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_StopTargetSearch(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_TargetSearchSchedule.Unregister(record);
    else
        g_TargetSearchSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopTargetCheck(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_TargetCheckSchedule.Unregister(record);
    else
        g_TargetCheckSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopDistanceToTarget(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_DistanceToTargetSchedule.Unregister(record);
    else
        g_DistanceToTargetSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopBuddyPlayerCheck(int** stack, void*) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_BuddyPlayerCheckSchedule.Unregister(record);
    else
        g_BuddyPlayerCheckSchedule.Unregister(g_pBSObject);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetGrenadeHoldTime(int** stack, void* object) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    float time = ((ISceneNode*)object)->AsPlayerObject()->m_grenadeHoldTime;
    **stack = *(int*)&time;
}

void BIFunc_StartGrenadeHold(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (player->m_grenadeHoldTime < 0.0f)
        player->m_grenadeHoldTime = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopGrenadeHold(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    player->m_grenadeHoldTime = -1.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartGrenadeCook(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->StartGrenadeCook();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetWeaponEnable(int** stack, void* object) {
    EWeaponTypes type = (EWeaponTypes)BSArgInt(stack, 1);
    bool enable = BSArgBool(stack, 2);
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    bool result = player->SetWeaponEnable(type, enable);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_BreakPoint(int** stack, void*) {
    printf("\nbreak point!");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DebugTTYPrint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_ScriptError(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) void CBullet::GetPosition(CVector3& v) const {
    v = PositionRow();
}

void BIFunc_GetObjInfo(int** stack, void* object) {
    ISceneNode* self;
    CAIFilterObject* filter;
    int targetOffset;
    BSGO_Basic* basic;
    int which;
    ISceneNode* node;
    bool isFloat;
    int iresult;
    BSObject* target;
    float fresult;
    float value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    filter = 0;
    iresult = 0;
    basic = 0;
    node = 0;
    fresult = 0.0f;
    target = ReadObject((int*)((char*)*stack - (targetOffset = (count - 2) * sizeof(int))));
    value = *(float*)ARG(3);
    self = (ISceneNode*)object;
    isFloat = false;
    which = *ARG(1);
    CVector3 selfPos;
    CVector3 targetPos;
    CAIFilterRealPosition pos;

    switch (which) {
    case 1:
        iresult = (int)g_scene.GetPlayer(0)->GetScriptObject();
        break;
    case 2:
        iresult = (int)g_pBSObject;
        break;
    case 3:
        if (target) {
            if (self)
                filter = self->GetAIDoodad()->m_filter;
            else
                filter = 0;
            iresult = (int)filter->GetTargetScript();
        }
        break;
    case 10:
        if (target)
            basic = target->basic;
        if (basic)
            node = (0, basic->GetSceneNode());
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            fresult = sqrtf(dx * dx + dy * dy);
        }
        break;
    case 11:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            selfPos -= targetPos;
            fresult = sqrtf(selfPos.d.v[0] * selfPos.d.v[0] + selfPos.d.v[1] * selfPos.d.v[1] + selfPos.d.v[2] * selfPos.d.v[2]);
        }
        break;
    case 12:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            fresult = dx * dx + dy * dy;
        }
        break;
    case 13:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetPosition(targetPos);
            isFloat = true;
            float dx = selfPos.d.v[0] - targetPos.d.v[0];
            float dy = selfPos.d.v[1] - targetPos.d.v[1];
            float dz = selfPos.d.v[2] - targetPos.d.v[2];
            fresult = dx * dx + dy * dy + dz * dz;
        }
        break;
    case 14:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 right;
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            self->GetRightward(right);
            fresult = MathFunGetPanAngleDiffNoRoll(&selfPos, &targetPos, &right);
            isFloat = true;
        }
        break;
    case 15:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 right;
            CVector3 forward;
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            self->GetRightward(right);
            self->GetForward(forward);
            fresult = MathFunGetTiltAngleDiffNoRoll(&selfPos, &targetPos, &right, &forward);
            isFloat = true;
        }
        break;
    case 16:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            self->GetPosition(selfPos);
            node->GetPosition(targetPos);
            isFloat = true;
            fresult = targetPos.d.v[2] - selfPos.d.v[2];
        }
        break;
    case 17: {
        CVector3 right;
        CAIFilterRealPosition guess;
        self->GetAIDoodad()->m_filter->GetTargetGuessPosition(guess);
        self->GetPosition(selfPos);
        guess.x -= selfPos.d.v[0]; guess.y -= selfPos.d.v[1]; guess.z -= selfPos.d.v[2];
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(guess.x, guess.y) - facing);
        isFloat = true;
        break;
    }
    case 18: {
        CVector3 right;
        CVector3 forward;
        CAIFilterRealPosition guess;
        self->GetAIDoodad()->m_filter->GetTargetGuessPosition(guess);
        self->GetPosition(selfPos);
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        self->GetForward(forward);
        MathFunRotateAboutZ(&forward.d.v[0], &forward.d.v[1], -facing);
        guess.x -= selfPos.d.v[0]; guess.y -= selfPos.d.v[1]; guess.z -= selfPos.d.v[2];
        MathFunRotateAboutZ(&guess.x, &guess.y, -MathFunAtan2F(guess.x, guess.y));
        float pitch = MathFunAtan2F(-forward.d.v[2], forward.d.v[1]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(-guess.z, guess.y) - pitch);
        isFloat = true;
        break;
    }
    case 20: {
        CVector3 right;
        ObjectInfoView* data = (ObjectInfoView*)((BSObject*)self->GetScriptObject())->basic->GetScriptData();
        self->GetPosition(selfPos);
        targetPos.d.v[0] = data->x;
        targetPos.d.v[1] = data->y;
        targetPos.d.v[2] = data->z;
        targetPos -= selfPos;
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(targetPos.d.v[0], targetPos.d.v[1]) - facing);
        isFloat = true;
        break;
    }
    case 21: {
        CVector3 right;
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        CAIObject* ai = filter->m_aiObject;
        { float z = ai->m_moveTarget.z; float y = ai->m_moveTarget.y; float x = ai->m_moveTarget.x; pos.Set(x, y, z); }
        self->GetPosition(selfPos);
        pos.x -= selfPos.d.v[0]; pos.y -= selfPos.d.v[1]; pos.z -= selfPos.d.v[2];
        self->GetRightward(right);
        float facing = MathFunAtan2F(-right.d.v[1], right.d.v[0]);
        fresult = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(pos.x, pos.y) - facing);
        isFloat = true;
        break;
    }
    case 23:
        iresult = 0;
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterRealPosition start;
            self->GetPosition(targetPos);
            start = targetPos;
            node->GetPosition(targetPos);
            pos = targetPos;
            start.z += value;
            pos.z += 0.8f;
            iresult = !CheckVisionLine(start, pos, 0);
        }
        break;
    case 24:
        isFloat = true;
        fresult = 0.0f;
        if (self && self->AsSoldierObject()) {
            CAIFilterObject* f = GetFilter(self);
            if (f && f->m_aiObject->m_lookPointSet) {
                if (target)
                    basic = target->basic;
                if (basic)
                    node = basic->GetSceneNode();
                if (node) {
                    CAIObject* ai = f->m_aiObject;
                    { float z = ai->m_lookPoint.d.v[2]; float y = ai->m_lookPoint.d.v[1]; float x = ai->m_lookPoint.d.v[0]; pos.Set(x, y, z); }
                    selfPos.Set(pos.x, pos.y, pos.z);
                    node->GetPosition(targetPos);
                    selfPos -= targetPos;
                    fresult = sqrtf(selfPos.d.v[0] * selfPos.d.v[0] + selfPos.d.v[1] * selfPos.d.v[1] + selfPos.d.v[2] * selfPos.d.v[2]);
                }
            }
        }
        break;
    case 25:
        iresult = 0;
        if (self->AsSoldierObject()) {
            CAIObject* ai = GetFilter(self)->m_aiObject;
            if (ai->m_lookPointSet) {
                { float z = ai->m_lookPoint.d.v[2]; float y = ai->m_lookPoint.d.v[1]; float x = ai->m_lookPoint.d.v[0]; pos.Set(x, y, z); }
                iresult = ai->IsObjectInLineOfSight(pos, value, false);
            }
        }
        break;
    case 26:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInLineOfSight(pos, value, false);
        }
        break;
    case 27:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        }
        break;
    case 28:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CAIFilterObject* f = GetFilter(self);
            node->GetPosition(targetPos);
            pos = targetPos;
            iresult = f->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        }
        break;
    case 29:
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        (*(ISceneNode**)((char*)*stack - targetOffset))->GetPosition(targetPos);
        pos = targetPos;
        iresult = filter->m_aiObject->IsObjectInFieldOfView(pos, value, 50.0f, false);
        break;
    case 30:
        if (self)
            filter = self->GetAIDoodad()->m_filter;
        (*(ISceneNode**)((char*)*stack - targetOffset))->GetPosition(targetPos);
        pos = targetPos;
        iresult = filter->m_aiObject->IsObjectReachable(pos);
        break;
    case 35:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 other;
            CVector3 forward;
            if (self) {
                self->GetPosition(selfPos);
            } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
                MOH_core_Struct* core = g_pBSObject->triggerObject->core;
                selfPos.Set(core->position[0], core->position[1], core->position[2]);
            }
            node->GetForward(forward);
            node->GetPosition(other);
            CVector3 d;
            d.d.v[0] = selfPos.d.v[0] - other.d.v[0];
            d.d.v[1] = selfPos.d.v[1] - other.d.v[1];
            d.d.v[2] = selfPos.d.v[2] - other.d.v[2];
            float length = sqrtf(d.d.v[0] * d.d.v[0] + d.d.v[1] * d.d.v[1] + d.d.v[2] * d.d.v[2]);
            if (length != 0.0f) {
                float scale = 1.0f / length;
                d.d.v[0] *= scale;
                d.d.v[1] *= scale;
            }
            isFloat = true;
            float dot = d.d.v[0];
            dot *= forward.d.v[0];
            dot += d.d.v[1] * forward.d.v[1];
            fresult = dot;
        } else {
            isFloat = true;
            fresult = 0.0f;
        }
        break;
    case 37:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 forward;
            CVector3 other;
            self->GetForward(forward);
            self->GetPosition(selfPos);
            node->GetPosition(other);
            float dot = other.d.v[0] - selfPos.d.v[0];
            dot *= forward.d.v[0];
            float dy = other.d.v[1] - selfPos.d.v[1];
            dot += dy * forward.d.v[1];
            iresult = dot < 0.0f;
        }
        break;
    case 38:
        if (target)
            basic = target->basic;
        if (basic)
            node = basic->GetSceneNode();
        if (node) {
            CVector3 other;
            CVector3 right;
            node->GetRightward(right);
            self->GetPosition(selfPos);
            node->GetPosition(other);
            CVector3 d;
            d.d.v[0] = selfPos.d.v[0] - other.d.v[0];
            d.d.v[1] = selfPos.d.v[1] - other.d.v[1];
            d.d.v[2] = selfPos.d.v[2] - other.d.v[2];
            float length = sqrtf(d.d.v[0] * d.d.v[0] + d.d.v[1] * d.d.v[1] + d.d.v[2] * d.d.v[2]);
            if (length != 0.0f) {
                float scale = 1.0f / length;
                d.d.v[0] *= scale;
                d.d.v[1] *= scale;
            }
            isFloat = true;
            float dot = d.d.v[0];
            dot *= right.d.v[0];
            dot += d.d.v[1] * right.d.v[1];
            fresult = dot;
        } else {
            isFloat = true;
            fresult = 0.0f;
        }
        break;
    case 44: {
        BSObject* script = (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
        ObjectInfoView* data;
        if (script && (data = (ObjectInfoView*)script->basic->GetScriptData()))
            iresult = data->value;
        break;
    }
    case 45: {
        BSObject* script = (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
        MOH_mechanic_Struct* record;     // the player's record
        if (script && (record = (MOH_mechanic_Struct*)script->triggerObject->core))
            iresult = record->health;
        break;
    }
    case 60:
        if (target) {
            if (g_bInMultiplayerMode) {
                if (target && target->basic && target->basic->GetSceneNode() &&
                    target->basic->GetSceneNode()->AsPlayerObject())
                    iresult = 1;
                else
                    iresult = 0;
            } else {
                iresult = target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject();
            }
        }
        break;
    case 61:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 1;
            else
                iresult = target->triggerObject->core->state.team == 1;
        }
        break;
    case 62:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 0;
            else
                iresult = target->triggerObject->core->state.team == 2;
        }
        break;
    case 63:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 0;
            else
                iresult = target->triggerObject->core->state.team == 0;
        }
        break;
    case 64:
        if (target)
            iresult = target->triggerObject->core->field38;
        break;
    case 65:
        if (target) {
            if (target == (BSObject*)g_scene.GetPlayer(0)->GetScriptObject())
                iresult = 1;
            else
                iresult = target->triggerObject->core->state.team;
        }
        break;
    case 66:
        if (target)
            iresult = target->triggerObject->core->flags & 1;
        break;
    case 67:
        if (target)
            iresult = target->triggerObject->core->field3a;
        break;
    case 68:
        if (target)
            iresult = (target->triggerObject->core->flags >> 1) & 1;
        break;
    case 69:
        if (target)
            iresult = target->triggerObject->core->field3c;
        break;
    case 70:
        if (target)
            iresult = ((MOH_enemy_Struct*)target->triggerObject->core)->health;
        break;
    case 71:
        if (target)
            iresult = ((MOH_enemy_Struct*)target->triggerObject->core)->health;
        break;
    case 72:
        if (target && target->basic)
            iresult = (int)target->basic->GetSceneNode();
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    if (isFloat)
        **stack = *(int*)&fresult;
    else
        **stack = *(int*)&iresult;
}

void BIFunc_SetObjInfo(int** stack, void* object) {
    ISceneNode* self = (ISceneNode*)object;
    bool result = false;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int which = *(*stack - (count - 1));
    BSObject* target = *(BSObject**)(*stack - (count - 2));
    int value = *(*stack - (count - 3));

    switch (which) {
    case 2: {
        BSObject* script = static_cast<ISceneNode*>(g_scene.GetPlayer(0))->GetScriptObject();

        if (script) {
            MOH_mechanic_Struct* core = (MOH_mechanic_Struct*)script->triggerObject->core; // the player's record
            ObjectInfoView* data = (ObjectInfoView*)script->basic->GetScriptData();

            if (core && data) {
                int health = data->value + value;

                if (health > core->health)
                    health = core->health;
                if (health < 0)
                    health = 0;
                data->value = health;
                result = true;
            }
        }
        break;
    }
    case 3:
        break;
    case 4:
        self->AsSoldierObject()->SwitchWeapon(value);
        result = true;
        break;
    case 5:
        EnableDumpCollisionsByType((EDumpType)0, -1, value != 0);
        break;
    case 6: {
        CSoldierObject* soldier = self->AsSoldierObject();

        if (soldier)
            soldier->m_noExplosionPush = value != 0;
        break;
    }
    case 7:
        if (self && target && self->AsSoldierObject()) {
            CAIFilterObject* holder = 0;

            if (object)
                holder = ((ISceneNode*)object)->GetAIDoodad()->m_filter;
            if (holder) {
                ISceneNode* node = 0;
                BSGO_Basic* user = 0;

                if (target)
                    user = target->basic;
                if (user)
                    node = user->GetSceneNode();
                if (node) {
                    CVector3 position;
                    CAIObject* ai;

                    node->GetPosition(position);
                    float z = position.d.v[2] += 0.5f;
                    float y = position.d.v[1];
                    float x = position.d.v[0];
                    ai = (CAIObject*)holder->m_aiObject;
                    ai->m_lookPoint.d.v[0] = x;
                    ai->m_lookPoint.d.v[1] = y;
                    ai->m_lookPoint.d.v[2] = z;
                    ai->m_lookPointSet = true;
                }
            }
        }
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void MakeNoise(void* source, CAIFilterObject* filter, const CVector3& position, int type, float loudness, bool flag,
               int value) {
    MakeNoiseAt(source, filter, (const CAIFilterRealPosition&)position, type, loudness, flag, value);
}

void MakeNoise(ISceneNode* node, int type, float loudness, int value) {
    CAIFilterObject* filter = 0;
    if (node && node->GetAIDoodad())
        filter = node->GetAIDoodad()->m_filter;
    CVector3 position;
    if (node)
        node->GetPosition(position);
    const CVector3& pos = position;
    MakeNoise(node, filter, pos, type, loudness, true, value);
}

void BIFunc_MakeNoiseFromInputTrigger(int** stack, void* object) {
    ENoiseType type;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    TriggerObject_struct* trigger = *(TriggerObject_struct**)(*stack - (count - 1));
    float loudness = *(float*)(*stack - (count - 3));
    if (*(*stack - (count - 2)) == 0)
        type = NOISE_TYPE_51;
    else
        type = NOISE_TYPE_52;
    MOH_core_Struct* core = trigger->core;
    CAIFilterRealPosition position(core->position[0], core->position[1], core->position[2]);
    MakeNoiseAt(object, 0, position, type, loudness, true, 1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MakeNoise(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int* args;
    long flag;
    int type = 52;
    float loudness;
    args = *stack;
    args = args - (count - 1);
    loudness = *(float*)(*stack - (count - 2));
    flag = *args;
    if (flag == 0)
        type = 51;
    if (g_pBSObject && g_pBSObject->basic && g_pBSObject->basic->GetSceneNode()) {
        ISceneNode* node = g_pBSObject->basic->GetSceneNode();
        MakeNoise(node, type, loudness, type == 51 ? 1 : 3);
    } else if (g_pBSObject && g_pBSObject->triggerObject && g_pBSObject->triggerObject->core) {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        CAIFilterRealPosition position(core->position[0], core->position[1], core->position[2]);
        MakeNoiseAt(object, 0, position, type, loudness, true, type == 51 ? 1 : 3);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetVoiceHandle(int** stack, void* object) {
    int value = -1;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier)
        value = soldier->m_voice;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_StopCurrentVoice(int** stack, void* object) {
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier && soldier->m_voice != -1) {
        g_SoundSchedule.RemoveSound(soldier->m_voice, true);
        soldier->m_voice = -1;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = 1;
}

void BIFunc_GetClosestValidWaypoint(int** stack, void*) {
    int value;
    DWI_OBJECT_CRC_ENUM type = (DWI_OBJECT_CRC_ENUM)BSArgInt(stack, 1);
    float radius = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 3));
    bool any = BSArgBool(stack, 5);
    _ProximityData* proximity = g_pBSObject->basic->GetProximityData();
    if (proximity->leaf) {
        CVector3 position;
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        radius *= radius;
        WaypointView* waypoint = (WaypointView*)g_aigAIFilterGlobalObject.GetClosestWaypointByType(proximity->leaf, (const CAIFilterRealPosition&)position, type, !any, radius);
        if (waypoint)
            value = waypoint->id;
        else
            value = -1;
    } else {
        value = -1;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_AIGetClosestCoverPoint(int** stack, void*) {
    int index = -1;
    float radius = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    _ProximityData* proximity = g_pBSObject->basic->GetProximityData();
    if (proximity->leaf) {
        CVector3 position;
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        radius *= radius;
        CCoverPoint* point = g_aigAIFilterGlobalObject.GetClosestWaypointByType(proximity->leaf, (const CAIFilterRealPosition&)position, (DWI_OBJECT_CRC_ENUM)0x9101c906, true, radius);
        if (point && point->GetAvailablePeekPosition())
            index = (TriggerObject_struct*)point - g_pTriggerObjects;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&index;
}

void BIFunc_DisplayLetterbox(int** stack, void*) {
    bool show = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    g_scene.GetPlayer(0)->m_ui.m_letterBox = show;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_LoadOneShotSoundBank(int** stack, void*) {
    int bank = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int mission;
    int level;
    if (g_bInMultiplayerMode) {
        mission = g_Shell.m_mp.mission;
        level = g_Shell.m_mp.stage;
    } else {
        mission = g_Shell.Get_currentMission();
        level = g_Shell.Get_currentStage();
    }
    LoadOneShotSound(bank, mission, level);
    g_CurrentMission = mission;
    g_CurrentLevel = level;
    g_CurrentSoundBank = bank;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DebugInitFromTrigger(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void displayPromptBuffer(int port) {
    char* text;
    int line = g_prompt;
    while (line != g_promptstart) {
        SetUpMessage(63, 63, 63, 63);
        text = g_promptBuffer[line];
        g_popUpMessage.SetString(text);
        if (!g_bInMultiplayerMode)
            port = 0;
        if (port == -1) {
            for (int i = 0; i < 4; i++)
                PromptUserMessage(g_promptBuffer[line], g_pPopUpMessageHandler[i], &g_popUpMessage);
        } else {
            PromptUserMessage(g_promptBuffer[line], g_pPopUpMessageHandler[port], &g_popUpMessage);
        }
        line = line != 0 ? line - 1 : 19;
    }
    g_promptstart = g_prompt;
    NextPromptLine();
}

void appendMessageToPrompt(const char* text, int) {
    int length = strlen(text);
    while (length > g_promptMaxSize - g_promptColumn) {
        const char* end = text;
        while (end - text <= g_promptLineWidth - g_promptColumn) {
            const char* space = strchr(end, ' ');
            if (!space || space + 1 - text > g_promptMaxSize - g_promptColumn)
                break;
            end = space + 1;
        }
        strncpy(g_promptCursor, text, end - text);
        g_promptCursor[end - text] = 0;
        text = end;
        g_promptColumn = 0;
        g_prompt = (g_prompt + 1) % 20;
        g_promptCursor = g_promptBuffer[g_prompt];
        length = strlen(end);
    }
    strcpy(g_promptCursor, text);
    g_promptCursor += length;
    g_promptColumn += length;
}

void DisplayHintText(const char* text) {
    int length = strlen(text);
    int lines = 0;
    if (g_bInMultiplayerMode)
        return;
    while (length > g_promptLineWidth) {
        const char* end = text;
        while (end - text <= g_promptLineWidth) {
            const char* space = strchr(end, ' ');
            if (space) {
                if (space + 1 - text > g_promptMaxSize)
                    break;
                end = space + 1;
            } else {
                if (length <= g_promptMaxSize)
                    end = text + length;
                break;
            }
        }
        int n = end - text;
        strncpy(g_szHintBuffer[g_iHintBufferIndex], text, n);
        lines++;
        text = end;
        g_szHintBuffer[g_iHintBufferIndex][n] = 0;
        NextHintLine();
        length = strlen(text);
    }
    if (length > 0) {
        strcpy(g_szHintBuffer[g_iHintBufferIndex], text);
        g_szHintBuffer[g_iHintBufferIndex][length] = 0;
        NextHintLine();
        lines++;
    }
    int line = g_iHintBufferIndex != 0 ? g_iHintBufferIndex - 1 : 7;
    for (int i = lines - 1; i >= 0; i--) {
        SetUpMessage(60, 60, 40, 128);
        g_popUpMessage.SetString(g_szHintBuffer[line]);
        PromptUserMessage(g_szHintBuffer[line], g_pPopUpMessageHandler[0], &g_popUpMessage);
        line = line != 0 ? line - 1 : 7;
    }
}

void BIFunc_DisplayPrompt(int** stack, void*) {
    int message = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (message != -1)
        PromptUserMessage(message, g_pPopUpMessageHandler[0]);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisplayPromptText(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int id = *(*sp - (count - 1));
    bool show = *(*sp - (count - 2));
    const char* text = umTable.GetText(id);
    if (text) {
        appendMessageToPrompt(text, -1);
        if (show && g_promptCursor != g_promptBuffer[g_prompt])
            displayPromptBuffer(-1);
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisplayPromptInteger(int** sp, void*) {
    char text[32];
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int value = *(*sp - (count - 1));
    bool show = *(*sp - (count - 2));
    sprintf(text, "%d", value);
    appendMessageToPrompt(text, -1);
    if (show && g_promptCursor != g_promptBuffer[g_prompt])
        displayPromptBuffer(-1);
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SEDEvent(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

int PlaySoundFromTriggerOrObject(TriggerObject_struct* trigger, BSObject* script, void* object, int sound, int mode, CVector3& offset) {
    int result = -1;
    int type = -1;
    int bank = -1;
    unsigned long* list;
    MOH_core_Struct* core = trigger->core;
    list = core->properties;
    if (list) {
        unsigned long* p = list + 1;
        unsigned long* end = p + list[0];
        for (; p <= end; p++) {
            int key = (int)*p >> 16;
            int value = *p & 0xffff;
            if (key == 11)
                type = value;
            else if (key == 12)
                bank = value;
        }
    }
    ISceneNode* node = (ISceneNode*)object;
    CVector3 position;
    if (node)
        node->GetPosition(position);
    else
        position.Set(core->position[0], core->position[1], core->position[2]);
    position.d.v[0] = position.d.v[0] + offset.d.v[0];
    position.d.v[1] = position.d.v[1] + offset.d.v[1];
    position.d.v[2] = position.d.v[2] + offset.d.v[2];
    if (type == -1 && sound == 82 && node && node->AsPlayerObject()) {
        if (g_bInMultiplayerMode) {
            int index = node->AsPlayerObject()->m_viewport;
            switch (g_Shell.m_mp.players[index].character) {
            case 5:
            case 7:
            case 8:
                type = 449;
                break;
            case 6:
            default:
                type = 454;
                break;
            }
        } else {
            type = 454;
        }
    }
    CSoundTable::SSoundParms parms;
    if (type != -1 && g_soundMapSingleton.GetSoundEvent(type, bank, sound, &parms))
        result = PlayScriptedSound(node, position, parms, mode, script);
    return result;
}

void BIFunc_PlaySoundFromInputTrigger(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    TriggerObject_struct* trigger = (TriggerObject_struct*)*(*stack - (count - 1));
    int sound = *(*stack - (count - 2));
    int mode = *(*stack - (count - 3));
    CVector3 offset;
    offset.Set(0.0f, 0.0f, 0.0f);
    int value = PlaySoundFromTriggerOrObject(trigger, (BSObject*)g_pBSObject, object, sound, mode, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_PlaySoundAtOffset(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int sound = *(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    CVector3 offset;
    float x = *(float*)(*stack - (count - 3));
    float y = *(float*)(*stack - (count - 4));
    float z = *(float*)(*stack - (count - 5));
    offset.Set(x, y, z);
    int value = PlaySoundFromTriggerOrObject(g_pBSObject->triggerObject, (BSObject*)g_pBSObject, object, sound, mode, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_PlaySound(int** stack, void* object) {
    int sound = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int flags = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    int handle = -1;
    CVector3 offset;
    offset.d.v[0] = 0.0f;
    offset.d.v[1] = 0.0f;
    offset.d.v[2] = 0.0f;
    if (sound != -1)
        handle = PlaySoundFromTriggerOrObject(g_pBSObject->triggerObject, g_pBSObject, object, sound, flags, offset);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&handle;
}

void BIFunc_EndSound(int** stack, void*) {
    int handle = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (handle != -1)
        g_SoundSchedule.RemoveSound(handle, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AEMSEvent(int** stack, void* object) {
    bool persistent;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int mode = *(*stack - (count - 1));
    int* data = (int*)*(*stack - (count - 2));
    int handle = *(*stack - (count - 3));
    int result = -1;
    int schedule = *(*stack - (count - 4));
    int event = *(*stack - (count - 5));
    float scale = *(float*)(*stack - (count - 6));
    CSoldierObject* soldier;
    ISceneNode* node = (ISceneNode*)object;
    int first;
    int second;
    int third;
    int fourth;
    CVector3 position;
    int positional;

    if (node)
        soldier = node->AsSoldierObject();
    else
        soldier = 0;
    AEMS_SetObject(soldier);
    GetAEMSStructureValues(data[0], &first, &second, &third, &fourth);
    data[second] *= scale;
    positional = false;
    if (schedule && !node) {
        positional = true;
        position.Set(g_pBSObject->triggerObject->core->position[0], g_pBSObject->triggerObject->core->position[1], g_pBSObject->triggerObject->core->position[2]);
    }
    persistent = false;
    if (soldier) {
        switch (data[0]) {
        case 8:
        case 15:
            persistent = true;
            break;
        case 7:
        case 14:
            persistent = data[1] == 1;
            break;
        }
    }
    switch (mode) {
    case 0:
        result = AEMS_SendEvent(data);
        if (schedule || persistent) {
            GetAEMSStructureValues(data[0], &first, &second, &third, &fourth);
            g_SoundSchedule.AddSound((SoundObjectType)positional, node,
                                     &position, data, fourth, result, first, second, third, g_pBSObject,
                                     (EBSEventEnum)event, scale, persistent, 0);
        }
        break;
    case 1:
        result = AEMS_BeginEvent(data);
        if (schedule || persistent) {
            GetAEMSStructureValues(data[0], &first, &second, &third, &fourth);
            g_SoundSchedule.AddSound((SoundObjectType)positional, node,
                                     &position, data, fourth, result, first, second, third, g_pBSObject,
                                     (EBSEventEnum)event, scale, persistent, 0);
        }
        break;
    case 2:
        result = AEMS_UpdateEvent(data, handle);
        if (schedule || persistent) {
            GetAEMSStructureValues(data[0], &first, &second, &third, &fourth);
            g_SoundSchedule.UpdateSound(handle, data, fourth);
        }
        break;
    case 3:
        result = AEMS_EndEvent(data, handle);
        if (schedule || persistent)
            g_SoundSchedule.RemoveSound(handle, false);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&result;
}

void BIFunc_PathfinderSetLevel(int** stack, void*) {
    MUSIC_SetLevel(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PathfinderEvent(int** stack, void*) {
    MUSIC_SendEvent(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PathfinderFadeVolume(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int level = *(*stack - (count - 1));
    int time = *(*stack - (count - 2));
    MUSIC_Fade(level / 100.0f, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PathfinderSetLatency(int** stack, void*) {
    MUSIC_SetLatency(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetGenericSoundStructureMemory(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = (int)g_pGenericSoundMemory;
}

void BIFunc_FloatToInt(int** stack, void*) {
    BSValueView value;
    value.i = (int)*(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_InitToInvalid(int** stack, void*) {
    BSValueView value;
    value.i = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_ResetParticleSystemRotation(int** stack, void*) {
    CParticleSystem* system = *(CParticleSystem**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (system) {
        CMatrix matrix;
        system->GetLocalToWorld(matrix);
        CVector3 position = *(const CVector3*)&matrix.pos.d.v[0];
        matrix.Ident();
        matrix.SetPos(position);
        system->SetLocalToWorld(matrix);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) CThrownObject* CStaticObject::AsThrownObject() {
    return 0;
}

__declspec(weak) void CParticleSystem::SetLocalToWorld(const CMatrix&) {
}

void BIFunc_CreateParticleSystemByType(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float x = *(float*)(*stack - (count - 2));
    float y = *(float*)(*stack - (count - 3));
    float z = *(float*)(*stack - (count - 4));
    unsigned long type = *(*stack - (count - 1));
    CVector3 offset(x, y, z);
    CMatrix matrix;
    if (object) {
        ISceneNode* node = (ISceneNode*)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() && !node->AsStaticObject()->AsHierTankObject()) {
            const IVolume* volume = node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume)
                matrix.SetPos(static_cast<const CVolBox*>(volume)->m_center);
        }
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        core->rotation.GetMatrix(matrix);
        matrix.SetPos(position);
    }
    matrix.PreTranslate(offset);
    CParticleSystem* system = CParticleSystem::Create(type);
    if (system)
        system->SetLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&system;
}

__declspec(weak) void CParticleSystem::SetSystemInitialVelocity(CVector3) {
}

void BIFunc_SetParticleSystemVelocity(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    CParticleSystem* system = *(CParticleSystem**)(*stack - (count - 1));
    float x = *(float*)(*stack - (count - 2));
    float y = *(float*)(*stack - (count - 3));
    float z = *(float*)(*stack - (count - 4));
    if (system) {
        CVector3 velocity(x, y, z);
        system->SetSystemInitialVelocity(velocity);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DestroyParticleSystem(int** stack, void*) {
    CParticleSystem* system = *(CParticleSystem**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (system)
        system->DeActivate();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateLightByType(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float x = *(float*)(*stack - (count - 2));
    float y = *(float*)(*stack - (count - 3));
    float z = *(float*)(*stack - (count - 4));
    bool attach = *(*stack - (count - 5)) != 0;
    unsigned long type = *(*stack - (count - 1));
    CVector3 offset(x, y, z);
    CLight* light = CLight::Create(type);
    if (object && attach) {
        ((ISceneNode*)object)->SetAttachedLight(light, offset);
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        const CQuaternion& rotation = core->rotation;
        CMatrix matrix;
        rotation.GetMatrix(matrix);
        matrix.SetPos(position);
        matrix.PreTranslate(offset);
        light->SetTMLocalToWorld(matrix);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&light;
}

void BIFunc_DestroyLight(int** stack, void*) {
    ((ISceneNode*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)))->MarkForDestruction(0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetEventSystemMemBlock(int** stack, void*) {
    BSValueView value;
    value.i = (int)BSEventGetEventMemoryBlock(32);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_GetEmbeddedHitReactionInfo(int** stack, void*) {
    void* info = 0;
    info = g_pBSObject->basic->GetEmbeddedHitReactionInfo();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&info;
}

void BIFunc_AddObjective(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int objective = *(*stack - (count - 1));
    AddObjective(objective, *(*stack - (count - 2)));
    if (objective > g_iHighestObjectiveNumber)
        g_iHighestObjectiveNumber = objective;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StaticObjectPlayAnimation(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int animation = *(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    int blend = *(*stack - (count - 3));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 4));
    CStaticObject* object = g_pBSObject->basic->GetSceneNode()->AsStaticObject();
    object->PlayAnimation(animation, mode, blend, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_HierObjectPlayAnimation(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int sub = *(*stack - (count - 1));
    int animation = *(*stack - (count - 2));
    int mode = *(*stack - (count - 3));
    int blend = *(*stack - (count - 4));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 5));
    CStaticObject* object = g_pBSObject->basic->GetSceneNode()->AsStaticObject();
    g_pBSObject->basic->GetSceneNode()->AsHierObject()->GetSubObject(sub)->PlayAnimation(animation, mode, blend, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StartMotionPlayback(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int sub = *(*stack - (count - 1));
    int motion = *(*stack - (count - 2));
    int mode = *(*stack - (count - 3));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 4));
    if (sub < 0)
        g_pBSObject->basic->GetSceneNode()->AsStaticObject()->StartMotionPlayback(motion, mode, event);
    else
        g_pBSObject->basic->GetSceneNode()->AsHierObject()->GetSubObject(sub)->StartMotionPlayback(motion, mode, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopMotionPlayback(int** stack, void*) {
    int sub = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (sub < 0)
        g_pBSObject->basic->GetSceneNode()->AsStaticObject()->StopMotionPlayback();
    else
        g_pBSObject->basic->GetSceneNode()->AsHierObject()->GetSubObject(sub)->StopMotionPlayback();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_TranslateRel(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int sub = *(*stack - (count - 1));
    float x = *(float*)(*stack - (count - 2));
    float y = *(float*)(*stack - (count - 3));
    float z = *(float*)(*stack - (count - 4));
    float sx = *(float*)(*stack - (count - 5));
    float sy = *(float*)(*stack - (count - 6));
    float sz = *(float*)(*stack - (count - 7));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 8));
    CVector3 delta(x, y, z);
    CVector3 speed(sx, sy, sz);
    if (sub != -1)
        g_pBSObject->basic->GetSceneNode()->AsHierObject()->GetSubObject(sub)->TranslateFromScript(delta, speed, event);
    else
        g_pBSObject->basic->GetSceneNode()->AsStaticObject()->TranslateFromScript(delta, speed, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_RotateRel(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float sub = *(*stack - (count - 1));
    float x = *(float*)(*stack - (count - 2));
    float y = *(float*)(*stack - (count - 3));
    float z = *(float*)(*stack - (count - 4));
    float sx = *(float*)(*stack - (count - 5));
    float sy = *(float*)(*stack - (count - 6));
    float sz = *(float*)(*stack - (count - 7));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 8));
    x = 3.1415927f * x / 180.0f;
    y = 3.1415927f * y / 180.0f;
    z = 3.1415927f * z / 180.0f;
    sx = 3.1415927f * sx / 180.0f;
    sy = 3.1415927f * sy / 180.0f;
    sz = 3.1415927f * sz / 180.0f;
    CVector3 angles(x, y, z);
    CVector3 speed(sx, sy, sz);
    if (sub != -1.0f)
        g_pBSObject->basic->GetSceneNode()->AsHierObject()->GetSubObject(sub)->RotateFromScript(angles, speed, event);
    else
        g_pBSObject->basic->GetSceneNode()->AsStaticObject()->RotateFromScript(angles, speed, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetObjective(int** stack, void*) {
    SetObjectiveStatus(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)), *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2)) != 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetObjective(int** stack, void*) {
    int value = GetObjectiveStatus(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_GetWayPointInfo(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int arg = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int info = *(*stack - (count - 3));
    MOH_wayPoint_Struct* waypoint = 0;
    int result = 0;
    float v;
    float u;
    switch (type) {
    case 0:
        waypoint = (MOH_wayPoint_Struct*)g_pTriggerObjects[arg].core;
        break;
    case 1:
        waypoint = (MOH_wayPoint_Struct*)((BSObject*)arg)->triggerObject->core;
        break;
    }
    switch (info) {
    case 0: {
        CVector3 front;
        CVector3 right;
        CVector3 position;
        g_pBSObject->basic->GetSceneNode()->GetForward(front);
        g_pBSObject->basic->GetSceneNode()->GetRightward(right);
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        CVector3 dir(waypoint->core.position[0], waypoint->core.position[1], waypoint->core.position[2]);
        dir -= position;
        dir.Normalize();
        float ahead = front.Dot(dir);
        float side = right.Dot(dir);
        if (side < 0.7071f)
            result = 3;
        else if (side > -0.7071f)
            result = 2;
        else if (ahead >= 0.0f)
            result = 0;
        else
            result = 1;
        break;
    }
    case 1: {
        float x = waypoint->core.position[0];
        float y = waypoint->core.position[1];
        float z = waypoint->core.position[2];
        CVector3 position;
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        x -= position.d.v[0];
        y -= position.d.v[1];
        z -= position.d.v[2];
        float distance = sqrtf(x * x + y * y + z * z);
        result = *(int*)&distance;
        break;
    }
    case 2: {
        CVector3 front;
        CVector3 right;
        CVector3 position;
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        float x;
        float z = 0.0f;
        x = waypoint->core.position[0];
        u = waypoint->core.position[1];
        x -= position.d.v[0];
        u -= position.d.v[1];
        g_pBSObject->basic->GetSceneNode()->GetForward(front);
        g_pBSObject->basic->GetSceneNode()->GetRightward(right);
        float angle = MathFunAtan2F(x * right.d.v[0] + u * right.d.v[1] + z * right.d.v[2],
                                    x * front.d.v[0] + u * front.d.v[1] + z * front.d.v[2]);
        result = *(int*)&angle;
        break;
    }
    case 3: {
        float angle = GetAngleDiff(((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject);
        result = *(int*)&angle;
        break;
    }
    case 4: {
        ((ISceneNode*)object)->GetAIDoodad();
        bool flag = false;
        result = *(int*)&flag;
        break;
    }
    case 5: {
        CMatrix matrix;
        waypoint->core.rotation.GetMatrix(matrix);
        CVector3 direction;
        direction = matrix.GetFront();
        CVector3 front;
        CVector3 right;
        g_pBSObject->basic->GetSceneNode()->GetForward(front);
        g_pBSObject->basic->GetSceneNode()->GetRightward(right);
        direction.d.v[2] = 0.0f;
        float x = direction.Dot(front);
        float y = direction.Dot(right);
        float angle = MathFunAtan2F(y, x);
        result = *(int*)&angle;
        break;
    }
    case 6:
        if (waypoint->wayFlags.bits.flag04)
            result = 2;
        else
            result = 1;
        break;
    case 7:
        result = IsMGUsed(((BSObject*)arg)->triggerObject);
        break;
    case 8:
        if (waypoint)
            result = waypoint->core.field3a;
        else
            result = 0;
        break;
    case 9: {
        CMatrix matrix;
        waypoint->core.rotation.GetMatrix(matrix);
        CVector3 inverse;
        CVector3 position;
        v = waypoint->core.position[1];
        u = waypoint->core.position[0];
        g_pBSObject->basic->GetSceneNode()->GetPosition(position);
        position.d.v[2] = 0.0f;
        position -= CVector3(u, v, 0.0f);
        inverse = matrix.GetFront();
        inverse.d.v[0] = -inverse.d.v[0];
        inverse.d.v[1] = -inverse.d.v[1];
        inverse.d.v[2] = 0.0f;
        float coverAngle = MathFunAtan2F(inverse.d.v[0], inverse.d.v[1]);
        float targetAngle = MathFunAtan2F(position.d.v[0], position.d.v[1]);
        float diff = MathFunNormalizeAngleNegativePiToPi(targetAngle - coverAngle);
        if (diff > 1.5707964f)
            diff = 1.5707964f;
        if (diff < -1.5707964f)
            diff = -1.5707964f;
        printf("******WAYPOINTINFO_TARGET_ANGLE_TO_COVER *****\n");
        printf("CoverInvAngle: %f, CoverToTargAngle: %f, AngleDiff: %f\n", coverAngle, targetAngle, diff);
        result = *(int*)&diff;
        break;
    }
    case 10:
        if (waypoint->wayFlags.bits.flag04 || waypoint->wayFlags.bits.flag08)
            result = 4;
        else if (waypoint->wayFlags.bits.flag01 || waypoint->wayFlags.bits.flag10 || waypoint->wayFlags.bits.flag40)
            result = 1;
        else if (waypoint->wayFlags.bits.flag02 || waypoint->wayFlags.bits.flag20 || waypoint->wayFlags.bits.flag80)
            result = 2;
        else
            result = 0;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&result;
}

void BIFunc_GetSoundInfo(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int info = *(*stack - (count - 1));
    int source = *(*stack - (count - 2));
    int result = 0;
    CWeapon* weapon = 0;
    CVector3 position;

    switch (source) {
    case 0: {
        CPlayerObject* player = (CPlayerObject*)g_pBSObject->basic->GetSceneNode();
        ((ISceneNode*)player)->GetPosition(position);
        weapon = player->GetCurrentWeapon();
        break;
    }
    case 2: {
        CSoldierObject* soldier = (CSoldierObject*)g_pBSObject->basic->GetSceneNode();
        soldier->GetPosition(position);
        weapon = soldier->m_weapons[soldier->m_currentWeapon];
        break;
    }
    case 5:
        ((ISceneNode*)g_pBSObject->basic->GetSceneNode())->GetPosition(position);
        break;
    case 1: {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        float x;
        float y;
        float z;
        z = core->position[2];
        y = core->position[1];
        x = core->position[0];

        position.d.v[0] = x;
        position.d.v[1] = y;
        position.d.v[2] = z;
        break;
    }
    }
    switch (info) {
    case 0: {
        CPlayerObject* player = (CPlayerObject*)g_scene.GetPlayer(0);

        result = GetAzimuth(position, player);
        break;
    }
    case 1: {
        ISceneNode* player = g_scene.GetPlayer(0);
        CVector3 listener;

        if (player) {
            player->GetPosition(listener);
        } else {
            listener.d.v[0] = listener.d.v[1] = listener.d.v[2] = 0.0f;
        }
        position -= listener;
        result = 256.0f * sqrtf(position.LengthSq());
        break;
    }
    case 2:
        result = weapon->GetWeaponSoundType();
        break;
    case 3: {
        CStaticObject* object = ((ISceneNode*)g_pBSObject->basic->GetSceneNode())->AsStaticObject();

        if (g_Shell.Get_currentMission() == 4 && g_Shell.Get_currentStage() == 2 && !g_bInMultiplayerMode) {
            bool moving = false;

            if (object->m_pathState != 0 && object->m_pathState != 1)
                moving = true;
            if (moving)
                result = (0.16f + object->m_speed) * (220.0f / (0.16f + object->m_pathMaxSpeed));
            else {
                float length = sqrtf(object->m_velocity.LengthSq());

                result = length * (220.0f * object->m_speedScale);
            }
        } else {
            bool moving = false;

            if (object->m_pathState != 0 && object->m_pathState != 1)
                moving = true;
            if (moving)
                result = object->m_speed * (220.0f / object->m_pathMaxSpeed);
            else {
                float length = sqrtf(object->m_velocity.LengthSq());

                result = length * (220.0f * object->m_speedScale);
            }
        }
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&result;
}

void BIFunc_GetWeaponType(int** stack, void*) {
    int value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int kind = *(*stack - (count - 1));
    int index = *(*stack - (count - 2));
    /* The kind is switched on through a copy (the original's register choice). */
    int selector;
    selector = kind;
    switch (selector) {
    case 0: {
        CPlayerObject* player = (CPlayerObject*)g_pBSObject->basic->GetSceneNode();
        if (index < 0) {
            CWeapon* weapon = player->GetCurrentWeapon();
            if (weapon)
                value = weapon->m_type;
            else
                value = -1;
        } else {
            CWeapon* weapon = player->GetWeapon(index)->m_weapon;
            if (weapon)
                value = weapon->m_type;
            else
                value = -1;
        }
        break;
    }
    case 2: {
        CWeapon* weapon = ((CSoldierObject*)g_pBSObject->basic->GetSceneNode())->GetSlotWeapon(index);
        if (weapon)
            value = weapon->m_type;
        else
            value = -1;
        break;
    }
    case 1:
    default:
        value = 2;
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_GetWeaponInfo(int** stack, void*) {
    int which = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int value = -1;
    int info = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    switch (which) {
    case 2: {
        CSoldierObject* soldier = (CSoldierObject*)g_pBSObject->basic->GetSceneNode();
        if (info == 2)
            value = soldier->m_currentWeapon;
        else
            value = GetWeaponInfo(soldier->GetSlotWeapon(-1), info);
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_SetGrenadeSlot(int** stack, void* object) {
    int slot = -1;
    for (int i = 0; i < 9; i++) {
        CWeapon* weapon = ((CSoldierObject*)g_pBSObject->basic->GetSceneNode())->GetSlotWeapon(i);
        if (weapon) {
            int type = weapon->m_type;
            if (type == 33 || type == 34 || type == 38 || type == 40) {
                slot = i;
                break;
            }
        }
    }
    ((PlayerGrenadeView*)((ISceneNode*)object)->GetScriptObject()->basic->GetScriptData())->grenadeSlot = slot;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CatchGrenade(int** stack, void*) {
    (*(CThrownBullet**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)))->SomebodyCaughtYou();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetGrenadeTimer(int** stack, void*) {
    int value = 0;
    value = (*(CThrownBullet**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)))->m_life;
    **stack = *(int*)&value;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetGrenadeTimer(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    GrenadeTimerView* grenade = (GrenadeTimerView*)*(*stack - (count - 1));
    int time = *(*stack - (count - 2));
    grenade->timer = time;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetPlayerAmmo(int** stack, void* object) {
    int request = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int value = 0;
    CPlayerObject* player;
    if (object && ((ISceneNode*)object)->AsPlayerObject())
        player = ((ISceneNode*)object)->AsPlayerObject();
    else
        player = g_scene.GetPlayer(0);
    CPlayerWeaponObject* weapon = player->GetWeapon(request & 0x1ff);
    if (weapon) {
        if (request & 0x200)
            value = weapon->m_weapon->m_properties->maxReserve;
        else if (request & 0x400)
            value = weapon->IsSelectable() != 0;
        else if (request & 0x800)
            value = weapon->m_weapon->m_loaded;
        else if (request & 0x1000)
            value = weapon->m_weapon->m_loaded == weapon->m_weapon->m_properties->clipSize;
        else
            value = weapon->m_weapon->m_reserve + weapon->m_weapon->m_loaded;
    } else {
        value = -1;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

void BIFunc_AddPlayerAmmo(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int weapon = *(*sp - (count - 1));
    int amount = *(*sp - (count - 2));
    bool notify = *(*sp - (count - 3));
    int message = *(*sp - (count - 4));
    CPlayerObject* player = g_scene.GetPlayer(0);
    CPlayerWeaponObject* object = player->GetWeapon(weapon);
    object->m_weapon->AddAmo(amount);
    if (!object->IsSelectable() && notify) {
        object->m_selectable = 1;
        object->DoneReloading();
        if (message >= 0) {
            appendMessageToPrompt(umTable.GetText(message), -1);
            displayPromptBuffer(-1);
        }
    }
    if (!player->GetCurrentWeapon()) {
        object->m_state = 3;
        player->TriggerScriptEvent(162, 0, 0);
        player->CycleWeapon(1, -1);
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerSuperAimMode(int** stack, void*) {
    bool enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    g_scene.GetPlayer(0)->m_superAim = enable;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_IsPlayerInvincible(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = g_cheats.m_invincible;
}

void BIFunc_PlayerEjectShell(int** stack, void* object) {
    int kind = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    CPlayerWeaponObject* weapon = player->GetCurrentPlayerWeapon();
    int shell;
    switch (kind) {
    case 1:
        shell = 0x997035a9;
        break;
    case 2:
        shell = 0x37ab0f02;
        break;
    case 3:
        shell = 0x9ab689e6;
        break;
    case 4:
        shell = 0x4375a62a;
        break;
    case 5:
        shell = 0xb2134d62;
        break;
    default:
        shell = 0x997035a9;
        break;
    }
    if (weapon && !player->m_noShells)
        weapon->CreateEjectedShell(shell);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisablePlayerShoot(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    if (player->GetCurrentWeapon())
        player->GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetWeaponDraw(int** stack, void* object) {
    bool draw = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    CWeapon* weapon = soldier->m_weapons[soldier->m_currentWeapon];
    if (weapon)
        weapon->m_drawEnabled = draw;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateDumpObject(int** stack, void* object) {
    ISceneNode* node = (ISceneNode*)object;
    MOH_core_Struct* core = node->GetScriptObject()->triggerObject->core;
    int flag;
    int type;
    switch (core->type) {
    case 3:
        flag = ((MOH_enemy_Struct*)core)->dumpFlag;
        type = ((MOH_enemy_Struct*)core)->dumpType;
        break;
    case 8:
        flag = ((MOH_mechanicEnvMod_Struct*)core)->dumpFlag;
        type = ((MOH_mechanicEnvMod_Struct*)core)->dumpType;
        break;
    case 2:
        flag = ((MOH_mechanic_Struct*)core)->dumpFlag;
        type = ((MOH_mechanic_Struct*)core)->dumpType;
        break;
    default:
        flag = 0;
        type = 0;
        break;
    }
    if (type != 0 && type != 0xffffffff) {
        CVector3 position;
        CQuaternion rotation(core->rotation.x, core->rotation.y, core->rotation.z, core->rotation.w);
        node->GetPosition(position);
        CreateDumpObject(position, rotation, type, flag);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

static void AdjustAim(CVector3& dir, float accuracy) {
    CVector3 up(0.0f, 0.0f, 1.0f);
    CVector3 side;
    side.Cross(dir, up);
    side.Unitize();
    up.Cross(side, dir);
    up.Unitize();
    float spread = 0.5f * accuracy;
    float a = MathFunRandomReal(-spread, spread);
    float b = MathFunRandomReal(-spread, spread);
    side *= a;
    up *= b;
    dir += side;
    dir += up;
    dir.Unitize();
}

void BIFunc_FireProjectile(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int crc = *(*stack - (count - 1));
    float accuracy = *(float*)(*stack - (count - 2));
    BSObject* from = *(BSObject**)(*stack - (count - 3));
    BSObject* to = *(BSObject**)(*stack - (count - 4));
    int boneId = *(*stack - (count - 5));
    int index = 0;
    int type = 0;
    float speed = 5.0f;
    bool projectile = true;
    WeaponProperties_struct* props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &index);
    if (props) {
        type = props->bulletType;
        speed = props->speed;
        projectile = props->projectile;
    }
    CVector3 start;
    CVector3 end;
    if (from && from->basic && from->basic->GetSceneNode()) {
        if (boneId) {
            StaticMesh* data = from->basic->GetSceneNode()->AsStaticObject()->m_mesh->m_mesh;
            MSHAttachNode* bone = data->attachNodes;
            for (int i = 0; i < data->attachNodeCount; i++) {
                if (bone->m_crc == boneId)
                    break;
                bone++;
            }
            CMatrix matrix;
            from->basic->GetSceneNode()->GetTMLocalToWorld(matrix);
            matrix.Multiply(bone->m_matrix, matrix);
            start = matrix.GetPos();
        } else {
            from->basic->GetSceneNode()->GetPosition(start);
        }
    } else if (from && from->triggerObject && from->triggerObject->core) {
        MOH_core_Struct* core = from->triggerObject->core;
        start = CVector3(core->position);
    }
    CVector3 lead(0.0f, 0.0f, 0.0f);
    if (to && to->basic && to->basic->GetSceneNode()) {
        ISceneNode* node = to->basic->GetSceneNode();
        node->GetPosition(end);
        lead = node->GetAIDoodad()->m_filter->m_aiObject->GetVelocity();
    } else if (to && to->triggerObject && to->triggerObject->core) {
        MOH_core_Struct* core = to->triggerObject->core;
        end = CVector3(core->position);
    }
    end -= start;
    float time = sqrtf(end.LengthSq()) / speed;
    lead *= time;
    end += lead;
    AdjustAim(end, accuracy);
    g_pBulletFactory->CreateBullet(type, projectile, start, end, speed, (EClsnId)4, 512.0f, (ISceneNode*)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToProp(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* other = *(BSObject**)(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    bool flag = BSArgBool(stack, 3);
    BSObject* prop = *(BSObject**)(*stack - (count - 4));
    ISceneNode* node;
    if (other)
        node = other->basic->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAttachableObject* attachable = (CAttachableObject*)prop->basic->GetSceneNode();
    bool isAnim = node->AsAnimObject() != 0;
    bool isPlayer = node->AsPlayerObject() != 0;
    if (isPlayer)
        attachable->AttachObject(node->AsPlayerObject(), slot, flag);
    else if (isAnim)
        attachable->AttachObject(node->AsAnimObject(), slot);
    else
        attachable->AttachObject(node->AsStaticObject(), slot);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToWaypoint(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* other = *(BSObject**)(*stack - (count - 1));
    BSObject* waypoint = *(BSObject**)(*stack - (count - 2));
    ISceneNode* node;
    if (other)
        node = other->basic->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAnimObject* anim = node->AsAnimObject();
    CMatrix matrix;
    if (waypoint) {
        MOH_core_Struct* core = waypoint->triggerObject->core;
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        core->rotation.GetMatrix(matrix);
        matrix.SetPos(position);
        if (anim->GetCollisionId() == 5)
            anim->SetCollisionId((EClsnId)27);
        anim->AttachToLocation(matrix);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachFromWaypoint(int** stack, void* object) {
    BSObject* other = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ISceneNode* node;
    if (other)
        node = other->basic->GetSceneNode();
    else
        node = (ISceneNode*)object;
    CAnimObject* anim = node->AsAnimObject();
    if (((const ISceneNode*)anim)->GetCollisionId() == 27) // through the base: the original emits its weak copy
        anim->SetCollisionId((EClsnId)5);
    anim->SetAttached(false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachPlayerToProp(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int slot = *(*stack - (count - 1));
    bool flag = BSArgBool(stack, 2);
    BSObject* prop = *(BSObject**)(*stack - (count - 3));
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject* attachable = (CAttachableObject*)prop->basic->GetSceneNode();
    CPlayerObject* player = g_scene.GetPlayer(0);
    attachable->AttachObject(player, slot, flag);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachFromProp(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* other = *(BSObject**)(*stack - (count - 1));
    CAttachableObject* prop = (CAttachableObject*)(*(BSObject**)(*stack - (count - 2)))->basic->GetSceneNode();
    ISceneNode* node;
    if (other)
        node = other->basic->GetSceneNode();
    else
        node = (ISceneNode*)object;
    prop->DetachObject(node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachPlayerFromProp(int** stack, void*) {
    BSObject* prop = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (!prop)
        prop = g_pBSObject;
    CAttachableObject* attachable = (CAttachableObject*)prop->basic->GetSceneNode();
    CPlayerObject* player = g_scene.GetPlayer(0);
    attachable->DetachObject(player);
    player = g_scene.GetPlayer(0);
    player->m_ui.m_fadeIn = 1.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToSoldier(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* prop = *(BSObject**)(*stack - (count - 1));
    int mode = *(*stack - (count - 2));
    int arg = *(*stack - (count - 3));
    CSoldierObject* soldier = (CSoldierObject*)object;
    ISceneNode* node = prop->basic->GetSceneNode();
    switch (mode) {
    case 0:
        soldier->AttachObject((CStaticObject*)node, "lt_hand", arg);
        break;
    case 1:
        soldier->AttachObject((CStaticObject*)node, "rt_hand", arg);
        break;
    }
    g_scene.Remove(*node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachToSoldierEmptyHand(int** stack, void* object) {
    BSValueView value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    value.i = -1;
    BSObject* prop = *(BSObject**)(*stack - (count - 1));
    int arg = *(*stack - (count - 2));
    CSoldierObject* soldier = (CSoldierObject*)object;
    ISceneNode* node = prop->basic->GetSceneNode();
    if (!g_scene.IsNodeInScene(node)) {
        if (prop)
            DebugMsg("Prop %d has already been attached or destroyed. "
                     "Check with Designers for possible duplicate ID.\n",
                     prop->triggerObject->core->field38);
    } else {
        if (!soldier->AttachObject((CStaticObject*)node, "rt_hand", arg)) {
            if (!soldier->AttachObject((CStaticObject*)node, "lt_hand", arg))
                goto done;
            value.i = 0;
        } else {
            value.i = 1;
        }
        g_scene.Remove(*node);
    }
done:
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_DetachFromSoldier(int** stack, void* node) {
    bool keep;
    CStaticObject* object = 0;
    int* args = *stack;
    short count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    keep = *(args - (count - 2)) != 0;
    int mode = *(args - (count - 1));
    switch (mode) {
    case 0:
        object = (CStaticObject*)(((CSoldierObject*)((ISceneNode*)node)->AsSoldierObject())->DetachObject("lt_hand"));
        break;
    case 1:
        object = (CStaticObject*)(((CSoldierObject*)((ISceneNode*)node)->AsSoldierObject())->DetachObject("rt_hand"));
        break;
    }
    if (object && keep) {
        g_scene.Add(*object);
        CWeaponView* weapon = (CWeaponView*)(object->AsWeaponObject());
        if (weapon)
            weapon->m_dropped = 1;
    } else if (object) {
        // through ISceneNode*: the original emitted ISceneNode's weak copy here
        if (((ISceneNode*)object)->GetScriptObject()) {
            BSGO_Basic* user = ((ScriptObjectView*)((ISceneNode*)object)->GetScriptObject())->user;
            if (user)
                DelayDestroyObject(user);
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetPropById(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int id = *(*stack - (count - 1));
    BSObject* self = *(BSObject**)(*stack - (count - 2));
    if (!self)
        self = g_pBSObject;
    CVector3 position;
    CVector3 delta;
    if (self->basic) {
        self->basic->GetSceneNode()->GetPosition(position);
    } else {
        MOH_core_Struct* core = self->triggerObject->core;
        position.Set(core->position[0], core->position[1], core->position[2]);
    }
    BSObject* closest = 0;
    BSGO_Basic* user = g_pBoxList;
    float best = 1000.0f;
    for (; user; user = user->m_next) {
        if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
            id == user->GetSceneNode()->GetScriptObject()->triggerObject->core->field38) {
            ISceneNode* node = user->GetSceneNode();
            BSObject* script = user->GetSceneNode()->GetScriptObject();
            if (script != self) {
                node->GetPosition(delta);
                delta -= position;
                if (delta.Length() < best) {
                    closest = script;
                    best = delta.Length();
                }
            }
        }
    }
    if (!closest) {
        for (user = g_pTankList; user; user = user->m_next) {
            if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
                id == user->GetSceneNode()->GetScriptObject()->triggerObject->core->field38) {
                ISceneNode* node = user->GetSceneNode();
                BSObject* script = user->GetSceneNode()->GetScriptObject();
                if (script != self) {
                        node->GetPosition(delta);
                    delta -= position;
                    if (delta.Length() < best) {
                        closest = script;
                        best = delta.Length();
                    }
                }
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&closest;
}

__declspec(weak) void CSoldierObject::SetMood(EMoodType mood) {
    switch (mood) {
    case 6:
        SetExpression(8, 1.0f);
        m_jaw.SetMotionType((EJawType)7);
        SetBlink(1.0f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    case 0:
        SetExpression(4, 1.0f);
        if (rand() % 100 < 50)
            m_jaw.SetMotionType((EJawType)5);
        else
            m_jaw.SetMotionType((EJawType)6);
        SetBlink(2.0f, 4.0f, 0.1f, 0.1f, 0.1f);
        break;
    case 1:
        if (rand() % 100 < 50) {
            SetExpression(3, 1.0f);
            if (rand() % 100 < 50)
                m_jaw.SetMotionType((EJawType)5);
            else
                m_jaw.SetMotionType((EJawType)6);
        } else {
            SetExpression(1, 1.0f);
            if (rand() % 100 < 30)
                m_jaw.SetMotionType((EJawType)6);
            else
                m_jaw.SetMotionType((EJawType)5);
        }
        SetBlink(1.0f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    case 2: {
        SetExpression(m_mood, 1.0f);
        int roll = rand() % 100;
        if (roll < 20)
            m_jaw.SetMotionType((EJawType)3);
        else if (roll < 60)
            m_jaw.SetMotionType((EJawType)2);
        else
            m_jaw.SetMotionType((EJawType)6);
        SetBlink(0.5f, 2.0f, 0.017f, 0.017f, 0.017f);
        break;
    }
    case 3:
        if (rand() % 100 < 50)
            SetExpression(11, 1.0f);
        else
            SetExpression(8, 0.7f);
        m_jaw.SetMotionType((EJawType)1);
        SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
        break;
    case 4:
        SetExpression(8, 0.7f);
        SetBlink(0.0f, 0.0f, 86400.0f, 0.5f, 0.0f);
        m_jaw.SetMotionType((EJawType)0);
        break;
    case 5: {
        int roll = rand() % 100;
        if (roll < 20) {
            SetExpression(8, 0.7f);
            SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
            m_jaw.SetMotionType((EJawType)4);
        } else if (roll < 60) {
            SetExpression(8, 0.7f);
            SetBlink(0.0f, 0.0f, 86400.0f, 0.5f, 0.0f);
            m_jaw.SetMotionType((EJawType)0);
        } else {
            SetExpression(11, 0.8f);
            SetBlink(0.0f, 0.0f, 0.0f, 86400.0f, 0.0f);
            m_jaw.SetMotionType((EJawType)1);
        }
        break;
    }
    default:
        SetExpression(0, 1.0f);
        m_jaw.SetMotionType((EJawType)0);
        SetBlink(2.0f, 4.0f, 0.1f, 0.1f, 0.1f);
        break;
    }
}

void BIFunc_SetMood(int** stack, void* object) {
    EMoodType mood = (EMoodType)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsSoldierObject()->SetMood(mood);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetExpression(int** stack, void* object) {
    BSValueView value;
    int expression = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    float time = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    value.i = -1;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier->m_nextExpression >= 0) {
        soldier->m_weightMax = time;
        soldier->m_weightRate = 0.0f;
        soldier->m_weight = time;
        soldier->m_expression = expression;
        soldier->m_nextWeightMax = 0.0f;
        soldier->m_nextWeightRate = 0.0f;
        soldier->m_nextWeight = 0.0f;
        soldier->m_nextExpression = -1;
    } else if (soldier->m_expression == -1) {
        soldier->m_weightMax = time;
        soldier->m_weightRate = 0.25f * soldier->m_weightMax;
        soldier->m_weight = 0.0f;
        soldier->m_expression = expression;
    } else if (soldier->m_expression != expression) {
        soldier->m_weightRate = 0.25f * -soldier->m_weight;
        soldier->m_nextWeightMax = time;
        soldier->m_nextWeightRate = 0.25f * soldier->m_nextWeightMax;
        soldier->m_nextWeight = 0.0f;
        soldier->m_nextExpression = expression;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_SetBlinkState(int** stack, void* object) {
    int state = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    switch (state) {
    case 0:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 0.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 86400.0f;
        break;
    case 1:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 4.0f;
        soldier->m_blinkClose = 0.1f;
        soldier->m_blinkDelay = 0.1f;
        soldier->m_blinkOpen = 0.1f;
        break;
    case 6:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 4.0f;
        soldier->m_blinkClose = 1.5f;
        soldier->m_blinkDelay = 0.5f;
        soldier->m_blinkOpen = 0.5f;
        break;
    case 2:
    case 3:
        soldier->m_blinkMin = 1.0f;
        soldier->m_blinkMax = 2.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 4:
        soldier->m_blinkMin = 0.5f;
        soldier->m_blinkMax = 2.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 5:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 6.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    case 8:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 0.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 86400.0f;
        break;
    case 7:
        soldier->m_blinkMin = 0.0f;
        soldier->m_blinkMax = 0.0f;
        soldier->m_blinkClose = 86400.0f;
        soldier->m_blinkDelay = 0.0f;
        soldier->m_blinkOpen = 0.5f;
        break;
    default:
        soldier->m_blinkMin = 2.0f;
        soldier->m_blinkMax = 5.0f;
        soldier->m_blinkClose = 0.017f;
        soldier->m_blinkDelay = 0.017f;
        soldier->m_blinkOpen = 0.017f;
        break;
    }
    soldier->m_blinkTimer = 0.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetJawMotion(int** stack, void* object) {
    EJawType type = (EJawType)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsSoldierObject()->m_jaw.SetMotionType(type);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AEMSSetMasterVolume(int** stack, void*) {
    float volume = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    AEMS_SetVolume(volume * ((unsigned char)g_Shell.m_audio.m_settings[0] - 1) / 6.0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AmbientTrack_Select(int** stack, void*) {
    AmbientTrack_Select(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AmbientTrack_Volume(int** stack, void*) {
    AmbientTrack_Volume(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) / 1000.0f);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetMuzzleFireForPlayer(int** stack, void*) {
    SetMuzzleStatusForPlayer(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AmbientTrack_Azimuth(int** stack, void*) {
    if (*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1))) {
        CVector3 position;
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        position.Set(core->position[0], core->position[1], core->position[2]);
        AmbientTrack_SetLocation(&position);
    } else {
        AmbientTrack_SetLocation(0);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateExplosion(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float radius = *(float*)(*stack - (count - 1));
    float damage = *(float*)(*stack - (count - 2));
    float dx = *(float*)(*stack - (count - 3));
    float dy = *(float*)(*stack - (count - 4));
    float dz = *(float*)(*stack - (count - 5));
    float force = *(float*)(*stack - (count - 6));
    CVector3 position;
    if (object) {
        ((ISceneNode*)object)->GetPosition(position);
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        position.Set(core->position[0], core->position[1], core->position[2]);
    }
    position.d.v[0] += dx;
    position.d.v[1] += dy;
    position.d.v[2] += dz;
    CExplosion explosion(g_scene, position, radius, damage, force, (EScriptBulletType)21, 0, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_CreateImpact(int** stack, void* object) {
    ISceneNode* node = (ISceneNode*)object;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float radius = *(float*)(*stack - (count - 1));
    float damage = *(float*)(*stack - (count - 2));
    float dx = *(float*)(*stack - (count - 3));
    float dy = *(float*)(*stack - (count - 4));
    float dz = *(float*)(*stack - (count - 5));
    float unknown6 = *(float*)(*stack - (count - 6));
    float unknown7 = *(float*)(*stack - (count - 7));
    CVector3 position;
    if (object) {
        node->GetPosition(position);
    } else {
        MOH_core_Struct* core = g_pBSObject->triggerObject->core;
        position.Set(core->position[0], core->position[1], core->position[2]);
    }
    position.d.v[0] += dx;
    position.d.v[1] += dy;
    position.d.v[2] += dz;
    CImpact impact(position, radius, damage, unknown6, unknown7, (EScriptBulletType)21, node);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GiveEnemyGrenadeWeapon(int** stack, void* object) {
    CSoldierObject* soldier = (CSoldierObject*)object;
    int type = (*(CGrenadeSourceView**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)))->GetGrenadeType();
    int crc;

    switch (type) {
    case 3:
        crc = 0xA55DDA2D;
        break;
    case 24:
        crc = 0x83674487;
        break;
    default:
        crc = 0xA55DDA2D;
        break;
    }
    soldier->AddWeapon(3, crc);
    if (soldier->m_weapons[soldier->m_currentWeapon]->m_properties->hand == 0)
        soldier->SwitchWeapon(3);
    else
        soldier->SwitchWeapon(0x83);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_FireProjectileAtPath(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int crc = *(*stack - (count - 1));
    float accuracy = *(float*)(*stack - (count - 2));
    BSObject* from = *(BSObject**)(*stack - (count - 3));
    unsigned long pathId = *(*stack - (count - 4));
    float position = *(float*)(*stack - (count - 5));
    int boneId = *(*stack - (count - 6));
    int index = 0;
    int type = 0;
    float speed = 5.0f;
    bool projectile = true;
    WeaponProperties_struct* props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &index);
    if (props) {
        type = props->bulletType;
        speed = props->speed;
        projectile = props->projectile;
    }
    CVector3 start;
    if (from && from->basic && from->basic->GetSceneNode()) {
        if (boneId) {
            StaticMesh* data = from->basic->GetSceneNode()->AsStaticObject()->m_mesh->m_mesh;
            MSHAttachNode* bone = data->attachNodes;
            for (int i = 0; i < data->attachNodeCount; i++) {
                if (bone->m_crc == boneId)
                    break;
                bone++;
            }
            CMatrix matrix;
            from->basic->GetSceneNode()->GetTMLocalToWorld(matrix);
            matrix.Multiply(bone->m_matrix, matrix);
            start = matrix.GetPos();
        } else {
            from->basic->GetSceneNode()->GetPosition(start);
        }
    } else if (from && from->triggerObject && from->triggerObject->core) {
        start = CVector3(from->triggerObject->core->position);
    }
    CAISplinePath* path = g_aigAIFilterGlobalObject.m_splines->GetPath(pathId);
    CVector3 end;
    path->Expand(position, end);
    end -= start;
    AdjustAim(end, accuracy);
    g_pBulletFactory->CreateBullet(type, projectile, start, end, speed, (EClsnId)4, 1.0f, (ISceneNode*)object);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

int GetMPWeaponPrompt(EScriptBulletType type) {
    int prompt;
    switch (type) {
    case 7:
        prompt = 407;
        break;
    case 0:
        prompt = 408;
        break;
    case 4:
        prompt = 409;
        break;
    case 8:
        prompt = 410;
        break;
    case 9:
        prompt = 411;
        break;
    case 10:
        prompt = 412;
        break;
    case 11:
        prompt = 415;
        break;
    case 12:
        prompt = 416;
        break;
    case 5:
        prompt = 417;
        break;
    case 13:
        prompt = 418;
        break;
    case 14:
        prompt = 419;
        break;
    case 15:
        prompt = 420;
        break;
    case 16:
        prompt = 423;
        break;
    case 17:
        prompt = 424;
        break;
    case 6:
        prompt = 425;
        break;
    case 18:
        prompt = 426;
        break;
    case 19:
        prompt = 429;
        break;
    case 20:
        prompt = 432;
        break;
    case 2:
        prompt = 433;
        break;
    case 1:
        prompt = 435;
        break;
    case 21:
        prompt = 437;
        break;
    case 22:
        prompt = 438;
        break;
    case 23:
        prompt = 439;
        break;
    case 3:
        prompt = 440;
        break;
    case 24:
        prompt = 441;
        break;
    case 25:
        prompt = 767;
        break;
    default:
        prompt = -1;
        break;
    }
    return prompt;
}

void BIFunc_UpdateFragCount(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* attackerObject = (BSObject*)*(*sp - (count - 1));
    EScriptBulletType bullet = (EScriptBulletType)*(*sp - (count - 2));
    if (g_bInMultiplayerMode) {
        if (!attackerObject)
            attackerObject = g_pBSObject;
        CPlayerObject* victim = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
        CPlayerObject* attacker = attackerObject->basic->GetSceneNode()->AsPlayerObject();
        g_Shell.Add_MPPlayerKilled(attacker->m_playerIndex, victim->m_playerIndex);
        int weapon = GetMPWeaponPrompt(bullet);
        if (attacker->m_team == victim->m_team) {
            if (attacker != victim) {
                char text[128];
                sprintf(text, "%s%s", umTable.GetText(764), victim->GetPlayerName());
                appendMessageToPrompt(text, -1);
                displayPromptBuffer(attacker->m_viewport);
                if (weapon >= 0)
                    {
                    char* msg = umTable.GetText(766);
                    sprintf(text, "%s%s's %s", msg, attacker->GetPlayerName(), umTable.GetText(weapon));
                }
                else
                    sprintf(text, "%s%s", umTable.GetText(766), attacker->GetPlayerName());
                appendMessageToPrompt(text, -1);
                displayPromptBuffer(victim->m_viewport);
            } else {
                appendMessageToPrompt(umTable.GetText(768), -1);
                displayPromptBuffer(attacker->m_viewport);
            }
        } else {
            char text[128];
            sprintf(text, "%s%s", umTable.GetText(763), victim->GetPlayerName());
            appendMessageToPrompt(text, -1);
            displayPromptBuffer(attacker->m_viewport);
            if (weapon >= 0)
                {
                char* msg = umTable.GetText(765);
                sprintf(text, "%s%s's %s", msg, attacker->GetPlayerName(), umTable.GetText(weapon));
            }
            else
                sprintf(text, "%s%s", umTable.GetText(765), attacker->GetPlayerName());
            appendMessageToPrompt(text, -1);
            displayPromptBuffer(victim->m_viewport);
        }
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_UpdatePlayerStats(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int stat = *(*stack - (count - 1));
    unsigned int value = *(*stack - (count - 2));
    /* The statistic is switched on through a copy (the original's register choice). */
    int selector;
    selector = stat;
    switch (selector) {
    case 0:
        g_Shell.Set_shotsFired(value, false);
        if (g_bInMultiplayerMode)
            g_Shell.Add_MPShotFired(g_pBSObject->basic->GetSceneNode()->AsPlayerObject()->m_playerIndex, value);
        break;
    case 1:
        g_Shell.Set_hits(value, false);
        break;
    case 2:
        g_Shell.Set_hitsTaken(value, false);
        break;
    case 3:
        g_Shell.Set_enemiesKilled(value, false);
        break;
    case 4:
        g_Shell.Set_shotLocation(value, (EShotLocations)0, false);
        break;
    case 5:
        g_Shell.Set_shotLocation(value, (EShotLocations)1, false);
        break;
    case 6:
        g_Shell.Set_shotLocation(value, (EShotLocations)2, false);
        break;
    case 7:
        g_Shell.Set_shotLocation(value, (EShotLocations)3, false);
        break;
    case 8:
        g_Shell.Set_shotLocation(value, (EShotLocations)4, false);
        break;
    case 9:
        g_Shell.Set_shotLocation(value, (EShotLocations)5, false);
        break;
    case 10:
        g_Shell.Set_shotLocation(value, (EShotLocations)6, false);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_ModifyTotalKillableEnemyCount(int** stack, void*) {
    int count = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    MOH_core_Struct* core = g_pBSObject->triggerObject->core;
    if (core->type == 3 && core->state.team == 2) {
        DebugMsg("-------------- Duplicate Creation:  Ignoring for total enemy count\n");
        g_iNumberOfEnemiesSpawned += count;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_ChangePlayersTeam(int** stack, void* object) {
    int team = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CAIFilterView* filter = (CAIFilterView*)((ISceneNode*)object)->AsPlayerObject()->GetAIDoodad()->m_filter;
    filter->object->team = team;
    filter->object->teamByte = team;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_TogglePlayerVsTriggerChecks(int** stack, void* object) {
    int enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    player->m_triggerChecks = enable != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AddHint(int** stack, void*) {
    const char* text;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int level = *(*stack - (count - 1));
    int slot = *(*stack - (count - 2));
    int string = *(*stack - (count - 3));
    if (level == 0x7fffffff)
        level = 20;
    if (string < umTable.m_count)
        text = umTable.m_messages[string].m_text;
    else
        text = 0;
    g_HintTextArray[level - 1][slot - 1] = text;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_EndLevel(int** stack, void*) {
    g_Shell.m_complete = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    DestroyBuddyDataStructures();
    g_uiGameState |= 1;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_ScaleRel(int** stack, void* object) {
    float scale = BSArgFloat(stack, 1);
    float time = BSArgFloat(stack, 2);
    EBSEventEnum event = (EBSEventEnum)BSArgInt(stack, 3);
    CStaticObject* staticObject = ((ISceneNode*)object)->AsStaticObject();
    staticObject->ScaleFromScript(scale, time, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachPlayerToMountedMachineGun(int** stack, void* object) {
    TriggerObject_struct* trigger;
    BSObject* gun = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int attach = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    trigger = gun->triggerObject;
    ((ISceneNode*)object)->AsPlayerObject()->SetUsingMountedMachineGun(attach != 0, (CStaticObject*)FindMMGNode(trigger));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetBSObject(int** stack, void*) {
    BSObject* object = 0;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    switch (*(*stack - (count - 2))) {
    case 0:
        object = ((ISceneNode*)*(*stack - (count - 1)))->GetScriptObject();
        break;
    }
    **stack = *(int*)&object;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetMGWaypointFlag(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    TriggerObject_struct* trigger = g_pBSObject->triggerObject;
    unsigned int flag = *(*stack - (count - 1));
    if (*(*stack - (count - 2)) != 0)
        trigger->flags |= flag;
    else
        trigger->flags &= flag ^ 0xffffffff;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerForceToWeapon(int** stack, void* object) {
    int weapon = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsPlayerObject()->CycleWeapon(1, weapon);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_ApplyForceToObject(int** stack, void* object) {
    int* args = *stack;
    int mode = args[-2];
    IMovingSceneNode* target = (IMovingSceneNode*)args[-1];
    float force = *(float*)args;
    CVector3 direction;

    ((ISceneNode*)object)->GetForward(direction);
    switch (mode) {
    case 2:
        break;
    case 4:
        direction.Normalize();
        direction.d.v[2] += 0.5f + (rand() % 100) / 500.0f;
        target->ApplyForceTo(direction, force);
        break;
    case 0:
        if (!target)
            target = (IMovingSceneNode*)g_scene.GetPlayer(0);
        direction.Normalize();
        direction.d.v[2] += MathFunRandomReal(0.5f, 0.65f);
        target->ApplyForceTo(direction, force);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MechFollowPath(int** stack, void* object) {
    CStaticObject* mech = ((ISceneNode*)object)->AsStaticObject();
    int speed;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int path = *(*stack - (count - 1));
    bool flag1 = (bool)*(*stack - (count - 2));
    bool flag2 = BoolArg(*stack - (count - 3));
    speed = *(*stack - (count - 4));
    bool reverse;
    if (speed > 1000) {
        reverse = true;
        speed -= 1000;
    } else {
        reverse = false;
    }
    int accel = *(*stack - (count - 5));
    float yaw = *(float*)(*stack - (count - 6));
    yaw = 0.017453292f * (0.016683351f * yaw);
    float pitch = *(float*)(*stack - (count - 7));
    pitch = 0.017453292f * (0.016683351f * pitch);
    BSObject* target = (BSObject*)*(*stack - (count - 8));
    int value = *(*stack - (count - 9));
    mech->SetMovementPath(path, flag1, flag2, 0.016683351f * speed, 0.001f * ((accel + 1) * (accel + 1)),
                          yaw, pitch, target, value, reverse);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MechSetPathFlag(int** stack, void* object) {
    CStaticObject* mech = ((ISceneNode*)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int mode = *(*stack - (count - 1));
    int value = *(*stack - (count - 2));
    /* The mode is tested through a copy (the original's register choice). */
    int selector;
    selector = mode;
    if (selector != 1)
        mech->m_turnSlowdown = 0.01f * value;
    else
        mech->m_noSteer = value != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MovingMechForceUpdateTrigger(int** stack, void*) {
    ForceUpdateProximityTriggerStatus(g_pBSObject->basic, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MechSetFlag(int** stack, void* object) {
    CStaticObject* mech = ((ISceneNode*)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int set = *(*stack - (count - 2));
    int bit = *(*stack - (count - 1));
    if (set)
        mech->m_mechFlags |= 1 << bit;
    else
        mech->m_mechFlags &= ~(1 << bit);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayVibrationEvent(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    long motor = *(*stack - (count - 1));
    float strength = *(float*)(*stack - (count - 2));
    float time = *(float*)(*stack - (count - 3));
    long mode = *(*stack - (count - 4));
    unsigned long controller;
    if (g_bInMultiplayerMode)
        controller = g_pBSObject->basic->GetSceneNode()->AsPlayerObject()->m_controller;
    else
        controller = g_scene.GetPlayer(0)->m_controller;
    g_inputMgr.SetFeedback(controller, motor, mode, time, strength);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_BlockNewVibrations(int** stack, void*) {
    int port = 0;
    bool block = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    if (g_bInMultiplayerMode)
        port = g_pBSObject->basic->GetSceneNode()->AsPlayerObject()->m_playerIndex;
    g_inputMgr.m_feedbackOff[port] = block;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_FadeOut(int** stack, void* object) {
    ((CSoldierObject*)object)->FadeOut(*(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AttachObjectToFloatingBone(int** stack, void* object) {
    char* name = 0;
    TriggerObject_struct* trigger;
    BSObject* target = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int mode = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 2));
    int arg = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 3));
    CSoldierObject* soldier = (CSoldierObject*)object;
    trigger = target->triggerObject;
    ISceneNode* node = FindNode(trigger);
    switch (mode) {
    case 0:
        name = "lt_hand";
        break;
    case 1:
        name = "rt_hand";
        break;
    }
    soldier->AttachObjectToFloatingBone((CStaticObject*)node, name, arg);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DetachObjectFromFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->DetachObjectFromFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_EnableFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->AttachFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DisableFloatingBone(int** stack, void* object) {
    ((CSoldierObject*)object)->DetachFloatingBone();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetDetonationTime(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    CThrownBullet* bullet = (CThrownBullet*)*(*stack - (count - 1));
    float time = *(float*)(*stack - (count - 2));
    bullet->SetDetonationTime(60.0f * time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetSingleAnimEndsEventDelivery(int** stack, void* object) {
    ((CAnimObject*)object)->m_singleAnimEndsEvent = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetFogParams(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float nearDistance = *(float*)(*stack - (count - 1));
    float farDistance = *(float*)(*stack - (count - 2));
    float red = *(float*)(*stack - (count - 3));
    float green = *(float*)(*stack - (count - 4));
    float blue = *(float*)(*stack - (count - 5));
    CColor color(0, 0, 0, 128);
    if (red < 0.0f || green < 0.0f || blue < 0.0f) {
        LevelFileContentsStruct_* resource = TLT_FindNextResourceByType((TLTResourceID)13, 0);
        if (resource) {
            TLTLevelResource* fog = TLT_RESOURCE_DATA(TLTLevelResource, resource);
            color.r = fog->fogColor[0].value;
            color.g = fog->fogColor[1].value;
            color.b = fog->fogColor[2].value;
        } else {
            color.r = 255;
            color.g = 0;
            color.b = 255;
        }
    } else {
        color.r = red * 255.5f;
        color.g = green * 255.5f;
        color.b = blue * 255.5f;
    }
    SetFog(color, nearDistance, farDistance);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetDefaultFogParams(int** stack, void*) {
    LevelFileContentsStruct_* resource = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    if (resource) {
        CColor color(0, 0, 0, 128);
        TLTLevelResource* fog = TLT_RESOURCE_DATA(TLTLevelResource, resource);
        color.r = fog->fogColor[0].value;
        color.g = fog->fogColor[1].value;
        color.b = fog->fogColor[2].value;
        SetFog(color, fog->fogNear.value, fog->fogFar.value);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_StopCorpseSearch(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record = *(BSScheduleRegistrationRecord_struct**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_CorpseSearchSchedule.Unregister(record);
    else
        g_CorpseSearchSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) void* BSGO_Basic::GetScriptData() {
    return 0;
}

void BIFunc_SetAIObjectSharedDataPropVars(int** stack, void*) {
    SharedDataView* data = (SharedDataView*)g_pBSObject->basic->GetScriptData();
    MOH_enemy_Struct* core = (MOH_enemy_Struct*)g_pBSObject->triggerObject->core;
    data->unknown34 = core->field77;
    data->unknown38 = core->field78;
    data->unknown48 = core->field7e >> 4;
    data->unknown4c = core->field76;
    int a = core->field80 >> 4;
    int b = core->field88 >> 4;
    if (a > b)
        data->unknown50 = a;
    else
        data->unknown50 = b;
    data->unknown54 = core->field8a >> 4;
    data->unknown58 = core->weapons[0];
    data->unknown5c = core->field84;
    data->unknown60 = core->field7a;
    if (data->unknown50 <= 0.001f)
        data->unknown50 = 100.0f;
    if (data->unknown54 <= 0.001f)
        data->unknown54 = 50.0f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_HierObjectSetLookObject(int** stack, void* object) {
    int look = BSArgInt(stack, 1);
    CTankObject* tank = ((ISceneNode*)object)->AsHierObject()->AsHierTankObject();
    tank->m_lookSubObject = look;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_HierObjectMapWeapon(int** stack, void* object) {
    int slot = BSArgInt(stack, 1);
    int weapon = BSArgInt(stack, 2);
    CTankObject* tank = ((ISceneNode*)object)->AsHierObject()->AsHierTankObject();
    tank->MapWeaponSlot(slot, weapon - 1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_HierObjectGetAimAngle(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float height;
    bool alternate;
    bool tilt;
    int index;
    index = *(*stack - (count - 1));
    tilt = *(*stack - (count - 2)) != 0;
    alternate = *(*stack - (count - 3)) != 0;
    height = *(float*)(*stack - (count - 4));
    float angle;
    CVector3 aim;
    CVector3 position;
    CVector3 target;
    CVector3 rightward;
    CVector3 forward;
    CTankObject* tank = ((ISceneNode*)object)->AsHierObject()->AsHierTankObject();
    // an ISceneNode*: the original emitted ISceneNode's weak copies for these calls
    ISceneNode* sub = ((CHierObject*)tank)->GetSubObject(index);
    sub->GetPosition(position);
    if (alternate)
        aim = tank->m_altAimTarget;
    else
        aim = tank->m_aimTarget;
    target = aim;
    target.d.v[2] += height;
    sub->GetRightward(rightward);
    if (tilt) {
        sub->GetForward(forward);
        angle = MathFunGetTiltAngleDiffNoRoll(&position, &target, &rightward, &forward);
        angle = -angle;
    } else {
        angle = MathFunGetPanAngleDiffNoRoll(&position, &target, &rightward);
    }
    angle = 57.295776f * angle;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&angle;
}

void BIFunc_HierObjectFire(int** stack, void* object) {
    int weapon = BSArgInt(stack, 1);
    CTankObject* tank = ((ISceneNode*)object)->AsHierObject()->AsHierTankObject();
    if (tank)
        tank->FireSubObject(weapon);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_HierObjectRegisterBulletDamage(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int a = *(*stack - (count - 1));
    int b = *(*stack - (count - 2));
    int c = *(*stack - (count - 3));
    float scale = *(float*)(*stack - (count - 4));
    CHierObject* hier = ((ISceneNode*)object)->AsHierObject();
    if (scale < 0.0f)
        scale = 1.0f / -scale;
    hier->RegisterBulletDamage(a, b, c, scale);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetConstrainedRotateAngle(int** stack, void*) {
    BSValueView value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    value.f = *(float*)(*stack - (count - 1));
    float current = *(float*)(*stack - (count - 2));
    float minimum = *(float*)(*stack - (count - 3));
    float maximum = *(float*)(*stack - (count - 4));
    if (current + value.f > maximum)
        value.f = maximum - current;
    else if (current + value.f < minimum)
        value.f = minimum - current;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_DoDamageIfLocationMatches(int** stack, void* object) {
    BSValueView value;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    HitInfoView* hit = *(HitInfoView**)(*stack - (count - 1));
    int location = *(*stack - (count - 2));
    value.i = *(*stack - (count - 3));
    if (hit->location == location) {
        CHierObject* hier = ((ISceneNode*)object)->AsHierObject();
        if (hier) {
            int cls;
            switch (hit->bodyClass) {
            case 26:
            case 27:
                cls = 0;
                break;
            case 10:
            case 11:
            case 17:
            case 18:
            case 25:
                cls = 1;
                break;
            case 1:
            case 4:
            case 6:
            case 7:
            case 8:
            case 9:
                cls = 2;
                break;
            case 0:
            case 14:
            case 15:
            case 19:
            case 20:
                cls = 3;
                break;
            case 12:
                cls = 4;
                break;
            case 5:
            case 13:
            case 16:
                cls = 5;
                break;
            case 2:
                cls = 6;
                break;
            case 3:
            case 21:
            case 22:
            case 23:
            case 24:
                cls = 7;
                break;
            default:
                cls = 0;
                break;
            }
            hit->damage = (float)hit->damage * hier->GetBulletDamageMultiplierByClass(location, cls);
        }
        value.i -= hit->damage;
        if (value.i < 0)
            value.i = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_SetHeadTrackPlayer(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    bool track = BSArgBool(stack, 1);
    float time = *(*stack - (count - 2));
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    soldier->SetHeadTrackPlayer(track, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetMySoundInfoStruct(int** stack, void* object) {
    int info;
    BSValueView value;
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    info = (int)&soldier->m_soundInfo;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    value.i = info;
    *(BSValueView*)*stack = value;
}

void BIFunc_SetMySoundInfoStruct(int** stack, void* object) {
    CSoldierSoundInfo* info = *(CSoldierSoundInfo**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsSoldierObject()->m_soundInfo = *info;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_GetNoiseInfo(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    int type = *(*stack - (count - 1));
    float angle = 0.0f;
    CVector3* point = *(CVector3**)(*stack - (count - 2));
    switch (type) {
    case 1: {
        ISceneNode* node = (ISceneNode*)object;
        CVector3 rightward;
        CVector3 position;
        node->GetPosition(position);
        node->GetRightward(rightward);
        CVector3 target(point->d.v[0], point->d.v[1], point->d.v[2]);
        angle = MathFunGetPanAngleDiffNoRoll(&position, &target, &rightward);
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&angle;
}

void BIFunc_EjectHelmet(int** stack, void* object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    CVector3 direction;
    direction.d.v[0] = direction.d.v[1] = direction.d.v[2] = 0.0f;
    direction.d.v[2] = *(float*)(*stack - (count - 1));
    ((ISceneNode*)object)->AsSoldierObject()->EjectHelmet(&direction);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_RegisterMMGCheck(int** stack, void*) {
    BSScheduleRegistrationRecord_struct* record = g_MMGPointCheckSchedule.Register(
        g_pBSObject, 0x102, true, *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)), 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = (int)record;
}

void BIFunc_StopMMGCheck(int** stack, void* object) {
    BSScheduleRegistrationRecord_struct* record =
        (BSScheduleRegistrationRecord_struct*)*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (record)
        g_MMGPointCheckSchedule.Unregister(record);
    else
        g_BuddyPlayerCheckSchedule.Unregister(((ISceneNode*)object)->GetScriptObject());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIChooseMMGPoint(int** stack, void* object) {
    void* point = 0;
    point = ((ISceneNode*)object)->GetAIDoodad()->m_filter->ChooseMMGPoint();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&point;
}

void BIFunc_ResetMMG(int** stack, void*) {
    TriggerObject_struct* trigger;
    BSObject* object = *(BSObject**)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (object) {
        trigger = object->triggerObject;
        ISceneNode* node = FindMMGNode(trigger);
        CMatrix matrix;
        MOH_core_Struct* core = ((CStaticObject*)node)->GetScriptObject()->triggerObject->core;
        core->rotation.GetMatrix(matrix);
        CVector3 position(core->position[0], core->position[1], core->position[2]);
        matrix.SetPos(position);
        ((IMovingSceneNode*)node)->SetTMLocalToWorld(matrix);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_MPCreateWeaponByWeaponSetID(int** stack, void*) {
    BSValueView value;
    int slot = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    value.i = 0;
    if (slot > 0 && slot <= g_pMPWeaponSet->data->count) {
        g_pBSObject->triggerObject->core->crc = g_pMPWeaponSet->data->slots[slot].crc;
        value.i = *CreateObject(g_pBSObject->triggerObject, g_pBSObject->triggerObject->core->createArgument, 0);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPCreateAmmoByWeaponSetID(int** stack, void*) {
    BSValueView value;
    int slot = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    value.i = 0;
    if (slot > 0 && slot <= g_pMPWeaponSet->data->count) {
        g_pBSObject->triggerObject->core->crc = g_pMPWeaponSet->data->slots[slot + 18].crc;
        value.i = *CreateObject(g_pBSObject->triggerObject, g_pBSObject->triggerObject->core->createArgument, 0);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPCreateWeaponByType(int** stack, void*) {
    BSValueView value;
    int count = g_pMPWeaponSet->data->count;
    TriggerObject_struct* trigger = g_pBSObject->triggerObject;
    MOH_core_Struct* core = trigger->core;
    int crc = core->crc;
    value.i = 0;
    for (int i = 0; i < count; i++) {
        if (crc == g_pMPWeaponSet->data->slots[i + 1].crc) {
            value.i = *CreateObject(trigger, core->createArgument, 0);
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPCreateAmmoByType(int** stack, void*) {
    BSValueView value;
    int count = g_pMPWeaponSet->data->count;
    TriggerObject_struct* trigger = g_pBSObject->triggerObject;
    MOH_core_Struct* core = trigger->core;
    int crc = core->crc;
    value.i = 0;
    for (int i = 0; i < count; i++) {
        if (crc == g_pMPWeaponSet->data->slots[i + 19].crc) {
            value.i = *CreateObject(trigger, core->createArgument, 0);
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPGetWeaponPickupPromptFromWeaponSetID(int** stack, void*) {
    int slot = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int weaponPrompt = 0;
    int ammoPrompt = 0;
    CPlayerObject::GetWeaponInfoByCRC(g_pMPWeaponSet->data->slots[slot].crc, &weaponPrompt, &ammoPrompt);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = weaponPrompt;
}

void BIFunc_MPGetAmmoPickupPromptFromWeaponSetID(int** stack, void*) {
    int slot = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    int weaponPrompt = 0;
    int ammoPrompt = 0;
    CPlayerObject::GetWeaponInfoByCRC(g_pMPWeaponSet->data->slots[slot].crc, &weaponPrompt, &ammoPrompt);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = ammoPrompt;
}

void BIFunc_MPGetWeaponTypeFromWeaponSetID(int** stack, void*) {
    BSValueView value;
    int slot = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    value.i = CPlayerObject::GetWeaponInfoByCRC(g_pMPWeaponSet->data->slots[slot].crc, 0, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPAddPlayerAmmo(int** stack, void*) {
    BSObject* other = (BSObject*)BSArgInt(stack, 1);
    int amount = BSArgInt(stack, 2);
    CPlayerObject* player = other->basic->GetSceneNode()->AsPlayerObject();
    int result = player->AddAmmoOrWeapon(g_pBSObject->triggerObject->core->crc, amount, 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&result;
}

void BIFunc_MPAddPlayerHealth(int** sp, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObject* object = (BSObject*)*(*sp - (count - 1));
    int amount = *(*sp - (count - 2));
    CPlayerObject* player = object->basic->GetSceneNode()->AsPlayerObject();
    int added = player->AddHealth(((ScriptClassView*)g_pBSObject->triggerObject->core)->m_crc, amount, 0);
    if (added) {
        int message = -1;
        switch (((ScriptClassView*)g_pBSObject->triggerObject->core)->m_crc) {
        case 0x598e4105:
        case 0x72441aa1:
            message = 266;
            break;
        case 0x10efeba2:
            message = 267;
            break;
        case -0x8452247:
            message = 268;
            break;
        }
        if (message >= 0) {
            appendMessageToPrompt(umTable.GetText(message), -1);
            displayPromptBuffer(player->m_viewport);
        }
    }
    *sp -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **sp = *(int*)&added;
}

void BIFunc_MPGetPlayerBody(int** stack, void*) {
    BSValueView value;
    CPlayerObject* player = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    value.i = (int)player->m_soldier;
    *(BSValueView*)*stack = value;
}

void BIFunc_MPGetPlayerVelocity(int** stack, void*) {
    long frame;
    float velocity;
    CPlayerObject* player = g_pBSObject->basic->GetSceneNode()->AsPlayerObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    player->m_soldier->GetFlocoParams(velocity, frame);
    **stack = *(int*)&velocity;
}

bool DoMMGPointCheck(BSObject* object, int point, int, int, int*, int* extra) {
    BSObject* mmg = (BSObject*)point;
    if (!mmg)
        return 0;
    CAIFilterObject* filter = object->basic->GetSceneNode()->GetAIDoodad()->m_filter;
    *extra = 0;
    return filter->ShouldILeaveMMG(mmg);
}

bool DoDistanceToTarget(BSObject* object, int minimum, int maximum, int, int* found, int* extra) {
    float distance = 0.0f;
    CAIObject* ai = object->basic->GetSceneNode()->GetAIDoodad()->m_filter->m_aiObject;
    bool hasTarget = false;
    if (ai && (ai->m_targetStored || ai->m_target))
        hasTarget = true;
    if (hasTarget) {
        distance = ai->m_targetStored ? ai->GetDistanceSquaredXYZReal() : ai->GetDistanceSquaredXYZReal(ai->m_target);
    } else {
        g_DistanceToTargetSchedule.Unregister(object);
        BSObjectTriggerEvent(object, 69, 0, object, true);
    }
    if (distance > minimum && distance < maximum)
        return 0;
    int value = sqrtf(distance);
    *extra = 0;
    *found = value;
    return 1;
}

bool DoTargetSearch(BSObject* object, int mode, int, int, int* found, int* extra) {
    BSObject* script = 0;
    CAIFilterObject* filter = object->basic->GetSceneNode()->GetAIDoodad()->m_filter;
    switch (mode) {
    case 2:
        script = GetScript(filter->m_aiObject->CheckFieldOfViewModeList());
        break;
    case 3:
        script = GetScript(filter->m_aiObject->CheckLineOfSightModeList());
        break;
    }
    if (!script)
        return 0;
    *extra = MathFunRandomI64(1, 9) * ((MOH_enemy_Struct*)object->triggerObject->core)->searchScale;
    *found = (int)script;
    return 1;
}

bool DoTargetCheck(BSObject* object, int mode, int distance, int target, int*, int* extra) {
    ISceneNode* node;
    bool result;
    result = 1;
    node = object->basic->GetSceneNode();
    CAIFilterObject* filter = node->GetAIDoodad()->m_filter;
    switch (mode) {
    case 1: {
        ISceneNode* other = ((BSObject*)target)->basic->GetSceneNode();
        if (other) {
            CVector3 position;
            CVector3 otherPosition;
            other->GetPosition(otherPosition);
            // the converted copy is never read: the distance uses the node's own position (the original keeps
            // the dead copy's stores)
            CAIFilterRealPosition targetPosition;
            ToFilterPosition(targetPosition, otherPosition);
            node->GetPosition(position);
            float dx = position.d.v[0] - otherPosition.d.v[0];
            float dy = position.d.v[1] - otherPosition.d.v[1];
            result = dx * dx + dy * dy > distance * distance;
        }
        break;
    }
    case 2:
        if (GetScript(filter->m_aiObject->CheckFieldOfViewModeObject()))
            result = 0;
        break;
    case 3:
        if (GetScript(filter->m_aiObject->CheckLineOfSightModeObject()))
            result = 0;
        break;
    case 4:
        result = GetScript(filter->m_aiObject->CheckVisionSeekingMode());
        break;
    case 5:
        if (!GetScript(filter->m_aiObject->CheckLineOfSightModeObject()))
            result = 0;
        break;
    }
    *extra = 0;
    return result;
}

bool DoCorpseSearch(BSObject* object, int, int, int, int* found, int* extra) {
    BSObject* script = GetScript(object->basic->GetSceneNode()->GetAIDoodad()->m_filter->m_aiObject->CheckFieldOfViewCorpse());
    if (!script)
        return 0;
    *extra = 0;
    *found = (int)script;
    return 1;
}

bool DoBuddyPlayerCheck(BSObject* object, int mode, int distance, int target, int*, int* extra) {
    CAIFilterObject* filter = object->basic->GetSceneNode()->GetAIDoodad()->m_filter;
    CVector3 position;
    ((BSObject*)target)->basic->GetSceneNode()->GetPosition(position);
    *extra = 0;
    if (mode)
        return filter->m_aiObject->IsObjectInLineOfSight((CAIFilterRealPosition&)position, distance, false) ? false : true;
    return filter->m_aiObject->IsObjectInLineOfSight((CAIFilterRealPosition&)position, distance, false) != 0;
}

void GetAEMSStructureValues(int type, int* first, int* second, int* third, int* fourth) {
    switch (type) {
    case 1:
        *first = 3;
        *second = 5;
        *third = -1;
        *fourth = 32;
        break;
    case 3:
        *first = 3;
        *second = 2;
        *third = -1;
        *fourth = 20;
        break;
    case 4:
        *first = 4;
        *second = 5;
        *third = -1;
        *fourth = 28;
        break;
    case 6:
        *first = 2;
        *second = 3;
        *third = -1;
        *fourth = 16;
        break;
    case 7:
        *first = 4;
        *second = 5;
        *third = -1;
        *fourth = 40;
        break;
    case 8:
        *first = 3;
        *second = 4;
        *third = -1;
        *fourth = 24;
        break;
    case 14:
        *first = 4;
        *second = 5;
        *third = -1;
        *fourth = 40;
        break;
    case 15:
        *first = 3;
        *second = 4;
        *third = -1;
        *fourth = 24;
        break;
    case 16:
        *first = 3;
        *second = 2;
        *third = 1;
        *fourth = 28;
        break;
    }
}

bool DisplayHint() {
    const char** texts;
    const char** slot;
    int objective;
    int next;
    if (g_iHighestObjectiveNumber == 0) {
        DisplayHintText(GetString(729));
        return true;
    }
    for (objective = 1; objective <= g_iHighestObjectiveNumber; objective++) {
        if (!GetObjectiveStatus(objective))
            break;
    }
    if (objective > g_iHighestObjectiveNumber)
        objective = 20;
    // Walk the row: the two texts, then the slot with the index.
    slot = g_HintTextArray[objective - 1];
    texts = slot++;
    if (texts[next = *(int*)++slot]) {
        DisplayHintText(texts[next]);
        do {
            next++;
            if (next >= 2)
                next -= 2;
        } while (!texts[next]);
        *(int*)slot = next;
    } else {
        DisplayHintText(GetString(729));
    }
    AEMSEventView event = {7, 3, 0, 0x1000, 0, 0, 2500, 0, 0, 0x7fff};
    AEMS_SendEvent(&event);
    return true;
}
