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

    inline CParticleSystem(); // defined inline by particlesystem.cpp, the one file that builds one (it reads the manager's clock)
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
    unsigned int m_active : 1;                 // +0x88
    unsigned int m_emitting : 1;
    unsigned int m_boundingBoxValid : 1;
    unsigned int m_moving : 1;
    unsigned int m_hasRotation : 1;
    unsigned int m_flags : 27;
};

#endif
