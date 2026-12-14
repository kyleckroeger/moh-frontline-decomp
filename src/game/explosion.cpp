// explosion.cpp, the whole file (0x800ce450..0x800cf794): CExplosion, the visitor that applies an explosion to
// every scene node in its sphere. The file is compiled with -inline deferred,auto: functions are emitted in
// reverse source order, so the source runs from the end of the image to its start.
//
// The constructor keeps its arguments, makes a noise at the position (type 52, six times the strength), visits the
// nodes in the sphere and tells the scene's world object about the explosion. Visit pushes, damages and alerts each
// visited node in range. CheckForObstructions is true when the world blocks the explosion from the node.
//
// Classes, the template and the functions are named by the mangled symbols; argument and member names are inferred,
// and the members before the sphere are not known.
struct BSObject;
class CVector3;
class CPlayerObject;
class CSoldierObject;
class IMovingSceneNode;
class CBullet;
#include "game/ISceneNode.h"

class CAIFilterObject;
class CExplosion;
enum EScriptBulletType {};


#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CLine3.h"
#include "game/CCollision.h"

void MakeNoise(void*, CAIFilterObject*, const CVector3&, int, float, bool, int);
#include "game/IVisitor.h"
#include "game/CVolSphere.h"
#include "game/CWorldObject.h"
#include "game/CScene.h"

/* inferred: the hit event's block (BS_STRUCT_HitByBulletInfo_struct) */
#include "game/BS_STRUCT_HitByBulletInfo_struct.h"
#include "game/UserInterface.h"
#include "game/CPlayerObject.h"
#include "game/CSoldierObject.h"
#include "game/IMovingSceneNode.h"
#include "game/CThrownBullet.h"
#include "game/CBullet.h"
#include "game/CInputManager.h"


extern CInputManager g_inputMgr;
extern CScene g_scene;
#include "game/Cheats.h"

extern bool g_bInMultiplayerMode;
extern float g_fScriptExplosionHeightScaleOnPlayer;
extern float g_fScriptExplosionVelocityScaleOnPlayer;
void* BSEventGetEventMemoryBlock(unsigned int);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
extern "C" int rand();

class CExplosion : public dwi::IVisitor<ISceneNode> {
public:
    virtual bool Visit(ISceneNode&);
    virtual ~CExplosion();
    bool CheckForObstructions(ISceneNode&);
    CExplosion(CScene&, CVector3, float, float, float, EScriptBulletType, ISceneNode*, bool);

    unsigned char unknown04[12];
    CVolSphere m_sphere;
    float data30;
    float data34;
    EScriptBulletType m_type;
    ISceneNode* m_source;
    bool data40;
};

CExplosion::CExplosion(CScene& scene, CVector3 position, float radius, float strength, float value34,
                       EScriptBulletType type, ISceneNode* source, bool flag)
    : m_sphere(position, radius), data30(strength), data34(value34), m_type(type), m_source(source),
      data40(flag) {
    MakeNoise(0, 0, position, 52, strength * 6.0, true, 5);
    scene.VisitAllNodesInVolume(*this, m_sphere, (ISceneNode::EVolumeType)0, true);
    if (scene.m_world)
        static_cast<CWorldObject*>(scene.m_world)->HandleExplosion(*this);
}

CExplosion::~CExplosion() {
}

bool CExplosion::Visit(ISceneNode& node) {
    if (node.GetScriptObject()) {
        if (CheckForObstructions(node))
            return false;
        float range = 0.8f * m_sphere.GetRadius();
        BS_STRUCT_HitByBulletInfo_struct* info = (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
        CVector3 delta;
        CVector3 forward;
        node.GetForward(forward);
        node.GetPosition(delta);
        const CVector3& center = m_sphere.GetCenter();
        delta.d.v[0] = delta.d.v[0] - center.d.v[0];
        delta.d.v[1] = delta.d.v[1] - center.d.v[1];
        delta.d.v[2] = delta.d.v[2] - center.d.v[2];
        float falloff = 1.0f - delta.Length() / m_sphere.GetRadius();
        if (falloff < 0.5f)
            falloff = 0.5f;
        info->m_damage = data34 * falloff;
        info->m_type = m_type;
        if (m_source)
            info->m_shooter = m_source->GetScriptObject();
        else
            info->m_shooter = 0;
        if (forward.d.v[0] * delta.d.v[0] + forward.d.v[1] * delta.d.v[1] + forward.d.v[2] * delta.d.v[2] <= 0.0f)
            info->m_side = 0;
        else
            info->m_side = 1;
        if (node.AsPlayerObject()) {
            if (g_cheats.m_invincible)
                info->m_damage = 0;
            else if (g_cheats.m_oneHitKills)
                info->m_damage = 1000;
            if (g_bInMultiplayerMode && info->m_shooter) {
                if (info->m_side == 1)
                    info->m_part = 10;
                else
                    info->m_part = 9;
                node.AsPlayerObject()->SetMPShotLocation(info);
            }
        }
        if (node.AsMovingNode() && delta.Length() < range) {
            int noPush = 0;
            CPlayerObject* player = node.AsPlayerObject();
            if (player)
                noPush = player->IsNoExplosionPush();
            CSoldierObject* soldier = node.AsSoldierObject();
            if ((!soldier || !soldier->m_noExplosionPush) && !noPush) {
                IMovingSceneNode* moving = node.AsMovingNode();
                delta.Normalize();
                if (player && data40) {
                    delta.d.v[2] = g_fScriptExplosionHeightScaleOnPlayer * (0.5f * falloff + 0.5f);
                    moving->ApplyForceTo(delta, g_fScriptExplosionVelocityScaleOnPlayer * (30.0f * falloff + 20.0f));
                } else {
                    delta.d.v[2] = 0.5f * falloff + 0.5f;
                    moving->ApplyForceTo(delta, 30.0f * falloff + 20.0f);
                }
            }
            if (!BSObjectTriggerEvent(node.GetScriptObject(), 176, info, 0, false)) {
                BS_STRUCT_HitByBulletInfo_struct* copy =
                    (BS_STRUCT_HitByBulletInfo_struct*)BSEventGetEventMemoryBlock(24);
                if (copy) {
                    *copy = *info;
                    if (!g_bInMultiplayerMode)
                        copy->m_type = 5;
                    if (info->m_side == 1)
                        copy->m_part = 10;
                    else
                        copy->m_part = 9;
                    BSObjectTriggerEvent(node.GetScriptObject(), 43, copy, 0, false);
                }
            }
        } else if (node.AsHierObject()) {
            info->m_part = 0;
            BSObjectTriggerEvent(node.GetScriptObject(), 176, info, 0, false);
        } else if (node.AsCollisionVolume()) {
            BSObjectTriggerEvent(node.GetScriptObject(), 43, info, 0, false);
        } else {
            if (!g_bInMultiplayerMode)
                info->m_type = 5;
            info->m_part = rand() % 21;
            BSObjectTriggerEvent(node.GetScriptObject(), 43, info, 0, false);
        }
        CPlayerObject* player = node.AsPlayerObject();
        if (player) {
            CVector3 playerForward;
            // through ISceneNode*: the original emitted ISceneNode's weak copy here (decision (n))
            ((ISceneNode*)player)->GetForward(playerForward);
            CVector3 playerRight;
            ((ISceneNode*)player)->GetRightward(playerRight);
            float ahead = playerForward.d.v[0] * delta.d.v[0] + playerForward.d.v[1] * delta.d.v[1] + playerForward.d.v[2] * delta.d.v[2];
            float side = playerRight.d.v[0] * delta.d.v[0] + playerRight.d.v[1] * delta.d.v[1] + playerRight.d.v[2] * delta.d.v[2];
            if (side < -0.7071f)
                player->m_ui.AddHitDirection(2);
            else if (side > 0.7071f)
                player->m_ui.AddHitDirection(4);
            else if (ahead < 0.0f)
                player->m_ui.AddHitDirection(1);
            else
                player->m_ui.AddHitDirection(3);
            g_inputMgr.SetFeedback(player->m_controller, 2, 0, falloff, 1.0f);
        }
    } else {
        CBullet* bullet = node.AsBullet();
        if (bullet) {
            CThrownBullet* thrown = bullet->AsThrown();
            if (thrown) {
                if (CheckForObstructions(node))
                    return false;
                thrown->Explode();
            }
        }
    }
    return false;
}

/* inferred: tests the line from the explosion side (end offset turned into the
   explosion's frame, from the center) to the target (start offset, from the
   target's position) against the world (1: nothing hit) */
inline ISceneNode* World() { return g_scene.m_world; }
inline IVolume* WorldVolume(ISceneNode* w) { return w->GetWorldBoundingVolume((ISceneNode::EVolumeType)0); }
inline int TestLine(const CMatrix& frame, const CVector3& start, const CVector3& end, const CVector3& position,
                        const CVolSphere& sphere) {
    CVector3 center(sphere.GetCenter());
    CVector3 target;
    frame.TransformPoint(target, start);
    CVector3 source;
    frame.TransformPoint(source, end);
    target.d.v[0] += position.d.v[0];
    target.d.v[1] += position.d.v[1];
    target.d.v[2] += position.d.v[2];
    source.d.v[0] += center.d.v[0];
    source.d.v[1] += center.d.v[1];
    source.d.v[2] += center.d.v[2];
    CLine3 line(source, target);
    CCollision collision;
    collision.m_scaleTime = 0;
    return WorldVolume(World())->TestCollision(line, collision, false);
}

static bool IsAbove(const CExplosion&, ISceneNode&);

bool CExplosion::CheckForObstructions(ISceneNode& node) {
    CVector3 center = m_sphere.GetCenter();
    CVector3 front;
    CVector3 position;
    node.GetPosition(position);
    front.Sub(position, center);
    front.d.v[2] = 0.0f;
    float distance = front.Normalize();
    if (distance < 0.001f)
        return false;
    CVector3 right;
    right.Cross(front, CVector3(0.0f, 0.0f, 1.0f));
    CMatrix frame;
    frame.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    frame.SetRight(right);
    frame.SetFront(front);
    CVector3 up;
    up.Cross(right, front);
    frame.SetUp(up);
    CVector3 end;
    CVector3 start;
    float scale = 1.0f;
    if (node.AsPlayerObject()) {
        if (node.AsPlayerObject()->IsPlayerCrouching())
            scale = 0.33f;
        position.d.v[2] = position.d.v[2] - node.AsPlayerObject()->GetEyeHeight();
    } else if (node.AsSoldierObject()) {
        CMatrix look;
        node.AsSoldierObject()->GetLookMatrix(look);
        CVector3 eye;
        eye = look.GetPos();
        float height = eye.d.v[2] - position.d.v[2];
        if (height < 0.0f)
            height = 0.0f;
        scale = height / 1.6f;
    }
    int sign;
    if (!IsAbove(*this, node))
        sign = 1;
    else
        sign = -1;
    float offset = 0.25f;
    float height = 1.6f * scale;
    end.d.v[0] = 0.0f;
    end.d.v[1] = 0.0f;
    end.d.v[2] = sign * height;
    start.d.v[0] = offset;
    start.d.v[1] = 0.0f;
    start.d.v[2] = height;
    if (TestLine(frame, start, end, position, m_sphere) != 1) {
        float height2 = 0.5f * height;
        end.d.v[0] = 0.0f;
        end.d.v[1] = 0.0f;
        end.d.v[2] = sign * height2;
        start.d.v[0] = -offset;
        start.d.v[1] = 0.0f;
        start.d.v[2] = height2;
        if (TestLine(frame, start, end, position, m_sphere) != 1) {
            float height3 = 0.01f * height;
            end.d.v[0] = 0.0f;
            end.d.v[1] = 0.0f;
            start.d.v[0] = 0.0f;
            end.d.v[2] = sign * (0.01f * height);
            start.d.v[1] = 0.0f;
            start.d.v[2] = height3;
            if (TestLine(frame, start, end, position, m_sphere) != 1)
                return true;
        }
    }
    return false;
}

/* inferred: is the explosion more than 2 units above the node (only for bullet types 21 to 23). It is inlined into
   CheckForObstructions and the linker drops the out-of-line copy, as the original's did: its 2.0 is the file's
   first constant, ahead of CheckForObstructions' own. */
static bool IsAbove(const CExplosion& explosion, ISceneNode& node) {
    bool above;
    switch (explosion.m_type) {
    case 21:
    case 22:
    case 23: {
        CVector3 nodePosition;
        node.GetPosition(nodePosition);
        CVector3 center = explosion.m_sphere.GetCenter();
        if (center.d.v[2] - nodePosition.d.v[2] > 2.0f)
            return true;
        above = false;
        break;
    }
    default:
        return false;
    }
    return above;
}

