// scene.cpp: CScene, which holds every node of the level (lists of all nodes, static objects, animated objects and
// lights, the players, world and camera), updates and draws them, and finds their collisions. Changes asked for while
// the nodes are walked are queued (SModCommand) and run afterwards. Update splits the frame into steps of at most one
// tick: the moving nodes are advanced, the overlapping pairs found by sweeping the nodes' extents along x and y, and the
// step is cut short at the earliest collision; bullets are handled once per frame by DetectFastCollisions.
// The functions are in reverse order of their addresses (the file was compiled with deferred inlining).
// Inferred: member names, the inline helpers and everything marked so; the classes, functions and templates are named
// by symbols.
extern "C" {
#include <math.h>
unsigned long OSGetTick();
void MEM_free(void*);
}

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CPlane.h"
#include "game/CFrustum.h"
#include "game/ISceneNode.h"
#include "game/IMovingSceneNode.h"
#include "game/IVisitor.h"
#include "game/IVolume.h"
#include "game/CAnimObject.h"
#include "game/CBullet.h"
#include "game/CCamera.h"
#include "game/CCDBObject.h"
#include "game/CCollision.h"
#include "game/CDrawContext.h"
#include "game/CHierObject.h"
#include "game/CLight.h"
#include "game/CPlayerObject.h"
#include "game/CScreen.h"
#include "game/CStaticObject.h"
#include "game/CViewport.h"
#include "game/CWorldObject.h"
#include "game/Cheats.h"
#include "game/DwiContainers.h"
#include "game/DwiHashMap.h"
#include "game/SProfileBin.h"
#include "game/CScene.h"

void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

extern void* SPR_BEGIN;
extern bool g_bInMultiplayerMode;
extern const signed char g_theCollisionTable[];
extern long g_updateTime;

extern const float TIME_STEP_EPSILON = 0.015625f;  // also read by collision.cpp
static const float MAX_TIME_STEP = 1.0f;

/* inferred view: a level's fog and its two planes */
class CFog {
public:
    CPlane m_near;
    CPlane m_far;
    unsigned char unknown40[4];
    float m_nearDistance;
    float m_farDistance;
};

/* inferred view: the event block sent with event 43 */
struct ExclusionEventView {
    int m_value0;
    int m_value4;
    int m_value8;
    int m_valuec;
    unsigned char unknown10[8];
};

/* matches the collisions that involve a bullet */
struct ClsnInvolvesThisBullet {
    ClsnInvolvesThisBullet(CBullet* bullet) : m_bullet(bullet) {}
    ClsnInvolvesThisBullet(const ClsnInvolvesThisBullet& other) : m_bullet(other.m_bullet) {}
    bool operator()(const CCollision& c) const { return m_bullet == c.m_first || m_bullet == c.m_second; }

    ISceneNode* m_bullet;
};

static void SweepExtents(dwi::list<ISceneNode::SExtent>&, dwi::fast_vec<CScene::UNodePair>&,
                         dwi::fast_vec<CScene::SExclusionEntry>&);
bool CmpNodePairs(const CScene::UNodePair&, const CScene::UNodePair&);

inline bool ISceneNode::SExtent::operator<(const SExtent& other) const {
    bool less = false;
    if (value < other.value || (value == other.value && start && !other.start))
        less = true;
    return less;
}

namespace dwi {
template <class T>
inline void list<T>::sort() {
    if (m_count > 1) {
        list_node<T>* head = &m_head;
        list_node<T>* first = m_head.m_next;
        for (iterator p = begin(); p != iterator(head); ++p) {
            if (*p < first->m_data)
                first = p.m_node;
        }
        list_node<T>* next = first->m_next;
        list_node<T>* prev = first->m_prev;
        prev->m_next = next;
        next->m_prev = prev;
        list_node<T>* front = m_head.m_next;
        first->m_next = front;
        front->m_prev = first;
        m_head.m_next = first;
        first->m_prev = head;
        for (list_node<T>* p = first->m_next; p != head; p = p->m_next) {
            iterator q = p;
            do {
                --q;
            } while (p->m_data < *q);
            list_node<T>* before = p->m_prev;
            if (q.m_node != before) {
                list_node<T>* after = p->m_next;
                before->m_next = after;
                after->m_prev = before;
                list_node<T>* qnext = q.m_node->m_next;
                p->m_next = qnext;
                qnext->m_prev = p;
                q.m_node->m_next = p;
                p->m_prev = q.m_node;
                p = q.m_node;
            }
        }
    }
}

template <class I, class O>
static inline O copy(I first, I last, O result) {
    while (first != last) {
        *result = *first;
        ++result;
        ++first;
    }
    return result;
}

template <class I, class P>
static inline I find_if(I first, I last, P pred) {
    I it = first;
    for (; it != last; ++it) {
        if (pred(*it))
            break;
    }
    return it;
}

template <class T> inline void vector<T>::reserve(int capacity, char* name) {
    if (capacity > m_capacity) {
        int bytes = capacity * sizeof(T);
        T* data = (T*)DWI_allocalign(name, bytes, 16, 1024);
        copy(begin(), end(), vec_iter<T>(data));
        clear();
        if (m_owned)
            MEM_free(m_data);
        m_data = data;
        m_capacity = capacity;
        m_owned = true;
    }
}

template <class T> inline vec_iter<T> vector<T>::erase(vec_iter<T> it) {
    it = copy(it + 1, end(), it);
    it->~T();
    m_size--;
    return it;
}

template <class I1, class I2>
static inline void iter_swap(I1 a, I2 b) {
    CScene::UNodePair tmp = *a;
    *a = *b;
    *b = tmp;
}

template <class T, class C>
static inline T median(T a, T b, T c, C comp) {
    if (comp(a, b))
        return comp(b, c) ? b : (comp(a, c) ? c : a);
    else
        return comp(a, c) ? a : (comp(b, c) ? c : b);
}

template <class I, class T, class C>
static inline I unguarded_partition_(I first, I last, T pivot, C comp);

template <class I, class T, class C>
static inline void sort_(I first, I last, C comp, T*) {
    while (last - first > 16) {
        T pivot = median(*first, *(first + (last - first) / 2), *(last - 1), comp);
        I cut = unguarded_partition_(first, last, pivot, comp);
        if (last - cut <= cut - first) {
            sort_(cut, last, comp, (T*)0);
            last = cut;
        } else {
            sort_(first, cut, comp, (T*)0);
            first = cut;
        }
    }
}

template <class I, class T, class C>
static inline I unguarded_partition_(I first, I last, T pivot, C comp) {
    for (;;) {
        while (comp(*first, pivot))
            ++first;
        do
            --last;
        while (comp(pivot, *last));
        if (!(last > first))
            return first;
        iter_swap(first, last);
        ++first;
    }
}

template <class I, class T, class C>
inline void unguarded_linear_insert(I last, T value, C comp) {
    I next = last - 1;
    while (comp(value, *next)) {
        *last = *next;
        last = next;
        --next;
    }
    *last = value;
}

template <class I, class C>
inline void backward_pass(I first, I last, C comp) {
    for (I i = last - 1; i != first; --i) {
        I prev = i - 1;
        if (comp(*i, *prev)) {
            CScene::UNodePair tmp = *i;
            *i = *prev;
            *prev = tmp;
        }
    }
}

template <class I, class C>
inline void insertion_sort(I first, I last, C comp) {
    I i;
    if (first + 1 < last) {
        if (first + 2 == last) {
            if (comp(*(last - 1), *first))
                iter_swap(first, last - 1);
        } else {
            backward_pass(first, last, comp);
            for (i = first + 2; i != last; ++i)
                unguarded_linear_insert(i, *i, comp);
        }
    }
}

template <class I, class C, class T>
static inline void quick_sort_(I first, I last, C comp, T&) {
    if (last - first <= 16) {
        insertion_sort(first, last, comp);
    } else {
        sort_(first, last, comp, (T*)0);
        I mid = first + 16;
        insertion_sort(first, mid, comp);
        for (I i = mid; i != last; ++i)
            unguarded_linear_insert(i, *i, comp);
    }
}

template <class I, class C>
static inline void quick_sort(I first, I last, C comp) {
    quick_sort_(first, last, comp, *first);
}
}


CScene::CScene()
    : m_head(0), m_world(0), m_camera(0), m_staticHead(0), m_staticTail(0), m_animHead(0), m_animTail(0), m_lightHead(0),
      m_lightTail(0), m_nodeCount(0), m_staticCount(0), m_animCount(0), m_lightCount(0), m_updating(false), m_playerCount(0),
      m_lights(2), m_shadows(0xDEADBEEF), m_pairsX(5), m_pairsY(6), m_exclusions(9), m_commands(10) {
    m_lights.reserve(20, "Scene lights");
    m_shadows.reserve(20, "Scene shadows");
    m_extentsX.reserve(500, "Scene extents X");
    m_extentsY.reserve(500, "Scene extents Y");
    m_pairsX.reserve(2048, "Scene node pairs X");
    m_pairsY.reserve(2048, "Scene node pairs Y");
    m_collisions.reserve(2048, "Scene collisions");
    m_exclusions.reserve(2048, "Scene exlusions");
    m_commands.reserve(40, "Scene mod commands");
}

CScene::~CScene() {
    if (m_nodeCount > 0)
        Shutdown();
}

void CScene::Shutdown() {
    while (m_head)
        Remove(*m_head);
}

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

// The node list's link helpers, declared inline in CScene.h (decision (z3)).
/* inferred: the same test as IsNodeInScene, expanded in RemoveNode_now (the compiler expands only `inline` functions in this file) */
static inline bool IsLinked(const CScene& scene, const ISceneNode* node) {
    if (!node)
        return false;
    if (scene.m_head == node)
        return true;
    if (scene.m_tail == node)
        return true;
    if (node->m_sceneNext)
        return true;
    if (node->m_scenePrev)
        return true;
    return false;
}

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

void CScene::AddPlayer(CPlayerObject* player) {
    if (m_updating) {
        SModCommand command;
        command.function = &CScene::AddPlayer_now;
        command.node = (ISceneNode*)player;
        m_commands.push_back(command);
    } else {
        AddPlayer_now((ISceneNode*)player);
    }
}

void CScene::SetWorld(CWorldObject* world) {
    if (m_updating) {
        SModCommand command;
        command.function = &CScene::SetWorld_now;
        command.node = world;
        m_commands.push_back(command);
    } else {
        SetWorld_now(world);
    }
}

void CScene::SetCamera(CCamera* camera) {
    if (m_updating) {
        SModCommand command;
        command.function = &CScene::SetCamera_now;
        command.node = (ISceneNode*)camera;
        m_commands.push_back(command);
    } else {
        SetCamera_now((ISceneNode*)camera);
    }
}

void CScene::Add(ISceneNode& node) {
    if (m_updating) {
        SModCommand command;
        command.function = &CScene::AddNode_now;
        command.node = &node;
        m_commands.push_back(command);
    } else {
        AddNode_now(&node);
    }
}

void CScene::Remove(ISceneNode& node) {
    if (m_updating) {
        SModCommand command;
        command.function = &CScene::RemoveNode_now;
        command.node = &node;
        m_commands.push_back(command);
    } else {
        RemoveNode_now(&node);
    }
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
    if (!IsLinked(*this, node))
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

// The exclusion search is an inline member (no symbol; name inferred), defined here, where the original's
// ExcludeCollision/IncludeCollision inline it (decision (z3)).
inline CScene::SExclusionEntry* CScene::FindExclusion(const ISceneNode* first, const ISceneNode* second) {
    SExclusionEntry* entry = m_exclusions.begin();
    SExclusionEntry* last = m_exclusions.end();
    for (; entry != last; entry++) {
        if (entry->Matches(first, second))
            break;
    }
    return entry;
}

void CScene::ExcludeCollision(const ISceneNode& a, const ISceneNode& b, int priority) {
    const ISceneNode* player;
    const ISceneNode* first;
    const ISceneNode* second;
    float value;
    if (&a < &b) {
        first = &a;
        second = &b;
    } else {
        first = &b;
        second = &a;
    }
    value = priority;
    player = (const ISceneNode*)(a.AsPlayerObject() ? a.AsPlayerObject() : b.AsPlayerObject());
    if (player) {
        const CHierObject* other = b.AsHierObject() ? b.AsHierObject() : a.AsHierObject();
        if (other && other->GetCollisionId() == 23) {
            if (other->IsMoving() || other->IsFollowingPath()) {
                ExclusionEventView* event = (ExclusionEventView*)BSEventGetEventMemoryBlock(24);
                event->m_valuec = 0;
                event->m_value4 = 0x7fffffff;
                event->m_value0 = 0;
                event->m_value8 = 0;
                if (g_cheats.m_invincible)
                    event->m_value4 = 0;
                BSObjectTriggerEvent(player->GetScriptObject(), 43, event, 0, false);
            }
        }
    }
    SExclusionEntry* entry = FindExclusion(first, second);
    if (entry == m_exclusions.end()) {
        SExclusionEntry* added = &m_exclusions.m_data[m_exclusions.m_size++];
        added->m_first = first;
        added->m_second = second;
        added->m_value = value;
    }
}

void CScene::IncludeCollision(const ISceneNode& a, const ISceneNode& b) {
    const ISceneNode* first;
    const ISceneNode* second;
    if (&a < &b) {
        first = &a;
        second = &b;
    } else {
        first = &b;
        second = &a;
    }
    SExclusionEntry* entry = FindExclusion(first, second);
    if (entry != m_exclusions.end()) {
        CPlayerObject* player0 = (CPlayerObject*)entry->m_first->AsPlayerObject();
        CPlayerObject* player1 = (CPlayerObject*)entry->m_second->AsPlayerObject();
        if (player0)
            player0->m_collided = 1;
        if (player1)
            player1->m_collided = 1;
        m_exclusions.erase(entry);
    }
}

bool CScene::VisitAllStaticObjects(dwi::IVisitor<ISceneNode>& visitor) {
    for (CStaticObject* object = m_staticHead; object; object = object->m_next) {
        if (visitor.Visit(*object))
            return true;
    }
    return false;
}

bool CScene::VisitAllNodesInVolume(dwi::IVisitor<ISceneNode>& visitor, const IVolume& volume,
                                   ISceneNode::EVolumeType type, bool skipWorld) {
    for (ISceneNode* node = m_head; node; node = node->m_sceneNext) {
        if (skipWorld && node->AsWorldObject())
            continue;
        CCollision collision;
        const IVolume* bounds = node->GetWorldBoundingVolume(type);
        bool hit;
        if (bounds) {
            hit = volume.TestCollision(*bounds, collision, false) != 1;
        } else {
            CVector3 position;
            node->GetPosition(position);
            hit = volume.TestCollision(position, collision, false) != 1;
        }
        if (hit && visitor.Visit(*node))
            return true;
    }
    return false;
}

// Runs and clears the deferred scene changes: an inline member (no symbol; name inferred), defined here, where the
// original's Update inlines it (decision (z3)).
inline void CScene::ProcessCommands() {
    m_updating = false;
    for (SModCommand* cmd = m_commands.begin(); cmd != m_commands.end(); cmd++) {
        SModCommand c = *cmd;
        (this->*c.function)(c.node);
    }
    m_commands.clear();
}

void CScene::Update(float dt) {
    g_ProfileBins[2].m_time -= OSGetTick();
    static bool isCSFWarningEnabled = true;
    if (dt == 0.0f)
        return;
    if (dt > 6.0f)
        dt = 6.0f;
    CScene::SExclusionEntry* it = m_exclusions.begin();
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
    g_ProfileBins[3].m_time -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->BeginUpdate(dt);
    g_ProfileBins[3].m_time += OSGetTick();
    g_ProfileBins[3].m_count++;
    g_ProfileBins[4].m_time -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->ConstrainVelocity();
    g_ProfileBins[4].m_time += OSGetTick();
    g_ProfileBins[4].m_count++;
    g_ProfileBins[5].m_time -= OSGetTick();
    g_ProfileBins[6].m_time -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->UpdateAI(dt);
    g_ProfileBins[6].m_time += OSGetTick();
    g_ProfileBins[6].m_count++;
    g_ProfileBins[7].m_time -= OSGetTick();
    for (node = m_head; node; node = node->m_sceneNext)
        node->CommitAI();
    ProcessCommands();
    g_ProfileBins[5].m_time += OSGetTick();
    g_ProfileBins[5].m_count++;
    g_ProfileBins[7].m_time += OSGetTick();
    g_ProfileBins[7].m_count++;
    g_ProfileBins[8].m_time -= OSGetTick();
    g_ProfileBins[9].m_time -= OSGetTick();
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
    g_ProfileBins[9].m_time += OSGetTick();
    g_ProfileBins[9].m_count++;
    g_ProfileBins[10].m_time -= OSGetTick();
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
    g_ProfileBins[10].m_time += OSGetTick();
    g_ProfileBins[10].m_count++;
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
    g_ProfileBins[2].m_time += OSGetTick();
    g_ProfileBins[2].m_count++;
    g_ProfileBins[8].m_time += OSGetTick();
    g_ProfileBins[8].m_count++;
}

inline void CScene::SetupView(CDrawContext& context, CScreen& screen, CViewport& viewport, CFog& fog) {
    CCamera* camera = static_cast<CCamera*>(m_camera);
    context.m_camera = camera;
    context.m_fog = &fog;
    context.m_lights = (dwi::fast_vec<CLight*>*)&m_lights;
    context.m_shadows = (dwi::fast_vec<CCharacterShadow*>*)&m_shadows;
    ((CFrustum&)camera->m_planes).Set(*camera, screen, viewport);
    ((CFrustum&)camera->m_planes).Transform(camera->m_tm);
}

inline void CScene::SetupFog(CFog& fog) {
    CCamera* camera = static_cast<CCamera*>(m_camera);
    CMatrix tm;
    camera->GetTMLocalToWorld(tm);
    fog.m_near.m_normal.d.v[0] = 0.0f;
    fog.m_near.m_normal.d.v[1] = 1.0f;
    fog.m_near.m_normal.d.v[2] = 0.0f;
    fog.m_near.m_d = fog.m_nearDistance;
    fog.m_near.Transform(tm);
    fog.m_far.m_normal.d.v[0] = 0.0f;
    fog.m_far.m_normal.d.v[1] = -1.0f;
    fog.m_far.m_normal.d.v[2] = 0.0f;
    fog.m_far.m_d = fog.m_farDistance;
    fog.m_far.Transform(tm);
}

void CScene::Draw(CViewport& viewport, CScreen& screen, CRenderList& list, CFog& fog) {
    ISceneNode* node2;
    CCamera* camera;
    struct VRef { const CMatrix* p; } vr;
    vr.p = &(camera = static_cast<CCamera*>(m_camera))->m_projection;
    CDrawContext context(camera->m_worldToCamera, *vr.p, viewport.GetTMClipToView(), *screen.GetTMViewToScreen(), viewport.m_mode);
    SetupView(context, screen, viewport, fog);
    SetupFog(fog);
    m_lights.clear();
    m_shadows.clear();
    for (CLight* node = m_lightHead; node; node = node->m_next) {
        if (node->IsVisible(context))
            m_lights.push_back(node);
    }
    m_updating = true;
    for (node2 = m_head; node2; node2 = node2->m_sceneNext) {
        if (node2->IsDrawEnabled() && node2->IsVisible(context))
            node2->Draw(context);
    }
    static_cast<CWorldObject*>(m_world)->DrawShadows(context);
    ProcessCommands();
}

CPlayerObject* CScene::FindClosestPlayer(CVector3 point) {
    float best = 3.4028235e+38f;
    CPlayerObject* closest = 0;
    for (int i = 0; i < m_playerCount; i++) {
        CVector3 position;
        m_players[i]->GetPosition(position);
        position -= point;
        float distance = position.Length();
        if (distance < best) {
            best = distance;
            closest = m_players[i];
        }
    }
    return closest;
}

/* inferred inline predicate */
inline bool IsExtent(const ISceneNode::SExtent& e, ISceneNode* node, bool max) {
    return e.node == node && e.start == max;
}

/* inferred inline helper: removes the node's extent of the given kind */
inline void RemoveExtent(dwi::list<ISceneNode::SExtent>& extents, ISceneNode* node, bool max) {
    dwi::list_node<ISceneNode::SExtent>* p;
    for (p = extents.m_head.m_next; p != &extents.m_head; p = p->m_next) {
        if (IsExtent(p->m_data, node, max))
            break;
    }
    if (p != &extents.m_head) {
        dwi::list_node<ISceneNode::SExtent>* prev = p->m_prev;
        dwi::list_node<ISceneNode::SExtent>* next = p->m_next;
        prev->m_next = next;
        next->m_prev = prev;
        p->m_prev = 0;
        p->m_next = extents.m_free;
        extents.m_free = p;
        extents.m_count--;
    }
}

void CScene::AddNodeExtents(ISceneNode& node) {
    ISceneNode::SExtent extent;
    extent.node = &node;
    extent.start = true;
    node.m_extentMinX = &*m_extentsX.insert(m_extentsX.end(), extent);
    extent.start = false;
    node.m_extentMaxX = &*m_extentsX.insert(m_extentsX.end(), extent);
    extent.start = true;
    node.m_extentMinY = &*m_extentsY.insert(m_extentsY.end(), extent);
    extent.start = false;
    node.m_extentMaxY = &*m_extentsY.insert(m_extentsY.end(), extent);
}

void CScene::RemoveNodeExtents(ISceneNode& node) {
    RemoveExtent(m_extentsX, &node, true);
    node.m_extentMinX = 0;
    RemoveExtent(m_extentsX, &node, false);
    node.m_extentMaxX = 0;
    RemoveExtent(m_extentsY, &node, true);
    node.m_extentMinY = 0;
    RemoveExtent(m_extentsY, &node, false);
    node.m_extentMaxY = 0;
}

static inline signed char GetCollisionOrder(int a, int b) {
    int index;

    if (a == -1 || b == -1)
        return 0;
    if (a <= b)
        index = a + b * (b + 1) / 2;
    else
        index = b + a * (a + 1) / 2;
    return g_theCollisionTable[index];
}

static inline bool IsExcluded(dwi::fast_vec<CScene::SExclusionEntry>& exclusions, ISceneNode* a, ISceneNode* b) {
    ISceneNode* hi;
    ISceneNode* lo;
    if (a < b) {
        lo = a;
        hi = b;
    } else {
        lo = b;
        hi = a;
    }
    CScene::SExclusionEntry* e;
    for (e = exclusions.begin(); e != exclusions.end(); e++) {
        if (e->Matches(lo, hi))
            break;
    }
    return e != exclusions.end();
}

static void SweepExtents(dwi::list<ISceneNode::SExtent>& extents, dwi::fast_vec<CScene::UNodePair>& pairs,
                         dwi::fast_vec<CScene::SExclusionEntry>& exclusions) {
    dwi::fast_vec<ISceneNode*> active;
    dwi::list<ISceneNode::SExtent>::iterator node;
    ISceneNode* sceneNode;
    ISceneNode** it;
    active.reserve((ISceneNode**)SPR_BEGIN, 250);
    for (node = extents.begin(); node != extents.end(); ++node) {
        sceneNode = (*node).node;
        if (sceneNode->GetCollisionId() == -1)
            continue;
        if ((*node).start) {
            for (it = active.begin(); it != active.end(); it++) {
                ISceneNode* other;
                int order = GetCollisionOrder((*it)->GetCollisionId(), sceneNode->GetCollisionId());
                if (order) {
                    other = *it;
                    if (!IsExcluded(exclusions, other, sceneNode)) {
                        CScene::UNodePair pair;
                        if (other < sceneNode) {
                            pair.nodes.first = other;
                            pair.nodes.second = sceneNode;
                        } else {
                            pair.nodes.first = sceneNode;
                            pair.nodes.second = other;
                        }
                        pair.nodes.order = order;
                        pairs.push_back(pair);
                    }
                }
            }
            active.push_back(sceneNode);
        } else {
            active.erase(active.find(sceneNode));
        }
    }
}

inline bool CmpNodePairs(const CScene::UNodePair& a, const CScene::UNodePair& b) {
    return a.key < b.key;
}

// Three profiling timers nothing reads. The original calls OSGetTick around each step of both axes, keeps the first three
// starts' negated results in registers and drops every other timer operation. One-pass loops on the second axis' starts
// give exactly that; the loops are inferred (accepted 2026-12-14, docs/Remaining.md).
void CScene::SweepAllExtents() {
    long t0, t2, t1;
    m_pairsX.m_size = 0;
    t0 = -OSGetTick();
    m_extentsX.sort();
    t0 += OSGetTick();
    t1 = -OSGetTick();
    SweepExtents(m_extentsX, m_pairsX, m_exclusions);
    t1 += OSGetTick();
    t2 = -OSGetTick();
    dwi::quick_sort(m_pairsX.m_data, m_pairsX.m_data + m_pairsX.m_size, CmpNodePairs);
    t2 += OSGetTick();
    m_pairsY.m_size = 0;
    for (int k = 0; k < 1; k++)
        t0 -= OSGetTick();
    m_extentsY.sort();
    t0 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t1 -= OSGetTick();
    SweepExtents(m_extentsY, m_pairsY, m_exclusions);
    t1 += OSGetTick();
    for (int k = 0; k < 1; k++)
        t2 -= OSGetTick();
    dwi::quick_sort(m_pairsY.m_data, m_pairsY.m_data + m_pairsY.m_size, CmpNodePairs);
    t2 += OSGetTick();
}

bool CScene::DetectFastCollisions(float dt) {
    UNodePair* aEnd;
    UNodePair* bEnd;
    long ticks = 0;
    UNodePair* a;
    UNodePair* b;

    OSGetTick();
    m_collisions.clear();
    SweepAllExtents();
    OSGetTick();
    a = m_pairsX.m_data;
    aEnd = m_pairsX.m_data + m_pairsX.m_size;
    b = m_pairsY.m_data;
    bEnd = m_pairsY.m_data + m_pairsY.m_size;
    while (a != aEnd && b != bEnd) {
        if (a->key == b->key) {
            if (InvolvesBullet(*a)) {
                CCollision collision;
                collision.m_first = a->nodes.first;
                collision.m_second = a->nodes.second;
                collision.m_time = dt;
                collision.m_volume = a->nodes.order > 1 ? a->nodes.order - 1 : 0;
                ticks -= OSGetTick();
                float limit = 1.0f;
                int status = collision.Test(limit);
                ticks += OSGetTick();
                switch (status) {
                case 1:
                    break;
                case 2: {
                    CBullet* bullet = collision.m_first->AsBullet();
                    if (!bullet)
                        bullet = collision.m_second->AsBullet();
                    if (collision.m_scale < bullet->m_closest) {
                        bullet->m_closest = collision.m_scale;
                        dwi::vec_iter<CCollision> it;
                        it = dwi::find_if(m_collisions.begin(), m_collisions.end(), ClsnInvolvesThisBullet(bullet));
                        if (it != m_collisions.end())
                            m_collisions.erase(it);
                        m_collisions.push_back(collision);
                    }
                    break;
                }
                case 3:
                    break;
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
    OSGetTick();
    OSGetTick();
    return m_collisions.m_size != 0;
}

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
