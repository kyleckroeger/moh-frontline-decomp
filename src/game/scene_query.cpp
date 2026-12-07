// A fragment of scene.cpp (0x800d8214): CScene::IsNodeInScene (a node is in
// the scene if it is the first node or the second scene pointer, or if its
// own link pointers at +8 or +4 are set), GetPlayer (the player pointers
// from +8) and DetectSlowCollisions: it destroys the previous collisions,
// sweeps the extents, then walks the two sorted node-pair lists (+216, +240)
// in step; for each pair found in both that involves no bullet it tests a
// collision (pass-through disabled when a player is involved), keeps it when
// the test returns 2 and stops with 1 when it returns 3. The OSGetTick calls
// are the remains of timing code. CScene, ISceneNode, CCollision,
// CCDBObject, UNodePair and the functions are named by the symbols; the
// members, the pair layout (two nodes and an order byte over the 64-bit key)
// and the InvolvesBullet helper are inferred (CScene is non-virtual; see
// scene.cpp; ISceneNode's virtuals follow __vt__10ISceneNode). Deferred
// inlining lists the functions in reverse. The collision iterator's
// destructor, which this compiles as a weak copy, is discarded as a duplicate
// of the one in scene_veciter_dtor.cpp. The rest of the file is not part of
// this unit.

class CDrawContext;
class CMatrix;
class CVector3;
class CBullet;
class CPlayerObject;

extern "C" long OSGetTick();

class ISceneNode;

#include "game/CCollision.h"


class CCDBObject {
public:
    static void DisablePassThru(bool);
};

#include "game/DwiContainers.h"

class CCollision;
#include "game/ISceneNode.h"


#include "game/CScene.h"


bool CScene::DetectSlowCollisions(float dt, float& time) {
    UNodePair* aEnd;
    UNodePair* bEnd;
    long ticks = 0;
    bool result;
    UNodePair* a;
    UNodePair* b;

    OSGetTick();
    m_collisions.clear();
    SweepAllExtents();
    OSGetTick();
    result = false;
    a = m_pairsX.m_data;
    aEnd = m_pairsX.m_data + m_pairsX.m_size;
    b = m_pairsY.m_data;
    bEnd = m_pairsY.m_data + m_pairsY.m_size;
    while (a != aEnd && b != bEnd) {
        if (a->key == b->key) {
            if (!InvolvesBullet(*a)) {
                CCollision collision;
                collision.m_first = a->nodes.first;
                collision.m_second = a->nodes.second;
                collision.m_time = dt;
                collision.m_volume = a->nodes.order > 1 ? a->nodes.order - 1 : 0;
                bool passThru = false;
                if (collision.m_first->AsPlayerObject() || collision.m_second->AsPlayerObject()) {
                    CCDBObject::DisablePassThru(true);
                    passThru = true;
                }
                ticks -= OSGetTick();
                int status = collision.Test(time);
                ticks += OSGetTick();
                if (passThru)
                    CCDBObject::DisablePassThru(false);
                switch (status) {
                case 1:
                    break;
                case 2:
                    m_collisions.push_back(collision);
                    break;
                case 3:
                    result = true;
                    goto done;
                }
            }
            a++;
            b++;
        } else {
            if (a->key < b->key)
                a++;
            if (b->key < a->key)
                b++;
        }
    }
done:
    OSGetTick();
    OSGetTick();
    return result;
}

CPlayerObject* CScene::GetPlayer(int index) const {
    return m_players[index];
}

bool CScene::IsNodeInScene(const ISceneNode* node) const {
    if (!node)
        return false;
    if (m_head == node)
        return true;
    if (m_tail == node)
        return true;
    if (node->m_sceneNext)
        return true;
    return node->m_scenePrev != 0;
}
