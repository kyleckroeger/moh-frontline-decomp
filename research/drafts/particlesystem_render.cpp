// Research draft for CParticleSystem::RenderSystem (0x8007d704), real 455 lines off (543 before loop12 mM,
// 854 before the 2026-11-30 deep dive). On the shared headers (CVector3 d.v[i], CMatrix rows, CColor,
// CRenderBin/CUcodeRenderBin) with src/game/particlesystem.cpp's declarations and statics; only
// CParticleSystem is a local copy of include/game/CParticleSystem.h with two result types changed (see the
// comment there; a policy question). Notes: research/drafts/notes/particlesystem_render.md.
// The end of particlesystem.cpp (0x8008128c): weak copies of header inlines
// emitted in this file: CParticleSystem::IsEmitting (a flag bit at +136) and
// the empty default setters (render type, texture, emission rate and delay,
// lifetimes, particle colour, size, position, velocity and acceleration, fog
// and system acceleration), then the static initialisation of the file's
// matrices (each inline constructor initialises the matrix class once; the
// model-to-screen matrix is set to the identity), the particle system manager
// (a CUcodeRenderBin with ISceneNode as a second base at +32: base tables,
// members cleared, priority 7, destructor registered) and the camera forward
// vector (0, 0, -1; its constants are entries of the file's .sdata2 pool).
// CParticleSystem, ShapeFile, CColor, CVector3, ERenderType and the globals
// are named by the mangled symbols; CParticleSystem is a non-virtual view and
// its flag bit-field, the manager's members, the vector constructor and the
// identity-matrix constructor are inferred. The weak this-adjusting thunks
// after the initialiser (for the ISceneNode base at +32: IsDrawEnabled,
// IsVisible, Draw, BeginUpdate and the destructor) belong to the manager's
// table, which is emitted with its key function IsUsed; IsUsed is defined here
// only for that and is placed by particlesystem_manager_init.cpp (a file
// duplicate, like the table). ISceneNode's virtual functions are named by its table.
struct ShapeFile;

#include "game/CColor.h"

#include "game/CVector3.h"

// CParticleSystem: the base of every particle system (CPropertyParticleSystem, CInstancedParticleSystem), a render
// bin the particle system manager links per texture; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__15CParticleSystem holds CRenderBin's five slots (destructor overridden), then DeActivate
// .. ValidateBoundingBox below in the table's order; the slots of GetRenderType .. SetSeed are empty (pure: the
// derived classes define them; names and parameter types from __vt__23CPropertyParticleSystem). Out of line:
// the destructor, DeActivate, Terminate, GetTexture, UpdateSystem, RenderSystem, UpdateBoundingBox, IsVisible and
// the statics (particlesystem*.cpp). Weak in the original (inline there), only declared here: IsActive, IsEmitting,
// IsBoundingBoxValid, IsMoving, HasRotation, the empty setters, SetLocalToWorld, SetSystemInitialVelocity and
// ValidateBoundingBox; their placing fragments define them __declspec(weak) (as CSoldierObject::SetMood). There is
// no constructor symbol: the constructor is inline in the original (CPropertyParticleSystem's inlines it); the
// files that need it keep their view until a header carries it.
//
// Inferred, not in any mangled name: the result types (from the defining fragments; CPropertyParticleSystem's
// getters for the pure slots; GetEmmisionRate/GetEmmisionDelay are int: UpdateSystem uses their results without
// sign-extending them, and the getters' lha of a short field is the same code either way), and the data members:
// the bounding boxes and centre (particlesystem_visible, particlesystem_emit), the texture bin (+0x74,
// CParticleSystemTextureBin.h; GetTexture returns its shape file, the ShapeFile that SetTexture takes), the tick
// counters (particlesystem_texture) and the flag bits (particlesystem.cpp). 0x8c bytes of members; sizeof is 0x90
// (CVector3 is 8-aligned), so the derived classes' members start at +0x90 (particlesystem_emit). The table is
// emitted with the destructor (the first declared out-of-line virtual): particlesystem_cparticlesystem_dtor; units
// that define the destructor again to inline it, as the original file did, list it and the table as file duplicates.
/* include/game/CParticleSystem.h with two result types this function shows (GetRenderType: int, no clrlwi
   after the call; RenderSystem: bool, li r3,1 on both returns); the header says unsigned char and void. */
#ifndef GAME_CPARTICLESYSTEM_H
#define GAME_CPARTICLESYSTEM_H

#include "game/CRenderBin.h"

// CVector3 must be complete before this header (the shared game/CVector3.h, or a file's own view).
class CMatrix;
class CColor;
class ShapeFile;
class CDmaPacket;
class CDrawContext;
class CRenderList;
class CScreen;
class CScene;
class CParticleSystemTextureBin;

class CParticleSystem : public CRenderBin {
public:
    enum ERenderType {};

    virtual ~CParticleSystem();
    virtual void DeActivate();
    virtual void Terminate();
    virtual bool IsActive() const;
    virtual bool IsEmitting() const;
    virtual bool IsBoundingBoxValid() const;
    virtual bool IsMoving() const;
    virtual bool HasRotation() const;
    virtual ShapeFile* GetTexture() const;
    virtual int GetRenderType() const = 0;
    virtual int GetSeed() const = 0;
    virtual int GetEmmisionRate() const = 0;
    virtual int GetEmmisionDelay() const = 0;
    virtual float GetSystemLifetime() const = 0;
    virtual float GetParticleLifetime() const = 0;
    virtual void GetLocalToWorld(CMatrix&) const = 0;
    virtual void GetSystemInitialVelocity(CVector3&) const = 0;
    virtual void GetSystemAcceleration(CVector3&) const = 0;
    virtual void GetParticleColor(CColor&, CColor&, CColor&, CColor&) const = 0;
    virtual void GetParticleSize(CVector3&, CVector3&, float&) const = 0;
    virtual void GetParticlePosition(CVector3&, CVector3&) const = 0;
    virtual void GetParticleVelocity(CVector3&, CVector3&) const = 0;
    virtual void GetParticleAcceleration(CVector3&) const = 0;
    virtual void GetParticleRotation(float&, float&) const = 0;
    virtual void GetParticleAlpha(float&, float&, float&) const = 0;
    virtual bool GetFogEnable() const = 0;
    virtual void SetSeed(int) = 0;
    virtual void SetRenderType(ERenderType);
    virtual void SetTexture(ShapeFile*);
    virtual void SetLocalToWorld(const CMatrix&);
    virtual void SetEmmisionRate(float);
    virtual void SetEmmisionDelay(float);
    virtual void SetSystemLifetime(float);
    virtual void SetParticleLifetime(float);
    virtual void SetSystemInitialVelocity(CVector3);
    virtual void SetSystemAcceleration(CVector3);
    virtual void SetParticleColor(CColor, CColor);
    virtual void SetParticleSize(CVector3, CVector3, float);
    virtual void SetParticlePosition(CVector3, CVector3);
    virtual void SetParticleVelocity(CVector3, CVector3);
    virtual void SetParticleAcceleration(CVector3);
    virtual void SetFogEnable(bool);
    virtual void UpdateSystem(float);
    virtual bool RenderSystem(CDmaPacket&);
    virtual void UpdateBoundingBox();
    virtual bool IsVisible(CDrawContext&);
    virtual void ValidateBoundingBox(bool);

    static CParticleSystem* Create(void*);
    static CParticleSystem* Create(unsigned long);
    static void Register(void*, int);
    static void Register(ShapeFile*);
    static void Reset();
    static void InitClass(CRenderList*, CScreen*, CScene*);

    CVector3 m_boundsMin;                       // +0x20
    CVector3 m_boundsMax;
    CVector3 m_localMin;
    CVector3 m_localMax;
    CVector3 m_center;
    float m_cameraDistSq;                       // +0x70
    CParticleSystemTextureBin* m_textureBin;
    float m_activationTicks;
    float m_deactivationTicks;
    float m_emitTicks;                          // +0x80
    float m_ticks;
    unsigned char m_active : 1;                 // +0x88
    unsigned char m_emitting : 1;
    unsigned char m_boundingBoxValid : 1;
    unsigned char m_moving : 1;
    unsigned char m_hasRotation : 1;
    unsigned char m_flags : 3;
};

#endif


__declspec(weak) bool CParticleSystem::IsEmitting() const {
    return m_emitting;
}

__declspec(weak) void CParticleSystem::SetRenderType(ERenderType) {
}

__declspec(weak) void CParticleSystem::SetTexture(ShapeFile*) {
}

__declspec(weak) void CParticleSystem::SetEmmisionRate(float) {
}

__declspec(weak) void CParticleSystem::SetEmmisionDelay(float) {
}

__declspec(weak) void CParticleSystem::SetSystemLifetime(float) {
}

__declspec(weak) void CParticleSystem::SetParticleLifetime(float) {
}

__declspec(weak) void CParticleSystem::SetParticleColor(CColor, CColor) {
}

__declspec(weak) void CParticleSystem::SetParticleSize(CVector3, CVector3, float) {
}

__declspec(weak) void CParticleSystem::SetParticlePosition(CVector3, CVector3) {
}

__declspec(weak) void CParticleSystem::SetParticleVelocity(CVector3, CVector3) {
}

__declspec(weak) void CParticleSystem::SetParticleAcceleration(CVector3) {
}

__declspec(weak) void CParticleSystem::SetFogEnable(bool) {
}

__declspec(weak) void CParticleSystem::SetSystemAcceleration(CVector3) {
}

class CDmaTag;
class CDmaPacket;
class CDrawContext;
class CCollision;
class CBullet;
class CLight;
struct BSObject;

#include "game/CMatrix.h"

#include "game/ISceneNode.h"

#include "game/CRenderBin.h"

// No Render of its own: the manager's table (0x801848d4) lists CRenderBin::Render.
// Link is declared (its weak default is in compartment_bins.cpp) so that this class's
// weak table is not emitted here.
#include "game/CUcodeRenderBin.h"

class CParticleSystemManager : public CUcodeRenderBin, public ISceneNode {
public:
    virtual bool IsUsed();
    virtual void Init();
    CParticleSystemManager()
        : data54(0), data58(0), data5c(0), data60(0), data64(0), data68(0), data6c(0), data70(0), data74(0),
          data78(0) {
        m_priority = 7;
    }
    virtual ~CParticleSystemManager();
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual bool IsDrawEnabled() const;
    virtual void BeginUpdate(float);

    float GetCurrentTicks() const { return *(const float*)unknown44; }
    int unknown44[4];
    int data54;
    int data58;
    int data5c;
    int data60;
    int data64;
    int data68;
    int data6c;
    int data70;
    int data74;
    int data78;
};

/* The manager's key function (declared first: inferred); its matched copy
   is placed by particlesystem_manager_init.cpp. Defining it here emits the
   table and the this-adjusting thunks after the initialiser. */
bool CParticleSystemManager::IsUsed() {
    return m_children != 0;
}

static CMatrix g_ModelToScreenMatrix(true);
static CVector3 g_XAxis;
static CVector3 g_YAxis;
static CVector3 g_ZAxis;
static CMatrix g_WorldToCamera;
static CParticleSystemManager g_ParticleSystemManager;
static CVector3 vCameraForward(0.0f, 0.0f, -1.0f);


#include <dolphin/gx.h>
extern "C" double sin(double);
extern "C" double cos(double);
extern int g_RenderTypeCache;
extern int g_ParticleCounter;
extern int g_ParticleCounterMax;
struct FogView {
    unsigned char unknown00[0x48];
    float m_end;
    int m_type;
};
extern FogView* g_pFog;
extern bool g_bAllowRotation;
extern bool g_bInMultiplayerMode;
extern int g_CurrentSeed;
class CShellMenu {
public:
    unsigned int Get_currentMission();
    unsigned char unknown[0x19dc];
};
extern CShellMenu g_Shell;

/* inferred: a 3x3 matrix view */
struct CMatrix33 {
    float* operator[](int i) { return ((float*)this) + 3 * i; }
    float e[3][3];
};

static inline short Random() { g_CurrentSeed = g_CurrentSeed * 1103515245 + 12345; return g_CurrentSeed & 0x7fff; }
static inline float RandomFloat() { float r = Random(); r *= 1.0f / 32767.0f; return r; }

static inline void RotateByRows(CVector3& r, const CMatrix& t, CVector3 v) {
    r.d.v[0] = v.d.v[0] * t.right.d.v[0] + v.d.v[1] * t.right.d.v[1] + v.d.v[2] * t.right.d.v[2];
    r.d.v[1] = v.d.v[0] * t.front.d.v[0] + v.d.v[1] * t.front.d.v[1] + v.d.v[2] * t.front.d.v[2];
    r.d.v[2] = v.d.v[0] * t.up.d.v[0] + v.d.v[1] * t.up.d.v[1] + v.d.v[2] * t.up.d.v[2];
}

bool CParticleSystem::RenderSystem(CDmaPacket&) {
    CVector3 sizeLow, sizeHigh, sizeRange;
    CVector3 spawnLow, spawnHigh, spawnRange;
    CVector3 velLow, velHigh, velRange;
    CVector3 pull, accel, drift;
    CVector3 birth, deathBase, birthRange, deathRange;
    CVector3 right, up;
    CVector3 offset, force, spawn, vel, color, size, centre, a, b;
    float growth;
    bool rotate = HasRotation(); rotate &= g_bAllowRotation;
    int renderType = GetRenderType();
    if (renderType != g_RenderTypeCache) {
        g_RenderTypeCache = renderType;
        switch (renderType) {
        default:
            GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)5, (GXLogicOp)5);
            break;
        case 0:
            GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)1, (GXLogicOp)5);
            break;
        case 1:
            GXSetBlendMode((GXBlendMode)3, (GXBlendFactor)1, (GXBlendFactor)1, (GXLogicOp)5);
            break;
        }
    }
    GXSetCullMode(GX_CULL_NONE);
    CMatrix toWorld;

    GetLocalToWorld(toWorld);
    float now = g_ParticleSystemManager.GetCurrentTicks();
    int delay = GetEmmisionDelay();
    int count = GetEmmisionRate();
    float lifetime = GetParticleLifetime();
    float life = 60.0f * lifetime;
    float endTime = m_ticks;
    if (!m_emitting && m_ticks > m_deactivationTicks)
        endTime = m_deactivationTicks;
    if (g_Shell.Get_currentMission() == 6 && !g_bInMultiplayerMode)
        count >>= 1;
    CColor c0(0, 0, 0, 0x80), c1(0, 0, 0, 0x80), c2(0, 0, 0, 0x80), c3(0, 0, 0, 0x80);

    int seed = GetSeed();
    GetParticleSize(sizeLow, sizeHigh, growth);
    GetParticlePosition(spawnLow, spawnHigh);
    GetParticleVelocity(velLow, velHigh);
    GetSystemInitialVelocity(pull);
    GetSystemAcceleration(accel);
    GetParticleAcceleration(drift);
    GetParticleColor(c0, c1, c2, c3);
    float rotLow, rotHigh;
    GetParticleRotation(rotLow, rotHigh);
    float a0, a1, a2;
    GetParticleAlpha(a0, a1, a2);

    if (g_pFog->m_type) {
        float z = g_WorldToCamera.pos.d.v[2] + (toWorld.pos.d.v[0] * g_WorldToCamera.right.d.v[2] + toWorld.pos.d.v[1] * g_WorldToCamera.front.d.v[2] + toWorld.pos.d.v[2] * g_WorldToCamera.up.d.v[2]);
        z *= -1.0f;
        float x = g_WorldToCamera.pos.d.v[0] + (toWorld.pos.d.v[0] * g_WorldToCamera.right.d.v[0] + toWorld.pos.d.v[1] * g_WorldToCamera.front.d.v[0] + toWorld.pos.d.v[2] * g_WorldToCamera.up.d.v[0]);
        x *= -1.0f;
        float fadeEnd = 2.0f * g_pFog->m_end;
        float fadeStart = (9.0f * fadeEnd) / 10.0f;
        fadeStart *= fadeStart;
        fadeEnd *= fadeEnd;
        float distance = x * x + z * z;
        if (distance > fadeStart) {
            float fade;
            if (distance < fadeEnd)
                fade = 1.0f - (distance - fadeStart) / (fadeEnd - fadeStart);
            else
                fade = 0.0f;
            if (fade == 0.0f)
                return true;
            a0 *= fade;
            a1 *= fade;
            a2 *= fade;
        }
    }

    float seconds;
    float spin = 3.1415927f * (2.0f * lifetime);
    growth -= 1.0f;
    sizeLow.d.c.y *= 0.7f;
    sizeHigh.d.c.y *= 0.7f;
    sizeRange.Sub(sizeHigh, sizeLow);
    spawnRange.Sub(spawnHigh, spawnLow);
    velRange.Sub(velHigh, velLow);
    rotLow *= spin;
    rotHigh *= spin;
    float rotRange = rotHigh - rotLow;
    ((float*)&birth)[0] = c0.r;
    ((float*)&birth)[1] = c0.g;
    ((float*)&birth)[2] = c0.b;
    ((float*)&birth)[3] = a0;
    birthRange.Sub(CVector3(c1.r, c1.g, c1.b), birth);
    ((float*)&deathBase)[1] = c2.g;
    ((float*)&deathBase)[0] = c2.r;
    ((float*)&birthRange)[3] = a1 - a0;
    ((float*)&deathBase)[2] = c2.b;
    ((float*)&deathRange)[3] = a2 - a2;
    ((float*)&deathBase)[3] = a2;
    deathRange.Sub(CVector3(c3.r, c3.g, c3.b), deathBase);
    float elapsed = now - m_emitTicks;
    float age = elapsed / life;
    seconds = elapsed / 60.0f;
    float secondsStep = -(float)delay / 60.0f;
    float ageStep = -(float)delay / life;
    float emitTime = (m_emitTicks - m_activationTicks) / 60.0f;
    float emitStep = (float)delay / 60.0f;
    CMatrix toCamera(g_WorldToCamera);
    toCamera.Multiply(toWorld, toCamera);
    float gc[3][4];
    toCamera.GetGAMECUBEMatrix34(gc);
    GXLoadPosMtxImm(gc, 3);
    GXSetCurrentMtx(3);

    RotateByRows(right, toWorld, g_XAxis);
    RotateByRows(up, toWorld, g_YAxis);
    CVector3 axis;
    RotateByRows(axis, toWorld, g_ZAxis);

    g_CurrentSeed = seed;
    float zero = 0.0f, one = 1.0f;
    for (int gen = (int)m_emitTicks; (float)gen <= endTime; gen += delay) {
        float emit2 = emitTime * emitTime;
        float seconds2 = seconds * seconds;
        offset.Scale(pull, emitTime);
        CVector3 acc;
        acc.Scale(accel, emit2);
        force.Scale(drift, seconds2);
        offset += acc;
        float scale = 0.5f * (growth * age + 1.0f);
        GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
        float youth = 1.0f - age;
        for (int i = 0; i < count; i++) {
            spawn.d.v[0] = spawnLow.d.v[0] + spawnRange.d.v[0] * RandomFloat();
            spawn.d.v[1] = spawnLow.d.v[1] + ((float*)&spawnRange)[1] * RandomFloat();
            spawn.d.v[2] = spawnLow.d.v[2] + spawnRange.d.v[2] * RandomFloat();
            ((float*)&vel)[0] = velLow.d.v[0] + ((float*)&velRange)[0] * RandomFloat();
            ((float*)&vel)[1] = ((float*)&velLow)[1] + ((float*)&velRange)[1] * RandomFloat();
            ((float*)&vel)[2] = ((float*)&velLow)[2] + velRange.d.v[2] * RandomFloat();
            float mixA = RandomFloat();
            float mixB = RandomFloat();
            ((float*)&color)[0] = youth * (((float*)&birth)[0] + birthRange.d.v[0] * mixA) + age * (((float*)&deathBase)[0] + ((float*)&deathRange)[0] * mixB);
            ((float*)&color)[1] = youth * (birth.d.v[1] + birthRange.d.v[1] * mixA) + age * (((float*)&deathBase)[1] + ((float*)&deathRange)[1] * mixB);
            ((float*)&color)[2] = youth * (birth.d.v[2] + ((float*)&birthRange)[2] * mixA) + age * (((float*)&deathBase)[2] + deathRange.d.v[2] * mixB);
            ((float*)&color)[3] = youth * (birth.d.v[3] + ((float*)&birthRange)[3] * mixA) + age * (((float*)&deathBase)[3] + ((float*)&deathRange)[3] * mixB);
            size.d.v[0] = sizeLow.d.v[0] + ((float*)&sizeRange)[0] * RandomFloat();
            size.d.v[1] = sizeLow.d.v[1] + sizeRange.d.v[1] * RandomFloat();
            ((float*)&centre)[0] = ((float*)&offset)[0] + (((float*)&spawn)[0] + (vel.d.v[0] * seconds + force.d.v[0]));
            ((float*)&centre)[1] = ((float*)&offset)[1] + (((float*)&spawn)[1] + (vel.d.v[1] * seconds + force.d.v[1]));
            ((float*)&centre)[2] = offset.d.v[2] + (spawn.d.v[2] + (((float*)&vel)[2] * seconds + ((float*)&force)[2]));
            float angle = age * (rotLow + rotRange * RandomFloat());
            if (!rotate) {
                float w = scale * ((float*)&size)[0];
                ((float*)&a)[0] = ((float*)&right)[0] * w;
                ((float*)&a)[1] = ((float*)&right)[1] * w;
                ((float*)&a)[2] = ((float*)&right)[2] * w;
                float h = scale * ((float*)&size)[1];
                ((float*)&b)[0] = ((float*)&up)[0] * h;
                ((float*)&b)[1] = ((float*)&up)[1] * h;
                ((float*)&b)[2] = ((float*)&up)[2] * h;
            } else {
                float s = sin(angle);
                float c = cos(angle);
                float k = 1.0f - c;
                CMatrix33 m;
                m[0][0] = k * axis.d.v[0] * axis.d.v[0] + c;
                m[0][1] = k * axis.d.v[0] * axis.d.v[1] - s * axis.d.v[2];
                m[0][2] = s * axis.d.v[1] + k * axis.d.v[0] * axis.d.v[2];
                m[1][0] = s * axis.d.v[2] + k * axis.d.v[0] * axis.d.v[1];
                m[1][1] = axis.d.v[1] * (k * axis.d.v[1]) + c;
                m[1][2] = axis.d.v[2] * (k * axis.d.v[1]) - s * axis.d.v[0];
                m[2][0] = k * axis.d.v[0] * axis.d.v[2] - s * axis.d.v[1];
                m[2][1] = s * axis.d.v[0] + axis.d.v[2] * (k * axis.d.v[1]);
                m[2][2] = axis.d.v[2] * (k * axis.d.v[2]) + c;
                float w = scale * ((float*)&size)[0];
                ((float*)&a)[0] = w * (((float*)&right)[0] * m[0][0] + ((float*)&right)[1] * m[0][1] + ((float*)&right)[2] * m[0][2]);
                ((float*)&a)[1] = w * (((float*)&right)[0] * m[1][0] + ((float*)&right)[1] * m[1][1] + ((float*)&right)[2] * m[1][2]);
                ((float*)&a)[2] = w * (((float*)&right)[0] * m[2][0] + ((float*)&right)[1] * m[2][1] + ((float*)&right)[2] * m[2][2]);
                float h = scale * ((float*)&size)[1];
                ((float*)&b)[0] = h * (((float*)&up)[0] * m[0][0] + ((float*)&up)[1] * m[0][1] + ((float*)&up)[2] * m[0][2]);
                ((float*)&b)[1] = h * (((float*)&up)[0] * m[1][0] + ((float*)&up)[1] * m[1][1] + ((float*)&up)[2] * m[1][2]);
                ((float*)&b)[2] = h * (((float*)&up)[0] * m[2][0] + ((float*)&up)[1] * m[2][1] + ((float*)&up)[2] * m[2][2]);
            }
            GXPosition3f32(((float*)&centre)[0] - ((float*)&a)[0] + ((float*)&b)[0], ((float*)&centre)[1] - ((float*)&a)[1] + ((float*)&b)[1], ((float*)&centre)[2] - ((float*)&a)[2] + ((float*)&b)[2]);
            GXColor4u8(color.d.v[0], color.d.v[1], color.d.v[2], color.d.v[3]);
            GXTexCoord2f32(zero, zero);
            GXPosition3f32(((float*)&centre)[0] + ((float*)&a)[0] + ((float*)&b)[0], ((float*)&centre)[1] + ((float*)&a)[1] + ((float*)&b)[1], ((float*)&centre)[2] + ((float*)&a)[2] + ((float*)&b)[2]);
            GXColor4u8(color.d.v[0], color.d.v[1], color.d.v[2], color.d.v[3]);
            GXTexCoord2f32(one, zero);
            GXPosition3f32(((float*)&centre)[0] + ((float*)&a)[0] - ((float*)&b)[0], ((float*)&centre)[1] + ((float*)&a)[1] - ((float*)&b)[1], ((float*)&centre)[2] + ((float*)&a)[2] - ((float*)&b)[2]);
            GXColor4u8(color.d.v[0], color.d.v[1], color.d.v[2], color.d.v[3]);
            GXTexCoord2f32(one, one);
            GXPosition3f32(((float*)&centre)[0] - ((float*)&a)[0] - ((float*)&b)[0], ((float*)&centre)[1] - ((float*)&a)[1] - ((float*)&b)[1], ((float*)&centre)[2] - ((float*)&a)[2] - ((float*)&b)[2]);
            GXColor4u8(color.d.v[0], color.d.v[1], color.d.v[2], color.d.v[3]);
            GXTexCoord2f32(zero, one);
            g_ParticleCounter++;
        }
        seconds += secondsStep;
        age += ageStep;
        emitTime += emitStep;
    }
    GXSetCurrentMtx(0);
    return true;
}
