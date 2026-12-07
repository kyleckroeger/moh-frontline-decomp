// A fragment of scene.cpp (0x800db9e0): CScene's immediate node changes, run
// directly or later from the queued commands (scene.cpp). RemoveNode_now
// unlinks a node that is in the scene from the node list and from the
// animated-object, static-object or light list it belongs to, removes its
// extents unless it is a light, and drops the collision exclusions (+280)
// that refer to it, flagging the players involved; AddNode_now links a node into
// the node list and the matching typed list and adds its extents unless it
// is a light; SetCamera_now and SetWorld_now replace the camera (+28; kept
// out of the lists in multiplayer) or world (+24) node; AddPlayer_now adds a
// player once. CScene, ISceneNode, CStaticObject and CPlayerObject are the
// shared headers' (the exclusion pair's nodes are const, so the players come
// from the const AsPlayerObject slot, +0xa0, cast to non-const; the flag is
// m_collided); the link/unlink helpers are declared inline in CScene.h and
// defined here (decision (z3)); IsNodeInScene, scene.cpp's own function at
// 0x800d8214 (placed by scene_query), is defined here before its use as a
// file duplicate, since the original inlines it. The animated-object and
// light list views are inferred. These functions are
// not inlined into the command functions in the original, so they are a
// separate unit here (deferred inlining in one TU would inline them).
// Compiled with deferred inlining, so the functions appear in reverse.
extern bool g_bInMultiplayerMode;

class CStaticObject;
class CPlayerObject;
class CAnimObject;
class CLight;

#include "game/ISceneNode.h"


#include "game/CPlayerObject.h"


// An entry of the scene's collision-exclusion vector at +280 (the view of
// scene_visit.cpp): the address-ordered node pair and a value.
struct SExclusionEntry {
    ISceneNode* m_first;
    ISceneNode* m_second;
    float m_value;
};

#include "game/DwiContainers.h"

class CAnimObject {
public:
    unsigned char unknown00[36];
    CAnimObject* m_prev;
    CAnimObject* m_next;
};

#include "game/CStaticObject.h"


class CLight {
public:
    unsigned char unknown00[36];
    CLight* m_prev;
    CLight* m_next;
};

#include "game/CScene.h"

// The node list's link helpers, declared inline in CScene.h (decision (z3)).
inline void CScene::Link(ISceneNode* node) {
    if (m_tail)
        m_tail->m_sceneNext = node;
    node->m_scenePrev = m_tail;
    if (!m_head)
        m_head = node;
    m_tail = node;
    m_nodeCount++;
}

inline void CScene::Unlink(ISceneNode* node) {
    ISceneNode* prev = node->m_scenePrev;
    ISceneNode* next = node->m_sceneNext;
    if (m_head == node)
        m_head = next;
    if (m_tail == node)
        m_tail = prev;
    if (prev)
        prev->m_sceneNext = next;
    if (next)
        next->m_scenePrev = prev;
    node->m_scenePrev = 0;
    node->m_sceneNext = 0;
    m_nodeCount--;
}

// scene.cpp's IsNodeInScene (placed by scene_query): the original's *_now functions in this file auto-inline it, so
// this fragment compiles it too, before its use (a file duplicate).
bool CScene::IsNodeInScene(const ISceneNode* node) const {
    if (!node)
        return false;
    if (m_head == node)
        return true;
    if (m_tail == node)
        return true;
    if (node->m_sceneNext)
        return true;
    if (node->m_scenePrev)
        return true;
    return false;
}


void CScene::AddPlayer_now(ISceneNode* node) {
    for (int i = 0; i < m_playerCount; i++) {
        if (node == m_players[i])
            return;
    }
    m_players[m_playerCount++] = (CPlayerObject*)node;
    Link(node);
    AddNodeExtents(*node);
}

void CScene::SetWorld_now(ISceneNode* world) {
    if (world == m_world)
        return;
    if (m_world) {
        Unlink(m_world);
        RemoveNodeExtents(*m_world);
    }
    if (world) {
        Link(world);
        AddNodeExtents(*world);
    }
    m_world = world;
}

void CScene::SetCamera_now(ISceneNode* camera) {
    if (camera == m_camera)
        return;
    if (m_camera && !g_bInMultiplayerMode) {
        Unlink(m_camera);
        RemoveNodeExtents(*m_camera);
    }
    if (camera && !g_bInMultiplayerMode) {
        Link(camera);
        AddNodeExtents(*camera);
    }
    m_camera = camera;
}

void CScene::AddNode_now(ISceneNode* node) {
    Link(node);
    CAnimObject* anim = node->AsAnimObject();
    CStaticObject* object = node->AsStaticObject();
    CLight* light = node->AsLight();
    if (anim) {
        if (m_animTail)
            m_animTail->m_next = anim;
        anim->m_prev = m_animTail;
        if (!m_animHead)
            m_animHead = anim;
        m_animTail = anim;
        m_animCount++;
    } else if (object) {
        if (m_staticTail)
            m_staticTail->m_next = object;
        object->m_prev = m_staticTail;
        if (!m_staticHead)
            m_staticHead = object;
        m_staticTail = object;
        m_staticCount++;
    } else if (light) {
        if (m_lightTail)
            m_lightTail->m_next = light;
        light->m_prev = m_lightTail;
        if (!m_lightHead)
            m_lightHead = light;
        m_lightTail = light;
        m_lightCount++;
    }
    if (!light)
        AddNodeExtents(*node);
}

void CScene::RemoveNode_now(ISceneNode* node) {
    if (!IsNodeInScene(node))
        return;
    Unlink(node);
    CStaticObject* object = node->AsStaticObject();
    CAnimObject* anim = node->AsAnimObject();
    CLight* light = node->AsLight();
    if (anim) {
        CAnimObject* next;
        CAnimObject* prev;
        prev = anim->m_prev;
        next = anim->m_next;
        if (m_animHead == anim)
            m_animHead = next;
        if (m_animTail == anim)
            m_animTail = prev;
        if (prev)
            prev->m_next = next;
        if (next)
            next->m_prev = prev;
        anim->m_prev = 0;
        anim->m_next = 0;
        m_animCount--;
    } else if (object) {
        CStaticObject* next;
        CStaticObject* prev;
        prev = object->m_prev;
        next = object->m_next;
        if (m_staticHead == object)
            m_staticHead = next;
        if (m_staticTail == object)
            m_staticTail = prev;
        if (prev)
            prev->m_next = next;
        if (next)
            next->m_prev = prev;
        object->m_prev = 0;
        object->m_next = 0;
        m_staticCount--;
    } else if (light) {
        CLight* next;
        CLight* prev;
        prev = light->m_prev;
        next = light->m_next;
        if (m_lightHead == light)
            m_lightHead = next;
        if (m_lightTail == light)
            m_lightTail = prev;
        if (prev)
            prev->m_next = next;
        if (next)
            next->m_prev = prev;
        light->m_prev = 0;
        light->m_next = 0;
        m_lightCount--;
    }
    if (!light)
        RemoveNodeExtents(*node);
    SExclusionEntry* it = m_exclusions.begin();
    while (it != m_exclusions.end()) {
        if (it->m_first == node || it->m_second == node) {
            CPlayerObject* a = (CPlayerObject*)it->m_first->AsPlayerObject();
            CPlayerObject* b = (CPlayerObject*)it->m_second->AsPlayerObject();
            if (a)
                a->m_collided = true;
            if (b)
                b->m_collided = true;
            m_exclusions.erase(it);
        } else {
            it++;
        }
    }
}
