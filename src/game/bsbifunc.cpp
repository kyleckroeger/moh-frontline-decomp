// The tail of bsbifunc.cpp (0x800307dc-0x80034d2c), whole: the player, event,
// collision, AI status, move-point, obstacle, cover-point, A* path, aim, target
// and AI built-ins, the per-level update, shutdown, reset and loading of the
// built-in table (BSInitBIFuncs), and the file's static initialisation. Six
// target/corpse/buddy/multiplayer check schedules, the sound schedule and the
// pop-up message are built through their constructors with their destructors
// registered, and the screen flash (a fade control from (128, 128, 128, 255) to
// (128, 128, 128, 0); its duration is an entry of the file's .sdata2 pool) is
// built through CFaderControl's constructor and its own table. The file's .bss
// block and .sbss data are defined here, and four of the initialised .sdata
// variables (the prompt variables before them are not part of this unit). The
// earlier built-ins of the file are the other bsbifunc_*.cpp units; the
// function between them and this unit (BIFunc_PlayerScreenFlash, 0x80030658)
// is not reconstructed yet. Each section below keeps the description of the
// built-ins it holds. The globals, BSSchedule, SoundSchedule, PopUpMessage,
// CFaderControl and CScreenFlash are named by the symbols; object sizes come
// from the symbols, element types from the other units' views, and the opaque
// objects' contents and the colour constructor are inferred.
// CScreenFlash has no virtual function of its own, so its table is weak (a
// weak duplicate) and its type information is local to the file; the unit is
// built with RTTI on so those records are emitted here.
#include "game/LevelFileContents.h"
#include "game/BIFFile.h"
#include "game/CColor.h"

#include "game/CFaderControl.h"

class CScreenFlash : public CFaderControl {
public:
    CScreenFlash() : CFaderControl(CColor(128, 128, 128, 255), CColor(128, 128, 128, 0), 10.0f) {}
};

#include "game/BSSchedule.h"

#include "game/SoundSchedule.h"

#include "game/PopUpMessage.h"

class PopUpMessageHandler;

// The level selection the built-ins read and set (.sdata globals, values from the
// original; they follow the prompt variables, which other parts of the file share).
int g_CurrentMission = -1;
int g_CurrentLevel = -1;
int g_CurrentSoundBank = -1;
int g_levelWeaponSetID = 1;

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
static char g_szHintBuffer[640];
static int g_iHintBufferIndex;
static char g_promptBuffer[20][80];
static int g_prompt;
static int g_promptColumn;
static PopUpMessage g_popUpMessage;
unsigned long g_pGenericSoundMemory[20];
CScreenFlash g_screenflash;
const char* g_HintTextArray[20][3];
int g_iHighestObjectiveNumber;
static LevelFileContentsStruct_* g_pMPWeaponSet;

#include "bsbifunc_block.h"

// The AI views shared by the AI built-ins below (members at their original offsets, inferred unless named by
// a symbol; the member functions are named by the symbols).
class CCollision;
class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CLight;
struct CAIDoodad;
struct BSObject;
class CAISplinePath;
enum EMovePointType {};
enum ECollisionTestDirection {};
struct BS_STRUCT_Vector_struct;

#include "game/ISceneNode.h"
#include "game/CAIFilterGlobal.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterObject.h"
#include "game/CAIDoodad.h"
#include "game/CAISplinePathTraversal.h"
#include "game/CQuaternion.h"

union BSValueView {
    int i;
    float f;
    void* p;
};

class CCoverPoint {
public:
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
};

class CAIObject {
public:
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
    unsigned char unknown024[20];
    CAIFilterRealVector3 m_coverTarget;     // +0x038: also the snap position
    float m_coverValue;                     // +0x048: also the snap angle
    bool m_coverOption;                     // +0x04c: also "snap to angle"
    unsigned char unknown04d[3];
    CAIFilterRealPosition m_moveTarget;     // +0x050
    unsigned char unknown05c[100];
    bool m_targetStored;                    // +0x0c0
    unsigned char unknown0c1[3];
    CAIObject* m_target;                    // +0x0c4
    unsigned char unknown0c8[224];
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
    unsigned char unknown2d4[1116];
    bool m_inShadow;                        // +0x730
};

// 0x800307dc: player built-ins that start a motion
// shake, allow or forbid crouching (a flag bit of the player) and stop or start
// a camera shake (on the script object's player in multiplayer, otherwise the
// first player). Each reads its arguments below the script stack top and pops
// the built-in's arguments. The file name is this project's; the original
// record is bsbifunc.cpp; PlayerScreenFlash before these uses pooled constants
// and is not reconstructed. The functions, classes and globals are named by the
// mangled symbols; ISceneNode is declared with its virtual functions in the
// order of __vt__10ISceneNode (AsPlayerObject at +156) and BSGO_Basic in the
// order of __vt__10BSGO_Basic; the player, scene and built-in record views are
// inferred (members at their offsets, names not original).
class CPlayerObject;

#include "game/BSGO_Basic.h"

#include "game/BSObject.h"

#include "game/CPlayerObject.h"

#include "game/CScene.h"

extern CScene g_scene;
extern bool g_bInMultiplayerMode;

extern BIFEntry* g_pBuiltInFunctions;
extern int g_iCurrentBIFIndex;

void BIFunc_PlayerMotionShake(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    float strength = *(float*)(*stack - (count - 1));
    float time = *(float*)(*stack - (count - 2));
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (player)
        player->DoMotionShake(strength, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerCanCrouch(int** stack, void*) {
    bool canCrouch = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    CPlayerObject* player = g_scene.GetPlayer(0);
    if (player)
        player->m_canCrouch = canCrouch;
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

// 0x80030c0c: the player reload built-ins. Each
// takes the script object's player (ISceneNode::AsPlayerObject) and its
// current weapon, then finishes reloading, clears the reloading bit, reloads
// a single round or starts reloading, and pops the built-in's arguments from
// the script stack. The file name is this project's; the original record is
// bsbifunc.cpp and the functions around these are not reconstructed. The
// classes, functions and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (as in the propdat.cpp fragments), CWeapon is an inferred view (the
// reloading bit in the flag byte at +704, cleared through an inferred inline
// helper), and the built-in record view is
// the one bsbifunc.cpp uses.

#include "game/CWeapon.h"

void BIFunc_PlayerFinishedReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->DoneReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerClearReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->ClearReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerReloadSingle(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->ReloadSingle();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerStartReloading(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->GetCurrentWeapon()->StartReloading();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// 0x80030db8: script built-ins that fire the
// player's weapon, set the player's wielding flag, test whether the current
// weapon fires projectiles, and send messages and events (to a given object
// unless it is null or -1, to an object immediately, after a delay through a
// timer event, to the parent object or to the script object itself). Each
// reads its arguments below the script stack top (by the built-in's parameter
// count; the parent and self forms read the top two values) and pops them.
// The file name is this project's; the original record is bsbifunc.cpp and
// the built-ins around these are not reconstructed. The functions, classes
// and globals are named by the mangled symbols; ISceneNode is declared with
// its virtual functions in the order of __vt__10ISceneNode, and the player,
// weapon, trigger and built-in record views are inferred (members at their
// offsets, names not original).

enum ETimerReplaceMethod {};

#include "game/TriggerObject_struct.h"

#include "game/WeaponProperties.h"

void BSSendMessage(unsigned short, BSObject*, TriggerObject_struct*, BSObject*, void*);
void BSRegisterTimerEvent(int, unsigned short, BSObject*, void*, ETimerReplaceMethod);

void BIFunc_PlayerFireMyWeapon(int** stack, void* object) {
    ((ISceneNode*)object)->AsPlayerObject()->FireMyWeapon(*(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetPlayerWielding(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    player->m_wielding = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PlayerIsMyWeaponAProjectile(int** stack, void* object) {
    CPlayerObject* player = ((ISceneNode*)object)->AsPlayerObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = player->GetCurrentWeapon()->m_properties->projectile != 0;
}

void BIFunc_SendMessage(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSSendMessage(*(*stack - (count - 1)), (BSObject*)g_pBSObject, g_pBSObject->triggerObject, (BSObject*)g_pBSObject,
                  (void*)*(*stack - (count - 2)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventDelayed(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSRegisterTimerEvent(*(*stack - (count - 1)), *(*stack - (count - 3)), (BSObject*)*(*stack - (count - 2)),
                         (void*)*(*stack - (count - 4)), (ETimerReplaceMethod)1);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventImmediate(int** stack, void*) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    BSObjectTriggerEvent((BSObject*)*(*stack - (count - 1)), *(*stack - (count - 2)), (void*)*(*stack - (count - 3)),
                         (BSObject*)g_pBSObject, true);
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

void BIFunc_SendEventParent(int** stack, void*) {
    BSObjectTriggerEvent(g_pBSObject->triggerObject->bsObject, (*stack)[-1], (void*)(*stack)[0], (BSObject*)g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SendEventSelf(int** stack, void*) {
    BSObjectTriggerEvent((BSObject*)g_pBSObject, (*stack)[-1], (void*)(*stack)[0], (BSObject*)g_pBSObject, false);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// 0x800312e0: the built-in that sets the first
// player's collision id by mode (1, -1 or 21; the -1 kept in a second local
// and copied back for mode 1, which reproduces the target's empty case
// block), the weak CPlayerObject::SetCollisionId (the id at +1740) it
// emits, then built-ins that set the
// soldier's head as the animation root and allow a path mechanic's collision
// damage (a flag bit of the static object), and the one that sets the
// collision id of the calling node (or its static object, unless the script
// trigger is of type 8) by mode, with the same kept -1 and an equivalent
// copy for the type-8 case. Each reads its argument below the
// script stack top and pops the built-in's arguments. The file name is this
// project's; the original record is bsbifunc.cpp. The
// functions, classes and globals are named by the mangled symbols; ISceneNode,
// CPlayerObject and CStaticObject come from their shared headers (the call on
// the player emits CPlayerObject's inline SetCollisionId), and the soldier,
// scene and built-in record views are inferred.
struct CStaticObject;

#include "game/CStaticObject.h"

#include "game/CSoldierObject.h"

#include "game/BPDRecords.h"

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

void BIFunc_SetHeadAsRoot(int** stack, void* object) {
    ((CSoldierObject*)object)->SetHeadTrans(*(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_PathMechAllowCollisionDamage(int** stack, void* object) {
    int allow = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsStaticObject()->m_damageable = allow != 0;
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

// 0x8003163c: built-ins that disable a scene
// node's collision (its animated object's collision id set to -1), mark its AI
// object as in shadow, and set whether its animated object can be pushed (each
// only when the node and the reached object exist), set its collision id for
// the player (2, otherwise 25), and switch between the high-detail and player
// collision ids (13 and 2) when it has one of them. Each reads its argument
// below the script stack top and pops the built-in's arguments. The file name
// is this project's; the original record is bsbifunc.cpp and the built-ins
// around these are not reconstructed. The functions, classes and globals are
// named by the mangled symbols; ISceneNode is declared with its virtual
// functions in the order of __vt__10ISceneNode (AsAnimObject at +140,
// GetAIDoodad at +204, GetCollisionId at +88, SetCollisionId at +92),
// CAnimObject derives from it, and the doodad, filter, AI object and animated
// object fields are inferred.
class CAnimObject;

#include "game/CAnimObject.h"

void BIFunc_DisableCollision(int** stack, void* object) {
    ((ISceneNode*)((ISceneNode*)object)->AsAnimObject())->SetCollisionId((EClsnId)-1);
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

void BIFunc_SetCanBePushed(int** stack, void* object) {
    bool canBePushed = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1)) != 0;
    if (object) {
        CAnimObject* anim = ((ISceneNode*)object)->AsAnimObject();
        if (anim)
            anim->m_flag2451 = canBePushed;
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

// 0x80031a00: built-ins that induce a ground
// check (an event 0x85 sent to the soldier's script object when the soldier's
// flag is set), and set the animated object's ground-check and gravity flags.
// Each reads its argument below the script stack top and pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (AsAnimObject at +140, AsSoldierObject at +148), and the soldier and
// animated object fields are inferred.
class CSoldierObject;

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

void BIFunc_InduceGroundCheck(int** stack, void* object) {
    CSoldierObject* soldier = ((ISceneNode*)object)->AsSoldierObject();
    if (soldier->m_onGround)
        BSObjectTriggerEvent(soldier->m_script, 0x85, 0, 0, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetGroundCheck(int** stack, void* object) {
    int enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsAnimObject()->m_detectGround = enable != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_SetGravity(int** stack, void* object) {
    int enable = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    ((ISceneNode*)object)->AsAnimObject()->m_keepZ = enable != 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// 0x80031bc4: AI built-ins that set up a grenade
// shot (for each of flags 1, 2 and 4 in turn, while the AI object has the
// pointer at +196, test a grenade shot at 20, 45 or 5 degrees and return the
// first flag whose test gives an angle other than -1, else 0; the last tested
// angle is stored in the script data at +184), set a status
// variable (status 13 set to 15 also clears status 0 and switches the animated
// object's high-detail or player collision id to 25), send a flag (flags 1, 4
// and others set bits; flags 2 and 8 set or clear a bit by the second argument,
// clearing 2 also clears a bit of another flag word), return the planar
// distance to the move point (the float result through its address), and snap
// to the move point (copying it to the snap position and setting a flag bit)
// with or without an angle. Each reaches the AI object through the scene node's
// AI doodad and its filter, reads its arguments below the script stack top and
// pops the built-in's arguments. The file name is this project's; the original
// record is bsbifunc.cpp and the built-ins around these are not reconstructed.
// The functions, classes and globals are named by the mangled symbols;
// ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (GetCollisionId at +88, SetCollisionId at +92,
// AsAnimObject at +140, GetAIDoodad at +204); the doodad, filter, AI object
// (members at their offsets, names not original) and built-in record views, the
// argument helpers, the grenade-shot helper, the script-object, script-data
// and result views and the reversed copy of the move point are inferred.

struct ScriptDataView {
    unsigned char unknown00[184];
    float m_unknown0b8;
};

inline int BSArgInt(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index));
}

inline float BSArgFloat(int** stack, int index) {
    return *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index));
}

inline CAIObject* GetAIObject(void* object) {
    return ((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject;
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

void BIFunc_SetupGrenadeShot(int** stack, void* object) {
    BSValueView value;
    float angle;
    int flags = BSArgInt(stack, 1);
    value.i = ChooseGrenadeShot(GetAIObject(object), flags, angle);
((ScriptDataView*)    ((ISceneNode*)object)->GetScriptObject()->basic->GetScriptData())->m_unknown0b8 = angle;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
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

void BIFunc_AIGetDistanceToMovePoint(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    float distance = ai->m_position.GetDistanceXYReal(ai->m_storedPosition);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&distance;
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

// 0x80032208: AI built-ins that continue (walk
// state 8) or stop (walk state 0) a move-point walk, start a walk to the move
// point held in the script m_aiObject's script data, and set that move point
// (AISetMovePoint) from the kind of point named by the first argument: the AI
// filter's guess of its target's position (1, 2), a script m_aiObject's scene node
// position (3), a placed m_aiObject's position (4, 5), the front row of its
// orientation matrix less its position (6), a scene node's position (7), the
// closest path node to a script vector (8, failing when there is none) or a
// point 1.5 units along its rotated -Y axis (10); the second argument is the
// m_aiObject or vector and the third the speed passed to
// CAIObject::SetupArbitraryPointUpdate, and the result (whether a point was
// found) replaces the arguments. Each reaches the script m_aiObject's AI m_aiObject
// through the scene node's AI doodad and its filter, and pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp; AISnapToMovePoint before these is 8 instructions off (a
// register swap in its three-float copy). The functions, classes and globals
// are named by the mangled symbols; ISceneNode is declared with its virtual
// functions in the order of __vt__10ISceneNode (GetPosition at +64,
// GetScriptObject at +96, GetAIDoodad at +204) and BSGO_Basic in the order of
// __vt__10BSGO_Basic; the doodad, filter, CAIObject, script m_aiObject, placed
// m_aiObject, path node and instance data views are inferred (members at their
// offsets, names not original), as are CVector3's in-place setter (its
// arguments are evaluated right to left, so the source is read z, y, x) and
// its double-pair assignment (the copy is made in two doublewords), and the
// quaternion's four-value constructor. The constants are entries of the
// file's .sdata2 pool.

#include "game/CVector3.h"

struct MovePointInstanceView {
    unsigned char unknown00[172];
    float x;
    float y;
    float z;
};

// BSGO_Basic, the m_aiObject at BSObject+12: 12 bytes of members, then its
// virtual table pointer; the virtual functions it needs, in the order of
// __vt__10BSGO_Basic.

void BIFunc_AISnapToMovePoint(int** stack, void* m_aiObject);

void BIFunc_AIContinueMovePointWalk(int** stack, void* m_aiObject) {
    GetAIObject(m_aiObject)->m_walkState = 8;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStopMovePointWalk(int** stack, void* m_aiObject) {
    GetAIObject(m_aiObject)->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStartMovePointWalk(int** stack, void* m_aiObject) {
    CAIFilterObject* filter = ((ISceneNode*)m_aiObject)->GetAIDoodad()->m_filter;
    MovePointInstanceView* data = (MovePointInstanceView*)((ISceneNode*)m_aiObject)->GetScriptObject()->basic->GetScriptData();
    CAIFilterRealPosition point(data->x, data->y, data->z);
    filter->m_aiObject->StartWalkToArbitraryPoint(point);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

#include "game/CMatrix.h"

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

// 0x80032778: AI built-ins that engage obstacle
// avoidance, perform a collision test in a direction (returning the float
// result through its address), fire the mounted machine gun of the given
// script object's trigger (the box- or tank-list node, through the scene
// node's AI doodad), followed by the weak, empty
// CAIDoodad::FireMMGAtCurrentTarget and the weak CSoldierObject::GetAIDoodad
// (the doodad at +12512), and fire at the current target, followed by the
// weak, empty CAIDoodad::FireAtCurrentTarget, and set a run-away move point
// (the filter finds a point away from the given node; it is stored in the
// script data at +172 and set as an arbitrary-point update of type 3 with
// 0.8, an entry of the file's .sdata2 pool; the declarations at the top
// reproduce the original register use). Each reads its arguments below the
// script stack top (through inferred inline argument helpers) and pops the
// built-in's arguments. The file name is this project's; the original record
// is bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols;
// ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (GetScriptObject at +96, AsStaticObject at +116,
// AsHierObject at +124, GetAIDoodad at +204), CAIDoodad in the order of
// __vt__9CAIDoodad (the unnamed entry at +12 as a placeholder), BSGO_Basic
// in the order of __vt__10BSGO_Basic (the list link at +4); CSoldierObject
// derives from ISceneNode (its destructor declared and defined elsewhere);
// the filter, AI object, script-object and built-in record views, the node
// search and the argument helpers are inferred.
class CAIDoodad;
class CStaticObject;

struct TriggerObject_struct;

class BSGO_Basic;

// Inferred: the script data's move point at +172.
struct ScriptMovePointView {
    unsigned char unknown00[172];
    float x;
    float y;
    float z;
};

extern BSGO_Basic* g_pBoxList;
extern BSGO_Basic* g_pTankList;

inline int BSArgBool(int** stack, int index) {
    return *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - index)) != 0;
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

void BIFunc_AIEngageObstacleAvoidance(int** stack, void* object) {
    bool engage = BSArgBool(stack, 1);
    float a = BSArgFloat(stack, 2);
    float b = BSArgFloat(stack, 3);
    float c = BSArgFloat(stack, 4);
    GetAIObject(object)->EngageObstacleAvoidance(engage, a, b, c);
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

__declspec(weak) void CAIDoodad::FireMMGAtCurrentTarget(CStaticObject*) {
}

__declspec(weak) CAIDoodad* CSoldierObject::GetAIDoodad() {
    return &m_doodad;
}

void BIFunc_AIFireAtCurrentTarget(int** stack, void* object) {
    float time = BSArgFloat(stack, 1);
    ((ISceneNode*)object)->GetAIDoodad()->FireAtCurrentTarget(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

__declspec(weak) void CAIDoodad::FireAtCurrentTarget(float) {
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

// 0x80032cf4: AI built-ins that set the cover
// point (an index and a flag), choose a cover point by selection type (relative
// to a given scene node when asked, otherwise none, within two distances),
// returning its index, leave the current cover point (clearing a flag bit, and
// when there is a cover point, flagging it unoccupied for the stored type and
// clearing the cover point, the cover state and the cover flag), and store the
// closest cover point, returning its index (-1 when none; results kept in
// memory before they are written). Each reaches the AI object through the scene
// node's AI doodad and its filter, reads its arguments below the script stack
// top (through inferred inline argument helpers) and pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (GetAIDoodad at +204); the doodad, filter, AI object, filter-global and
// built-in record views and the index helper are inferred (members at their
// offsets, names not original).

inline int GetCoverPointIndex(CCoverPoint* point) {
    if (point)
        return g_aigAIFilterGlobalObject.GetCoverPointIndex(point);
    return -1;
}

void BIFunc_AISetCoverPoint(int** stack, void* object) {
    int index = BSArgInt(stack, 1);
    bool flag = BSArgBool(stack, 2);
    GetAIObject(object)->SetCoverPoint(index, flag);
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

void BIFunc_AIStoreBestCoverPoint(int** stack, void* object) {
    int value = GetCoverPointIndex(((ISceneNode*)object)->GetAIDoodad()->m_filter->m_aiObject->StoreClosestCoverPoint());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = *(int*)&value;
}

// 0x80033098: the file name is this project's. Built-in script functions that only drop their arguments: stopping,
// continuing and starting orientation towards a cover point pop the current
// built-in's argument count from the script stack. The globals are named by
// the symbols; the built-in record view (16 bytes, argument count at +10) is
// inferred, as in bsmachin.cpp. The rest of the file is not part of this unit.

void BIFunc_AIStopOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIContinueOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStartOrientTowardsCoverPoint(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// 0x80033110: AI built-ins that report whether
// the AI object has arrived at a cover point (the cover point with the given
// index is its current one and its cover flag is set), continue a
// cover-point walk (walk state 9) invalidate a cover point by id (when
// non-zero), and snap to the current cover point's position (while in cover:
// the modified position becomes the cover target, with the two arguments
// from the stack top; beyond 0.6 in XY the script gets event 66, otherwise
// flag 2 is set; 0.6f is an entry of the file's .sdata2 pool). Each reads
// its arguments below the script stack top and pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols;
// ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (GetAIDoodad at +204), and the doodad, filter,
// CAIObject and built-in record views are inferred.

class CCoverPoint;

class BSObject;

bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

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

void BIFunc_AIContinueCoverPointWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 9;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIInvalidateCoverPointByID(int** stack, void*) {
    int id = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    if (id != 0)
        g_aigAIFilterGlobalObject.InvalidateCoverPointByID(id);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// Inferred: an argument read at an offset from the stack top as a 0/1 int.
inline int BSTopArgBool(int** stack, int index) {
    return (*stack)[index] != 0;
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

// 0x800333ec: AI built-ins that stop a cover-point
// walk (walk state 5 when the cover flag is set, else 0) and commit a
// cover-point walk to the stored point. Each reaches the script object's AI
// object through the scene node's AI doodad and its filter, and pops the
// built-in's arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (GetAIDoodad at +204), and the doodad, filter and CAIObject views are
// inferred (members at their offsets, names not original).

void BIFunc_AIStopCoverPointWalk(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    if (ai->m_coverFlag)
        ai->m_walkState = 5;
    else
        ai->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AICommitCoverPointWalkToStored(int** stack, void* object) {
    GetAIObject(object)->CommitCoverPointWalkToStored();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AIStartCoverPointWalkToStored(int** stack, void* object);

void BIFunc_AIStartCoverPointWalk(int** stack, void* object);

void BIFunc_AIContinueAStarPathWalk(int** stack, void* object);

void BIFunc_AIStopAStarPathWalk(int** stack, void* object);

void BIFunc_AIStartAStarPathWalkToMovePoint(int** stack, void* object);

void BIFunc_AIStartAStarPathWalkWithCurrentTarget(int** stack, void* object);

// 0x800334e0: AI built-ins that start a
// cover-point walk to the stored point (with the script's flag, and with true;
// both return the result), continue an A*
// path walk (walk state 2) and stop one (clearing the path, moving the target
// back to the stored position, read z, y and x, and recomputing the squared
// distance to it, then cleaning the walk up). Each reaches the script object's
// AI object through the scene node's AI doodad and its filter, and pops the
// built-in's arguments. The file name is this project's; the original record is
// bsbifunc.cpp and the built-ins around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (GetAIDoodad at +204), and the doodad, filter and CAIObject views are
// inferred (members at their offsets, names not original).

void BIFunc_AIStopCoverPointWalk(int** stack, void* object);

void BIFunc_AICommitCoverPointWalkToStored(int** stack, void* object);

inline int BSTopBool(int** stack) {
    return **stack != 0;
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

void BIFunc_AIStartCoverPointWalk(int** stack, void* object) {
    bool result = GetAIObject(object)->StartCoverPointWalkToStored(true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AIContinueAStarPathWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 2;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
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

void BIFunc_AIStartAStarPathWalkToMovePoint(int** stack, void* object);

void BIFunc_AIStartAStarPathWalkWithCurrentTarget(int** stack, void* object);

// 0x80033728: AI built-ins that start an A* path
// walk to the move point, to the current target, or to the AI object of a given
// script object (reached through its user object's scene node, AI doodad and
// filter; false when there is none), returning the result. Each reaches the
// script object's AI object through the scene node's AI doodad and its filter,
// and pops the built-in's arguments. The file name is this project's; the
// original record is bsbifunc.cpp and the built-ins around these are not
// reconstructed. The functions, classes and globals are named by the mangled
// symbols; ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (GetAIDoodad at +204) and BSGO_Basic in the order of
// __vt__10BSGO_Basic, and the script-object, doodad, filter and CAIObject views
// are inferred (members at their offsets, names not original).

void BIFunc_AIStopCoverPointWalk(int** stack, void* object);

void BIFunc_AICommitCoverPointWalkToStored(int** stack, void* object);

void BIFunc_AIStartCoverPointWalkToStored(int** stack, void* object);

void BIFunc_AIStartCoverPointWalk(int** stack, void* object);

void BIFunc_AIContinueAStarPathWalk(int** stack, void* object);

void BIFunc_AIStopAStarPathWalk(int** stack, void* object);

void BIFunc_AIStartAStarPathWalkToMovePoint(int** stack, void* object) {
    bool result = GetAIObject(object)->StartAStarPathWalk();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
}

void BIFunc_AIStartAStarPathWalkWithCurrentTarget(int** stack, void* object) {
    CAIObject* ai = GetAIObject(object);
    bool result = ai->StartAStarPathWalk(ai->m_target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = result;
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

// 0x8003394c: AI built-ins that report a good time
// to fire (always), enable target aim (no effect), return the squared distance
// to the target (in 3D, or from the stored target position when the target flag
// is set; and in the plane), continue a spline path walk (states 2, 4 and 6
// first continue the A* traversal; walk state 1) and stop it (walk state 0),
// start one forward on the spline path for an id (the second argument as a
// flag), and return the scene node's script object and the address of the AI
// doodad's match list (+16). Each reaches the script object's AI object through
// the scene node's AI doodad and its filter, and pops the built-in's arguments;
// results go through an integer/float union. The file name is this project's;
// the original record is bsbifunc.cpp and the built-ins around these are not
// reconstructed. The functions, classes and globals are named by the mangled
// symbols; ISceneNode is declared with its virtual functions in the order of
// __vt__10ISceneNode (GetScriptObject at +96, GetAIDoodad at +204), and the
// doodad, filter, filter-global, traversal and CAIObject views are inferred
// (members at their offsets, names not original).

class CAIFilterObject;

void BIFunc_AIIsItAGoodTimeToFire(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    **stack = 1;
}

void BIFunc_AIEnableTargetAim(int** stack, void*) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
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

void BIFunc_AIGetDistanceToTargetXY(int** stack, void* object) {
    BSValueView value;
    CAIObject* ai = GetAIObject(object);
    value.f = ai->GetDistanceSquaredXYReal(ai->m_target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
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

void BIFunc_AIStopSplinePathWalk(int** stack, void* object) {
    GetAIObject(object)->m_walkState = 0;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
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

void BIFunc_AIGetSoldierPointer(int** stack, void* object) {
    BSValueView value;
    value.p = ((ISceneNode*)object)->GetScriptObject();
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AIGetSoldierMatchListStruct(int** stack, void* object) {
    BSValueView value;
    value.i = (int)&((ISceneNode*)object)->GetAIDoodad()->data10;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

// 0x80033de4: AI built-ins that set the hearing
// radius (at most 0.001 replaced by 20 with a warning; stored at +528
// truncated to sixteenths), choose a target by
// script object (none for 0 or -1, returning false; otherwise that object's AI
// object, reached through its user object's scene node, AI doodad and filter,
// or the object itself as a non-AI target, returning true) and choose a target
// (the AI filter's virtual ChooseTarget with the given time, its result
// returned through an integer/float union), and set up the AI filter's target
// match list (its virtual SetupTargetMatchList with the mode, the list read
// through the second argument and the count). Each pops the built-in's
// arguments. The file name is this project's; the original record is
// bsbifunc.cpp. The functions,
// classes and globals are named by the mangled symbols; ISceneNode is declared
// with its virtual functions in the order of __vt__10ISceneNode,
// CAIFilterObject in the order of __vt__15CAIFilterObject (its AI object at +8)
// and BSGO_Basic in the order of __vt__10BSGO_Basic; BSObject (its user object
// at +12), the doodad, value and built-in record views, the AI object's
// hearing radius and the filter and argument helpers are inferred.

struct aistatus_match;
class CAIObject;

extern "C" int printf(const char*, ...);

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

void BIFunc_AIChooseTarget(int** stack, void* object) {
    BSValueView value;
    float time = *(float*)(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount - 1));
    value.p = ((ISceneNode*)object)->GetAIDoodad()->m_filter->ChooseTarget(time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    *(BSValueView*)*stack = value;
}

void BIFunc_AISetupTargetMatchList(int** stack, void* object);

void BIFunc_AISetupTargetMatchList(int** stack, void* object) {
    CAIDoodad* doodad = ((ISceneNode*)object)->GetAIDoodad();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].parameterCount;
    doodad->m_filter->SetupTargetMatchList((aifilter_target_mode)*(*stack - (count - 1)),
                                 *(aistatus_match**)*(*stack - (count - 2)), *(*stack - (count - 3)));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

// 0x800341c0: the AI built-ins that reset the
// target match list and set the target mode of the script object's AI filter
// (through the scene node's AI doodad; the mode is the first argument), and
// DoSomethingInteresting, which sends the object towards the camera's position,
// followed by BSBifuncInvalid, the handler for built-ins without an
// implementation (two debug messages with the built-in's CRC; the second names
// the header source\ai_script\bsbifunc.h). Each pops the built-in's arguments.
// The file name is this project's; the original record is bsbifunc.cpp and the
// built-ins around these are not reconstructed. ISceneNode is declared with its
// virtual functions in the order of __vt__10ISceneNode (GetAIDoodad at +204);
// CAIFilterObject with the first virtual functions of __vt__15CAIFilterObject;
// the doodad view (its filter at +4) is inferred, as is the built-in record
// view (its CRC at +4).

#include "game/CCamera.h"

extern CCamera g_camera;

void DebugMsg(const char*, ...);

void BIFunc_AIResetTargetMatchList(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad()->m_filter->ResetTargetMatchList((aifilter_target_mode)**stack);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_AISetTargetMode(int** stack, void* object) {
    ((ISceneNode*)object)->GetAIDoodad()->m_filter->SetTargetMode((aifilter_target_mode)**stack);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BIFunc_DoSomethingInteresting(int** stack, void* object) {
    CVector3 position;
    g_camera.GetPosition(position);
    ((CAnimObject*)object)->SetMoveTarget(position);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void BSBifuncInvalid(int** stack, void*) {
    DebugMsg("WARNING: Your engine has no implementation for BIF CRC 0x%x\n...ignoring\n", g_pBuiltInFunctions[g_iCurrentBIFIndex].crc);
    DebugMsg("  look in source\\ai_script\\bsbifunc.h for string name of BIF CRC\n");
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
}

void DebugMsg(const char*, ...);

#include "game/PopUpMessageHandler.h"

bool DoDistanceToTarget(BSObject*, int, int, int, int*, int*);
bool DoTargetSearch(BSObject*, int, int, int, int*, int*);
bool DoTargetCheck(BSObject*, int, int, int, int*, int*);
bool DoCorpseSearch(BSObject*, int, int, int, int*, int*);
bool DoBuddyPlayerCheck(BSObject*, int, int, int, int*, int*);
bool DoMMGPointCheck(BSObject*, int, int, int, int*, int*);
void* TLT_LoadFileFromLevelBigFile(const char*, int*);
LevelFileContentsStruct_* TLT_FindNextResourceByTypeAndVal(TLTResourceID, int, int, LevelFileContentsStruct_*);

struct HintText {
    int a;
    int b;
    int c;
};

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

// The built-in function table is loaded from the level's "bif" file, whose fields
// are little endian. Each entry's CRC names one of the engine's built-ins.
struct BIFCRCEntry {
    int m_crc;
    int (*m_function)(int**, void*);
};
extern BIFCRCEntry g_BIFCRCArray[288];
extern int g_NumPlayers;
extern int g_promptLineWidth;
extern int g_promptMaxSize;

static inline void SwapEntry(BIFEntry& entry) {
    ChangeEndian(entry.crc);
    ChangeEndian(entry.field08);
    ChangeEndian(entry.argumentCount);
    ChangeEndian(entry.parameterCount);
}

// bsbifunc_block.h recreates the head of the file's constant block, which
// BSInitBIFuncs reaches through a base register. It is included just before
// BSInitBIFuncs: any earlier position swaps the .rodata and .bss base registers.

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
        g_pMPWeaponSet = TLT_FindNextResourceByTypeAndVal((TLTResourceID)22, 0, g_levelWeaponSetID, 0);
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
