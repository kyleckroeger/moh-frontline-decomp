// One of AIObject.cpp's two units (0x8004eee0): CAIObject's destructor, its constructor and the empty destructor of
// CAIObjectParameters. The destructor drops the target as SetTarget(0) does, leaves the global list and deletes the search
// nodes; the constructor clears the members or sets their defaults (the parameters' come from their inline constructor).
// A unit of its own because in one file the compiler expands RemoveFromGlobalList in the destructor
// (research/notes/merge-AIObject.md). It uses deferred inlining with the functions in reverse image order: the empty
// destructor is expanded in CAIObject's destructor but called from the constructor's clean-up.
// The file name is this project's. The destructor is CAIObject's key function, so this unit is compiled with RTTI on and holds
// the class's virtual table and type information; the inline IsCrouching and IsPlayer are emitted elsewhere. The functions are
// named by the symbols; AdjustTargetedCount is inferred. The constants are entries of the file's .sdata2 pool.
#include "game/CAIObject.h"

// Inferred: the count of objects targeting this one and its value capped at 15 in the status (as in AIObject.cpp).
static inline void AdjustTargetedCount(CAIObject* object, int delta) {
    object->m_targetedCount += delta;
    if (object->m_targetedCount <= 15)
        object->m_status.m_values[8] = object->m_targetedCount;
    else
        object->m_status.m_values[8] = 15;
}

CAIObjectParameters::~CAIObjectParameters() {
}

CAIObject::CAIObject()
    : m_next(0), m_updateTime(0.0f), m_targetTime(0.0f), m_nonAITarget(false), m_target(0),
      m_flags(0), m_previousFlags(0), m_statusFlags(0), m_targetedCount(0), m_coverPoint(0), m_nextCoverCheck(0.0f),
      m_avoidObstacles(false), m_listObject(0), m_seekObject(0), m_inShadow(false) {
    m_obstacleAvoidance.m_owner = this;
    m_lookPointSet = false;
}

CAIObject::~CAIObject() {
    m_nonAITarget = false;
    if (m_target) {
        m_targetSeen = false;
        CAIObject* old = m_target;
        m_target = 0;
        if (m_parameters.m_moveMode == 8 || m_parameters.m_moveMode == 2) {
            if (m_arbitraryPointType == 1 || m_arbitraryPointType == 2)
                m_arbitraryPointType = 3;
        }
        if (old)
            AdjustTargetedCount(old, -1);
    }
    RemoveFromGlobalList();
    CSearchNode* node = (CSearchNode*)m_searchNodes.head;
    while (node) {
        m_searchNodes.RemoveElement(node);
        delete node;
        node = (CSearchNode*)m_searchNodes.head;
    }
}
