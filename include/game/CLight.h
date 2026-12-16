// CLight: a dynamic light in the scene (a moving scene node holding a GX light object, its transform, colour,
// spot angle and range); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (IMovingSceneNode), the member functions and the statics (mangled names;
// light.cpp defines them; EDefaultLights from SetDefaultLight's mangled name) and the table's overrides. Inferred,
// not in any mangled name: the data (light.cpp's view; +0x24/+0x28 are the scene's light-list links, scene.cpp's
// names; +0xc4 the range, which animated/compartment.cpp read as the radius), the result types, and the inline
// constructor and helpers, which only light.cpp uses: declared inline here and defined there (decision (z3)).
// light.cpp itself keeps its own view for now (its file-private CVector3, question 17).
#ifndef GAME_CLIGHT_H
#define GAME_CLIGHT_H

#include "game/IMovingSceneNode.h"
#include "game/CMatrix.h"

class CColor;
class CScene;
class CDrawContext;
struct BPDLightVolume;

class CLight : public IMovingSceneNode {
public:
    enum EDefaultLights {};

    inline CLight();
    virtual void MarkForDestruction(int);
    virtual ~CLight();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void GetTMLocalToWorld(CMatrix&) const;
    virtual void GetPosition(CVector3&) const;
    virtual void GetRightward(CVector3&) const;
    virtual void GetForward(CVector3&) const;
    virtual void GetUpward(CVector3&) const;
    virtual bool IsVisible(CDrawContext&) const;
    virtual CLight* AsLight() { return this; }
    virtual const CLight* AsLight() const { return this; }
    virtual void Reset();
    virtual void SetTMLocalToWorld(const CMatrix&);
    virtual void PreTransform(const CMatrix&);
    virtual void Transform(const CMatrix&);
    virtual void Move(CVector3);
    virtual void Rotate(CVector3, float);
    virtual void Pitch(float);
    virtual void Roll(float);
    virtual void Yaw(float);
    virtual void SetPosition(CVector3);
    virtual void SetBasis(CVector3, CVector3, CVector3);
    virtual void Orthonormalize();

    static BPDLightVolume* GetDefaultLightVolume();
    static CLight* Create(void*);
    static CLight* Create(unsigned long);
    static void Register(void*, int);
    static void ResetClass();
    static void InitClass(CScene*);
    static void SetDefaultLight(EDefaultLights, CVector3, CColor, float);

    inline void UpdateColor();
    inline void UpdateDirection();
    inline void UpdateAttenuation();
    inline void UpdateSpot();
    inline void SetRange(float);
    inline CVector3 UpRow() const;
    inline CVector3 ForwardRow() const;
    inline CVector3 RightRow() const;
    inline CVector3 PositionRow() const;

    CLight* m_prev;                             // +0x24
    CLight* m_next;                             // +0x28
#ifdef _DOLPHIN_GX_GXSTRUCT_H_
    GXLightObj m_light;                         // +0x2c
#else
    unsigned long m_light[16];
#endif
    unsigned char unknown6c[4];
    CMatrix m_tm;                               // +0x70
    float m_color[4];                           // +0xb0
    float m_spotAngle;                          // +0xc0
    float m_range;                              // +0xc4
    unsigned char unknownc8[8];
};

#endif
