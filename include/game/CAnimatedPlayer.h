// CAnimatedPlayer: the soldier a player controls (multiplayer and the AI-driven player bodies), a CSoldierObject with
// its player, flocking parameters and reset helpers; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__15CAnimatedPlayer and __RTTI__15CAnimatedPlayer (animplayer.cpp, the whole file, which
// emits the table and the weak copies of the inline UpdateAI and AsAnimatedPlayerObject). Out of line in
// animplayer.cpp: every virtual below but those, the constructor, GetFlocoParams/SetFlocoParams.
//
// Inferred, not in any mangled name: the result types, the reset helpers (inline; the constructor and Init inline
// them), GetPlayer (anim_callback_weapon), and the members from +0x44b0 (the constructor sets only that word).
#ifndef GAME_CANIMATEDPLAYER_H
#define GAME_CANIMATEDPLAYER_H

#include "game/CSoldierObject.h"

class CPlayerObject;
class CAnimatedPlayerObject;
class IVolume;
class CBullet;
class CCollision;
class CDrawContext;

class CAnimatedPlayer : public CSoldierObject {
public:
    CAnimatedPlayer();
    virtual ~CAnimatedPlayer();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float) {}
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual IVolume* GetLocalBoundingVolume(EVolumeType) const;
    virtual IVolume* GetWorldBoundingVolume(EVolumeType) const;
    virtual void HandleBulletCollision(CBullet*, const CCollision&);
    virtual CAnimatedPlayerObject* AsAnimatedPlayerObject() { return (CAnimatedPlayerObject*)this; }
    virtual const CAnimatedPlayerObject* AsAnimatedPlayerObject() const { return (const CAnimatedPlayerObject*)this; }
    virtual void Init();
    virtual void UpdateAnimation(float);
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3&, const CVector3&);
    virtual void InitAI();

    void GetFlocoParams(float&, long&);
    void SetFlocoParams(float, long);
    void ResetState4498() {
        m_headTransState = false;
        m_rootMotion.d.v[0] = m_rootMotion.d.v[1] = m_rootMotion.d.v[2] = 0.0f;
    }
    void ResetState() {
        m_floatingBoneAttached = false;
        m_emitterValid = false;
        m_voice = -1;
        m_helmetValue = 1;
        m_helmetChance = 40;
        m_helmetDamageScale = 0.75f;
        m_fading = false;
        m_value43bc = 0.0f;
        m_shadow.m_owner = this;
        m_shadow.m_alpha = 1.0f;
        m_headTrackPlayer = false;
        m_headTrackTarget = 0;
        m_headTrackChanged = 0;
        m_soundInfo.m_value1c = 1;
        m_soundInfo.m_value10 = 0.0f;
        m_soundInfo.m_vector.x = 0.0f;
        m_soundInfo.m_vector.y = 0.0f;
        m_soundInfo.m_vector.z = 0.0f;
        m_soundInfo.m_value0c = 0;
        m_soundInfo.m_value14 = 0;
        m_flag3160 = false;
        m_noExplosionPush = false;
        m_firingMMG = false;
        m_mmg = 0;
        m_mmgWeapon = 0;
        m_hitTimer = 0.0f;
        m_hitCount = 0;
        ResetState4498();
    }

    // View-only inline accessor (no symbol; ruling 11): name inferred from anim_callback_weapon
    CPlayerObject* GetPlayer() { return m_player; }

    CPlayerObject* m_player;                    // +0x44b0
    float m_flocoParam;
    long m_flocoCount;
};

#endif
