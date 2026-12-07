// A fragment of static_obj.cpp (0x800b194c): CStaticObject's AnimUpdate
// (advances the frame counter at +532 - backwards when the reverse flag is
// set - by whole frame times; at the last frame it fires the animation's
// script event once and stops, otherwise it wraps around the frame count)
// and Init (takes the script rotation from the transform, sets the scale
// value to 1 and a value at +232 to 0.5, shows the object, clears the
// script motions, velocity, path state and two flags). CStaticObject,
// CMatrix, CQuaternion, CLightVolumeManager and CDrawContext are named by
// the mangled symbols; CStaticObject declares its virtual functions in the
// order of __vt__13CStaticObject (placeholders named by offset for the slots
// not used here), its members, the flag names and the mesh, key, extent and
// listener views are inferred, and the CVector3 view copies through a double
// pair as in player_weapon.cpp. The rest of the file is not part of this
// unit.


#include "game/CVector3.h"

#include "game/CMatrix.h"


#include "game/CQuaternion.h"


class BPDLightVolume;

#include "game/CStaticObject.h"


/* inferred: the draw context's transform pointer at +192 */
class CDrawContext {
public:
    unsigned char unknown000[192];
    CMatrix* m_localToWorld;
};

/* inferred: the object's mesh (+48), drawn through its slot +12 */
class MeshView {
public:
    virtual void unknown08();
    virtual void Draw(CDrawContext&, int);
    virtual void unknown10();
    virtual bool IsLit();
};

/* inferred: a motion key (32 bytes): position and rotation */
struct MotionKey {
    CVector3 m_position;
    CQuaternion m_rotation;
};

/* inferred: the other matrix listener, told through its slot +16 */
class MatrixListenerView {
public:
    virtual void unknown08();
    virtual void unknown0c();
    virtual void Update(void*, const CMatrix&);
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
    virtual void GetExtents(CVector3&, CVector3&) const;
};

/* inferred: a node of the scene's extent lists, its value at +8 */
struct ExtentNodeView {
    unsigned char unknown00[8];
    float m_value;
};




void CStaticObject::AnimUpdate(float dt) {
    if (m_frameCount && m_ticksPerFrame) {
        m_animTime += dt;
        while (m_animTime >= (float)m_ticksPerFrame) {
            m_animTime -= (float)m_ticksPerFrame;
            if (m_flag1e0_02)
                m_drawMode--;
            else
                m_drawMode++;
        }
        if (m_animLast) {
            if (m_drawMode >= m_animLast && !m_flag1e0_02) {
                if (m_animEvent != -1) {
                    TriggerScriptEvent(m_animEvent, 0, false);
                    m_animEvent = -1;
                }
                m_drawMode = m_animLast - 1;
                m_ticksPerFrame = 0;
            } else if (m_drawMode <= m_animLast && m_flag1e0_02) {
                if (m_animEvent != -1) {
                    TriggerScriptEvent(m_animEvent, 0, false);
                    m_animEvent = -1;
                }
                m_drawMode = m_animLast;
                m_ticksPerFrame = 0;
            }
        } else if (m_flag1e0_02) {
            while (m_drawMode < 0)
                m_drawMode += m_frameCount;
        } else {
            while (m_drawMode >= m_frameCount)
                m_drawMode -= m_frameCount;
        }
    }
}

void CStaticObject::Init() {
    m_animRotation.SetFromMatrix(m_matrix);
    m_value1b4 = 1.0f;
    m_drawEnabled = true;
    m_scriptValue = false;
    m_scriptMove = false;
    m_scriptTurn = false;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    m_pathState = 0;
    m_damageable = false;
    m_turnSlowdown = 0.5f;
    m_noSteer = false;
}
