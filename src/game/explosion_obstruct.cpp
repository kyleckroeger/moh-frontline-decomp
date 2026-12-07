// A fragment of explosion.cpp (0x800ce450): CExplosion::CheckForObstructions is true when
// the world blocks the explosion from the node. A node closer than 0.001 to the centre (in
// the ground plane) is never obstructed. The test frame faces from the explosion
// to the node; the height is 1.6 (the player's eye height subtracted for a player, a
// crouching player scaled to 0.33, a soldier's eye height over 1.6 otherwise) and points up,
// or down when the explosion is more than 2 above the node (bullet types 21-23). Three lines
// (offsets 0.25, -0.25 and 0 sideways at full, half and 1% height) are tested against the
// world's bounding volume; true only when all three hit something. The world volume is read
// through two small returning inlines (World(), WorldVolume()): their results are copies the
// allocator coalesces, and the stale interference they leave lifts 'sign' into the first
// colour (research/notes/matching-rules.md, coalescing sweep 2026-11-29). Classes are views
// named by the mangled symbols; members and argument names are inferred.
#include "game/CVector3.h"


#include "game/CMatrix.h"


#include "game/CLine3.h"


#include "game/CCollision.h"


class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CVolFiber;
class CAnimatedVolume;
class CWorldVolume;

/* IVolume's virtuals in table order up to the line test. */
#include "game/IVolume.h"


#include "game/CVolSphere.h"


class CPlayerObject;
class CSoldierObject;

#include "game/ISceneNode.h"


#include "game/CPlayerObject.h"


#include "game/CSoldierObject.h"


#include "game/CScene.h"


extern CScene g_scene;

enum EScriptBulletType {};

#include "game/IVisitor.h"

class CExplosion : public dwi::IVisitor<ISceneNode> {
public:
    virtual bool Visit(ISceneNode&);
    virtual ~CExplosion();
    bool CheckForObstructions(ISceneNode&);

    unsigned char unknown04[12];
    CVolSphere m_sphere;
    float data30;
    float data34;
    EScriptBulletType m_type;
    ISceneNode* m_source;
    bool data40;
};

/* inferred: tests the line from the explosion side (end offset turned into the
   explosion's frame, from the center) to the target (start offset, from the
   target's position) against the world (1: nothing hit) */
inline int HitLine(const IVolume* v, const CLine3& line, CCollision& collision) { return v->TestCollision(line, collision, false); }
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

/* inferred: is the explosion more than 2 units above the node (only for
   bullet types 21 to 23) */
inline bool IsAbove(const CExplosion& explosion, ISceneNode& node) {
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
