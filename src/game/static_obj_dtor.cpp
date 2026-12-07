// A fragment of static_obj.cpp (0x800b1d64): the CStaticObject destructor
// (its virtual table pointer; the light-volume manager at +608 and the
// spline-path traversals at +176 and +136 destroyed; then the inline
// IMovingSceneNode and ISceneNode destructors and IObserver's; the object
// freed when asked) and the two constructors. Both run the scene-node base
// constructors (table pointers, eight cleared words), the transform's class
// initialisation, the two traversals and the light-volume manager; the mesh
// constructor keeps the mesh, its five integer arguments (in two groups of
// fields, with a flag bit set when the fifth is non-zero) and the motion
// frame, and the default one clears its own set of fields. The same body
// follows in both: the transform reset to identity, 1.9979998f (bits
// 0x3fffbe75) at +128, 0.5f at +232, -1 at +476 and further fields and flag
// bits cleared. The file name is this project's; the original record is
// static_obj.cpp, after static_obj_bounds.cpp. The classes, the nested
// MotionFrame type and the functions are named by the mangled symbols; the
// member positions come from the code, while their names, their types (the
// flags are one-bit bool fields: one is set from "!= 0") and the space
// between them are inferred. CStaticObject is the shared header's (its key
// function MarkForDestruction is in static_obj_type, so the table is not
// emitted here); the motion frame pointer is stored into m_keys through a
// pointer cast (the mangled name's CStaticObject::MotionFrame, MotionData.h's
// MotionKey).
// IMovingSceneNode's and ISceneNode's destructors are inline and their
// tables weak in the original, so the compiler's copies are weak duplicates,
// linked to the original copies. The float constants are items of the file's
// .sdata2 pool, linked at their original addresses.

#include "game/ISceneNode.h"

#include "game/IMovingSceneNode.h"

#include "game/CVector3.h"

#include "game/CMatrix.h"

#include "game/CStaticObject.h"

CStaticObject::~CStaticObject() {
}

CStaticObject::CStaticObject(CStaticMesh* mesh, int a, int b, int c, int d, int flag, MotionFrame* frame)
    : m_link(0), m_prev(0), m_next(0), m_mesh(mesh), m_script(0), m_drawEnabled(1), m_transformDelta(flag != 0),
      m_animMove(0), m_reverse(0), m_animEvent(-1), m_animStart(0), m_animLast(0), m_frameCount(a), m_animTime(0.0f), m_ticksPerFrame(b),
      m_animFrame(0), m_keyEvent(-1), m_startKey(0), m_lastKey(0), m_keyCount(c), m_keyTime(0.0f), m_keyFrames(d), m_key(0),
      m_keys((MotionKey*)frame) {
    m_matrix.Ident();
    m_speedScale = 1.9979998f; /* bits 0x3fffbe75 */
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_scriptTurn = 0;
    m_scriptMove = 0;
    m_turnTime = 0.0f;
    m_moveTime = 0.0f;
    m_collisionId = (EClsnId)-1;
    m_pathState = 0;
    m_damageable = 0;
    m_turnSlowdown = 0.5f;
    m_noSteer = 0;
    m_velocity.z = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.x = 0.0f;
    m_mechFlags = 0;
    m_dumped = 0;
    m_scriptHold = 0;
}

CStaticObject::CStaticObject()
    : m_link(0), m_prev(0), m_next(0), m_mesh(0), m_speed(0.0f), m_acceleration(0.0f), m_deceleration(0.0f), m_pathLeader(0), m_pathGap(0.0f), m_pathState(0), m_script(0), m_drawEnabled(1),
      m_reverse(0), m_animEvent(-1), m_animStart(0), m_animLast(0), m_frameCount(0), m_ticksPerFrame(0), m_animFrame(0) {
    m_matrix.Ident();
    m_speedScale = 1.9979998f; /* bits 0x3fffbe75 */
    m_worldVolume3 = 0;
    m_worldVolume = 0;
    m_localVolume3 = 0;
    m_localVolume = 0;
    m_scriptTurn = 0;
    m_scriptMove = 0;
    m_turnTime = 0.0f;
    m_moveTime = 0.0f;
    m_collisionId = (EClsnId)-1;
    m_pathState = 0;
    m_damageable = 0;
    m_turnSlowdown = 0.5f;
    m_noSteer = 0;
    m_velocity.z = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.x = 0.0f;
    m_mechFlags = 0;
    m_dumped = 0;
    m_scriptHold = 0;
}
