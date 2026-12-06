// CSoldierObject: a soldier (CAnimObject subclass), shared by every file that uses it (PortReadiness step
// 3.3).
//
// From the original: __RTTI__14CSoldierObject and __vt__14CSoldierObject: CAnimObject's 80 slots with the
// destructor, Destroy, BeginUpdate, UpdateAI, AttemptUpdate, OnCollision, CommitUpdate, Draw, both bounding
// volume getters, HandleBulletCollision, AsSoldierObject, GetAIDoodad, SetAttachedLight, Init,
// UpdateAnimation, UpdateLocalBoundingVolume, AttachObject, DetachObject, GetAttachPointMatrix and the
// floating-bone pair overridden, and one more slot (InitAI). AsSoldierObject, GetAIDoodad and SetMood are
// weak in the original (inline here; SetMood declared only: its weak copy is placed by its own fragment);
// every other member is out of line (Soldier_object*.cpp). Member functions and parameter types from the
// mangled names; result types from the defining fragments.
//
// Inferred, not in any mangled name: the data members, named by offset or role as most matched views name
// them (the views disagree on several; offsets are what they agree on), the result types. The member
// objects that have no shared header yet are kept as their byte ranges: the AI doodad (CAISoldierDoodad,
// +0x30e0), the head (CAnimMorph, +0x3170; the views put its end anywhere up to +0x3f60), the shadow
// (CCharacterShadow, +0x43d0). The jaw controller (+0x4440) is game/CJawController.h. 0x44b0 bytes.
#ifndef GAME_CSOLDIEROBJECT_H
#define GAME_CSOLDIEROBJECT_H

#include "game/CAnimObject.h"
#include "game/CVolSphere.h"
#include "game/CJawController.h"

class CWeapon;
class CTexture;
class CStaticMesh;
class CLight;
class CAIDoodad;

enum EMoodType {};

class CSoldierObject : public CAnimObject {
public:
    CSoldierObject();
    virtual ~CSoldierObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision&);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CSoldierObject* AsSoldierObject() { return this; }
    virtual const CSoldierObject* AsSoldierObject() const { return this; }
    virtual CAIDoodad* GetAIDoodad() { return (CAIDoodad*)m_doodad; }
    virtual const CAIDoodad* GetAIDoodad() const { return (const CAIDoodad*)m_doodad; }
    virtual void SetAttachedLight(CLight*, CVector3);
    virtual void Init();
    virtual void UpdateAnimation(float);
    virtual void UpdateLocalBoundingVolume(EVolumeType, const CVector3&, const CVector3&);
    virtual bool AttachObject(CStaticObject*, char*, int);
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

    unsigned char m_doodad[84];             // +0x30e0: CAISoldierDoodad
    CTexture* m_modelTexture;               // +0x3134
    CTexture* m_headTexture;
    char m_modelTextureFlag;
    unsigned char unknown313d[3];
    float m_value3140;                      // +0x3140
    float m_value3144;
    float m_value3148;
    int m_value314c;
    float m_value3150;                      // +0x3150
    int m_value3154;
    unsigned char unknown3158[4];
    int m_value315c;
    bool m_flag3160;                        // +0x3160
    bool m_noExplosionPush;
    unsigned char unknown3162[14];
    unsigned char m_head[3568];             // +0x3170: CAnimMorph
    CMatrix m_aimMatrix;                    // +0x3f60
    CVector3 m_aimOffset;                   // +0x3fa0
    unsigned char unknown3fb0[16];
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
    int m_value43a4;
    int m_helmetChance;
    float m_helmetDamageScale;
    bool m_fading;                          // +0x43b0
    unsigned char unknown43b1[3];
    float m_fadeTime;
    float m_fadeDuration;
    float m_value43bc;
    bool m_fadeFlag;                        // +0x43c0
    bool m_headTrackPlayer;
    unsigned char unknown43c2[2];
    int m_headTrackTarget;
    int m_headTrackChanged;
    unsigned char unknown43cc[4];
    unsigned char m_shadow[100];            // +0x43d0: CCharacterShadow
    CSoldierObject* m_self;                 // +0x4434
    float m_alpha;
    unsigned char unknown443c[4];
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

#endif
