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

#include "game/CParticleSystem.h"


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
class CUcodeRenderBin : public CRenderBin {
public:
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual ~CUcodeRenderBin() {}
};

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
