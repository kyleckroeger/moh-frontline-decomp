// A fragment of scene.cpp (0x800dc44c): CScene::Reset clears the scene's node
// and player pointers, the scene lists and counts (every word from m_world to
// m_lightCount; m_updating at +0x48 is left alone), empties the two extent
// lists (nodes back to each list's free list), the fast vectors and the
// collision vector (destroying each collision). CScene as include/game/CScene.h
// declares it; the order of the stores is the original's. The collision
// iterator's destructor, which this compiles as a weak copy, is discarded as a
// duplicate of the one in scene_veciter_dtor.cpp. The rest of the file is not
// part of this unit.
extern "C" void MEM_free(void*);

#include "game/CCollision.h"
#include "game/ISceneNode.h"
#include "game/DwiContainers.h"
#include "game/CScene.h"

void CScene::Reset() {
    m_playerCount = 0;
    m_players[0] = 0;
    m_players[1] = 0;
    m_players[2] = 0;
    m_players[3] = 0;
    m_head = 0;
    m_tail = 0;
    m_world = 0;
    m_camera = 0;
    m_staticHead = 0;
    m_staticTail = 0;
    m_animHead = 0;
    m_animTail = 0;
    m_lightHead = 0;
    m_lightTail = 0;
    m_nodeCount = 0;
    m_staticCount = 0;
    m_animCount = 0;
    m_lightCount = 0;
    m_lights.clear();
    m_shadows.clear();
    m_extentsX.clear();
    m_extentsY.clear();
    m_pairsX.clear();
    m_pairsY.clear();
    m_collisions.clear();
    m_exclusions.clear();
    m_commands.clear();
}
