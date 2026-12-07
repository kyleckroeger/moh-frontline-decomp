// A fragment of scene.cpp (0x800da8f4): CScene::Update. It expires the
// collision exclusions (+280; an entry whose value reaches zero flags both
// players and is erased), runs the nodes' BeginUpdate, ConstrainVelocity,
// UpdateAI and CommitAI passes, then steps the non-bullet nodes through
// AttemptUpdate/DetectSlowCollisions/CommitUpdate in slices of at most
// MAX_TIME_STEP (a collision shortens the slice to the time of impact;
// a slice under 1/64 resets the moving nodes and ends the update), and
// finally moves the bullets with DetectFastCollisions. The queued node
// commands (+304) run after every pass. Each pass is timed into a profile
// bin. CScene, ISceneNode, the As* accessors and the virtual functions are
// named by the symbols (slots from __vt__10ISceneNode); the members, the
// profile bins and the command record are
// inferred views, as in scene_now.cpp and scene_fast.cpp; the moving node's slot +0xe0 is
// IMovingSceneNode::Halt (its weak copy is a weak duplicate), the player flag CPlayerObject::m_collided. The iterator
// destructors are the weak copies placed by scene_veciter_dtor.cpp and
// scene_vecconst_dtor.cpp. The rest of the file is not part of this unit.
extern "C" unsigned long OSGetTick();

struct SProfileBin {
    int m_id;
    int m_values[5];
};

extern SProfileBin g_ProfileBins[31];
extern long g_updateTime;

class CDrawContext;
class CMatrix;
class CVector3;
class CCollision;
class CBullet;
class CPlayerObject;


#include "game/ISceneNode.h"


#include "game/IMovingSceneNode.h"
#include "game/CBullet.h"
#include "game/CPlayerObject.h"

#include "game/CCollision.h"


struct SExclusionEntry {
    const ISceneNode* m_first;
    const ISceneNode* m_second;
    float m_value;
};

#include "game/DwiContainers.h"

static const float MAX_TIME_STEP = 1.0f;

class CScene {
public:
    struct SModCommand {
        void (CScene::*m_fn)(ISceneNode*);
        ISceneNode* m_node;
    };

    void Update(float);
    bool DetectSlowCollisions(float, float&);
    bool DetectFastCollisions(float);

    void ProcessCommands() {
        m_updating = false;
        for (SModCommand* cmd = m_commands.begin(); cmd != m_commands.end(); cmd++) {
            SModCommand c = *cmd;
            (this->*c.m_fn)(c.m_node);
        }
        m_commands.clear();
    }

    ISceneNode* m_head;
    ISceneNode* m_tail;
    ISceneNode* m_players[4];
    ISceneNode* m_world;
    ISceneNode* m_camera;
    unsigned char unknown020[40];
    bool m_updating;
    unsigned char unknown049[3];
    int m_playerCount;
    unsigned char unknown050[184];
    dwi::vector<CCollision> m_collisions;
    dwi::fast_vec<SExclusionEntry> m_exclusions;
    dwi::fast_vec<SModCommand> m_commands;
    unsigned char unknown148[8];
};

void CScene::Update(float dt) {
    g_ProfileBins[2].m_values[1] -= OSGetTick();
    static bool isCSFWarningEnabled = true;
    if (dt == 0.0f)
        return;
    if (dt > 6.0f)
        dt = 6.0f;
    SExclusionEntry* it = m_exclusions.begin();
    while (it != m_exclusions.end()) {
        if (it->m_value == 0.0f) {
            CPlayerObject* a = (CPlayerObject*)it->m_first->AsPlayerObject();
            CPlayerObject* b = (CPlayerObject*)it->m_second->AsPlayerObject();
            if (a)
                a->m_collided = true;
            if (b)
                b->m_collided = true;
            m_exclusions.erase(it);
        } else {
            if (it->m_value > 0.0f) {
                it->m_value -= (int)dt;
                if (it->m_value < 0.0f)
                    it->m_value = 0.0f;
            }
            it++;
        }
    }
    float time;
    ISceneNode* node;
    m_updating = true;
    g_ProfileBins[3].m_values[1] -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->BeginUpdate(dt);
    g_ProfileBins[3].m_values[1] += OSGetTick();
    g_ProfileBins[3].m_values[4]++;
    g_ProfileBins[4].m_values[1] -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->ConstrainVelocity();
    g_ProfileBins[4].m_values[1] += OSGetTick();
    g_ProfileBins[4].m_values[4]++;
    g_ProfileBins[5].m_values[1] -= OSGetTick();
    g_ProfileBins[6].m_values[1] -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->UpdateAI(dt);
    g_ProfileBins[6].m_values[1] += OSGetTick();
    g_ProfileBins[6].m_values[4]++;
    g_ProfileBins[7].m_values[1] -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->CommitAI();
    ProcessCommands();
    g_ProfileBins[5].m_values[1] += OSGetTick();
    g_ProfileBins[5].m_values[4]++;
    g_ProfileBins[7].m_values[1] += OSGetTick();
    g_ProfileBins[7].m_values[4]++;
    g_ProfileBins[8].m_values[1] -= OSGetTick();
    g_ProfileBins[9].m_values[1] -= OSGetTick();
    g_updateTime -= OSGetTick();
    float step = dwi::min(dt, MAX_TIME_STEP);
    int count = (int)(dt / (1.0f / 64.0f)) + 1;
    float cur = 0.0f;
    float end = step;
    float prev = dt;
    for (int i = 1; i <= count; i++) {
        float slice = end - cur;
        if (slice > step) {
            slice = step;
            end = cur + step;
        }
        if (slice < 1.0f / 64.0f)
            goto tooSmall;
        m_updating = true;
        for (node = m_head; node; node = node->m_sceneNext) {
            if (!node->AsBullet())
                node->AttemptUpdate(slice);
        }
        float fraction = 1.0f;
        if (DetectSlowCollisions(slice, fraction)) {
            prev = end;
            end = slice * fraction + cur;
        } else {
            if (m_collisions.size()) {
                for (dwi::vec_const_iter<CCollision> c = m_collisions.begin(); c != m_collisions.end(); ++c) {
                    c->m_first->OnCollision(*c);
                    c->m_second->OnCollision(*c);
                }
            }
            for (node = m_head; node; node = node->m_sceneNext) {
                if (!node->AsBullet())
                    node->CommitUpdate();
            }
            if (dt - end < 1.0f / 64.0f) {
                ProcessCommands();
                break;
            }
            cur = end;
            end = prev;
            prev = dt;
        }
        ProcessCommands();
    }
    g_ProfileBins[9].m_values[1] += OSGetTick();
    g_ProfileBins[9].m_values[4]++;
    g_ProfileBins[10].m_values[1] -= OSGetTick();
    time = dt;
    isCSFWarningEnabled = true;
    m_updating = true;
    for (node = m_head; node; node = node->m_sceneNext) {
        if (node->AsBullet())
            node->AttemptUpdate(time);
    }
    if (DetectFastCollisions(time)) {
        for (dwi::vec_const_iter<CCollision> c = m_collisions.begin(); c != m_collisions.end(); ++c) {
            ISceneNode* other = c->m_second;
            CBullet* bullet = c->m_first->AsBullet();
            if (!bullet)
                bullet = other->AsBullet();
            else if (other->AsBullet())
                continue;
            bullet->AttemptUpdate(c->m_time);
            bullet->OnCollision(*c);
        }
    }
    for (node = m_head; node; node = node->m_sceneNext) {
        if (node->AsBullet())
            node->CommitUpdate();
    }
    ProcessCommands();
    g_ProfileBins[10].m_values[1] += OSGetTick();
    g_ProfileBins[10].m_values[4]++;
    goto done;
tooSmall:
    if (isCSFWarningEnabled)
        isCSFWarningEnabled = false;
    m_updating = true;
    for (node = m_head; node; node = node->m_sceneNext) {
        IMovingSceneNode* moving = node->AsMovingNode();
        if (moving)
            moving->Halt();
        node->AttemptUpdate(0.0f);
        node->CommitUpdate();
    }
    ProcessCommands();
done:
    g_updateTime += OSGetTick();
    g_ProfileBins[2].m_values[1] += OSGetTick();
    g_ProfileBins[2].m_values[4]++;
    g_ProfileBins[8].m_values[1] += OSGetTick();
    g_ProfileBins[8].m_values[4]++;
}
