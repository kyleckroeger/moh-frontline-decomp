// player.cpp: CPlayerObject, the player: movement, crouch/lean, camera shake and field of view, weapons and
// mounted guns, health and pickups, bullet hits, the death sequence, drawing (HUD overlays, crosshair, sleeve) and
// multiplayer set-up (InitMultiplayer, the MP weapon sets).
// The whole file as one unit (merged from 30 fragments by loop11 mH/mH2, 2026-12-07): it owns the file's virtual
// table, RTTI records, file statics and function statics. "// ---- <name>" marks the declarations each former
// fragment unit brought; each function keeps its fragment's comment.
//
// Compiled as the original was: RTTI on and deferred inlining, `-inline on,deferred` (decision (bu): the template
// MathFunClamp is called out of line 11 times), under the game C++ profile's inline budget (`-pragma
// inline_max_total_size(6300)` in every game .cpp unit's flags, decision (ap)). Deferred emission reverses the
// functions, so the definitions below run from the end of the original's .text back to its start. CPlayerObject's
// key function is its destructor: its global table and RTTI record are emitted after the weak tables the code
// references (BSGO_Basic, ISceneNode, IMovingSceneNode, then CFadeOut through the death sequence's static), which
// gives the original's order of type-name strings. BSGO_Basic::Destroy/GetScriptData are defined inline here, where
// the original's emission shows them (decision (bv)); GelziabarStone at the end is a linker-stripped stub (bw).
#include "game/CColor.h"
#include "game/CFaderControl.h"

class CFadeOut : public CFaderControl {
public:
    CFadeOut() : CFaderControl(CColor(0, 0, 0, 0), CColor(0, 0, 0, 128), 180.0f) {}
};

#include "game/CShellMenu.h"
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CInputManager.h"
#include "game/CQuaternion.h"
#include "game/BSGO_Basic.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CWeapon.h"
#include "game/WeaponProperties.h"
#include "game/BSObject.h"
#include "game/BS_STRUCT_HitByBulletInfo_struct.h"
#include "game/CLine3.h"
#include "game/CCollision.h"
#include "game/IVolume.h"
#include "game/CVolCapsule.h"
#include "game/ISceneNode.h"
#include "game/CScene.h"
#include "game/CCDBObject.h"
#include "game/CAnimatedPlayer.h"
#include "game/CColor.h"
#include "game/CFaderControl.h"
#include "game/CFader.h"
#include "game/Pause.h"
#include "game/CStaticObject.h"
#include "game/StaticMeshFile.h"
#include "game/CStaticMesh.h"
#include "game/BPDRecords.h"
#include "game/TriggerObject_struct.h"
#include "game/CHierObject.h"
#include "game/CAISplinePathSegment.h"
#include "game/CAISplinePath.h"
#include "game/CAIFilterSoldierObject.h"
#include "game/CAnimObject.h"
#include "game/CDrawContext.h"
#include "game/DwiContainers.h"
#include "game/Cheats.h"
#include "game/CSurfaceType.h"
#include "game/SClsnContact.h"
#include "game/CVolFiber.h"
#include "game/CThrownObject.h"
#include "game/CRenderBin.h"
#include "game/CParticleSystem.h"
#include "game/CSoldierObject.h"
#include "game/IMovingSceneNode.h"
#include "game/CLightVolumeManager.h"
#include "game/UserInterface.h"
#include "game/CCamera.h"
#include "game/CAIPlayerDoodad.h"
#include "game/DwiHashMap.h"
#include "game/_spritepolyvert.h"
#include "game/CScreen.h"
#include "game/CSprite.h"
#include "game/PopUpMessageHandler.h"
#include "game/CAnimObjectFactory.h"
#include "game/LevelFileContents.h"
#include <string.h>
#include "game/CVolBox.h"
#include "game/CWeaponFactory.h"
#include "game/CHearingVolume.h"
#include "game/CPlane.h"
#include "game/BSGO_Player.h"

inline void BSGO_Basic::Destroy() {}
inline void* BSGO_Basic::GetScriptData() { return 0; }

// ---- player_crouch
extern bool g_bInMultiplayerMode;
void AEMS_SendEvent(void*);
void MakeNoise(class ISceneNode*, int, float, int);
struct PlayerSoundEvent {
    int type;
    int event;
    int handle;
    int unknown0c;
    int unknown10;
    int unknown14;
    int unknown18;
};
class CShellMenu;
class CPlayerObject;
extern CInputManager g_inputMgr;
inline double fabs(double x) { return __fabs(x); }
void CreateDumpObject(const CVector3&, const CQuaternion&, int, int);
// ---- player_begincrouch
class CVolCapsule;
extern CScene g_scene;
inline void SaveWeaponEntry(CPlayerWeaponObject* weapon, int i, int mission, int stage) {
    short offset; short base;
    if (weapon && weapon->m_weapon) {
        base = weapon->m_weapon->m_reserve;
        offset = weapon->m_weapon->m_loaded;
        if (g_Shell.Get_currentMission() != 2 || g_Shell.Get_currentStage() != 2 || g_bInMultiplayerMode || i == 8) {
            g_Shell.SetPlayersFinishedLevelAmmo(mission, stage, (EWeaponTypes)i, base + offset);
            if (i == 8)
                g_Shell.SetPlayersFinishedLevelAmmo(mission, stage, (EWeaponTypes)7, base + offset);
        }
    }
}
// ---- player_fov
extern "C" {
double cos(double);
double atan2(double, double);
}
void SoundSetMasterVolume(int);
static inline float Lerp(float a, float b, float t) {
    return a + t * (b - a);
}
// ---- player_death
/* Inferred: the weapon attachment's value at +648. */
struct WeaponAttachmentView {
    unsigned char unknown000[648];
    float value288;
};
// ---- player_lightvolume
struct BPDLightVolume;
// ---- player_mmg
template <class T> __declspec(weak) T MathFunClamp(T, T, T);
extern const float CONTACT_EPSILON;
struct MGTriggerObjectView {
    TriggerObject_struct* waypoint;
    TriggerObject_struct* mechanic;
    unsigned char unknown08[4];
};
extern MGTriggerObjectView g_pMGTriggerObject[32];
class ISceneNode;
int SearchForClosestMachineGun(ISceneNode*, float);
bool IsMGUsed(TriggerObject_struct*);
void MarkMGAsUsed(TriggerObject_struct*, bool);
class CHierObject;
// ---- player_weapon
class CSprite;
namespace std {

}
inline void CAISplinePath::Expand(float t, CVector3& out) {
    float position = t * m_lastIndex;
    int index = position;
    position -= index;
    m_segments[index].Expand(position, out);
}
inline void CAISplinePath::ExpandDerivative(float t, CVector3& out) {
    float position = t * m_lastIndex;
    int index = position;
    position -= index;
    m_segments[index].ExpandDerivative(position, out);
}
void DebugMsg(const char*, ...);
struct PlayerScriptDataView {
    int unknown0;
    int weaponType;
    CPlayerWeaponObject* weapon;
};
struct WeaponSoundEvent {
    int event;
    int sound;
};
extern "C" double sin(double);
float MathFunRandomReal(float, float);
// ---- player_transform
class CPlayerWeaponObject;
// ---- player_bullet
class CCollision;
class CDrawContext;
class CMatrix;
class CBullet;
class CLight;
struct CAIDoodad;
struct BSObject;
void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void PlayImpactSound(unsigned short, unsigned short, CVector3, bool);
/* inferred: a damage multiplier applied through an inline (a plain 1.0f
   factor would be folded away) */
inline float ScaleDamage(float damage, float scale) { return scale * damage; }
class CThrownBullet : public ISceneNode {
public:
    virtual ~CThrownBullet();
    void Explode();

    unsigned char unknown024[128];
    int m_type;
};
class CBullet : public ISceneNode {
public:
    virtual ~CBullet();
    virtual void vf0e0();
    virtual void vf0e4();
    virtual void vf0e8();
    virtual void vf0ec();
    virtual void vf0f0();
    virtual void vf0f4();
    virtual void vf0f8();
    virtual void vf0fc();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10c();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11c();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12c();
    virtual void vf130();
    virtual float GetDamage();
    virtual int GetDamageType();
    virtual ISceneNode* GetFiredBy();
    virtual CThrownBullet* AsThrown();
    virtual void* AsProjectile();
};
// ---- player_health
long long MathFunRandomI64(long long, long long);
enum EDumpType {};
void EnableDumpCollisionsByType(EDumpType, int, bool);
void MarkDumpObjectForDestruction(void*);
extern "C" int sprintf(char*, const char*, ...);
void appendMessageToPrompt(const char*, int);
void displayPromptBuffer(int);
/* inferred: the user message table (entries of text and type, count +12) */
struct MessageView {
    const char* text;
    unsigned char type;
    unsigned char unknown05[3];
};
struct MessageTableView {
    MessageView* entries;
    unsigned char unknown04[8];
    int count;

    const char* GetText(int i) const { return i < count ? entries[i].text : 0; }
};
extern MessageTableView umTable;
/* inferred: the script data's health (first word) */
struct ScriptDataView {
    int m_health;
};
/* inferred: the script object's trigger (TriggerObject_struct): the player's trigger record */
struct ScriptOwnerView {
    unsigned char unknown00[4];
    MOH_core_Struct* core;
};
class CStaticObject;
void* HitDumpObject(CStaticObject*, int*, int*, EDumpType*, int*);
struct SurfaceView {
    unsigned char unknown00[12];
    short m_type : 11;
};
static inline void Give(CPlayerObject* self, const int& crc, const int& amount, CPlayerWeaponObject* weapon, int health,
                        void* dump) {
    if (weapon)
        self->AddAmmoOrWeapon(crc, amount, dump);
    if (health > 0)
        self->AddHealth(crc, health, dump);
}
static inline void Classify(CPlayerObject* self, ISceneNode* other, const int& crc, int value, int& health,
                            CPlayerWeaponObject*& weapon) {
    switch (value) {
    case 0x598e4105:
    case 0x72441aa1:
        health = 10;
        break;
    case 0x10efeba2:
        health = 25;
        break;
    case (int)0xf7baddb9:
        health = 50;
        break;
    default:
        weapon = self->m_weapons[CPlayerObject::GetWeaponInfoByCRC(value, 0, 0)];
        if (!weapon) {
            DebugMsg("What the heck are we trying to pick up?  crc = 0x%x\n", crc);
            other->SetCollisionId((EClsnId)-1);
        }
        break;
    }
}
static inline void PickUp(CPlayerObject* self, ISceneNode* other) {
    CPlayerWeaponObject* weapon;
    int health;
    void* dump;
    health = 0;
    weapon = 0;
    int amount;
    int crc;
    int extra;
    EDumpType kind;
    dump = HitDumpObject((CStaticObject*)other, &amount, &crc, &kind, &extra);
    Classify(self, other, crc, crc, health, weapon);
    Give(self, crc, amount, weapon, health, dump);
}
// ---- player_commit
class CVolFiber;
struct TriggerObject_struct;
CThrownObject* CreateSpecialThrownObject(TriggerObject_struct*, int, int);
extern ISceneNode* g_pStaticObjectMuzzleFlashPlayer;
/* inferred single-purpose inline (CPlayerObject.h declares it) */
inline void CPlayerObject::EjectCasing() {
    CThrownObject* thrown = CreateSpecialThrownObject(0, 0x9ab689e6, -1);
    if (thrown) {
        // SetCollisionId, SetPosition, BeginUpdate through the base: the original emits those weak copies (decision (n))
        static_cast<IMovingSceneNode*>(thrown)->SetCollisionId((EClsnId)-1);
        CMatrix matrix;
        m_weaponNode->GetTMLocalToWorld(matrix);
        matrix.Multiply(m_handMatrix, matrix);
        float rx = MathFunRandomReal(-0.5f, 0.5f);
        float ry = MathFunRandomReal(-0.5f, 0.5f);
        float rz = MathFunRandomReal(-0.5f, 0.5f);
        CVector3 velocity(0.016683351f * MathFunRandomReal(2.0f, 2.5f), 0.016683351f * MathFunRandomReal(0.0f, 0.5f), 0.016683351f * MathFunRandomReal(1.0f, 2.0f));
        matrix.TransformVector(velocity, velocity);
        static_cast<IMovingSceneNode*>(thrown)->SetPosition(matrix.GetPos());
        thrown->SetVelocity(velocity);
        CMatrix rotation(matrix);
        rotation.RotateX(rx);
        rotation.RotateY(ry);
        rotation.RotateZ(rz);
        thrown->m_orientation.SetFromMatrix(rotation);
        static_cast<IMovingSceneNode*>(thrown)->BeginUpdate(1.0f);
    }
}
// ---- player_updateai
/* inferred: the animated mesh the multiplayer player drives */
class CAnimMeshView {
public:
    virtual void vf08();
};
class CAnimMesh {
public:
    void* m_vtable;
};
/* inferred: a sweep endpoint (value at +8) */
struct SweepEndpoint {
    unsigned char unknown00[8];
    float m_value;
};
class CMeshNode {
public:
    virtual void vf08();
    virtual void vf0c();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1c();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2c();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3c();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4c();
    virtual void vf50();
    virtual void vf54();
    virtual void vf58();
    virtual void vf5c();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6c();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7c();
    virtual void vf80();
    virtual void vf84();
    virtual void vf88();
    virtual void vf8c();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9c();
    virtual void vfa0();
    virtual void vfa4();
    virtual void vfa8();
    virtual void vfac();
    virtual void vfb0();
    virtual void vfb4();
    virtual void vfb8();
    virtual void vfbc();
    virtual void vfc0();
    virtual void vfc4();
    virtual void vfc8();
    virtual void vfcc();
    virtual void vfd0();
    virtual void vfd4();
    virtual void vfd8();
    virtual void vfdc();
    virtual void vfe0();
    virtual void vfe4();
    virtual void SetTMLocalToWorld(const CMatrix&);
    virtual void vfec();
    virtual void vff0();
    virtual void vff4();
    virtual void vff8();
    virtual void vffc();
    virtual void vf100();
    virtual void vf104();
    virtual void SetPosition(CVector3);
};
// ---- player_beginupdate
extern "C" double cos(double);
extern "C" double pow(double, double);
class BSObject;
struct BSGO_Basic;
/* inferred: a mounted gun's script node (position floats, rotation) */
struct MountNodeView {
    unsigned char unknown00[16];
    float m_position[3];
    CQuaternion m_rotation;
};
/* inferred: the weapon node's script object */
struct ScriptNodeView {
    unsigned char unknown00[8];
    struct {
        unsigned char unknown00[4];
        MountNodeView* m_node;
    }* m_data;
};
/* inferred: a hierarchy object's transform at +1520 */
struct CHierObjectView {
    unsigned char unknown000[1520];
    CMatrix m_tm;
};
float MathFunAtan2F(float, float);
float MathFunRandomRealSigned(float, float);
void TriggerActivateMessages(BSGO_Basic*, bool);
void DisplayHint();
/* inferred: the player's script object (its basic object at +12) */
struct PlayerScriptView {
    unsigned char unknown00[12];
    BSGO_Basic* m_basic;
};
/* inferred inline: the zoom type, 3 under the zoom cheat */
inline int CPlayerWeaponObject::GetZoomType() const { return g_cheats.m_zoomCheat ? 3 : m_zoomType; }
// ---- player_sqrtf
namespace std {

inline float sqrtf(float x)
{
    const double _half = .5;
    const double _three = 3.0;
    volatile float y;
    if (x > 0.0f)
    {
        double guess = __frsqrte((double)x);
        guess = _half*guess*(_three - guess*guess*x);
        guess = _half*guess*(_three - guess*guess*x);
        guess = _half*guess*(_three - guess*guess*x);
        y = (float)(x*guess);
        return y;
    }
    return x;
}

}
// ---- player_vec_sub
struct AIDoodadView;
// ---- player_bounds
class IVolume;
/* inferred: storage of an embedded volume object (its class is not known) */
struct EmbeddedVolumeView {
    unsigned char data[80];
};
// ---- player_draw
/* inferred: the current viewport's corners (fractions of the screen) and scale */
struct ViewportView {
    float m_left;
    float m_top;
    float m_right;
    float m_bottom;
    float m_scaleX;
    float m_scaleY;
    unsigned char unknown18[88];
};
extern ViewportView g_viewport;
extern PopUpMessageHandler* g_pPopUpMessageHandler[];
extern int g_bMPEndLevel;
extern int g_NumPlayers;
// ---- player_dtor
extern "C" void MEM_free(void*);
class CAnimObject;
// ---- player_init
class CScreen;
class CCamera;
// ---- player_initmp
/* inferred: the multiplayer weapon set resource read by InitMultiplayer */
struct WeaponSetItem {
    int unknown;
    int value;
};
struct WeaponSetData {
    unsigned char unknown00[12];
    int m_count;
    WeaponSetItem m_enabled[9];
    WeaponSetItem m_ammo[9];
    WeaponSetItem m_crc[9];
    WeaponSetItem m_slot[9];
};
struct WeaponSetResource {
    unsigned char unknown00[8];
    WeaponSetData* m_data;
};
extern int g_levelWeaponSetID;
// ---- player_respawn
struct MPPlayerData;
struct InputManagerView {
    unsigned char unknown0000[9286];
    unsigned char m_rumble[4];
};
void RestartPlayer(int);
/* inferred: three floats set together */
struct Float3 {
    void Set(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }

    float x;
    float y;
    float z;
};
class IMovingSceneNode;
void PlayBulletWhizBys(IMovingSceneNode*, CBullet*);
// player.cpp's first .sbss globals: the level's explosion scales for the player.
float g_fScriptExplosionVelocityScaleOnPlayer;
float g_fScriptExplosionHeightScaleOnPlayer;
// ---- player_setweaponenable
/* inferred: the weapon's enable bit */
struct WeaponView {
    unsigned char unknown0000[12754];
    unsigned char m_flag80 : 1;
    unsigned char m_flag40 : 1;
    unsigned char m_enabled : 1;
    unsigned char m_flags : 5;
};
// ---- player_ctor
// view-only helper (ruling 11): clears the player, then the base's three words
static inline void ResetScriptObject(BSGO_Player& script) {
    script.m_player = 0;
    script.m_object = 0;
    script.m_next = 0;
    script.m_prev = 0;
}
// ---- player
static CVector3 CAMERA_STAND_OFFSET(0.0f, 0.0f, 1.2f);
static CVector3 CAMERA_CROUCH_OFFSET_SP(0.0f, 0.0f, 0.1f);
static CVector3 CAMERA_CROUCH_OFFSET_MP(0.0f, 0.0f, 0.8f);
static CVector3 g_CameraOffset = CAMERA_STAND_OFFSET;
// The file's statics (file-local in the original; owned here, decision (bx)).
static int RESPAWN_FIRE_DELAY = 120;
static float MMG_TURNSPEED = 0.015f;
static float g_MPAnimMeshZOffset = -0.4f;
static unsigned char g_pMGCrossHairMem[100];
static CSprite* g_pMGCrossHair;
static CSprite* g_pBazookaOverlay;
static CScreen* g_pScreen;
static int g_cScreenWidth;
static int g_cScreenHeight;
static ISceneNode* g_pCamera;
template <class T> __declspec(weak) T MathFunClamp(T value, T low, T high) {
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}
template float MathFunClamp<float>(float, float, float);

__declspec(weak) void CPlayerObject::Destroy() {
    delete this;
}

__declspec(weak) CVector3 CPlayerObject::GetWorldLinearVelocity() const {
    return m_velocity;
}

__declspec(weak) CPlayerObject* CPlayerObject::AsPlayerObject() {
    return this;
}

__declspec(weak) const CPlayerObject* CPlayerObject::AsPlayerObject() const {
    return this;
}

__declspec(weak) const CAIDoodad* CPlayerObject::GetAIDoodad() const {
    return &m_doodad;
}

CPlayerObject::CPlayerObject() : m_muzzleFlash(0), m_crossHair(0) {
    m_collisions.reserve(128, 0);
    ResetScriptObject(m_scriptObject);
}

bool CPlayerObject::CanPlayerSwitchWeapon() {
    for (int i = 1; i < 45; i++) {
        int index = m_currentWeapon + i;
        if (index >= 45)
            index -= 45;
        if (m_weapons[index] && m_weapons[index]->IsSelectable())
            return true;
    }
    return false;
}

bool CPlayerObject::SetWeaponEnable(EWeaponTypes type, bool enable) {
    WeaponView* weapon = (WeaponView*)(m_weapons[type]);
    if (weapon) {
        weapon->m_enabled = enable;
        return true;
    }
    return false;
}

void CPlayerObject::Init() {
    m_ui.Init();
    m_mgIndex = -1;
    m_collisionId = (EClsnId)1;
    m_localVolume3 = 0;
    m_worldVolume3 = 0;
    m_soldier = 0;
    m_localCapsule.m_radius = 0.4f;
    m_crouchHeight = 1.1f;
    m_localCapsule.m_line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, m_crouchHeight));
    Reset();
    m_boxA.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
    m_boxA.SetWidth(0.75f);
    m_boxA.SetHeight(1.5f);
    m_boxA.SetDepth(0.6f);
    m_boxA.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
    if (!g_bInMultiplayerMode) {
        LevelFileContentsStruct_* resource;
        for (resource = TLT_FindNextResourceByType((TLTResourceID)19, 0); resource;
             resource = TLT_FindNextResourceByType((TLTResourceID)19, resource)) {
            unsigned long crc = TLT_RESOURCE_DATA(TLTPlayerWeaponResource, resource)->id.value;
            EWeaponTypes type = (EWeaponTypes)GetWeaponInfoByCRC(crc, 0, 0);
            if (!m_weapons[type]) {
                m_weapons[type] = (CPlayerWeaponObject*)g_AnimObjFactory.AllocateObject(crc, (EObjectClass)3);
                m_weapons[type]->Init(type, 0, this);
                m_weapons[type]->m_selectable = 0;
                m_weapons[type]->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, &m_boxA);
                m_weapons[type]->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, &m_boxB);
            }
        }
        int mission;
        int stage;
        if (g_bInMultiplayerMode) {
            mission = g_Shell.m_mp.mission;
            stage = g_Shell.m_mp.stage;
        } else {
            mission = g_Shell.Get_currentMission();
            stage = g_Shell.Get_currentStage();
        }
        if (g_Shell.ShouldIUsePlayersFinishedLevelData(mission, stage)) {
            for (int i = 0; i < 45; i++) {
                if (m_weapons[i]) {
                    int ammo = g_Shell.GetPlayersFinishedLevelAmmo(mission, stage - 1, (EWeaponTypes)i);
                    m_weapons[i]->AddAmo(ammo);
                }
            }
        }
    }
    m_mgWeaponA = g_WeaponFactory.CreateWeapon((EWeaponTypes)27, (ISceneNode*)this, 999);
    m_mgWeaponA->SetInfiniteAmo(true);
    m_mgWeaponB = g_WeaponFactory.CreateWeapon((EWeaponTypes)43, (ISceneNode*)this, 999);
    m_mgWeaponB->SetInfiniteAmo(true);
    m_lastWeapon = g_WeaponFactory.CreateWeapon((EWeaponTypes)39, (ISceneNode*)this, 999);
    m_lastWeapon->SetInfiniteAmo(true);
    LevelFileContentsStruct_* level = TLT_FindNextResourceByType((TLTResourceID)11, 0);
    m_flashScale.Set(TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[0].value, TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[1].value, TLT_RESOURCE_DATA(TLTSettingsResource, level)->playerValues[2].value);
    g_fScriptExplosionVelocityScaleOnPlayer = TLT_RESOURCE_DATA(TLTSettingsResource, level)->explosionVelocityScale.value;
    g_fScriptExplosionHeightScaleOnPlayer = TLT_RESOURCE_DATA(TLTSettingsResource, level)->explosionHeightScale.value;
    m_lastMG = 0;
    m_currentWeapon = -1;
    m_fireDelay = -1.0f;
    m_grenadeHoldTime = -1.0f;
    m_flag394_04 = 0;
    m_flag397_02 = 0;
    m_hearing.Init((IMovingSceneNode*)this, (EClsnId)8, 3.0f, 0.5f, PlayBulletWhizBys);
    g_cScreenWidth = g_pScreen->GetWidth();
    g_cScreenHeight = g_pScreen->GetHeight();
    m_script = 0;
    m_crouched = 0;
    m_jumping = 0;
    m_canCrouch = 1;
    m_motionShaking = 0;
    m_cameraShaking = 0;
    m_onPath = 0;
    m_climbing = 0;
    m_flag395_01 = 0;
    m_fallStartZ = 0.0f;
    m_usingMountedWeapon = 0;
    m_mountingMG = 0;
    m_collided = 1;
    m_flag396_01 = 1;
    m_noExplosionPush = 0;
    m_weaponHidden = 0;
    m_wielding = 0;
    m_fallingDamage = 1;
    m_flag397_10 = 1;
    m_delta = 1.0f;
    m_footstepTimer = 0.0f;
    m_mountedWeapon = 0;
    m_triggerChecks = 1;
    m_superAim = 0;
    m_respawnFireDelay = 0;
    m_speedState = 0;
    m_recoil = 0.0f;
    m_lastPitch = 0.0f;
    m_recoilStep = 0.0f;
    m_value7c0 = 0.0f;
    m_value7c4 = 0;
    m_fov = 35.0f;
    m_zoomFov = 35.0f;
    m_noShells = 0;
    m_fovSpeed = 0.0f;
    m_lastGroundPosition = CVector3(0.0f, 0.0f, 0.0f);
    m_peek = 0.0f;
    m_duck = 0.0f;
    m_value078 = 0.0f;
    m_value07c = 0.0f;
    m_recoilYaw = 0.0f;
    m_recoilPitch = 0.0f;
    m_soundHandle = 1;
    m_landTimer = 0;
    m_peeking = 0;
    LevelFileContentsStruct_* player = TLT_FindNextResourceByType((TLTResourceID)13, 0);
    if (TLT_RESOURCE_DATA(TLTLevelResource, player)->startCrouched.value)
        StartPlayerCrouched();
    if (TLT_RESOURCE_DATA(TLTLevelResource, player)->weaponSpeedScale.value > 0.0f && m_lastWeapon)
        m_lastWeapon->m_weaponSpeedScale = TLT_RESOURCE_DATA(TLTLevelResource, player)->weaponSpeedScale.value;
    m_forceApplied = 0;
    m_fireValue = 0.0f;
    m_dead = 0;
    if (!g_pMGCrossHair) {
        LevelFileContentsStruct_* hud = TLT_FindNextResourceByType((TLTResourceID)11, 0);
        g_pMGCrossHair = new (g_pMGCrossHairMem) CSprite(TLT_RESOURCE_DATA(TLTSettingsResource, hud)->crossHair.value, (CSprite::ESpriteLoadType)1, (ERenderPriority)10);
    }
    m_crossHair = g_pMGCrossHair;
    if (!m_muzzleFlash)
        m_muzzleFlash = new CSprite("data\\bitmaps\\MuzzleFlash.gsh", (CSprite::ESpriteLoadType)1, (ERenderPriority)7);
    m_value760 = -1;
    m_playerIndex = 0;
    m_viewport = 0;
    m_value1298 = 0;
}

void CPlayerObject::Respawn() {
    if (!g_bMPEndLevel) {
        BSObject* script = (BSObject*)(GetScriptObject());
        if (script) {
            MOH_mechanic_Struct* core = (MOH_mechanic_Struct*)script->triggerObject->core; // the player's record
            unsigned int* data = (unsigned int*)script->basic->GetScriptData();
            if (g_bInMultiplayerMode)
                *data = g_Shell.m_mp.handicaps[m_controller];
            else if (core)
                *data = core->health;
            else
                *data = 255;
        }
        m_mgIndex = -1;
        m_collisionId = (EClsnId)1;
        m_localVolume3 = 0;
        m_worldVolume3 = 0;
        m_localCapsule.m_radius = 0.4f;
        m_crouchHeight = 1.1f;
        m_localCapsule.m_line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, m_crouchHeight));
        m_boxA.SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
        m_boxA.SetWidth(0.75f);
        m_boxA.SetHeight(1.5f);
        m_boxA.SetDepth(0.6f);
        m_boxA.SetCenter(CVector3(0.25f, 0.7f, -0.1f));
        m_lastMG = 0;
        m_currentWeapon = -1;
        m_fireDelay = -1.0f;
        m_grenadeHoldTime = -1.0f;
        m_respawnFireDelay = RESPAWN_FIRE_DELAY;
        m_flag394_04 = 0;
        m_flag397_02 = 0;
        m_crouched = 0;
        m_crouchStarted = 0;
        m_canCrouch = 1;
        m_motionShaking = 0;
        m_cameraShaking = 0;
        m_onPath = 0;
        m_climbing = 0;
        m_flag395_01 = 0;
        m_fallStartZ = 0.0f;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        m_collided = 1;
        m_flag396_01 = 1;
        m_noExplosionPush = 0;
        m_weaponHidden = 0;
        m_wielding = 0;
        m_fallingDamage = 1;
        m_flag397_10 = 1;
        m_delta = 1.0f;
        m_footstepTimer = 0.0f;
        m_mountedWeapon = 0;
        m_triggerChecks = 1;
        m_superAim = 0;
        m_speedState = 0;
        m_recoil = 0.0f;
        m_lastPitch = 0.0f;
        m_recoilStep = 0.0f;
        m_value7c0 = 0.0f;
        m_value7c4 = 0;
        m_fov = 35.0f;
        m_zoomFov = 35.0f;
        m_noShells = 0;
        m_fovSpeed = 0.0f;
        m_lastGroundPosition = CVector3(0.0f, 0.0f, 0.0f);
        m_peek = 0.0f;
        m_duck = 0.0f;
        m_value078 = 0.0f;
        m_value07c = 0.0f;
        m_recoilYaw = 0.0f;
        m_recoilPitch = 0.0f;
        m_soundHandle = 1;
        m_landTimer = 0;
        m_peeking = 0;
        m_forceApplied = 0;
        m_fireValue = 0.0f;
        m_dead = 0;
        m_value760 = -1;
        m_pitch = 0.0f;
        g_inputMgr.m_feedbackOff[m_viewport] = 0;
        InitMultiplayer(&g_Shell.m_mp.players[m_controller], true);
        RestartPlayer(m_playerIndex);
    }
}

void CPlayerObject::InitMultiplayer(MPPlayerData* data, bool refill) {
    char sleeve[32];
    strncpy(m_name, data->name, 19);
    char c;
    int j = 19;
    do {
        m_name[j] = 0;
        if (--j < 0)
            break;
        c = m_name[j];
    } while (c == ' ' || c == '\0');
    m_team = data->id;
    if (!m_soldier) {
        unsigned long crc;
        switch (data->character) {
        case 0:
            crc = 0x6400f245;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 1:
            crc = 0x984c0c7c;
            strcpy(sleeve, "GI_SLEEVE_GREEN");
            break;
        case 2:
            crc = 0x93eab2b9;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 3:
            crc = 0x56cfd653;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 4:
            crc = 0x4477eeca;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 5:
            crc = 0x4fbd6e03;
            strcpy(sleeve, "GI_SLEEVE_BLUE");
            break;
        case 6:
            crc = 0x961a11a8;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 7:
            crc = 0xb155881b;
            strcpy(sleeve, "GI_SLEEVE_GREY");
            break;
        case 8:
            crc = 0x1eaf7765;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 9:
            crc = 0xe9fcad04;
            strcpy(sleeve, "GI_SLEEVE_BLACK");
            break;
        case 10:
            crc = 0xafbce1df;
            strcpy(sleeve, "GI_SLEEVE_GREY");
            break;
        case 11:
            crc = 0x3e35bb3e;
            strcpy(sleeve, "GI_SLEEVE_WHITE");
            break;
        case 12:
            crc = 0xd924f993;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        case 13:
            crc = 0xce9664a6;
            strcpy(sleeve, "GI_SLEEVE_BLUE");
            break;
        case 14:
            crc = 0x81b474a3;
            strcpy(sleeve, "GI_SLEEVE_GREEN");
            break;
        case 15:
            crc = 0x9fb1ff81;
            strcpy(sleeve, "GI_SLEEVE_BLUE");
            break;
        case 16:
            crc = 0x8fab68ce;
            strcpy(sleeve, "GI_SLEEVE_GREY");
            break;
        case 17:
            crc = 0x410c8385;
            strcpy(sleeve, "GI_SLEEVE_GREEN");
            break;
        case 18:
            crc = 0x7b8bf438;
            strcpy(sleeve, "GI_SLEEVE_WHITE");
            break;
        case 19:
            crc = 0x6abc144b;
            strcpy(sleeve, "GI_SLEEVE_TAN");
            break;
        default:
            crc = 0x410c8385;
            strcpy(sleeve, "GI_SLEEVE_GREEN");
            break;
        }
        m_soldier = static_cast<CAnimatedPlayer*>(g_AnimObjFactory.AllocateObject(crc, (EObjectClass)4));
        m_soldier->SetScript(m_script);
        m_soldier->m_player = this;
        g_scene.Add(*m_soldier);
    }
    WeaponSetResource* set =
        (WeaponSetResource*)TLT_FindNextResourceByTypeAndVal((TLTResourceID)22, 0, g_levelWeaponSetID, 0);
    int count = set->m_data->m_count;
    for (int i = 0; i < count; i++) {
        unsigned long crc = set->m_data->m_crc[i].value;
        int slot = set->m_data->m_slot[i].value;
        EWeaponTypes type = (EWeaponTypes)GetWeaponInfoByCRC(crc, 0, 0);
        if (!m_weapons[type]) {
            m_weapons[type] = (CPlayerWeaponObject*)g_AnimObjFactory.AllocateObject(crc, (EObjectClass)3);
            m_weapons[type]->Init(type, 0, this);
            m_weapons[type]->m_selectable = 0;
            m_weapons[type]->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, &m_boxA);
            m_weapons[type]->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, &m_boxB);
            m_weapons[type]->SetScript(m_script);
            m_weapons[type]->SetSleeveTexture(sleeve);
            m_soldier->AddWeapon(i, slot);
            m_soldierWeapons[type] = i;
        }
    }
    for (int i = 0; i < count; i++) {
        if (set->m_data->m_enabled[i].value != 0) {
            EWeaponTypes type = (EWeaponTypes)GetWeaponInfoByCRC(set->m_data->m_crc[i].value, 0, 0);
            if (refill)
                m_weapons[type]->m_weapon->Empty();
            m_weapons[type]->AddAmo(set->m_data->m_ammo[i].value);
            m_weapons[type]->m_selectable = 1;
            m_weapons[type]->DoneReloading();
        }
    }
    TriggerScriptEvent(162, 0, false);
    CycleWeapon(1, -1);
}

void CPlayerObject::ReInit() {
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i]) {
            if (m_weapons[i]->m_scopeSprite)
                m_weapons[i]->m_scopeSprite->CSprite::~CSprite();
            if (m_weapons[i]->m_scopeSprite2)
                m_weapons[i]->m_scopeSprite2->CSprite::~CSprite();
            if (m_weapons[i]->m_crosshair)
                m_weapons[i]->m_crosshair->CSprite::~CSprite();
        }
    }
    Init();
}

void CPlayerObject::InitAI() {
    m_doodad.Init(this);
}

void CPlayerObject::CleanUp() {
    m_doodad.CleanUp();
}

void CPlayerObject::InitClass(CScreen* screen, CCamera* camera) {
    g_pScreen = screen;
    g_pCamera = camera;
    g_pBazookaOverlay = 0;
}

CPlayerObject::~CPlayerObject() {
    for (int i = 0; i < 45; i++) {
        CPlayerWeaponObject* weapon = m_weapons[i];
        if (weapon) {
            weapon->Shutdown();
            g_AnimObjFactory.ReleaseObject((CAnimObject*)weapon);
        }
    }
}

void CPlayerObject::Draw(CDrawContext& context) {
    CWeapon* weapon;
    CPlayerWeaponObject* playerWeapon;
    int midX;
    int span;
    bool showCrosshair;
    bool scope;
    int width;
    CSprite* crosshair;
    int height;
    int left;
    int right;
    int top;
    int bottom;
    if (context.m_viewport != m_viewport)
        return;
    if (!g_Pause.bIsGamePaused() && !g_bMPEndLevel)
        g_pPopUpMessageHandler[m_viewport]->PopUpMessageHandler_Loop();
    if (g_bInMultiplayerMode && m_dead) {
        if (!g_bMPEndLevel && !g_Pause.bIsGamePaused())
            m_ui.DrawFragCount(false);
    }
    weapon = CurrentWeapon();
    playerWeapon = CurrentPlayerWeapon();
    scope = false;
    m_noShells = 0;
    if (m_aiming && weapon && playerWeapon && (!weapon->reloading || (unsigned int)weapon->m_reserve == 0)) {
        m_noShells = playerWeapon->GetZoomType() == 3;
        scope = playerWeapon->m_scopeSprite != 0;
    }
    if (!m_noShells || !scope) {
        crosshair = 0;
        if (playerWeapon)
            crosshair = playerWeapon->m_crosshair;
        else if (m_usingMountedWeapon)
            crosshair = 0;
        if (g_bInMultiplayerMode)
            showCrosshair = g_Shell.m_mp.players[m_controller].crosshair != 0;
        else
            showCrosshair = g_Shell.GetCrosshairStatus() != 0;
        if (crosshair && !IsDisabled() && !weapon->reloading && !m_weaponHidden && (m_aiming || showCrosshair)) {
            width = g_pScreen->GetWidth();
            height = g_pScreen->GetHeight();
            int x = (int)((float)width * ((g_viewport.m_left + g_viewport.m_right) / 2.0f));
            int y = (int)((float)height * ((g_viewport.m_top + g_viewport.m_bottom) / 2.0f));
            crosshair->Draw((float)(x - 16), (float)(y - 8), CColor(128, 128, 128, 128));
        }
    }
    if (scope) {
        width = g_pScreen->GetWidth();
        height = g_pScreen->GetHeight();
        left = (int)((float)width * g_viewport.m_left);
        right = (int)((float)width * g_viewport.m_right);
        top = (int)((float)height * g_viewport.m_top);
        bottom = (int)((float)height * g_viewport.m_bottom);
        switch (weapon->m_type) {
        default:
            if (g_NumPlayers == 2) {
                int quarter = (right - left) / 4;
                _spritepolyvert verts[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                verts[0].x = left;
                verts[0].y = top;
                verts[1].x = left + quarter;
                verts[1].y = top;
                verts[2].x = left + quarter;
                verts[2].y = bottom;
                verts[3].x = left;
                verts[3].y = bottom;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = right - quarter;
                verts[1].x = right;
                verts[2].x = right;
                verts[3].x = right - quarter;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = left + quarter;
                verts[1].x = right - quarter;
                verts[2].x = right - quarter;
                verts[3].x = left + quarter;
                verts[1].u = 1.0f;
                verts[2].u = 1.0f;
                verts[2].v = 1.0f;
                verts[3].v = 1.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            } else {
                _spritepolyvert verts[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                verts[0].x = left;
                verts[0].y = top;
                verts[1].x = right;
                verts[1].y = top;
                verts[2].x = right;
                verts[2].y = bottom;
                verts[3].x = left;
                verts[3].y = bottom;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            }
            break;
        case 15:
        case 16:
        case 30: {
            int edge;
            if (g_NumPlayers == 2)
                edge = (int)(33.0f * g_viewport.m_scaleX + (float)((right - left) / 4));
            else
                edge = (int)(66.0f * g_viewport.m_scaleX);
            _spritepolyvert verts[4] = {
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
            };
            verts[0].x = left;
            verts[0].y = top;
            verts[1].x = left + edge;
            verts[1].y = top;
            verts[2].x = left + edge;
            verts[2].y = bottom;
            verts[3].x = left;
            verts[3].y = bottom;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].x = right - edge;
            verts[1].x = right;
            verts[2].x = right;
            verts[3].x = right - edge;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            span = right - left;
            midX = left + (span >> 1);
            int midY = top + ((bottom - top) >> 1);
            verts[0].x = left + edge;
            verts[1].x = midX;
            verts[2].x = midX;
            verts[2].y = midY;
            verts[3].x = left + edge;
            verts[3].y = midY;
            verts[1].u = 1.0f;
            verts[2].u = 1.0f;
            verts[2].v = 1.0f;
            verts[3].v = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].y = midY;
            verts[1].y = midY;
            verts[2].y = bottom;
            verts[3].y = bottom;
            verts[0].u = 1.0f;
            verts[1].u = 1.0f;
            verts[1].v = 1.0f;
            verts[2].u = 0.0f;
            verts[3].v = 0.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].x = midX;
            verts[1].x = right - edge;
            verts[2].x = right - edge;
            verts[3].x = midX;
            verts[0].v = 1.0f;
            verts[1].v = 0.0f;
            verts[2].v = 0.0f;
            verts[3].v = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            verts[0].y = top;
            verts[1].y = top;
            verts[2].y = midY;
            verts[3].y = midY;
            verts[1].u = 0.0f;
            verts[0].v = 0.0f;
            verts[1].u = 0.0f;
            verts[2].v = 1.0f;
            verts[3].u = 1.0f;
            playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            if (weapon->m_type == 15) {
                verts[1].x = midX + 1;
                verts[2].x = midX + 1;
                verts[2].y = bottom;
                verts[3].y = bottom;
                verts[0].u = 0.0f;
                verts[0].v = 0.0f;
                verts[2].v = 0.0f;
                verts[3].u = 0.0f;
                verts[3].v = 0.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[0].x = left;
                verts[0].y = midY;
                verts[1].x = right;
                verts[1].y = midY;
                verts[2].x = right;
                verts[2].y = midY + 1;
                verts[3].x = left;
                verts[3].y = midY + 1;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            } else if (weapon->m_type == 30) {
                int insetLeft;
                int insetRight;
                if (g_NumPlayers == 2) {
                    insetLeft = (int)(54.0f * g_viewport.m_scaleX + (float)(span / 4));
                    insetRight = (int)(54.0f * g_viewport.m_scaleX + (float)(span / 4));
                } else {
                    insetLeft = (int)(108.0f * g_viewport.m_scaleX);
                    insetRight = (int)(108.0f * g_viewport.m_scaleX);
                }
                int insetTop = (int)(82.0f * g_viewport.m_scaleY);
                _spritepolyvert reticle[4] = {
                    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0x80808080 },
                };
                int insetBottom = (int)(68.0f * g_viewport.m_scaleY);
                reticle[0].x = left + insetLeft;
                reticle[0].y = top + insetTop;
                reticle[1].x = right - insetRight;
                reticle[1].y = top + insetTop;
                reticle[2].x = right - insetRight;
                reticle[2].y = bottom - insetBottom;
                reticle[3].x = left + insetLeft;
                reticle[3].y = bottom - insetBottom;
                playerWeapon->m_scopeSprite2->DrawPoly(reticle, 4, (CSprite::EPolyPrimType)5);
            } else {
                verts[0].y = bottom;
                verts[1].x = midX - 1;
                verts[1].y = bottom;
                verts[2].x = midX - 1;
                verts[0].u = 0.0f;
                verts[0].v = 0.0f;
                verts[2].v = 0.0f;
                verts[3].u = 0.0f;
                verts[3].v = 0.0f;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
                verts[1].x = midX + 1;
                verts[2].x = midX + 1;
                playerWeapon->m_scopeSprite->DrawPoly(verts, 4, (CSprite::EPolyPrimType)5);
            }
            break;
        }
        }
    }
    if (m_usingMountedWeapon) {
        if (m_mountedWeapon != m_lastWeapon && m_mountedWeapon->GetMuzzleFlashStatus() && !g_cheats.m_noMuzzleFlash && g_pStaticObjectMuzzleFlashPlayer)
            g_pStaticObjectMuzzleFlashPlayer->Draw(context);
    }
}

IVolume* CPlayerObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_localVolume3;
    case 0:
    case 1:
    case 2:
        return (IVolume*)&m_localCapsule;
    case 4:
        return 0;
    }
    return 0;
}

IVolume* CPlayerObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return m_worldVolume3;
    case 0:
    case 1:
    case 2:
        return (IVolume*)&m_worldCapsule;
    case 4:
        return 0;
    }
    return 0;
}

void CPlayerObject::SetPlayersMountedMGPositions(CMatrix* matrix) {
    m_tm = *matrix;
    m_tm.Multiply(m_mountMatrix, m_tm);
    CMatrix world;
    world.Multiply(m_cameraTM, m_tm);
    m_camera.SetTMLocalToWorld(world);
    m_camera.AttemptUpdate(1.0f);
    CMatrix gun(*matrix);
    gun.Multiply(m_flashMatrix, gun);
    m_mountedWeapon->m_direction = gun.GetFront();
    m_mountedWeapon->m_weaponPosition = gun.GetPos();
}

void CPlayerObject::StartPlayerCrouched() {
    m_crouched = 1;
    m_crouchStarted = 0;
    m_crouchHeight = g_bInMultiplayerMode ? 0.7f : 0.0f;
    m_localCapsule.m_line = CLine3(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, m_crouchHeight));
    m_worldCapsule.TransformedCopy(m_localCapsule, m_tm);
}

void CPlayerObject::BeginUpdate(float dt) {
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i])
            m_weapons[i]->m_lightVolumes.Update(dt);
    }
    bool onGround = false;
    float pitchRate = 0.0f;
    float yawRate = 0.0f;
    if (!m_climbing) {
        IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 position(m_tm.pos);
        float radius = m_localCapsule.m_radius;
        float z = position.d.v[2];
        CLine3 line(position, CVector3(position.d.v[0], position.d.v[1], z - radius - 0.05f));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        bool ground = false;
        if (result != 1 || m_onFloor)
            ground = true;
        onGround = ground;
    }
    if (g_inputMgr.GetValue(m_controller, 22)) {
        if (m_usingMountedWeapon)
            m_mgPitch = 0.0f;
        else if (m_flag396_01)
            m_pitch = 0.0f;
    }
    bool jump = (bool)g_inputMgr.GetValue(m_controller, 11);
    if (jump && m_onFloor && !m_jumping) {
        BSObjectTriggerEvent(m_script, 276, 0, 0, false);
        m_jumping = true;
    }
    if (g_cheats.m_slowmoOnJump) {
        if (g_cheats.m_slowmo > 0.0f)
            g_cheats.m_slowmo -= dt;
        if (jump)
            g_cheats.m_slowmo = 45.0f;
        else if (g_cheats.m_slowmo <= 0.0f)
            g_cheats.m_slowmo = 0.0f;
    }
    if (fabs(m_fovSpeed) > 0.0) {
        m_fov = 0.016683351f * (m_fovSpeed * dt) + m_fov;
        if (m_fovSpeed > 0.0f) {
            if (m_fov >= m_targetFov) {
                m_fovSpeed = 0.0f;
                m_fov = m_targetFov;
            }
        } else if (m_fov <= m_targetFov) {
            m_fovSpeed = 0.0f;
            m_fov = m_targetFov;
        }
    }
    if (g_bInMultiplayerMode && m_respawnFireDelay > 0)
        m_respawnFireDelay -= (int)dt;
    CWeapon* weapon = GetCurrentWeapon();
    if (weapon && weapon->reloading && (unsigned int)weapon->m_reserve != 0)
        m_noShells = 0;
    g_inputMgr.m_zooming[m_controller] = m_noShells;
    if (m_noShells) {
        float zoom = (float)g_inputMgr.GetValue(m_controller, 143);
        zoom -= (float)g_inputMgr.GetValue(m_controller, 142);
        if (fabs(zoom) > 0.0) {
            m_zoomFov = 59.94f * (0.01f * zoom * dt) + m_zoomFov;
            m_zoomFov = MathFunClamp<float>(m_zoomFov, 5.0f, 35.0f);
        }
        TransitionFOV(m_zoomFov, 140.0f);
    } else if (weapon && weapon->reloading) {
        TransitionFOV(35.0f, 140.0f);
    } else if (m_aiming) {
        CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
        if (playerWeapon && playerWeapon->GetZoomType() == 2)
            TransitionFOV(playerWeapon->m_zoomFov, 140.0f);
        else
            TransitionFOV(35.0f, 140.0f);
    } else {
        TransitionFOV(35.0f, 140.0f);
    }
    m_flag394_04 = m_aiming;
    int crouch = g_inputMgr.GetValue(m_controller, 16);
    if (GetCurrentPlayerWeapon() && GetCurrentPlayerWeapon()->GetZoomType() && !m_wielding)
        m_aiming = crouch > 0;
    else
        m_aiming = 0;
    if (!m_aiming)
        m_peeking = 0;
    if (m_usingMountedWeapon || m_mountingMG || !m_flag396_01)
        m_aiming = 0;
    if (!m_flag394_04 && m_aiming) {
        m_lastGroundPosition = m_tm.GetPos();
        m_value078 = 0.0f;
        m_value07c = 0.0f;
    }
    if (m_crouched && !m_canCrouch) {
        BeginStand();
    } else {
        bool crouch = (bool)g_inputMgr.GetValue(m_controller, 12);
        if (crouch && m_flag396_01 && onGround) {
            if (m_crouched)
                BeginStand();
            else
                BeginCrouch();
        }
    }
    if (!m_crouchStarted && m_flag396_01) {
        if (m_crouched) {
            float peek = 0.0f;
            if (!g_bInMultiplayerMode) {
                if (m_aiming && g_Shell.Get_currentControllerSetting() != 2) {
                    peek = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
                    if (peek < 0.01f)
                        peek = 0.0f;
                }
            } else if (m_aiming && g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2) {
                peek = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
                if (peek < 0.01f)
                    peek = 0.0f;
            }
            PeekUp(peek);
        } else if (m_canCrouch) {
            float duck = 0.0f;
            if (!g_bInMultiplayerMode) {
                if (m_aiming && g_Shell.Get_currentControllerSetting() != 2 && onGround) {
                    duck = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 7);
                    if (duck < 0.01f)
                        duck = 0.0f;
                }
            } else if (m_aiming && g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2 && onGround) {
                duck = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 7);
                if (duck < 0.01f)
                    duck = 0.0f;
            }
            DuckDown(duck);
        }
        if (g_bInMultiplayerMode) {
            if (m_heightSpeed > 0.026666669f)
                m_heightSpeed = 0.026666669f;
            else if (m_heightSpeed < -0.026666669f)
                m_heightSpeed = -0.026666669f;
        } else {
            if (m_heightSpeed > 0.073333338f)
                m_heightSpeed = 0.073333338f;
            else if (m_heightSpeed < -0.073333338f)
                m_heightSpeed = -0.073333338f;
        }
        m_heightSpeed = m_heightSpeed / dt;
    }
    g_CameraOffset.d.v[2] = 0.1f + m_localCapsule.m_line.GetEnd().d.v[2];
    if (m_aiming) {
        if (m_flag396_01) {
            if (g_bInMultiplayerMode) {
                float invert = g_Shell.m_mp.players[m_controller].invertLook ? -1.0f : 1.0f;
                if (g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) == 2)
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 138));
                else
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            } else {
                float invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
                if (g_Shell.Get_currentControllerSetting() == 2)
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 138));
                else
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            }
            yawRate = 0.00035156251f * (float)-g_inputMgr.GetValue(m_controller, 9);
            CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
            if (playerWeapon) {
                float scale = 1.0f;
                if (m_noShells)
                    scale = 0.26000002f * ((m_fov - 5.0f) / 30.0f) + 0.04f;
                else if (playerWeapon->GetZoomType() == 2)
                    scale = playerWeapon->m_zoomTurnScale;
                if (m_superAim)
                    scale *= 2.0f;
                pitchRate *= scale;
                yawRate *= scale;
            }
        } else {
            pitchRate = 0.0f;
            yawRate = 0.0f;
        }
        if (!m_flag395_02) {
            m_localVelocity.d.v[0] = 0.0f;
            m_localVelocity.d.v[1] = 0.0f;
            if (!m_noExplosionPush)
                PeekLeftRight();
        } else {
            m_lastGroundPosition = m_tm.GetPos();
        }
        if (m_onFloor) {
            m_flag395_02 = 0;
            m_localVelocity.d.v[2] = 0.0f;
        }
        jump = false;
    } else if (m_mountingMG) {
        CVector3 target;
        m_weaponNode->GetPosition(target);
        CMatrix matrix;
        m_weaponNode->GetTMLocalToWorld(matrix);
        matrix.Multiply(m_mountMatrix, matrix);
        CVector3 front;
        CVector3 direction;
        front = matrix.GetFront();
        direction = m_tm.GetPos();
        direction.Sub(target, direction);
        direction.d.v[2] = 0.0f;
        direction.Normalize();
        float dot = direction.d.v[0] * front.d.v[0] + direction.d.v[1] * front.d.v[1] + direction.d.v[2] * front.d.v[2];
        if (dot < (float)cos(m_mgYawLimit) && m_mgYawLimit < 3.1415927f) {
            BSObjectTriggerEvent(m_script, 168, 0, 0, true);
        } else {
            m_usingMountedWeapon = 1;
            m_mountingMG = 0;
            if (m_currentWeapon >= 0)
                m_weapons[m_currentWeapon]->m_drawEnabled = 0;
            m_mgYaw = 0.0f;
            m_mgPitch = 0.0f;
            m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
            m_pitch = 0.0f;
            m_tm = matrix;
            g_CameraOffset.d.v[2] = g_CameraOffset.d.v[1] = g_CameraOffset.d.v[0] = 0.0f;
        }
    } else if (m_usingMountedWeapon) {
        if (m_mgIsHier) {
            CHierObjectView* mg = (CHierObjectView*)m_weaponNode->AsHierObject();
            CMatrix matrix;
            CMatrix view;
            m_mgObject->DoBeginUpdate(dt, true);
            matrix = mg->m_tm;
            view = matrix;
            CVector3 front(view.front);
            float oldAngle = MathFunAtan2F(m_mgDirection.d.v[0], m_mgDirection.d.v[1]);
            float newAngle = MathFunAtan2F(front.d.v[0], front.d.v[1]);
            m_mgDirection = front;
            m_mgYaw -= newAngle - oldAngle;
            if (m_mgYaw > 3.1415927f)
                m_mgYaw -= 6.2831855f;
            if (m_mgYaw < -3.1415927f)
                m_mgYaw += 6.2831855f;
        }
        float turnSpeed = m_mountedWeapon == m_lastWeapon ? 0.045f : MMG_TURNSPEED;
        float invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
        if (g_Shell.Get_currentControllerSetting() == 2)
            pitchRate = m_turnScale * ((0.0078125f * turnSpeed) * (invert * (float)g_inputMgr.GetValue(m_controller, 138)));
        else
            pitchRate = m_turnScale * ((0.0078125f * turnSpeed) * (invert * (float)g_inputMgr.GetValue(m_controller, 10)));
        yawRate = m_turnScale * ((0.0078125f * turnSpeed) * (float)-g_inputMgr.GetValue(m_controller, 9));
        if (m_mountedWeapon == m_lastWeapon) {
            if (pitchRate == 0.0f && yawRate == 0.0f) {
                if (m_flag397_02) {
                    BSObjectTriggerEvent(m_script, 23, 0, 0, true);
                    m_flag397_02 = 0;
                }
            } else if (!m_flag397_02) {
                BSObjectTriggerEvent(m_script, 22, 0, 0, true);
                m_flag397_02 = 1;
            }
        }
        ShakeCamera(pitchRate, yawRate, dt);
        m_mgYaw = yawRate * dt + m_mgYaw;
        m_mgPitch = pitchRate * dt + m_mgPitch;
        if (m_mgYawLimit < 3.1415927f) {
            m_mgYaw = m_mgYaw >= m_mgYawLimit ? m_mgYawLimit : m_mgYaw;
            m_mgYaw = m_mgYaw <= -m_mgYawLimit ? -m_mgYawLimit : m_mgYaw;
        }
        m_mgPitch = m_mgPitch >= m_mgPitchLimit ? m_mgPitchLimit : m_mgPitch;
        m_mgPitch = m_mgPitch <= -m_mgPitchLimit ? -m_mgPitchLimit : m_mgPitch;
        if (m_mgYaw > 6.2831855f)
            m_mgYaw -= 6.2831855f;
        else if (m_mgYaw < -6.2831855f)
            m_mgYaw += 6.2831855f;
        CMatrix mount;
        if (!m_mgIsHier) {
            ScriptNodeView* script = (ScriptNodeView*)m_weaponNode->GetScriptObject();
            MountNodeView* node = script->m_data->m_node;
            node->m_rotation.GetMatrix(mount);
            mount.RotateZ(-m_mgYaw);
            CMatrix axis(mount);
            axis.Multiply(m_mountMatrix, axis);
            mount.Rotate(axis.right, -m_mgPitch);
            CVector3 position;
            position.d.v[0] = node->m_position[0];
            position.d.v[1] = node->m_position[1];
            position.d.v[2] = node->m_position[2];
            mount.SetPos(position);
            m_weaponNode->SetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        } else {
            CHierObject* mg = m_weaponNode->AsHierObject();
            mount.Ident();
            mount.RotateZ(-m_mgYaw);
            CMatrix axis(mount);
            axis.Multiply(m_mountMatrix, axis);
            mount.Rotate(axis.right, -m_mgPitch);
            CQuaternion rotation;
            rotation.SetFromMatrix(mount);
            mg->SetRotation(rotation);
            mg->DoBeginUpdate(dt, false);
            m_weaponNode->GetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        }
        m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        g_CameraOffset.d.v[2] = g_CameraOffset.d.v[1] = g_CameraOffset.d.v[0] = 0.0f;
        if (m_mountedWeapon != m_lastWeapon) {
            float angle = MathFunRandomReal(0.0f, 6.2831855f);
            if (g_pStaticObjectMuzzleFlashPlayer) {
                CMatrix flash;
                CMatrix weaponMatrix;
                flash.BuildScale(m_flashScale);
                flash.RotateY(angle);
                flash.Multiply(flash, m_flashMatrix);
                m_weaponNode->GetTMLocalToWorld(weaponMatrix);
                flash.Multiply(flash, weaponMatrix);
                static_cast<IMovingSceneNode*>(g_pStaticObjectMuzzleFlashPlayer)->SetTMLocalToWorld(flash);
            }
        }
    } else {
        m_peek = 0.0f;
        m_duck = 0.0f;
        if (onGround)
            m_flag395_02 = 0;
        if (!m_noExplosionPush) {
            float strafe = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 8);
            float forward = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
            if (m_climbing) {
                m_localVelocity.d.v[0] = 0.1f * (0.09175843f * strafe);
                m_localVelocity.d.v[1] *= 0.5f;
                m_localVelocity.d.v[2] = m_pitch < 0.0f ? forward : -forward;
                m_localVelocity.d.v[2] *= m_localVelocity.d.v[2] > 0.0f ? 0.04170838f : 0.025025027f;
            } else if (!m_flag395_02) {
                if (onGround) {
                    m_localVelocity.d.v[0] = 0.09175843f * strafe;
                    m_localVelocity.d.v[1] = forward;
                    if (g_bInMultiplayerMode)
                        m_localVelocity.d.v[1] *= 0.09175843f;
                    else
                        m_localVelocity.d.v[1] *= m_localVelocity.d.v[1] > 0.0f ? 0.09175843f : 0.066733405f;
                    m_fallScale = 1.0f;
                } else {
                    m_localVelocity.d.v[0] = 0.09175843f * (0.1f * strafe) + m_localVelocity.d.v[0];
                    m_localVelocity.d.v[1] = 0.09175843f * (0.1f * forward) + m_localVelocity.d.v[1];
                    float lengthSq = m_localVelocity.d.v[0] * m_localVelocity.d.v[0] + m_localVelocity.d.v[1] * m_localVelocity.d.v[1];
                    if (lengthSq > 0.0084196096f) {
                        float scale = 0.09175843f / std::sqrtf(lengthSq);
                        m_localVelocity.d.v[0] *= scale;
                        m_localVelocity.d.v[1] *= scale;
                    }
                }
                if (m_onFloor)
                    m_localVelocity.d.v[2] = 0.0f;
                if (m_onGround) {
                    if (m_fallScale > 0.01f)
                        m_fallScale *= (float)pow(0.99f, dt);
                    if (m_fallScale < 0.01f)
                        m_fallScale = 0.01f;
                    m_localVelocity.d.v[0] *= m_fallScale;
                    m_localVelocity.d.v[1] *= m_fallScale;
                }
            }
        } else {
            m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        }
        if (jump && m_climbing)
            m_climbing = 0;
        if (m_crouched && onGround) {
            m_localVelocity.d.v[0] *= 0.25f;
            m_localVelocity.d.v[1] *= 0.25f;
        }
        if (m_flag396_01) {
            float invert;
            if (g_bInMultiplayerMode)
                invert = g_Shell.m_mp.players[m_controller].invertLook ? -1.0f : 1.0f;
            else
                invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
            pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            yawRate = 0.00035156251f * (float)-g_inputMgr.GetValue(m_controller, 9);
        } else {
            pitchRate = 0.0f;
            yawRate = 0.0f;
        }
    }
    if (!m_noExplosionPush && !m_onFloor && !m_mountingMG && !m_usingMountedWeapon && !m_climbing) {
        if (m_collided)
            m_localVelocity.d.v[2] = -0.005455351f * dt + m_localVelocity.d.v[2];
        if (!m_flag395_01 && m_localVelocity.d.v[2] <= 0.0f) {
            m_fallStartZ = m_tm.GetPos().d.v[2];
            m_flag395_01 = 1;
        }
    }
    float fall = 0.0f;
    if (m_flag395_01 && (onGround || m_onGround)) {
        m_flag395_01 = 0;
        fall = m_fallStartZ - m_tm.GetPos().d.v[2];
        if (fall > 4.0f) {
            if (g_cheats.m_invincible) {
                TriggerScriptEvent(232, 0, false);
            } else if (m_fallingDamage) {
                m_ui.AddHitDirection(1);
                m_ui.AddHitDirection(3);
                m_ui.AddHitDirection(4);
                m_ui.AddHitDirection(2);
                g_inputMgr.SetFeedback(m_controller, 12, 0, 1.0f, 0.1f);
                TriggerScriptEvent(232, (void*)((int)(fall - 4.0f) * 5), false);
            }
        }
    }
    if (m_forceApplied && !m_noExplosionPush) {
        m_forceApplied = 0;
        m_flag395_02 = 1;
        CMatrix inverse;
        inverse.FastInverse(m_tm);
        CVector3 force;
        inverse.TransformVector(force, m_force);
        m_localVelocity.Add(force);
        if (m_localVelocity.d.v[2] < 0.0f)
            m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], -0.21f, 0.0f);
        else
            m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], 0.0f, 0.21f);
    }
    if (onGround && jump && !m_noExplosionPush && !m_crouched && !m_crouchStarted) {
        m_localVelocity.d.v[2] += 0.09175843f;
        if (m_flag395_02) {
            if (m_localVelocity.d.v[2] < 0.0f)
                m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], -0.21f, 0.0f);
            else
                m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], 0.0f, 0.21f);
        }
    } else {
        jump = false;
    }
    if (m_crouchStarted && !m_noExplosionPush && m_heightSpeed > 0.0f) {
        m_localVelocity.d.v[1] = 0.0f;
        m_localVelocity.d.v[0] = 0.0f;
    }
    m_tm.TransformVector(m_velocity, m_localVelocity);
    if (m_deathTime > 0.0f || m_dead) {
        m_velocity.d.v[0] = 0.0f;
        m_velocity.d.v[1] = 0.0f;
        m_localVelocity.d.v[0] = 0.0f;
        m_localVelocity.d.v[1] = 0.0f;
        if (m_deathTime > 0.0f)
            UpdateDeathSequence(dt);
    }
    if (!m_usingMountedWeapon) {
        ShakeCamera(pitchRate, yawRate, dt);
        m_pitch = pitchRate * dt + m_pitch;
        m_yaw = yawRate * dt + m_yaw;
        if (m_yaw > (double)6.2831855f)
            m_yaw -= (double)6.2831855f;
        else if (m_yaw < -(double)6.2831855f)
            m_yaw += (double)6.2831855f;
        if (m_recoil < 0.0f) {
            if (m_pitch > m_lastPitch)
                m_recoil += m_pitch - m_lastPitch;
            float step;
            if (m_recoil < 0.0f) {
                CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
                step = 0.003f * playerWeapon->m_recoilRecovery * dt;
                if (-step < m_recoil) {
                    step = -m_recoil;
                    m_recoil = 0.0f;
                } else {
                    m_recoil += step;
                }
            } else {
                step = 0.0f;
                m_recoil = 0.0f;
            }
            m_pitch += step;
        }
        m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
        float pitch = m_pitch;
        float recoil = MathFunClamp<float>(m_recoilPitch * dt, 0.0f, m_recoilPitch);
        m_pitch -= recoil;
        if (fabs(m_recoilYaw) > 0.0) {
            m_yaw += MathFunRandomRealSigned(-m_recoilYaw / 2.0f, m_recoilYaw / 2.0f);
            m_recoilYaw = 0.0f;
        }
        m_recoilStep = -recoil;
        m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
        if (fabs(m_recoilPitch) < 0.001f)
            m_recoilPitch = 0.0f;
        m_recoil += m_pitch - pitch;
        m_lastPitch = m_pitch;
        m_recoilPitch -= recoil;
        if (m_recoilPitch < 0.0f)
            m_recoilPitch = 0.0f;
    }
    UpdateMovePath(dt);
    if (!m_noExplosionPush || m_flag396_01) {
        m_cameraTM.BuildRotX(-m_pitch);
        m_cameraTM.Translate(g_CameraOffset);
    } else {
        m_cameraTM.BuildTrans(g_CameraOffset);
    }
    CVector3 cameraPosition;
    g_pCamera->GetPosition(cameraPosition);
    m_camera.GetForward(m_cameraForward);
    float fire = (float)g_inputMgr.GetValue(m_controller, 14);
    if (m_grenadeHoldTime >= 0.0f && !m_weaponHidden) {
        m_grenadeHoldTime += dt;
        if (m_grenadeHoldTime > 120.0)
            m_grenadeHoldTime = 120.0f;
    }
    bool fired = false;
    if (!IsDisabled()) {
        if (m_fireDelay >= 0.0 && !m_weaponHidden) {
            if (m_fireDelay < dt) {
                FireMyWeapon(0.0f);
                BSObjectTriggerEvent(m_script, 160, 0, 0, true);
                fired = true;
                m_fireDelay = -1.0f;
            } else {
                m_fireDelay -= dt;
            }
        }
        if (!fired && !m_weaponHidden && (m_currentWeapon >= 0 || m_usingMountedWeapon)) {
            if (fire) {
                if (m_respawnFireDelay <= 0) {
                    BSObjectTriggerEvent(m_script, 16, *(void**)&fire, 0, true);
                    m_fireValue = fire;
                    if (m_usingMountedWeapon && m_mountedWeapon != m_lastWeapon) {
                        static float osc = 0.0f;
                        static float osc_add = 1.0f;
                        static float max_osc = 1.0f;
                        static float osc_dist = 0.006f;
                        CMatrix matrix;
                        CVector3 offset;
                        if (!m_mgIsHier) {
                            m_weaponNode->GetTMLocalToWorld(matrix);
                            offset.Scale(matrix.GetFront(), osc_dist * osc);
                            offset.Add(matrix.GetPos());
                            matrix.SetPos(offset);
                            m_weaponNode->SetTMLocalToWorld(matrix);
                        } else {
                            osc_dist = 0.02f;
                            offset.Scale(m_mountMatrix.GetFront(), osc_dist * osc);
                            offset.Add(m_mountMatrix.GetPos());
                            m_mountMatrix.SetPos(offset);
                        }
                        osc = osc_add * dt + osc;
                        if (osc >= max_osc || osc <= -max_osc) {
                            osc = osc_add * max_osc;
                            osc_add = -osc_add;
                        }
                    }
                }
            } else if (!fire && m_fireValue) {
                BSObjectTriggerEvent(m_script, 148, *(void**)&fire, 0, true);
                if (m_usingMountedWeapon)
                    m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                else
                    m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
            } else {
                if (m_usingMountedWeapon)
                    m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                else
                    m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
            }
        }
        if (!m_weaponHidden) {
            if (g_inputMgr.GetValue(m_controller, 21))
                BSObjectTriggerEvent(m_script, 20, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 15))
                BSObjectTriggerEvent(m_script, 17, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 19))
                BSObjectTriggerEvent(m_script, 18, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 20))
                BSObjectTriggerEvent(m_script, 19, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 13)) {
                if (!g_bInMultiplayerMode) {
                    if (m_triggerChecks && m_grenadeHoldTime < 0.0f && m_fireDelay < 0.0f)
                        TriggerActivateMessages(((PlayerScriptView*)m_script)->m_basic, false);
                } else if (g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2) {
                    BSObjectTriggerEvent(m_script, 18, 0, 0, false);
                }
            }
        }
        float speed = m_velocity.Length();
        if (speed > 0.07340675f) {
            if (m_speedState != 2) {
                BSObjectTriggerEvent(m_script, 130, (void*)2, 0, false);
                m_speedState = 2;
            }
        } else if (speed > 0.0091758426f) {
            if (m_speedState != 1) {
                BSObjectTriggerEvent(m_script, 130, (void*)1, 0, false);
                m_speedState = 1;
            }
        } else if (m_speedState != 0) {
            BSObjectTriggerEvent(m_script, 130, 0, 0, false);
            m_speedState = 0;
        }
    }
    m_position = m_tm.GetPos();
    m_crouchHeight = m_localCapsule.m_line.GetEnd().d.v[2];
    m_doodad.PreUpdate();
    PlaySounds(onGround, jump, fall, dt);
    if (g_inputMgr.GetValue(m_controller, 126) && !g_bInMultiplayerMode)
        DisplayHint();
}

void CPlayerObject::UpdateAI(float delta) {
    m_doodad.Update(delta);
}

void CPlayerObject::AttemptUpdate(float delta) {
    if (g_bInMultiplayerMode) {
        if (m_dead) {
            CVector3 position = m_tm.GetPos();
            position.d.v[2] += g_MPAnimMeshZOffset;
            m_soldier->SetPosition(position);
        } else {
            CMatrix tm(m_tm);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
            m_soldier->SetTMLocalToWorld(tm);
        }
    }
    m_delta = delta;
    CVector3 move(delta * m_velocity.d.v[0], delta * m_velocity.d.v[1], delta * m_velocity.d.v[2]);
    if (!m_usingMountedWeapon && !m_noExplosionPush) {
        m_tm.BuildRotZ(m_yaw);
        m_tm.SetPos(m_position);
        m_tm.Translate(move);
    }
    float height = m_heightSpeed * delta + m_crouchHeight;
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    if (height > 1.1f) {
        m_crouchStarted = 0;
        height = 1.1f;
    } else if (height < low) {
        m_crouchStarted = 0;
        height = low;
    }
    CVector3 start;
    start.d.v[0] = start.d.v[1] = start.d.v[2] = 0.0f;
    CVector3 end(0.0f, 0.0f, height);
    m_localCapsule.m_line = CLine3(start, end);
    // through IVolume&: the original emitted IVolume's weak TransformedCopy here (decision (n))
    ((IVolume&)m_worldCapsule).TransformedCopy(m_localCapsule, m_tm);
    CVector3 low3;
    CVector3 high3;
    m_worldCapsule.GetExtents(low3, high3);
    ((SweepEndpoint*)m_extentMinX)->m_value = low3.d.v[0] - CONTACT_EPSILON;
    ((SweepEndpoint*)m_extentMinY)->m_value = low3.d.v[1] - CONTACT_EPSILON;
    ((SweepEndpoint*)m_extentMaxX)->m_value = CONTACT_EPSILON + high3.d.v[0];
    ((SweepEndpoint*)m_extentMaxY)->m_value = CONTACT_EPSILON + high3.d.v[1];
    m_onFloor = 0;
    m_onGround = 0;
    m_landed = 0;
    if (!m_usingMountedWeapon)
        m_collisions.clear();
    m_highestContact = 0.0f;
}

void CPlayerObject::CommitUpdate() {
    if (g_bInMultiplayerMode) {
        if (m_dead) {
            CVector3 position = m_tm.GetPos();
            position.d.v[2] += g_MPAnimMeshZOffset;
            m_soldier->SetPosition(position);
        } else {
            CMatrix tm(m_tm);
            tm.Translate(CVector3(0.0f, 0.0f, g_MPAnimMeshZOffset));
            m_soldier->SetTMLocalToWorld(tm);
        }
        CVector3 direction = m_tm.GetPos();
        direction.d.v[0] -= m_position.d.v[0];
        direction.d.v[1] -= m_position.d.v[1];
        direction.d.v[2] -= m_position.d.v[2];
        direction.d.v[2] = 0.0f;
        float speed = direction.Normalize();
        long type = 0;
        if (speed > 1.1920929e-07f) {
            CVector3 front = m_tm.GetFront();
            front.Normalize();
            float dot = front.d.v[0] * direction.d.v[0] + front.d.v[1] * direction.d.v[1] + front.d.v[2] * direction.d.v[2];
            if (dot < -0.7071f) {
                type = 3;
            } else if (dot < 0.7071f) {
                front.d.v[2] = 0.0f;
                direction.d.v[2] = 0.0f;
                front.d.v[0] = front.d.v[1] * direction.d.v[2] - front.d.v[2] * direction.d.v[1];
                front.d.v[1] = front.d.v[2] * direction.d.v[0] - front.d.v[0] * direction.d.v[2];
                front.d.v[2] = front.d.v[0] * direction.d.v[1] - front.d.v[1] * direction.d.v[0];
                if (front.d.v[2] > 0.0f)
                    type = 2;
                else
                    type = 1;
            }
        }
        float offset;
        long current;
        m_soldier->GetFlocoParams(offset, current);
        m_soldier->SetFlocoParams(speed + offset, type);
    }
    if (!m_noExplosionPush) {
        IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 start = m_tm.GetPos();
        start.d.v[2] += 0.4f;
        CLine3 line(start, CVector3(start.d.v[0], start.d.v[1], -1e30f));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        static bool toggle = true;
        if (result == 1) {
            if (toggle)
                toggle = false;
            m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
            m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
            m_onFloor = 1;
            AttemptUpdate(0.0f);
            return;
        }
        toggle = true;
    } else {
        if (m_flag396_01) {
            m_tm.BuildRotZ(m_yaw);
            m_tm.SetPos(m_scriptPosition);
        }
        const CMatrix& eye = m_cameraTM;
        CMatrix tm(m_tm);
        CMatrix view;
        view.Multiply(eye, tm);
        m_camera.SetTMLocalToWorld(view);
        float fov = 0.017453292f * m_fov;
        m_camera.SetPerspective(fov, fov * CCamera::ASPECT_4x3);
        m_camera.AttemptUpdate(1.0f);
        CPlayerWeaponObject* weapon = CurrentPlayerWeapon();
        if (!m_weaponHidden && weapon)
            weapon->UpdateWeaponTransforms();
    }
    ConstrainVelocity();
    m_position = CVector3(m_tm.GetPos());
    m_crouchHeight = m_localCapsule.m_line.GetEnd().d.v[2];
    if (m_mountedWeapon) {
        m_mountedWeapon->Update(m_delta, !m_usingMountedWeapon);
        if (m_mountedWeapon->fired) {
            if (m_mountedWeapon != m_lastWeapon) {
                CParticleSystem* flash = CParticleSystem::Create(0x2c0c51fb);
                if (flash) {
                    CMatrix matrix;
                    g_pStaticObjectMuzzleFlashPlayer->GetTMLocalToWorld(matrix);
                    flash->SetLocalToWorld(matrix);
                }
            }
            g_Shell.Set_shotsFired(1, false);
            if (m_throwHelmet) {
                EjectCasing();
            }
        }
    }
}

bool CPlayerObject::AddAmmoOrWeapon(int crc, int amount, void* dump) {
    CPlayerWeaponObject* weapon = m_weapons[GetWeaponInfoByCRC(crc, 0, 0)];
    CWeapon* info = weapon->m_weapon;
    int pickupMessage = -1;
    int ammoMessage = -1;
    int sound = 9;
    GetWeaponInfoByCRC(crc, &pickupMessage, &ammoMessage);
    bool noPickup;
    switch (crc) {
    case 0xa8b9679d:
    case 0x985b620e:
    case 0x900b140b:
    case 0x87a43cca:
    case 0x9884da57:
    case 0x0c839118:
    case 0xcc7202da:
    case 0xaf3a77e7:
    case 0x112a938a:
    case 0x4405e37b:
    case 0x2fa05716:
    case 0x2446755f:
    case 0x36ead81a:
    case 0x5c95b07a:
    case 0x47285958:
    case 0x72787373:
        noPickup = true;
        break;
    case 0x1a496fab:
    case 0x1e042f0c:
        sound = 29;
        noPickup = false;
        break;
    default:
        noPickup = false;
        break;
    }
    bool taken = false;
    bool picked = false;
    if (!weapon->IsSelectable() && !noPickup) {
        short type = info->GetWeaponSoundType();
        if (type < 7)
            sound = 30;
        else if (type < 14)
            sound = 31;
        else if (type < 20)
            sound = 32;
        else if (type < 22)
            sound = 29;
        else if (type < 24)
            sound = 33;
        weapon->m_selectable = true;
        picked = true;
        if (pickupMessage >= 0) {
            appendMessageToPrompt(umTable.GetText(pickupMessage), m_viewport);
            displayPromptBuffer(m_viewport);
        }
        if (m_currentWeapon < 0) {
            TriggerScriptEvent(162, (void*)sound, false);
            CycleWeapon(1, -1);
        }
        taken = true;
    }
    short maxAmmo = info->m_properties->maxReserve;
    short ammo = info->m_reserve;
    if (amount > 0 && ammo < maxAmmo) {
        if (ammoMessage >= 0) {
            char text[32];
            int room = maxAmmo - ammo;
            if (room < amount)
                sprintf(text, "%d", room);
            else
                sprintf(text, "%d", amount);
            appendMessageToPrompt(text, m_viewport);
            appendMessageToPrompt(umTable.GetText(ammoMessage), m_viewport);
            displayPromptBuffer(m_viewport);
        }
        taken = true;
        weapon->AddAmo(amount);
        if (picked)
            weapon->DoneReloading();
        TriggerScriptEvent(162, (void*)sound, false);
    }
    if ((taken || g_bInMultiplayerMode) && dump) {
        MarkDumpObjectForDestruction(dump);
        return true;
    }
    return taken;
}

bool CPlayerObject::AddHealth(int crc, int amount, void* dump) {
    bool added = false;
    int sound;
    switch (crc) {
    case 0x598e4105:
    case 0x72441aa1:
        sound = 6;
        break;
    case 0x10efeba2:
        sound = 7;
        break;
    case (int)0xf7baddb9:
        sound = 8;
        break;
    default:
        sound = -1;
        break;
    }
    BSObject* script = GetScriptObject();
    if (script) {
        MOH_mechanic_Struct* properties = (MOH_mechanic_Struct*)script->triggerObject->core;
        ScriptDataView* data = (ScriptDataView*)script->basic->GetScriptData();
        if (properties && data) {
            int maximum;
            if (g_bInMultiplayerMode)
                maximum = g_Shell.m_mp.handicaps[m_controller];
            else
                maximum = properties->health;
            int health = data->m_health + amount;
            if (maximum != data->m_health) {
                if (sound != -1) {
                    int event[10];
                    event[0] = 7;
                    event[1] = 3;
                    event[2] = sound;
                    event[3] = MathFunRandomI64(3800, 4400);
                    event[4] = 0;
                    event[5] = 0;
                    event[6] = 0;
                    event[7] = 24999;
                    event[8] = 0;
                    event[9] = 32000;
                    AEMS_SendEvent(event);
                }
                added = true;
            }
            if (health > maximum)
                health = maximum;
            if (health < 0)
                health = 0;
            data->m_health = health;
            if (health == maximum)
                EnableDumpCollisionsByType((EDumpType)0, -1, false);
        }
    }
    if ((added || g_bInMultiplayerMode) && dump) {
        MarkDumpObjectForDestruction(dump);
        return true;
    }
    return added;
}

void CPlayerObject::OnCollision(const CCollision& collision) {
    bool first;
    ISceneNode* other;
    SClsnContact* contact;
    first = collision.m_first == (ISceneNode*)this;
    other = collision.m_first == (ISceneNode*)this ? collision.m_second : collision.m_first;
    if (other->GetCollisionId() == 14)
        PickUp(this, other);
    if (!other->AsBullet()) {
        for (contact = collision.m_contacts; contact; contact = contact->m_next) {
            CClsnInfo c;
            c.m_object = other->AsAnimObject();
            c.m_depth = contact->m_depth;
            if (first)
                c.m_normal.SetNegative(contact->m_normal);
            else
                c.m_normal = contact->m_normal;
            m_collisions.push_back(c);
            if (contact->m_normal.d.v[2] > 0.642f)
                m_onFloor = 1;
            if (other->AsWorldObject()) {
                if (contact->m_normal.d.v[2] > m_highestContact) {
                    m_highestContact = contact->m_normal.d.v[2];
                    SurfaceView* surface = (SurfaceView*)(contact->m_tri);
                    if (surface && surface->m_type >= 0)
                        m_soundHandle = CSurfaceType::GetSoundIndex(surface->m_type);
                    else
                        m_soundHandle = 1;
                }
            }
        }
        m_landed = 1;
    }
}

void CPlayerObject::HandleBulletCollision(CBullet* bullet, const CCollision& collision) {
    if (m_dead)
        return;
    void* projectile = bullet->AsProjectile();
    bool grenade = false;
    CThrownBullet* thrown = bullet->AsThrown();
    if (thrown)
        grenade = thrown->m_type == 5 || thrown->m_type == 9;
    if (projectile || grenade) {
        ISceneNode* firer = bullet->GetFiredBy();
        BS_STRUCT_HitByBulletInfo_struct* event = (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
        event->m_type = bullet->GetDamageType();
        event->m_damage = bullet->GetDamage();
        if (firer)
            event->m_shooter = firer->GetScriptObject();
        else
            event->m_shooter = 0;
        CVector3 direction;
        bullet->GetForward(direction);
        CVector3 forward;
        // through ISceneNode*: the original emitted ISceneNode's weak copy here (decision (n))
        ((ISceneNode*)this)->GetForward(forward);
        CVector3 right;
        ((ISceneNode*)this)->GetRightward(right);
        float front = forward.d.v[0] * direction.d.v[0] + forward.d.v[1] * direction.d.v[1] + forward.d.v[2] * direction.d.v[2];
        float side = right.d.v[0] * direction.d.v[0] + right.d.v[1] * direction.d.v[1] + right.d.v[2] * direction.d.v[2];
        if (side < -0.7071f) {
            m_ui.AddHitDirection(2);
            event->m_side = 3;
        } else if (side > 0.7071f) {
            m_ui.AddHitDirection(4);
            event->m_side = 2;
        } else if (front < 0.0f) {
            m_ui.AddHitDirection(1);
            event->m_side = 0;
        } else {
            m_ui.AddHitDirection(3);
            event->m_side = 1;
        }
        if (g_cheats.m_invincible)
            event->m_damage = 0;
        else if (g_cheats.m_oneHitKills)
            event->m_damage = 1000;
        if (g_bInMultiplayerMode) {
            CPlayerObject* shooter = firer->AsPlayerObject();
            if (g_Shell.m_mp.friendlyFire == 0 && shooter->m_team == m_team)
                event->m_damage = 0;
            event->m_part = collision.m_contacts->m_part;
            switch (event->m_part) {
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
                event->m_damage = 0.5f * event->m_damage;
                break;
            case 0:
            case 1:
                event->m_damage = ScaleDamage(3.0f * event->m_damage, 1.0f);
                break;
            case 2:
            case 9:
            case 10:
            case 11:
            case 12:
                event->m_damage = (float)event->m_damage;
                break;
            }
            CPlayerObject* attacker = event->m_shooter->basic->GetSceneNode()->AsPlayerObject();
            if (event->m_damage != 0 && *(int*)m_script->basic->GetScriptData() > 0) {
                int location;
                switch (event->m_part) {
                case 3:
                case 4:
                case 5:
                    location = 1;
                    break;
                case 6:
                case 7:
                case 8:
                    location = 2;
                    break;
                case 13:
                case 14:
                case 15:
                    location = 4;
                    break;
                case 16:
                case 17:
                case 18:
                    location = 5;
                    break;
                case 19:
                case 20:
                    location = 6;
                    break;
                case 0:
                case 1:
                    location = 0;
                    break;
                case 2:
                case 9:
                case 10:
                case 11:
                case 12:
                    location = 3;
                    break;
                default:
                    location = 3;
                    break;
                }
                g_Shell.Add_MPShotLocation(attacker->m_playerIndex, m_playerIndex, 1, (EShotLocations)location);
            }
        }
        BSObjectTriggerEvent(m_script, 43, event, 0, false);
        g_inputMgr.SetFeedback(m_controller, 12, 0, MathFunClamp<float>(event->m_damage / 20.0f, 0.0f, 1.0f), 0.1f);
        CVector3 position;
        bullet->GetPosition(position);
        unsigned short kind = 1;
        if (thrown) {
            if (thrown->m_type == 5)
                kind = 5;
            else
                kind = 2;
        }
        PlayImpactSound(14, kind, position, true);
        if (thrown && thrown->m_type == 5)
            thrown->MarkForDestruction(0);
    }
    if (g_bInMultiplayerMode && thrown)
        thrown->Explode();
}

void CPlayerObject::ConstrainVelocity() {
    if (m_collisions.m_size == 0)
        return;
    if ((float)__fabs(m_velocity.LengthSq()) < 1e-06f && m_heightSpeed <= 0.0f) {
        m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
        m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        return;
    }
    if (m_usingMountedWeapon)
        return;

    CClsnInfo* end;
    CClsnInfo* begin;
    CClsnInfo* data;
    CClsnInfo* it;
    CClsnInfo* first;
    CClsnInfo* second;
    bool changed = false;
    data = m_collisions.m_data;
    begin = data;
    end = begin + m_collisions.m_size;
    first = end;
    second = end;
    float best = 0.0f;
    float best2 = best;
    float zero = best;
    float length;
    CVector3 velocity = m_velocity;
    m_onGround = 1;
    for (it = begin; it != end; ++it) {
        if (it->m_object)
            it->m_object->ConstrainVelocity();
        CVector3 normal = it->m_normal;
        float d = velocity.d.v[0] * normal.d.v[0] + velocity.d.v[1] * normal.d.v[1] + velocity.d.v[2] * normal.d.v[2];
        if (d < best) {
            best = d;
            first = it;
        }
        bool onFloor = false;
        if (it->m_normal.d.v[2] <= 0.642f && it->m_normal.d.v[2] > 0.01f)
            onFloor = true;
        m_onGround &= onFloor;
        if (m_heightSpeed > zero && it->m_normal.d.v[2] < zero) {
            if (m_crouchStarted && m_canCrouch) {
                float depth = it->m_depth;
                if (depth > zero)
                    depth = zero;
                float scale = (CONTACT_EPSILON + depth) / CONTACT_EPSILON;
                CVector3 dir = velocity;
                dir.Normalize();
                float limit = -0.28f * scale * (0.5f * (dir.d.v[0] * it->m_normal.d.v[0] + dir.d.v[1] * it->m_normal.d.v[1] + dir.d.v[2] * it->m_normal.d.v[2]) + 0.5f);
                if (limit > -0.0f)
                    limit = -0.0f;
                else if (limit < -0.28f)
                    limit = -0.28f;
                if (it->m_normal.d.v[2] < limit && m_canCrouch) {
                    m_crouched = 1;
                    m_crouchStarted = 1;
                    m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
                }
            } else if (it->m_normal.d.v[2] < -0.0f) {
                m_heightSpeed = 0.0f;
            }
        }
    }
    bool found = first != end;
    if (found) {
        float k = 1.00001f * best;
        float bx = k * first->m_normal.d.v[0];
        float by = k * first->m_normal.d.v[1];
        float bz = k * first->m_normal.d.v[2];
        m_velocity.d.v[0] = velocity.d.v[0] - bx;
        m_velocity.d.v[1] = velocity.d.v[1] - by;
        m_velocity.d.v[2] = velocity.d.v[2] - bz;
        length = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
        changed = true;
        for (it = begin; it != end; ++it) {
            if (it == first)
                continue;
            CVector3 normal = it->m_normal;
            float d = m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2];
            if (d < -0.0034906515f * length && d < best2) {
                best2 = d;
                second = it;
            }
        }
        found = second != end;
    }
    if (found) {
        CVector3& n1 = first->m_normal;
        CVector3& n2 = second->m_normal;
        CVector3 axis;
        axis.d.v[0] = n1.d.v[1] * n2.d.v[2] - n1.d.v[2] * n2.d.v[1];
        axis.d.v[1] = n1.d.v[2] * n2.d.v[0] - n1.d.v[0] * n2.d.v[2];
        axis.d.v[2] = n1.d.v[0] * n2.d.v[1] - n1.d.v[1] * n2.d.v[0];
        float len = axis.Normalize();
        found = len > 0.0034906515f;
        if (found) {
            float d = axis.d.v[0] * velocity.d.v[0] + axis.d.v[1] * velocity.d.v[1] + axis.d.v[2] * velocity.d.v[2];
            m_velocity.d.v[0] = d * axis.d.v[0];
            m_velocity.d.v[1] = d * axis.d.v[1];
            m_velocity.d.v[2] = d * axis.d.v[2];
            length = sqrtf(m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]);
            changed = true;
        }
    }
    if (found) {
        for (; found && begin != end; ++begin) {
            if (begin == first || begin == second)
                continue;
            CVector3 normal = begin->m_normal;
            if (m_velocity.d.v[0] * normal.d.v[0] + m_velocity.d.v[1] * normal.d.v[1] + m_velocity.d.v[2] * normal.d.v[2] < -0.0034906515f * length) {
                changed = true;
                found = false;
                m_velocity.d.v[0] = m_velocity.d.v[1] = m_velocity.d.v[2] = 0.0f;
            }
        }
    }
    if (changed) {
        CMatrix inverse;
        inverse.FastInverse(m_tm);
        inverse.TransformVector(m_localVelocity, m_velocity);
    }
}

void CPlayerObject::GetTMLocalToWorld(CMatrix& matrix) const {
    matrix = m_tm;
}

bool CPlayerObject::IsVisible(CDrawContext& context) const {
    if (m_localVolume3)
        m_worldVolume3->TransformedCopy(*m_localVolume3, m_tm);
    context.m_clipFlags = 63;
    return true;
}

bool CPlayerObject::IsDrawEnabled() const {
    return true;
}

EClsnId CPlayerObject::GetCollisionId() const {
    return m_collisionId;
}

void CPlayerObject::Reset() {
    m_tm.Ident();
    m_cameraTM.Ident();
    m_localVelocity.Zero();
    m_velocity.Zero();
    m_position.Zero();
    m_yaw = 0.0f;
    m_pitch = 0.0f;
    m_onFloor = 0;
    m_onGround = 0;
    m_deathTime = 0.0f;
    m_highestContact = 0.0f;
    m_fallScale = 1.0f;
    m_crouchHeight = 1.1f;
    m_heightSpeed = 0.0f;
    m_scriptPosition.Zero();
    for (int i = 0; i < 45; i++) {
        m_weapons[i] = 0;
        m_soldierWeapons[i] = -1;
        if (g_bInMultiplayerMode && m_soldier)
            m_soldier->RemoveWeapons();
    }
    m_mgWeaponA = 0;
    m_mgWeaponB = 0;
    m_lastWeapon = 0;
}

void CPlayerObject::Halt() {
    m_localVelocity.Zero();
    m_velocity.Zero();
    m_heightSpeed = 0.0f;
}

void CPlayerObject::PreTransform(const CMatrix& matrix) {
    m_tm.Multiply(matrix, m_tm);
}

void CPlayerObject::Transform(const CMatrix& matrix) {
    m_tm.Multiply(m_tm, matrix);
}

void CPlayerObject::SetTMLocalToWorld(const CMatrix& tm) {
    m_tm = tm;
    float roll;
    tm.ToEulerXYZ(m_pitch, roll, m_yaw);
    m_cameraTM.BuildTrans(g_CameraOffset);
    if (!m_noExplosionPush || m_flag396_01)
        m_cameraTM.RotateX(m_pitch);
    m_position = PositionRow();
}

void CPlayerObject::SetPosition(CVector3 position) {
    m_tm.SetPos(position);
}

void CPlayerObject::SetBasis(CVector3 right, CVector3 forward, CVector3 up) {
    m_tm.SetRight(right);
    m_tm.SetFront(forward);
    m_tm.SetUp(up);
}

void CPlayerObject::Move(CVector3 delta) {
    m_tm.Translate(delta);
}

void CPlayerObject::Rotate(CVector3 axis, float angle) {
    m_tm.Rotate(axis, angle);
}

void CPlayerObject::Pitch(float angle) {
    m_pitch += angle;
}

void CPlayerObject::Roll(float) {
}

void CPlayerObject::Yaw(float angle) {
    m_tm.RotateZ(angle);
    m_yaw += angle;
}

void CPlayerObject::Orthonormalize() {
    m_tm.Orthonormalize();
}

void CPlayerObject::GetPosition(CVector3& v) const {
    v = PositionRow();
}

void CPlayerObject::GetRightward(CVector3& v) const {
    v = RightRow();
}

void CPlayerObject::GetForward(CVector3& v) const {
    v = ForwardRow();
}

void CPlayerObject::GetUpward(CVector3& v) const {
    v = UpRow();
}

void CPlayerObject::ApplyForceTo(CVector3 force, float scale) {
    m_forceApplied = 1;
    float strength = scale / 512.0f;
    m_force = force;
    m_force.Unitize();
    m_force *= strength;
}

bool CPlayerObject::CycleWeapon(int direction, int only) {
    for (int i = 1; i < 45; i++) {
        int slot;
        if (direction > 0)
            slot = m_currentWeapon + i;
        else
            slot = m_currentWeapon - i;
        if (slot >= 45)
            slot -= 45;
        else if (slot < 0)
            slot += 45;
        if ((only < 0 || slot == only) && m_weapons[slot] && m_weapons[slot]->IsSelectable()) {
            if (m_currentWeapon >= 0 && m_weapons[m_currentWeapon]) {
                m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
                m_weapons[m_currentWeapon]->m_drawEnabled = 0;
                m_weapons[m_currentWeapon]->m_weapon->reloading = 0;
            }
            m_currentWeapon = slot;
            m_weapons[m_currentWeapon]->m_drawEnabled = 1;
            PlayerScriptDataView* data = (PlayerScriptDataView*)m_script->basic->GetScriptData();
            data->weapon = m_weapons[m_currentWeapon];
            if (m_weapons[m_currentWeapon])
                data->weaponType = m_weapons[m_currentWeapon]->m_weapon->m_type;
            else
                data->weaponType = -1;
            if (g_bInMultiplayerMode)
                m_soldier->SelectWeapon(m_soldierWeapons[m_currentWeapon]);
            int sound = m_weapons[m_currentWeapon]->m_weapon->GetWeaponSoundType();
            WeaponSoundEvent event;
            event.event = 10;
            event.sound = sound;
            AEMS_SendEvent(&event);
            return true;
        }
    }
    return false;
}

CPlayerWeaponObject* CPlayerObject::GetCurrentPlayerWeapon() const {
    if (m_usingMountedWeapon)
        return 0;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon];
    return 0;
}

CWeapon* CPlayerObject::GetCurrentWeapon() const {
    if (m_usingMountedWeapon)
        return m_mountedWeapon;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon]->m_weapon;
    return 0;
}

CPlayerWeaponObject* CPlayerObject::GetWeapon(int slot) const {
    return m_weapons[slot];
}

// The CRCs are of weapon names; the two values written for each are ids
// whose meaning is not established (-1 for none).
int CPlayerObject::GetWeaponInfoByCRC(int crc, int* first, int* second) {
    int unused;
    if (!first)
        first = &unused;
    if (!second)
        second = &unused;
    switch (crc) {
    case -1896116718:
    case -1021255877:
    case 1553313914:
        *first = 348;
        *second = 534;
        return 14;
    case -864943398:
    case -665576871:
    case 958924262:
        *first = 349;
        *second = 535;
        return 20;
    case -1355122713:
    case -871513808:
    case -195145515:
        *first = 350;
        *second = 270;
        return 29;
    case -1736123817:
    case -1096117951:
        *first = 351;
        *second = 533;
        return 7;
    case -1379654328:
    case 921360410:
    case 1208277298:
        *first = 352;
        *second = 538;
        return 16;
    case -1738841586:
    case -154155496:
    case 1851280536:
        *first = 353;
        *second = 539;
        return 15;
    case -1909284242:
    case -966596322:
    case 209948952:
        *first = 354;
        *second = 536;
        return 21;
    case -1659995028:
    case 1141236603:
        *first = 355;
        *second = 540;
        return 25;
    case 608597343:
    case 1796663563:
        *first = 356;
        *second = 541;
        return 24;
    case -1878322165:
    case -1572858027:
        *first = 362;
        *second = 272;
        return 30;
    case -1520575955:
    case 503590668:
        *first = -1;
        *second = 271;
        return 33;
    case -1464244323:
    case -86564309:
        *first = 357;
        *second = 542;
        return 5;
    case -2029810030:
    case -2019279670:
    case 917370864:
        *first = 359;
        *second = 543;
        return 8;
    case -284586767:
    case 1193826648:
        *first = 360;
        *second = -1;
        return 36;
    case 704609950:
    case 799037206:
        *first = 361;
        *second = -1;
        return 35;
    case -772383655:
    case 333140481:
        *first = -1;
        *second = -1;
        return 37;
    case 288002954:
    case 1333379419:
        *first = 363;
        *second = 544;
        return 32;
    case -2090384249:
    case 441020331:
    case 1482684816:
        *first = -1;
        *second = 545;
        return 34;
    case -2001962608:
    case -1048131012:
    case 1920496499:
        *first = 358;
        *second = 537;
        return 6;
    default:
        DebugMsg("Unrecognized player weapon CRC: %d\n", crc);
        *first = -1;
        *second = -1;
        return 14;
    }
}

CPlayerWeaponObject* CPlayerObject::GetWeaponByCRC(int crc) const {
    return m_weapons[GetWeaponInfoByCRC(crc, 0, 0)];
}

CSprite* CPlayerObject::GetCurrentBulletSprite() const {
    if (m_usingMountedWeapon)
        return m_mountedWeapon->GetBulletSprite();
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon]->m_weapon->GetBulletSprite();
    return 0;
}

int CPlayerObject::GetCurrentWeaponClipAmoCount() const {
    if (m_usingMountedWeapon)
        return m_mountedWeapon->m_loaded;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon]->m_weapon->m_loaded;
    return 0;
}

int CPlayerObject::GetCurrentWeaponReserveAmoCount() const {
    if (m_usingMountedWeapon)
        return m_mountedWeapon->m_reserve;
    if (m_currentWeapon >= 0)
        return m_weapons[m_currentWeapon]->m_weapon->m_reserve;
    return 0;
}

void CPlayerObject::StartCameraShake(float strength, float time) {
    if (time < 0.0f)
        time = -time;
    m_cameraShakeStrength = strength;
    m_cameraShakeTime = time;
    if (time == 0.0f)
        time = 1.0f;
    m_cameraShakeRate = 1.0f / time;
    m_cameraShaking = 1;
}

void CPlayerObject::StopCameraShake(float time) {
    if (time < 0.0f)
        time = -time;
    m_cameraShakeTime = -time;
    if (time == 0.0f) {
        m_cameraShaking = 0;
        time = 1.0f;
    }
    m_cameraShakeRate = -1.0f / time;
}

void CPlayerObject::DoMotionShake(float strength, float time) {
    m_motionShakeStrength = strength;
    m_motionShakeTime = time;
    m_motionShakeElapsed = 0.0f;
    if (strength > 0.0f)
        m_motionShaking = 1;
    else
        m_motionShaking = 0;
}

void CPlayerObject::ShakeCamera(float& yaw, float& pitch, float dt) {
    if (m_cameraShaking) {
        float time = m_cameraShakeTime;
        float fade = 1.0f - time * m_cameraShakeRate;
        if (time > 0.0f) {
            m_cameraShakeTime = time - dt;
            if (m_cameraShakeTime <= 0.0f)
                m_cameraShakeTime = 0.0f;
        } else if (time < 0.0f) {
            m_cameraShakeTime = time + dt;
            fade = 1.0f - fade;
            if (m_cameraShakeTime >= 0.0f) {
                m_cameraShakeTime = 0.0f;
                m_cameraShaking = 0;
            }
        }
        float range = 0.25f * m_cameraShakeStrength * fade;
        pitch += MathFunRandomReal(-range, range);
        yaw += MathFunRandomReal(-range, range);
    }
    if (m_motionShaking) {
        float step = m_motionShakeStrength / m_motionShakeTime;
        float speed = (m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2]) / 0.008419609628617764f;
        if (speed > 1.0f)
            speed = 1.0f;
        if (speed * m_motionShakeStrength >= m_motionShakeElapsed)
            m_motionShakeElapsed += step;
        else
            m_motionShakeElapsed -= step;
        if (m_motionShakeElapsed > m_motionShakeStrength)
            m_motionShakeElapsed = m_motionShakeStrength;
        else if (m_motionShakeElapsed < 0.0f)
            m_motionShakeElapsed = 0.0f;
        float range = 0.25f * m_motionShakeElapsed;
        pitch += MathFunRandomReal(-range, range);
        yaw += MathFunRandomReal(-range, range);
    }
}

void CPlayerObject::MoveOnPath(CAISplinePath* path, CAISplinePath* nextPath, float speed) {
    m_onPath = 1;
    m_path = path;
    m_nextPath = nextPath;
    m_pathTime = 0.0f;
    m_pathRate = (1.0f / 59.94f) * (1.0f / speed);
}

void CPlayerObject::StopPath() {
    m_onPath = 0;
}

void CPlayerObject::UpdateMovePath(float dt) {
    if (m_onPath) {
        float t = m_pathTime + 0.5f * m_pathRate * dt;
        m_pathTime += m_pathRate * dt;
        if (t < 0.0f)
            t = 0.0f;
        if (t > 1.0f) {
            m_onPath = 0;
            t = 1.0f;
        }
        CVector3 position;
        if (m_path)
            m_path->Expand(t, position);
        else {
            float dx = dt * m_velocity.d.v[0];
            float dy = dt * m_velocity.d.v[1];
            float dz = dt * m_velocity.d.v[2];
            position.d.v[0] = m_position.d.v[0] + dx;
            position.d.v[1] = m_position.d.v[1] + dy;
            position.d.v[2] = m_position.d.v[2] + dz;
        }
        m_velocity.Sub(position, m_position);
        m_velocity *= 1.0f / dt;
        CVector3 front;
        if (m_nextPath && m_nextPath == m_path) {
            m_path->ExpandDerivative(t, front);
            front.Unitize();
        } else if (m_nextPath) {
            CVector3 next;
            m_nextPath->Expand(t, next);
            front.Sub(next, position);
            front.Unitize();
        } else
            return;
        CVector3 up(0.0f, 0.0f, 1.0f);
        CVector3 right;
        right.Cross(front, up);
        right.Unitize();
        up.Cross(right, front);
        up.Unitize();
        CMatrix matrix;
        matrix.SetRight(right);
        matrix.SetUp(up);
        matrix.SetFront(front);
        float unused;
        matrix.ToEulerXYZ(m_pitch, unused, m_yaw);
    }
}

void CPlayerObject::SetScript(BSObject* script) {
    m_script = script;
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i])
            ((CAnimObject*)m_weapons[i])->SetScript(script);
    }
}

void CPlayerObject::TriggerScriptEvent(int event, void* data, bool flag) {
    if (m_script)
        BSObjectTriggerEvent(m_script, event, data, 0, flag);
}

void CPlayerObject::SetClimbingState(bool state) {
    m_climbing = state;
    if (m_climbing)
        m_flag395_01 = 0;
}

void CPlayerObject::SetFallingDamageState(bool state) {
    m_fallingDamage = state;
}

void CPlayerObject::FireMyWeapon(float power) {
    if (CurrentPlayerWeapon()) {
        CPlayerWeaponObject* weapon = CurrentPlayerWeapon();
        float value3190 = weapon->m_value3190;
        float value318c = weapon->m_value318c;
        m_recoilPitch += value3190;
        m_recoilYaw += value318c;
    }
    int type = CurrentWeapon()->m_type;
    if (type == 33 || type == 34) {
        if (power < 0.0f)
            power = 0.0f;
        power = 220.0f * (float)sin(1.5707964f * (power / 255.0f));
    }
    CurrentWeapon()->Shoot((EWeaponShootType)0, power, m_fireDelay);
    m_fireDelay = -1.0f;
}

void CPlayerObject::StartGrenadeCook() {
    if (CurrentWeapon()->CanCook())
        m_fireDelay = 240.0f;
}

void CPlayerObject::SetUsingMountedMachineGun(bool use, CStaticObject* mg) {
    if (use && !m_usingMountedWeapon && !m_mountingMG) {
        m_weaponNode = mg;
        m_mgIsHier = mg->AsHierObject() != 0;
        if (m_mgIsHier) {
            CHierObject* hier = mg->AsHierObject();
            CHierObject* sub = 0;
            bool found = false;
            for (int i = 0; i < 20 && !found; i++) {
                sub = hier->GetSubObject(i);
                if (sub) {
                    StaticMesh* data = sub->m_mesh->m_mesh;
                    MSHAttachNode* node = data->attachNodes;
                    int count = data->attachNodeCount;
                    for (int j = 0; j < count; j++, node++) {
                        if (node->m_crc == 0x48c00881) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            m_weaponNode = sub;
            m_mgObject = hier;
            m_mgObject->m_paused = 1;
            sub->m_independent = 1;
            CMatrix mount;
            mount = sub->m_mountMatrix;
            m_mgDirection = mount.GetFront();
        } else {
            m_mgObject = 0;
        }
        CStaticMesh* mesh = m_weaponNode->m_mesh;
        BSObject* script = m_weaponNode->GetScriptObject();
        MOH_mechanicGun_Struct* record = (MOH_mechanicGun_Struct*)script->triggerObject->core;
        m_mgPitchLimit = 3.1415927f * (float)record->core.field3c / 180.0f;
        m_mgYawLimit = 3.1415927f * (float)record->core.field3a / 180.0f;
        m_flag397_02 = 0;
        if ((record->core.flags >> 1) & 1) {
            m_mountedWeapon = m_lastWeapon;
            m_mgHasWeapon = 1;
            m_turnScale = (float)record->turnRate / 20.0f;
        } else {
            m_mgHasWeapon = 0;
            m_turnScale = 1.0f;
            if (record->core.crc == 0xf6798fe8)
                m_mountedWeapon = m_mgWeaponB;
            else
                m_mountedWeapon = m_mgWeaponA;
        }
        m_savedClipSize = m_mountedWeapon->m_properties->fireDelay;
        int clip = record->clipSize;
        if (clip > 1)
            m_mountedWeapon->m_properties->fireDelay = clip;
        m_mountingMG = 1;
        StaticMesh* data = mesh->m_mesh;
        int count = data->attachNodeCount;
        MSHAttachNode* node = data->attachNodes;
        m_throwHelmet = false;
        for (int i = 0; i < count; i++, node++) {
            unsigned int crc = node->m_crc;
            if (crc == 0xe6e804d5) {
                m_flashMatrix = node->m_matrix;
            } else if (crc == 0x48c00881) {
                m_mountMatrix = node->m_matrix;
            } else if (crc == 0x11bc0f1f) {
                m_handMatrix = node->m_matrix;
                m_throwHelmet = true;
            }
        }
        m_collisionId = (EClsnId)21;
        if (!m_mgIsHier) {
            m_mgCollisionId = m_weaponNode->GetCollisionId();
            m_weaponNode->SetCollisionId((EClsnId)22);
            m_mgSaved = m_tm;
        } else {
            CVector3 offset;
            m_mgObject->GetPosition(offset);
            offset -= m_tm.GetPos();
            m_mgSaved = m_tm;
            m_mgSaved.SetPos(offset);
            m_mgCollisionId = m_mgObject->GetCollisionId();
            m_mgObject->SetCollisionId((EClsnId)22);
        }
        if (m_lastMG != m_weaponNode) {
            m_mountedWeapon->DoneReloading();
            m_mountedWeapon->m_fireTimer = 0.0f;
        }
        m_lastMG = m_weaponNode;
        m_mgIndex = SearchForClosestMachineGun((ISceneNode*)this, 10.0f);
        if (m_mgIndex >= 0) {
            if (g_pMGTriggerObject[m_mgIndex].mechanic == script->triggerObject) {
                if (IsMGUsed(g_pMGTriggerObject[m_mgIndex].waypoint)) {
                    m_mgIndex = -1;
                    BSObjectTriggerEvent(m_script, 168, 0, 0, true);
                } else {
                    if (g_pMGTriggerObject[m_mgIndex].waypoint->bsObject)
                        BSObjectTriggerEvent(g_pMGTriggerObject[m_mgIndex].waypoint->bsObject, 218, (void*)1, 0, true);
                    MarkMGAsUsed(g_pMGTriggerObject[m_mgIndex].waypoint, true);
                }
            } else {
                m_mgIndex = -1;
            }
        }
    } else if (!use && (m_usingMountedWeapon || m_mountingMG)) {
        if (m_mgIndex >= 0) {
            MarkMGAsUsed(g_pMGTriggerObject[m_mgIndex].waypoint, false);
            if (g_pMGTriggerObject[m_mgIndex].waypoint->bsObject)
                BSObjectTriggerEvent(g_pMGTriggerObject[m_mgIndex].waypoint->bsObject, 218, 0, 0, true);
            m_mgIndex = -1;
        }
        m_throwHelmet = false;
        m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (m_currentWeapon >= 0)
            m_weapons[m_currentWeapon]->m_drawEnabled = 1;
        if (!m_mgIsHier) {
            if (!m_mountingMG) {
                CVector3 position(0.0f, 0.0f, 0.01f);
                position += m_mgSaved.GetPos();
                float roll;
                m_tm.ToEulerXYZ(m_pitch, roll, m_yaw);
                m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
                m_tm.BuildRotZ(m_yaw);
                m_tm.SetPos(position);
                CVector3 push(0.0f, 0.0f, 0.0f);
                for (CClsnInfo* it = m_collisions.m_data; it != m_collisions.m_data + m_collisions.m_size; it++)
                    push += it->m_normal;
                push.Normalize();
                push *= 3.0f * CONTACT_EPSILON;
                push += m_tm.GetPos();
                m_tm.SetPos(push);
                CMatrix camera;
                g_CameraOffset = CAMERA_STAND_OFFSET;
                m_cameraTM.BuildTrans(g_CameraOffset);
                m_cameraTM.RotateX(m_pitch);
                camera.Multiply(m_cameraTM, m_tm);
                m_camera.SetTMLocalToWorld(camera);
                m_camera.AttemptUpdate(1.0f);
            }
            m_weaponNode->SetCollisionId((EClsnId)m_mgCollisionId);
            CMatrix tm;
            MOH_core_Struct* core = m_weaponNode->GetScriptObject()->triggerObject->core;
            core->rotation.GetMatrix(tm);
            CVector3 position(core->position[0], core->position[1], core->position[2]);
            tm.SetPos(position);
            m_weaponNode->SetTMLocalToWorld(tm);
        } else {
            if (!m_mountingMG) {
                CVector3 position;
                m_mgObject->GetPosition(position);
                position -= m_mgSaved.GetPos();
                position += CVector3(0.0f, 0.0f, 0.01f);
                float roll;
                m_tm.ToEulerXYZ(m_pitch, roll, m_yaw);
                m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
                m_tm.BuildRotZ(m_yaw);
                m_tm.SetPos(position);
                CVector3 push(0.0f, 0.0f, 0.0f);
                for (CClsnInfo* it = m_collisions.m_data; it != m_collisions.m_data + m_collisions.m_size; it++)
                    push += it->m_normal;
                push.Normalize();
                push *= 3.0f * CONTACT_EPSILON;
                push += m_tm.GetPos();
                m_tm.SetPos(push);
                CMatrix camera;
                g_CameraOffset = CAMERA_STAND_OFFSET;
                m_cameraTM.BuildTrans(g_CameraOffset);
                m_cameraTM.RotateX(m_pitch);
                camera.Multiply(m_cameraTM, m_tm);
                m_camera.SetTMLocalToWorld(camera);
                m_camera.AttemptUpdate(1.0f);
            }
            m_mgObject->SetCollisionId((EClsnId)m_mgCollisionId);
            m_mgObject->m_paused = 0;
            CHierObject* hier = m_weaponNode->AsHierObject();
            hier->m_independent = 0;
            CQuaternion rotation;
            rotation.Set(0.0f, 0.0f, 0.0f, 1.0f);
            hier->SetRotation(rotation);
        }
        m_mountedWeapon->m_properties->fireDelay = m_savedClipSize;
        m_collisionId = (EClsnId)1;
        m_mgYaw = 0.0f;
        m_mgPitch = 0.0f;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        m_usingMountedWeapon = 0;
        m_mountingMG = 0;
        if (m_mountedWeapon == m_lastWeapon)
            BSObjectTriggerEvent(m_script, 23, 0, 0, true);
    }
}

void CPlayerObject::EnterLightVolume(BPDLightVolume* volume) {
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i])
            m_weapons[i]->EnterLightVolume(volume);
    }
}

void CPlayerObject::ExitLightVolume(BPDLightVolume* volume) {
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i])
            m_weapons[i]->ExitLightVolume(volume);
    }
}

void CPlayerObject::StartDeathSequence() {
    if (m_deathTime != 0.0f)
        return;
    m_dead = true;
    m_collisionId = (EClsnId)25;
    if (m_currentWeapon >= 0) {
        m_weapons[m_currentWeapon]->m_drawEnabled = false;
        m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
        WeaponAttachmentView* attachment = (WeaponAttachmentView*)(m_weapons[m_currentWeapon]->m_weapon);
        if (attachment)
            attachment->value288 = 0.0f;
    }
    m_deathTime = 180.0f;
    m_flag396_01 = false;
    if (m_canCrouch) {
        m_crouched = true;
        m_crouchStarted = true;
        m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
    }
    if (!g_bInMultiplayerMode) {
        static CFadeOut fadeOut;
        CFader::SetControl(&fadeOut);
        g_Pause.SetState((PauseState)7);
    }
    m_startYaw = m_yaw;
    m_startPitch = m_pitch;
}

void CPlayerObject::UpdateDeathSequence(float dt) {
    float time = m_deathTime / 180.0f;
    float left = 1.0f - time;
    float yaw = dt * (0.05f * (float)cos(3.1415927f * (2.5f * left)));
    float pitch = dt * ((0.035f * (float)cos(3.1415927f / (0.5f + left))) / (2.0f * left + 1.0f));
    m_deathTime -= dt;
    if (!g_bInMultiplayerMode) {
        m_yaw += yaw;
        m_pitch -= pitch;
    } else {
        CMatrix look;
        m_soldier->GetLookMatrix(look);
        CVector3 front = look.front;
        float angle = atan2(front.d.v[0], front.d.v[1]);
        m_yaw = Lerp(m_startYaw, angle, left);
        m_pitch = Lerp(m_startPitch, -3.1415927f * front.d.v[2], left);
    }
    if (m_deathTime <= 0.0f) {
        m_deathTime = 0.0f;
        TriggerScriptEvent(120, 0, false);
    } else if (!g_bInMultiplayerMode) {
        SoundSetMasterVolume((int)(127.0f * time));
    }
}

void CPlayerObject::TransitionFOV(float target, float speed) {
    if (m_fov == target)
        return;
    m_targetFov = target;
    if (m_targetFov < m_fov)
        m_fovSpeed = -speed;
    else
        m_fovSpeed = speed;
}

void CPlayerObject::SetFinishedLevelData() {
    if (!g_Shell.m_complete)
        return;
    int mission;
    int stage;
    if (g_bInMultiplayerMode) {
        mission = g_Shell.m_mp.mission;
        stage = g_Shell.m_mp.stage;
    } else {
        mission = g_Shell.Get_currentMission();
        stage = g_Shell.Get_currentStage();
    }
    g_Shell.SetPlayersFinishedLevelSuccessfully(mission, stage);
    g_Shell.SetPlayersFinishedLevelHealth(mission, stage, *(int*)m_script->basic->GetScriptData());
    for (int i = 0; i < 45; i++)
        SaveWeaponEntry(m_weapons[i], i, mission, stage);
}

void CPlayerObject::BeginStand() {
    CLine3 crouchAxis = m_localCapsule.GetAxis();
    float radius = m_localCapsule.GetRadius();
    float speed = g_bInMultiplayerMode ? 0.02666667f : 0.07333334f;
    static CLine3 standingAxis(CVector3(0.0f, 0.0f, 0.0f), CVector3(0.0f, 0.0f, 1.1f));
    m_localCapsule.SetAxis(standingAxis);
    m_localCapsule.m_radius = radius;
    m_worldCapsule.TransformedCopy(m_localCapsule, m_tm);
    IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    CCollision collision;
    CCDBObject::DisablePassThru(true);
    int result = world->TestCollision(m_worldCapsule, collision, false);
    CCDBObject::DisablePassThru(false);
    m_localCapsule.SetAxis(crouchAxis);
    m_localCapsule.m_radius = radius;
    m_worldCapsule.TransformedCopy(m_localCapsule, m_tm);
    if (result != 3) {
        m_crouched = false;
        m_crouchStarted = true;
        m_heightSpeed = speed;
    }
}

void CPlayerObject::BeginCrouch() {
    if (!m_canCrouch)
        return;
    m_crouched = true;
    m_crouchStarted = true;
    m_heightSpeed = -(g_bInMultiplayerMode ? 0.02666667f : 0.07333334f);
}

void CPlayerObject::PeekLeftRight() {
    CVector3 dir;
    CVector3 local;
    float ox;
    float oy;
    float peek;
    float len;
    peek = 0.0078125f * g_inputMgr.GetValue(m_controller, 8);
    m_peekStarted = false;
    if ((float)fabs(peek) > 0.01f) {
        if (!m_peeking)
            m_peekStarted = true;
        m_peeking = true;
    } else {
        m_peeking = false;
    }
    CVector3 right = m_tm.right;
    ((double*)&m_peekRight)[0] = ((double*)&right)[0];
    ((double*)&m_peekRight)[1] = ((double*)&right)[1];
    m_field448 = m_yaw;
    ox = peek * m_peekRight.d.v[0];
    oy = peek * m_peekRight.d.v[1];
    peek *= m_peekRight.d.v[2];
    ox += m_lastGroundPosition.d.v[0];
    oy += m_lastGroundPosition.d.v[1];
    peek += m_lastGroundPosition.d.v[2];
    CVector3 pos = m_tm.pos;
    dir.d.v[0] = ox - pos.d.v[0];
    dir.d.v[1] = oy - pos.d.v[1];
    dir.d.v[2] = peek - pos.d.v[2];
    dir.d.v[2] = 0.0f;
    len = dir.Length();
    if (len > 0.1f)
        dir *= 0.04170838f / len;
    else
        dir *= 0.04170838f;
    CMatrix inverse;
    inverse.FastInverse(m_tm);
    inverse.TransformVector(local, dir);
    m_localVelocity.d.v[0] = local.d.v[0];
    m_localVelocity.d.v[1] = local.d.v[1];
}

void CPlayerObject::PeekUp(float t) {
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    float high = 1.1f;
    float target = high * t + low * (1.0f - t);
    m_heightSpeed = 0.04170838f * (target - m_crouchHeight) / 0.1f;
}

void CPlayerObject::DuckDown(float t) {
    if (!m_canCrouch)
        return;
    float low = g_bInMultiplayerMode ? 0.7f : 0.0f;
    float high = 1.1f;
    float target = low * t + high * (1.0f - t);
    m_heightSpeed = 0.04170838f * (target - m_crouchHeight) / 0.1f;
}

void CPlayerObject::PlaySounds(bool moving, bool start, float landSpeed, float dt) {
    if (m_soundHandle == 0)
        m_soundHandle = 1;
    if (start) {
        PlayerSoundEvent event;
        event.type = 4;
        event.event = 0;
        event.handle = m_soundHandle;
        event.unknown0c = 1;
        event.unknown10 = 0;
        event.unknown14 = 0;
        event.unknown18 = 0;
        AEMS_SendEvent(&event);
    }
    if (landSpeed > 0.25f) {
        if (landSpeed > 4.0f) {
            m_landTimer = 10;
            PlayerSoundEvent event;
            event.type = 4;
            event.handle = m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            event.event = 18;
            AEMS_SendEvent(&event);
            AEMS_SendEvent(&event);
            event.event = 9;
            AEMS_SendEvent(&event);
            event.event = 20;
            AEMS_SendEvent(&event);
        } else {
            m_landTimer = 1;
        }
        MakeNoise(this, 51, 0.5f, 1);
    }
    if (m_landTimer) {
        m_landTimer -= (int)(0.5f + dt);
        if (m_landTimer <= 0) {
            PlayerSoundEvent event;
            event.type = 4;
            event.handle = m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            event.event = 9;
            AEMS_SendEvent(&event);
            event.event = 20;
            AEMS_SendEvent(&event);
            m_landTimer = 0;
        }
    }
    float speed = m_velocity.d.v[0] * m_velocity.d.v[0] + m_velocity.d.v[1] * m_velocity.d.v[1] + m_velocity.d.v[2] * m_velocity.d.v[2];
    if (m_onPath || speed < 1e-05f) {
        if (m_footstepTimer > 0.0f && (moving || m_climbing)) {
            PlayerSoundEvent event;
            event.type = 4;
            event.event = 4;
            event.handle = m_climbing ? 6 : m_soundHandle;
            event.unknown0c = 1;
            event.unknown10 = 0;
            event.unknown14 = 0;
            event.unknown18 = 0;
            AEMS_SendEvent(&event);
            MakeNoise(this, 51, 0.0f, 1);
        }
        m_flag397_10 = true;
        m_footstepTimer = 0.0f;
    } else {
        float scale = sqrtf(speed) / 0.08074742f;
        if (scale > 1.0f)
            scale = 1.0f;
        else if (scale < 0.0f)
            scale = 0.0f;
        if (m_footstepTimer > 0.0f)
            m_footstepTimer -= 0.016683351f * dt;
        if (m_footstepTimer <= 0.0f) {
            if (m_flag397_10 || m_climbing)
                m_footstepTimer = 0.37f;
            else
                m_footstepTimer = 1.32f - scale;
            if (moving || m_climbing) {
                PlayerSoundEvent event;
                event.type = 4;
                event.event = (int)(4.0f * scale + 4.5f);
                event.handle = m_climbing ? 6 : m_soundHandle;
                event.unknown0c = 1;
                event.unknown10 = 0;
                event.unknown14 = 0;
                event.unknown18 = 0;
                AEMS_SendEvent(&event);
                m_flag397_10 = false;
                MakeNoise(this, 51, 2.0f * speed / 0.00841961f, 1);
            }
        }
    }
}

unsigned char CPlayerObject::IsPlayerJumping() const {
    return m_jumping;
}

bool CPlayerObject::IsPlayerCrouching() const {
    if (g_bInMultiplayerMode) {
        bool crouching = false;
        if (m_usingMountedWeapon || m_crouchHeight - 0.7f < 0.24000002f)
            crouching = true;
        return crouching;
    }
    bool crouching = false;
    if (m_usingMountedWeapon || m_crouchHeight < 0.66f)
        crouching = true;
    return crouching;
}

void CPlayerObject::SetHideWeapon(bool hide) {
    if (m_weaponHidden && !hide)
        TriggerScriptEvent(275, 0, false);
    else if (!m_weaponHidden && hide)
        TriggerScriptEvent(274, 0, false);
    m_weaponHidden = hide;
}

char* CPlayerObject::GetPlayerName() {
    return m_name;
}

void CPlayerObject::SetMPShotLocation(BS_STRUCT_HitByBulletInfo_struct* info) {
    CPlayerObject* shooter = info->m_shooter->basic->GetSceneNode()->AsPlayerObject();
    if (info->m_damage && *(int*)m_script->basic->GetScriptData() > 0) {
        int location;
        switch (info->m_part) {
        case 3:
        case 4:
        case 5:
            location = 1;
            break;
        case 6:
        case 7:
        case 8:
            location = 2;
            break;
        case 13:
        case 14:
        case 15:
            location = 4;
            break;
        case 16:
        case 17:
        case 18:
            location = 5;
            break;
        case 19:
        case 20:
            location = 6;
            break;
        case 0:
        case 1:
            location = 0;
            break;
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            location = 3;
            break;
        default:
            location = 3;
            break;
        }
        g_Shell.Add_MPShotLocation(shooter->m_playerIndex, m_playerIndex, 1, (EShotLocations)location);
    }
}

void CPlayerObject::DropMPDumpObject() {
    CPlayerWeaponObject* weapon = m_weapons[m_currentWeapon];
    if (weapon) {
        CWeapon* info = weapon->m_weapon;
        int type = info->m_properties->crc;
        int flag = info->m_reserve + info->m_loaded;
        CQuaternion rotation(0.0f, 0.0f, 0.0f, 1.0f);
        CVector3 position = m_tm.pos;
        CreateDumpObject(position, rotation, type, flag);
    }
}

#include "game/IVisitor.h"

// Linker-stripped in the original; attested only by its RTTI name strings (decision (bw)). The body is
// unknown (its code was stripped); `return true;` is a stub.
class GelziabarStone : public dwi::IVisitor<ISceneNode> {
public:
    virtual bool Visit(ISceneNode&);
};

bool GelziabarStone::Visit(ISceneNode& node) {
    return true;
}
