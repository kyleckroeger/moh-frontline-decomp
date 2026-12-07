// A fragment of static_obj.cpp (0x800af7c0): CStaticObject's Stop- and
// StartMotionPlayback (clamps the key range, saves the starting rotation and
// position and, unless a flag defers it, jumps to the first key), PlayAnimation
// (clamps the frame range and records speed, range and event, reversing for a
// negative speed over a descending range), the light-volume forwards to its
// manager (+608), SetBasis (sets the transform's rows and refreshes the
// rotation at +384), SetPosition and SetTMLocalToWorld (also refreshing the
// rotation), forwarding to the object's transform
// (a CMatrix at +64). The animation fields and flag bits are inferred. The file
// name is this project's; the original record is static_obj.cpp and the functions
// around these are not reconstructed. CStaticObject and CMatrix's methods are named by
// the mangled symbols; CStaticObject is the shared header's and the motion keys are
// MotionData.h's MotionKey; the bodies are inferred from the calls, and the by-value
// row getter is an inferred inline helper.
#include "game/CVector3.h"

#include "game/CMatrix.h"


#include "game/MotionData.h"


#include "game/CStaticObject.h"

// view-only helper (ruling 11; inline in the original): the transform's position row, by value
static inline CVector3 PositionRow(const CStaticObject* o) { return o->m_matrix.pos; }

void CStaticObject::StopMotionPlayback() {
    m_animMove = 0;
}

void CStaticObject::StartMotionPlayback(int frame, int end, EBSEventEnum event) {
    if (!m_keys)
        return;
    if (frame < 0)
        frame = 0;
    if (frame >= m_keyCount)
        frame = m_keyCount - 1;
    if (end < 0)
        end = 0;
    if (end >= m_keyCount)
        end = m_keyCount;
    m_startKey = frame;
    m_key = frame;
    m_lastKey = end;
    m_keyEvent = event;
    m_keyRotation.SetFromMatrix(m_matrix);
    m_keyOffset = PositionRow(this);
    if (!m_transformDelta) {
        m_rotation = m_keys[m_key].m_rotation;
        m_position = m_keys[m_key].m_position;
        m_rotation.GetMatrix(m_matrix);
        m_matrix.SetPos(m_position);
    }
    m_animMove = 1;
}

void CStaticObject::PlayAnimation(int speed, int start, int end, EBSEventEnum event) {
    if (speed < 0 && start > end) {
        m_reverse = 1;
        speed = -speed;
    } else if (speed < 0) {
        m_reverse = 0;
        speed = 0;
    } else {
        m_reverse = 0;
    }
    if (start < 0)
        start = 0;
    if (start >= m_frameCount)
        start = m_frameCount - 1;
    if (end < 0)
        end = 0;
    if (end >= m_frameCount)
        end = m_frameCount;
    m_ticksPerFrame = speed;
    m_animStart = start;
    m_animFrame = start;
    m_animLast = end;
    m_animEvent = event;
}

BPDLightVolume* CStaticObject::GetLightVolume() {
    return m_lightVolumes.GetVolume();
}

void CStaticObject::ExitLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.RemoveVolume(volume);
}

void CStaticObject::EnterLightVolume(BPDLightVolume* volume) {
    m_lightVolumes.AddVolume(volume);
}

void CStaticObject::SetBasis(CVector3 right, CVector3 front, CVector3 up) {
    m_matrix.SetRight(right);
    m_matrix.SetFront(front);
    m_matrix.SetUp(up);
    m_animRotation.SetFromMatrix(m_matrix);
}

void CStaticObject::SetPosition(CVector3 position) {
    m_matrix.SetPos(position);
}

void CStaticObject::SetTMLocalToWorld(const CMatrix& tm) {
    m_matrix = tm;
    m_animRotation.SetFromMatrix(tm);
}
