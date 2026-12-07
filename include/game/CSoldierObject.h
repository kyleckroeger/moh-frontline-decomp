// CSoldierObject: a soldier (CAnimObject subclass), shared by every file that uses it (PortReadiness step
// 3.3).
//
// From the original: __RTTI__14CSoldierObject and __vt__14CSoldierObject: CAnimObject's 80 slots with the
// destructor, Destroy, BeginUpdate, UpdateAI, AttemptUpdate, OnCollision, CommitUpdate, Draw, both bounding
// volume getters, HandleBulletCollision, AsSoldierObject, GetAIDoodad, SetAttachedLight, Init,
// UpdateAnimation, UpdateLocalBoundingVolume, AttachObject, DetachObject, GetAttachPointMatrix and the
// floating-bone pair overridden, and one more slot (InitAI). AsSoldierObject, GetAIDoodad and SetMood are
// weak in the original (declared only here: their weak copies are placed by Soldier_object, SetMood's own fragment
// and bsbifunc_obstacle);
// every other member is out of line (Soldier_object*.cpp). Member functions and parameter types from the
// mangled names; result types from the defining fragments.
//
// Inferred, not in any mangled name: the data members, named by offset or role as most matched views name
// them (the views disagree on several; offsets are what they agree on), the result types. The head
// (+0x3170) is game/CAnimMorph.h (0xdf0 bytes). The AI doodad (+0x30e0) is game/CAISoldierDoodad.h, the shadow (+0x43d0, 0x70
// bytes; its owner at +0x4434 is what two views called the soldier's m_self) game/CCharacterShadow.h, the jaw
// controller (+0x4440) game/CJawController.h. 0x44b0 bytes.
#ifndef GAME_CSOLDIEROBJECT_H
#define GAME_CSOLDIEROBJECT_H

#include "game/CAnimObject.h"
#include "game/CAnimMorph.h"
#include "game/CVolSphere.h"
#include "game/CJawController.h"
#include "game/CAISoldierDoodad.h"
#include "game/CCharacterShadow.h"
#include "game/CAIFilterSoldierObject.h"
#include "game/WeaponProperties.h"

extern bool g_bInMultiplayerMode;

class CWeapon;

class CTexture;
class CStaticMesh;
class CLight;

enum EMoodType {};

// The 32-byte sound information record a script copies into a soldier and reads back by address
// (bsbifunc_soundinfo: BIFunc_SetMySoundInfoStruct/GetMySoundInfoStruct). Inferred from that copy (memberwise: the
// first 12 bytes as words, so a nested plain 3-float record; +0x10 as a float; the rest as words) and from
// Soldier_object_cleanup, which zeroes the three floats and the words and sets +0x1c to 1. Names are placeholders.
struct CSoldierSoundInfoVector {
    float x;
    float y;
    float z;
};

struct CSoldierSoundInfo {
    CSoldierSoundInfoVector m_vector;  // +0x00
    int m_value0c;
    float m_value10;
    int m_value14;
    int m_value18;                     // not written by any matched unit
    int m_value1c;
};

class CSoldierObject : public CAnimObject {
public:
    CSoldierObject();
    // AttachObject is declared first (it overrides a base slot, so the table's layout is the same): the class's
    // first out-of-line virtual decides where its table is emitted, and the table, its RTTI records and base lists
    // lie in the data of the Soldier_object_attach fragment (0x80188230), which defines AttachObject (decision (x)).
    virtual bool AttachObject(CStaticObject*, char*, int);
    virtual void Destroy();
    virtual ~CSoldierObject();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    // AsSoldierObject, GetAIDoodad: weak in the original; declared only, defined __declspec(weak) where the
    // original placed them (decision (y)): the const GetAIDoodad and both AsSoldierObject by Soldier_object, ahead
    // of Destroy; the non-const GetAIDoodad by bsbifunc_obstacle.
    virtual CSoldierObject* AsSoldierObject();
    virtual const CSoldierObject* AsSoldierObject() const;
    virtual CAIDoodad* GetAIDoodad();
    virtual const CAIDoodad* GetAIDoodad() const;
    virtual void SetAttachedLight(CLight*, CVector3);
    virtual void Init();
    virtual void UpdateAnimation(float);
    virtual void UpdateLocalBoundingVolume(EVolumeType, const CVector3&, const CVector3&);
    virtual CStaticMesh* DetachObject(char*);
    virtual bool GetAttachPointMatrix(char*, CMatrix*);
    virtual void AttachFloatingBone();
    virtual void DetachFloatingBone();
    virtual void InitAI();

    void SetMood(EMoodType);
    void SetHeadTrans(bool);
    void SetHeadTrackPlayer(bool, int);
    void FadeOut(float);
    void SetBulletEmitter(CStaticObject*, char*);
    void DetachObjectFromFloatingBone();
    bool AttachObjectToFloatingBone(CStaticObject*, char*, int);
    void SetHelmetOffset(CVector3&);
    bool AttachMesh(CStaticMesh*, char*, int);
    bool FireMMG(CVector3&, CStaticObject*);
    bool FireWeapon(int, CVector3&, CVector3&, float);
    void GetBulletEmitterMatrix(CMatrix&);
    bool EjectHelmet(CVector3*);
    void GetLookMatrix(CMatrix&);
    bool AddWeapon(int, int);
    void DrawMuzzleFlash(CDrawContext&, CWeapon*, bool);
    int SetFaceAnimationState(unsigned short, long);
    void RemoveWeapons();
    void CleanUp();

    // Inferred (ruling 11; names inferred from bsbifunc_mood, inlined into SetMood): no symbol. Blend the face
    // towards expression morph `index` at `weight` (0.25 per second; queued when one is already blending), and set
    // the blink timing.
    void SetExpression(int index, float weight) {
        if (m_nextExpression >= 0) {
            m_weightMax = weight;
            m_weightRate = 0.0f;
            m_weight = weight;
            m_expression = index;
            m_nextWeightMax = 0.0f;
            m_nextWeightRate = 0.0f;
            m_nextWeight = 0.0f;
            m_nextExpression = -1;
        } else if (m_expression == -1) {
            m_weightMax = weight;
            m_weightRate = 0.25f * m_weightMax;
            m_weight = 0.0f;
            m_expression = index;
        } else if (m_expression != index) {
            m_weightRate = 0.25f * -m_weight;
            m_nextWeightMax = weight;
            m_nextWeightRate = 0.25f * m_nextWeightMax;
            m_nextWeight = 0.0f;
            m_nextExpression = index;
        }
    }
    void SetBlink(float minimum, float maximum, float close, float open, float delay) {
        m_blinkMin = minimum;
        m_blinkMax = maximum;
        m_blinkClose = close;
        m_blinkDelay = delay;
        m_blinkOpen = open;
        m_blinkTimer = 0.0f;
    }
    // Inferred (bsbifunc_givegrenade, bsbifunc_setobjinfo; decision (k)): no symbol, inlined at each use; defined
    // below once CWeapon.h is included too.
    inline void SwitchWeapon(int slot);
    // Inferred (ruling 11, decision (ac); name inferred from player_weapon): no symbol. SwitchWeapon without the
    // hand bit in the slot; defined in game/CSoldierObjectWeapons.h with SwitchWeapon.
    inline void SelectWeapon(int index);
    // Inferred (ruling 11; names inferred from objcreate_german): no symbol. The aim offset and its limits.
    void SetAimDirection(CVector3 d) { m_aimOffset = d; }
    void SetAimPitchLimits(float lo, float hi) { m_aimLimits[0] = lo; m_aimLimits[1] = hi; }
    void SetAimYawLimits(float lo, float hi) { m_aimLimits[2] = lo; m_aimLimits[3] = hi; }
    // Inferred (ruling 11; names inferred from AISoldierDoodad): no symbol. The current weapon, a slot's weapon,
    // whether the current weapon is reloading, and finishing a slot's reload (20 rounds added).
    CWeapon* GetCurrentWeapon() { return m_weapons[m_currentWeapon]; }
    CWeapon* GetWeapon(int i) { return m_weapons[i]; }
    inline bool IsReloading();
    inline void FinishReloading(int i);
    // Inferred (ruling 11; name inferred from bsbifunc_grenade): no symbol. The weapon in a slot, the current one
    // for a negative index.
    CWeapon* GetSlotWeapon(int index) {
        if (index < 0)
            return m_weapons[m_currentWeapon];
        return m_weapons[index];
    }

    CAISoldierDoodad m_doodad;              // +0x30e0
    CTexture* m_modelTexture;               // +0x3134
    CTexture* m_headTexture;
    char m_modelTextureFlag;
    unsigned char unknown313d[3];
    CSoldierSoundInfo m_soundInfo;          // +0x3140
    bool m_flag3160;                        // +0x3160
    bool m_noExplosionPush;
    unsigned char unknown3162[14];
    CAnimMorph m_head;                      // +0x3170
    CMatrix m_aimMatrix;                    // +0x3f60
    CVector3 m_aimOffset;                   // +0x3fa0
    float m_aimLimits[4];                   // +0x3fb0 pitch low/high, yaw low/high (objcreate_german)
    bool m_floatingBoneAttached;            // +0x3fc0
    unsigned char unknown3fc1[3];
    CStaticObject* m_floatingObject;
    unsigned char unknown3fc8[8];
    CMatrix m_floatingMatrix;               // +0x3fd0
    CWeapon* m_weapons[9];                  // +0x4010
    void* m_attachments[8];                 // +0x4034
    unsigned int m_attachTypes[8];          // +0x4054
    int m_currentWeapon;                    // +0x4074
    unsigned char unknown4078[8];
    CMatrix m_handMatrices[8];              // +0x4080
    bool m_emitterValid;                    // +0x4280
    unsigned char unknown4281[3];
    int m_emitterIndex;
    unsigned char unknown4288[8];
    CMatrix m_emitterMatrix;                // +0x4290
    long m_morphTarget;                     // +0x42d0
    int m_expression;
    int m_nextExpression;
    float m_weight;
    float m_nextWeight;                     // +0x42e0
    float m_weightMax;
    float m_nextWeightMax;
    float m_weightRate;
    float m_nextWeightRate;                 // +0x42f0
    float m_blinkTimer;
    float m_blinkMin;
    float m_blinkMax;
    float m_blinkClose;                     // +0x4300
    float m_blinkOpen;
    float m_blinkDelay;
    unsigned char unknown430c[4];
    float m_blinkStart;                     // +0x4310
    float m_blinkShut;
    float m_blinkEnd;
    bool m_faceStateSet;
    unsigned char unknown431d;
    unsigned short m_faceState;
    CVolSphere m_localVolume1;              // +0x4320
    CVolSphere m_worldVolume1;              // +0x4340
    CVolSphere m_localVolume2;              // +0x4360
    CVolSphere m_worldVolume2;              // +0x4380
    int m_voice;                            // +0x43a0
    int m_helmetValue;                      // +0x43a4 (name from AnimObjFactory: the TLT helmetValue)
    int m_helmetChance;
    float m_helmetDamageScale;
    bool m_fading;                          // +0x43b0
    unsigned char unknown43b1[3];
    float m_fadeTime;
    float m_fadeDuration;
    float m_value43bc;
    bool m_weaponsRemoved;                  // +0x43c0 (once while fading: Soldier_object_draw)
    bool m_headTrackPlayer;
    unsigned char unknown43c2[2];
    int m_headTrackTarget;
    int m_headTrackChanged;
    unsigned char unknown43cc[4];
    CCharacterShadow m_shadow;              // +0x43d0
    CJawController m_jaw;                   // +0x4440
    int m_mood;                             // +0x4480
    bool m_firingMMG;
    unsigned char unknown4485[3];
    CStaticObject* m_mmg;
    CWeapon* m_mmgWeapon;
    float m_hitTimer;                       // +0x4490
    int m_hitCount;
    signed char m_headTransState;
    unsigned char unknown4499[7];
    CVector3 m_rootMotion;                  // +0x44a0
};

#include "game/CSoldierObjectWeapons.h"

#endif
