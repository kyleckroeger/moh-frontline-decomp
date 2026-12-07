// player.cpp was compiled under a global inline budget (decision (at)): on the shared headers BeginUpdate would
// otherwise inline CVector3 Add/Sub/Scale/Length that the original calls.
#pragma inline_max_total_size(6300)
// A fragment of player.cpp (0x800a27f8): CPlayerObject::BeginUpdate, the
// player's per-frame input and movement step. It updates every weapon
// object's light volumes, tests a fiber from the position down past the
// capsule radius against the scene's world volume (on ground unless the
// test reports 1, or with bit 0x40 of +916 set), reads the controller
// (+1892) through g_inputMgr: the jump event (276) and the zoom cheat timer,
// the field-of-view transition and the zoom (sniper) field of view, the
// aim button (bit 0x08 of +916), crouch/stand, peeking up and ducking,
// clamps the height speed (+676), and sets the camera's height offset.
// Then, by state: aiming turns the view (scaled by the zoomed weapon),
// mounting a gun checks the view cone against the gun's yaw limit (+1044),
// a mounted gun turns its yaw/pitch (+1052/+1056, clamped to the limits)
// with the turn speed, moves the gun node and the player's matrices
// (SetPlayersMountedMGPositions) and places the muzzle flash; otherwise
// walking sets the local velocity (+616) from the stick (ladder, ground or
// air control, a slow-down factor at +1884), and the view rates. Falling is
// tracked from the start height (+1040) to a landing that may hurt (fall
// damage event 232 with hit directions and rumble); an applied force is
// added; jumping adds the jump speed. The local velocity becomes the world
// velocity (+600); a dying player stops. The view yaw/pitch (+668/+672)
// integrate the rates, with the weapon's recoil (+1972..+1980, +1088,
// +1092) recovering over time; the move path and the eye matrix (+192) are
// updated, the camera forward is read, the fire button fires (with a
// mounted gun's oscillating muzzle, function-static osc/osc_add/max_osc/
// osc_dist) or releases the weapon, the use/reload/next/previous buttons
// send their script events, and the speed class event (130) is sent when
// it changes. Last the position and crouch height are stored for the next
// frame, the AI doodad is pre-updated, the sounds are played and the hint
// button shows a hint. The class, functions and globals are named by the
// symbols; the member and flag names, the views (CPlayerObject as an
// IMovingSceneNode view, the gun's script node, the weapon object, the
// input manager, shell and cheat layouts) and the inline accessors marked
// below are inferred. The function is too large for CW's auto-inliner, so
// the CVector3/CLine3 helpers it calls out of line (emitted weak after it)
// are declared here without bodies. The rest of the file is in other units.
extern bool g_bInMultiplayerMode;

extern "C" double cos(double);
inline double fabs(double x) { return __fabs(x); }
extern "C" double pow(double, double);

namespace std {
float sqrtf(float);
}

#include "game/CVector3.h"




#include "game/CLine3.h"


#include "game/CMatrix.h"


#include "game/CQuaternion.h"


#include "game/CCollision.h"


class CVolFiber;

#include "game/IVolume.h"


#include "game/CVolFiber.h"


#include "game/CVolCapsule.h"


class CDrawContext;
class CBullet;
class CLight;
class CHierObject;
class CPlayerObject;
class BSObject;
struct BSGO_Basic;

#include "game/ISceneNode.h"


#include "game/IMovingSceneNode.h"


#include "game/CHierObject.h"

/* inferred: a mounted gun's script node (position floats, rotation) */
struct MountNodeView {
    unsigned char unknown00[16];
    float m_position[3];
    CQuaternion m_rotation;
};

/* inferred: the weapon node's script object */
struct ScriptNodeView {
    unsigned char unknown00[8];
    struct {
        unsigned char unknown00[4];
        MountNodeView* m_node;
    }* m_data;
};

/* inferred: a hierarchy object's transform at +1520 */
struct CHierObjectView {
    unsigned char unknown000[1520];
    CMatrix m_tm;
};

#include "game/CLightVolumeManager.h"


#include "game/CWeapon.h"



#include "game/CPlayerWeaponObject.h"


#include "game/UserInterface.h"


#include "game/CCamera.h"


#include "game/CAIPlayerDoodad.h"


#include "game/CInputManager.h"


extern CInputManager g_inputMgr;

#include "game/CShellMenu.h"

#include "game/Cheats.h"


#include "game/CScene.h"


extern CScene g_scene;

#include "game/CCDBObject.h"


template <class T> T MathFunClamp(T, T, T);
float MathFunAtan2F(float, float);
float MathFunRandomReal(float, float);
float MathFunRandomRealSigned(float, float);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);
void TriggerActivateMessages(BSGO_Basic*, bool);
void DisplayHint();

extern float MMG_TURNSPEED;
extern IMovingSceneNode* g_pStaticObjectMuzzleFlashPlayer;
extern ISceneNode* g_pCamera;
extern CVector3 g_CameraOffset;

/* inferred: the player's script object (its basic object at +12) */
struct PlayerScriptView {
    unsigned char unknown00[12];
    BSGO_Basic* m_basic;
};

#include "game/CPlayerObject.h"


/* inferred inline: the zoom type, 3 under the zoom cheat */
inline int CPlayerWeaponObject::GetZoomType() const { return g_cheats.m_zoomCheat ? 3 : m_zoomType; }

void CPlayerObject::BeginUpdate(float dt) {
    for (int i = 0; i < 45; i++) {
        if (m_weapons[i])
            m_weapons[i]->m_lightVolumes.Update(dt);
    }
    bool onGround = false;
    float pitchRate = 0.0f;
    float yawRate = 0.0f;
    if (!m_climbing) {
        IVolume* world = g_scene.m_world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 position(m_tm.pos);
        float radius = m_localCapsule.m_radius;
        float z = position.d.v[2];
        CLine3 line(position, CVector3(position.d.v[0], position.d.v[1], z - radius - 0.05f));
        CVolFiber fiber(line);
        CCollision collision;
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, false);
        CCDBObject::DisablePassThru(false);
        bool ground = false;
        if (result != 1 || m_onFloor)
            ground = true;
        onGround = ground;
    }
    if (g_inputMgr.GetValue(m_controller, 22)) {
        if (m_usingMountedWeapon)
            m_mgPitch = 0.0f;
        else if (m_flag396_01)
            m_pitch = 0.0f;
    }
    bool jump = (bool)g_inputMgr.GetValue(m_controller, 11);
    if (jump && m_onFloor && !m_jumping) {
        BSObjectTriggerEvent(m_script, 276, 0, 0, false);
        m_jumping = true;
    }
    if (g_cheats.m_slowmoOnJump) {
        if (g_cheats.m_slowmo > 0.0f)
            g_cheats.m_slowmo -= dt;
        if (jump)
            g_cheats.m_slowmo = 45.0f;
        else if (g_cheats.m_slowmo <= 0.0f)
            g_cheats.m_slowmo = 0.0f;
    }
    if (fabs(m_fovSpeed) > 0.0) {
        m_fov = 0.016683351f * (m_fovSpeed * dt) + m_fov;
        if (m_fovSpeed > 0.0f) {
            if (m_fov >= m_targetFov) {
                m_fovSpeed = 0.0f;
                m_fov = m_targetFov;
            }
        } else if (m_fov <= m_targetFov) {
            m_fovSpeed = 0.0f;
            m_fov = m_targetFov;
        }
    }
    if (g_bInMultiplayerMode && m_respawnFireDelay > 0)
        m_respawnFireDelay -= (int)dt;
    CWeapon* weapon = GetCurrentWeapon();
    if (weapon && weapon->reloading && (unsigned int)weapon->m_reserve != 0)
        m_noShells = 0;
    g_inputMgr.m_zooming[m_controller] = m_noShells;
    if (m_noShells) {
        float zoom = (float)g_inputMgr.GetValue(m_controller, 143);
        zoom -= (float)g_inputMgr.GetValue(m_controller, 142);
        if (fabs(zoom) > 0.0) {
            m_zoomFov = 59.94f * (0.01f * zoom * dt) + m_zoomFov;
            m_zoomFov = MathFunClamp<float>(m_zoomFov, 5.0f, 35.0f);
        }
        TransitionFOV(m_zoomFov, 140.0f);
    } else if (weapon && weapon->reloading) {
        TransitionFOV(35.0f, 140.0f);
    } else if (m_aiming) {
        CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
        if (playerWeapon && playerWeapon->GetZoomType() == 2)
            TransitionFOV(playerWeapon->m_zoomFov, 140.0f);
        else
            TransitionFOV(35.0f, 140.0f);
    } else {
        TransitionFOV(35.0f, 140.0f);
    }
    m_flag394_04 = m_aiming;
    int crouch = g_inputMgr.GetValue(m_controller, 16);
    if (GetCurrentPlayerWeapon() && GetCurrentPlayerWeapon()->GetZoomType() && !m_wielding)
        m_aiming = crouch > 0;
    else
        m_aiming = 0;
    if (!m_aiming)
        m_peeking = 0;
    if (m_usingMountedWeapon || m_mountingMG || !m_flag396_01)
        m_aiming = 0;
    if (!m_flag394_04 && m_aiming) {
        m_lastGroundPosition = m_tm.GetPos();
        m_value078 = 0.0f;
        m_value07c = 0.0f;
    }
    if (m_crouched && !m_canCrouch) {
        BeginStand();
    } else {
        bool crouch = (bool)g_inputMgr.GetValue(m_controller, 12);
        if (crouch && m_flag396_01 && onGround) {
            if (m_crouched)
                BeginStand();
            else
                BeginCrouch();
        }
    }
    if (!m_crouchStarted && m_flag396_01) {
        if (m_crouched) {
            float peek = 0.0f;
            if (!g_bInMultiplayerMode) {
                if (m_aiming && g_Shell.Get_currentControllerSetting() != 2) {
                    peek = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
                    if (peek < 0.01f)
                        peek = 0.0f;
                }
            } else if (m_aiming && g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2) {
                peek = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
                if (peek < 0.01f)
                    peek = 0.0f;
            }
            PeekUp(peek);
        } else if (m_canCrouch) {
            float duck = 0.0f;
            if (!g_bInMultiplayerMode) {
                if (m_aiming && g_Shell.Get_currentControllerSetting() != 2 && onGround) {
                    duck = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 7);
                    if (duck < 0.01f)
                        duck = 0.0f;
                }
            } else if (m_aiming && g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2 && onGround) {
                duck = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 7);
                if (duck < 0.01f)
                    duck = 0.0f;
            }
            DuckDown(duck);
        }
        if (g_bInMultiplayerMode) {
            if (m_heightSpeed > 0.026666669f)
                m_heightSpeed = 0.026666669f;
            else if (m_heightSpeed < -0.026666669f)
                m_heightSpeed = -0.026666669f;
        } else {
            if (m_heightSpeed > 0.073333338f)
                m_heightSpeed = 0.073333338f;
            else if (m_heightSpeed < -0.073333338f)
                m_heightSpeed = -0.073333338f;
        }
        m_heightSpeed = m_heightSpeed / dt;
    }
    g_CameraOffset.d.v[2] = 0.1f + m_localCapsule.m_line.GetEnd().d.v[2];
    if (m_aiming) {
        if (m_flag396_01) {
            if (g_bInMultiplayerMode) {
                float invert = g_Shell.m_mp.players[m_controller].invertLook ? -1.0f : 1.0f;
                if (g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) == 2)
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 138));
                else
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            } else {
                float invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
                if (g_Shell.Get_currentControllerSetting() == 2)
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 138));
                else
                    pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            }
            yawRate = 0.00035156251f * (float)-g_inputMgr.GetValue(m_controller, 9);
            CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
            if (playerWeapon) {
                float scale = 1.0f;
                if (m_noShells)
                    scale = 0.26000002f * ((m_fov - 5.0f) / 30.0f) + 0.04f;
                else if (playerWeapon->GetZoomType() == 2)
                    scale = playerWeapon->m_zoomTurnScale;
                if (m_superAim)
                    scale *= 2.0f;
                pitchRate *= scale;
                yawRate *= scale;
            }
        } else {
            pitchRate = 0.0f;
            yawRate = 0.0f;
        }
        if (!m_flag395_02) {
            m_localVelocity.d.v[0] = 0.0f;
            m_localVelocity.d.v[1] = 0.0f;
            if (!m_noExplosionPush)
                PeekLeftRight();
        } else {
            m_lastGroundPosition = m_tm.GetPos();
        }
        if (m_onFloor) {
            m_flag395_02 = 0;
            m_localVelocity.d.v[2] = 0.0f;
        }
        jump = false;
    } else if (m_mountingMG) {
        CVector3 target;
        m_weaponNode->GetPosition(target);
        CMatrix matrix;
        m_weaponNode->GetTMLocalToWorld(matrix);
        matrix.Multiply(m_mountMatrix, matrix);
        CVector3 front;
        CVector3 direction;
        front = matrix.GetFront();
        direction = m_tm.GetPos();
        direction.Sub(target, direction);
        direction.d.v[2] = 0.0f;
        direction.Normalize();
        float dot = direction.d.v[0] * front.d.v[0] + direction.d.v[1] * front.d.v[1] + direction.d.v[2] * front.d.v[2];
        if (dot < (float)cos(m_mgYawLimit) && m_mgYawLimit < 3.1415927f) {
            BSObjectTriggerEvent(m_script, 168, 0, 0, true);
        } else {
            m_usingMountedWeapon = 1;
            m_mountingMG = 0;
            if (m_currentWeapon >= 0)
                m_weapons[m_currentWeapon]->m_drawEnabled = 0;
            m_mgYaw = 0.0f;
            m_mgPitch = 0.0f;
            m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
            m_pitch = 0.0f;
            m_tm = matrix;
            g_CameraOffset.d.v[2] = g_CameraOffset.d.v[1] = g_CameraOffset.d.v[0] = 0.0f;
        }
    } else if (m_usingMountedWeapon) {
        if (m_mgIsHier) {
            CHierObjectView* mg = (CHierObjectView*)m_weaponNode->AsHierObject();
            CMatrix matrix;
            CMatrix view;
            m_mgObject->DoBeginUpdate(dt, true);
            matrix = mg->m_tm;
            view = matrix;
            CVector3 front(view.front);
            float oldAngle = MathFunAtan2F(m_mgDirection.d.v[0], m_mgDirection.d.v[1]);
            float newAngle = MathFunAtan2F(front.d.v[0], front.d.v[1]);
            m_mgDirection = front;
            m_mgYaw -= newAngle - oldAngle;
            if (m_mgYaw > 3.1415927f)
                m_mgYaw -= 6.2831855f;
            if (m_mgYaw < -3.1415927f)
                m_mgYaw += 6.2831855f;
        }
        float turnSpeed = m_mountedWeapon == m_lastWeapon ? 0.045f : MMG_TURNSPEED;
        float invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
        if (g_Shell.Get_currentControllerSetting() == 2)
            pitchRate = m_turnScale * ((0.0078125f * turnSpeed) * (invert * (float)g_inputMgr.GetValue(m_controller, 138)));
        else
            pitchRate = m_turnScale * ((0.0078125f * turnSpeed) * (invert * (float)g_inputMgr.GetValue(m_controller, 10)));
        yawRate = m_turnScale * ((0.0078125f * turnSpeed) * (float)-g_inputMgr.GetValue(m_controller, 9));
        if (m_mountedWeapon == m_lastWeapon) {
            if (pitchRate == 0.0f && yawRate == 0.0f) {
                if (m_flag397_02) {
                    BSObjectTriggerEvent(m_script, 23, 0, 0, true);
                    m_flag397_02 = 0;
                }
            } else if (!m_flag397_02) {
                BSObjectTriggerEvent(m_script, 22, 0, 0, true);
                m_flag397_02 = 1;
            }
        }
        ShakeCamera(pitchRate, yawRate, dt);
        m_mgYaw = yawRate * dt + m_mgYaw;
        m_mgPitch = pitchRate * dt + m_mgPitch;
        if (m_mgYawLimit < 3.1415927f) {
            m_mgYaw = m_mgYaw >= m_mgYawLimit ? m_mgYawLimit : m_mgYaw;
            m_mgYaw = m_mgYaw <= -m_mgYawLimit ? -m_mgYawLimit : m_mgYaw;
        }
        m_mgPitch = m_mgPitch >= m_mgPitchLimit ? m_mgPitchLimit : m_mgPitch;
        m_mgPitch = m_mgPitch <= -m_mgPitchLimit ? -m_mgPitchLimit : m_mgPitch;
        if (m_mgYaw > 6.2831855f)
            m_mgYaw -= 6.2831855f;
        else if (m_mgYaw < -6.2831855f)
            m_mgYaw += 6.2831855f;
        CMatrix mount;
        if (!m_mgIsHier) {
            ScriptNodeView* script = (ScriptNodeView*)m_weaponNode->GetScriptObject();
            MountNodeView* node = script->m_data->m_node;
            node->m_rotation.GetMatrix(mount);
            mount.RotateZ(-m_mgYaw);
            CMatrix axis(mount);
            axis.Multiply(m_mountMatrix, axis);
            mount.Rotate(axis.right, -m_mgPitch);
            CVector3 position;
            position.d.v[0] = node->m_position[0];
            position.d.v[1] = node->m_position[1];
            position.d.v[2] = node->m_position[2];
            mount.SetPos(position);
            m_weaponNode->SetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        } else {
            CHierObject* mg = m_weaponNode->AsHierObject();
            mount.Ident();
            mount.RotateZ(-m_mgYaw);
            CMatrix axis(mount);
            axis.Multiply(m_mountMatrix, axis);
            mount.Rotate(axis.right, -m_mgPitch);
            CQuaternion rotation;
            rotation.SetFromMatrix(mount);
            mg->SetRotation(rotation);
            mg->DoBeginUpdate(dt, false);
            m_weaponNode->GetTMLocalToWorld(mount);
            SetPlayersMountedMGPositions(&mount);
        }
        m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        g_CameraOffset.d.v[2] = g_CameraOffset.d.v[1] = g_CameraOffset.d.v[0] = 0.0f;
        if (m_mountedWeapon != m_lastWeapon) {
            float angle = MathFunRandomReal(0.0f, 6.2831855f);
            if (g_pStaticObjectMuzzleFlashPlayer) {
                CMatrix flash;
                CMatrix weaponMatrix;
                flash.BuildScale(m_flashScale);
                flash.RotateY(angle);
                flash.Multiply(flash, m_flashMatrix);
                m_weaponNode->GetTMLocalToWorld(weaponMatrix);
                flash.Multiply(flash, weaponMatrix);
                g_pStaticObjectMuzzleFlashPlayer->SetTMLocalToWorld(flash);
            }
        }
    } else {
        m_peek = 0.0f;
        m_duck = 0.0f;
        if (onGround)
            m_flag395_02 = 0;
        if (!m_noExplosionPush) {
            float strafe = 0.0078125f * (float)g_inputMgr.GetValue(m_controller, 8);
            float forward = 0.0078125f * (float)-g_inputMgr.GetValue(m_controller, 7);
            if (m_climbing) {
                m_localVelocity.d.v[0] = 0.1f * (0.09175843f * strafe);
                m_localVelocity.d.v[1] *= 0.5f;
                m_localVelocity.d.v[2] = m_pitch < 0.0f ? forward : -forward;
                m_localVelocity.d.v[2] *= m_localVelocity.d.v[2] > 0.0f ? 0.04170838f : 0.025025027f;
            } else if (!m_flag395_02) {
                if (onGround) {
                    m_localVelocity.d.v[0] = 0.09175843f * strafe;
                    m_localVelocity.d.v[1] = forward;
                    if (g_bInMultiplayerMode)
                        m_localVelocity.d.v[1] *= 0.09175843f;
                    else
                        m_localVelocity.d.v[1] *= m_localVelocity.d.v[1] > 0.0f ? 0.09175843f : 0.066733405f;
                    m_fallScale = 1.0f;
                } else {
                    m_localVelocity.d.v[0] = 0.09175843f * (0.1f * strafe) + m_localVelocity.d.v[0];
                    m_localVelocity.d.v[1] = 0.09175843f * (0.1f * forward) + m_localVelocity.d.v[1];
                    float lengthSq = m_localVelocity.d.v[0] * m_localVelocity.d.v[0] + m_localVelocity.d.v[1] * m_localVelocity.d.v[1];
                    if (lengthSq > 0.0084196096f) {
                        float scale = 0.09175843f / std::sqrtf(lengthSq);
                        m_localVelocity.d.v[0] *= scale;
                        m_localVelocity.d.v[1] *= scale;
                    }
                }
                if (m_onFloor)
                    m_localVelocity.d.v[2] = 0.0f;
                if (m_onGround) {
                    if (m_fallScale > 0.01f)
                        m_fallScale *= (float)pow(0.99f, dt);
                    if (m_fallScale < 0.01f)
                        m_fallScale = 0.01f;
                    m_localVelocity.d.v[0] *= m_fallScale;
                    m_localVelocity.d.v[1] *= m_fallScale;
                }
            }
        } else {
            m_localVelocity.d.v[0] = m_localVelocity.d.v[1] = m_localVelocity.d.v[2] = 0.0f;
        }
        if (jump && m_climbing)
            m_climbing = 0;
        if (m_crouched && onGround) {
            m_localVelocity.d.v[0] *= 0.25f;
            m_localVelocity.d.v[1] *= 0.25f;
        }
        if (m_flag396_01) {
            float invert;
            if (g_bInMultiplayerMode)
                invert = g_Shell.m_mp.players[m_controller].invertLook ? -1.0f : 1.0f;
            else
                invert = g_inputMgr.m_inverted ? -1.0f : 1.0f;
            pitchRate = 0.00035156251f * (invert * (float)g_inputMgr.GetValue(m_controller, 10));
            yawRate = 0.00035156251f * (float)-g_inputMgr.GetValue(m_controller, 9);
        } else {
            pitchRate = 0.0f;
            yawRate = 0.0f;
        }
    }
    if (!m_noExplosionPush && !m_onFloor && !m_mountingMG && !m_usingMountedWeapon && !m_climbing) {
        if (m_collided)
            m_localVelocity.d.v[2] = -0.005455351f * dt + m_localVelocity.d.v[2];
        if (!m_flag395_01 && m_localVelocity.d.v[2] <= 0.0f) {
            m_fallStartZ = m_tm.GetPos().d.v[2];
            m_flag395_01 = 1;
        }
    }
    float fall = 0.0f;
    if (m_flag395_01 && (onGround || m_onGround)) {
        m_flag395_01 = 0;
        fall = m_fallStartZ - m_tm.GetPos().d.v[2];
        if (fall > 4.0f) {
            if (g_cheats.m_invincible) {
                TriggerScriptEvent(232, 0, false);
            } else if (m_fallingDamage) {
                m_ui.AddHitDirection(1);
                m_ui.AddHitDirection(3);
                m_ui.AddHitDirection(4);
                m_ui.AddHitDirection(2);
                g_inputMgr.SetFeedback(m_controller, 12, 0, 1.0f, 0.1f);
                TriggerScriptEvent(232, (void*)((int)(fall - 4.0f) * 5), false);
            }
        }
    }
    if (m_forceApplied && !m_noExplosionPush) {
        m_forceApplied = 0;
        m_flag395_02 = 1;
        CMatrix inverse;
        inverse.FastInverse(m_tm);
        CVector3 force;
        inverse.TransformVector(force, m_force);
        m_localVelocity.Add(force);
        if (m_localVelocity.d.v[2] < 0.0f)
            m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], -0.21f, 0.0f);
        else
            m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], 0.0f, 0.21f);
    }
    if (onGround && jump && !m_noExplosionPush && !m_crouched && !m_crouchStarted) {
        m_localVelocity.d.v[2] += 0.09175843f;
        if (m_flag395_02) {
            if (m_localVelocity.d.v[2] < 0.0f)
                m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], -0.21f, 0.0f);
            else
                m_localVelocity.d.v[2] = MathFunClamp<float>(m_localVelocity.d.v[2], 0.0f, 0.21f);
        }
    } else {
        jump = false;
    }
    if (m_crouchStarted && !m_noExplosionPush && m_heightSpeed > 0.0f) {
        m_localVelocity.d.v[1] = 0.0f;
        m_localVelocity.d.v[0] = 0.0f;
    }
    m_tm.TransformVector(m_velocity, m_localVelocity);
    if (m_deathTime > 0.0f || m_dead) {
        m_velocity.d.v[0] = 0.0f;
        m_velocity.d.v[1] = 0.0f;
        m_localVelocity.d.v[0] = 0.0f;
        m_localVelocity.d.v[1] = 0.0f;
        if (m_deathTime > 0.0f)
            UpdateDeathSequence(dt);
    }
    if (!m_usingMountedWeapon) {
        ShakeCamera(pitchRate, yawRate, dt);
        m_pitch = pitchRate * dt + m_pitch;
        m_yaw = yawRate * dt + m_yaw;
        if (m_yaw > (double)6.2831855f)
            m_yaw -= (double)6.2831855f;
        else if (m_yaw < -(double)6.2831855f)
            m_yaw += (double)6.2831855f;
        if (m_recoil < 0.0f) {
            if (m_pitch > m_lastPitch)
                m_recoil += m_pitch - m_lastPitch;
            float step;
            if (m_recoil < 0.0f) {
                CPlayerWeaponObject* playerWeapon = GetCurrentPlayerWeapon();
                step = 0.003f * playerWeapon->m_recoilRecovery * dt;
                if (-step < m_recoil) {
                    step = -m_recoil;
                    m_recoil = 0.0f;
                } else {
                    m_recoil += step;
                }
            } else {
                step = 0.0f;
                m_recoil = 0.0f;
            }
            m_pitch += step;
        }
        m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
        float pitch = m_pitch;
        float recoil = MathFunClamp<float>(m_recoilPitch * dt, 0.0f, m_recoilPitch);
        m_pitch -= recoil;
        if (fabs(m_recoilYaw) > 0.0) {
            m_yaw += MathFunRandomRealSigned(-m_recoilYaw / 2.0f, m_recoilYaw / 2.0f);
            m_recoilYaw = 0.0f;
        }
        m_recoilStep = -recoil;
        m_pitch = MathFunClamp<float>(m_pitch, -1.45f, 1.45f);
        if (fabs(m_recoilPitch) < 0.001f)
            m_recoilPitch = 0.0f;
        m_recoil += m_pitch - pitch;
        m_lastPitch = m_pitch;
        m_recoilPitch -= recoil;
        if (m_recoilPitch < 0.0f)
            m_recoilPitch = 0.0f;
    }
    UpdateMovePath(dt);
    if (!m_noExplosionPush || m_flag396_01) {
        m_cameraTM.BuildRotX(-m_pitch);
        m_cameraTM.Translate(g_CameraOffset);
    } else {
        m_cameraTM.BuildTrans(g_CameraOffset);
    }
    CVector3 cameraPosition;
    g_pCamera->GetPosition(cameraPosition);
    m_camera.GetForward(m_cameraForward);
    float fire = (float)g_inputMgr.GetValue(m_controller, 14);
    if (m_grenadeHoldTime >= 0.0f && !m_weaponHidden) {
        m_grenadeHoldTime += dt;
        if (m_grenadeHoldTime > 120.0)
            m_grenadeHoldTime = 120.0f;
    }
    bool fired = false;
    if (!IsDisabled()) {
        if (m_fireDelay >= 0.0 && !m_weaponHidden) {
            if (m_fireDelay < dt) {
                FireMyWeapon(0.0f);
                BSObjectTriggerEvent(m_script, 160, 0, 0, true);
                fired = true;
                m_fireDelay = -1.0f;
            } else {
                m_fireDelay -= dt;
            }
        }
        if (!fired && !m_weaponHidden && (m_currentWeapon >= 0 || m_usingMountedWeapon)) {
            if (fire) {
                if (m_respawnFireDelay <= 0) {
                    BSObjectTriggerEvent(m_script, 16, *(void**)&fire, 0, true);
                    m_fireValue = fire;
                    if (m_usingMountedWeapon && m_mountedWeapon != m_lastWeapon) {
                        static float osc = 0.0f;
                        static float osc_add = 1.0f;
                        static float max_osc = 1.0f;
                        static float osc_dist = 0.006f;
                        CMatrix matrix;
                        CVector3 offset;
                        if (!m_mgIsHier) {
                            m_weaponNode->GetTMLocalToWorld(matrix);
                            offset.Scale(matrix.GetFront(), osc_dist * osc);
                            offset.Add(matrix.GetPos());
                            matrix.SetPos(offset);
                            m_weaponNode->SetTMLocalToWorld(matrix);
                        } else {
                            osc_dist = 0.02f;
                            offset.Scale(m_mountMatrix.GetFront(), osc_dist * osc);
                            offset.Add(m_mountMatrix.GetPos());
                            m_mountMatrix.SetPos(offset);
                        }
                        osc = osc_add * dt + osc;
                        if (osc >= max_osc || osc <= -max_osc) {
                            osc = osc_add * max_osc;
                            osc_add = -osc_add;
                        }
                    }
                }
            } else if (!fire && m_fireValue) {
                BSObjectTriggerEvent(m_script, 148, *(void**)&fire, 0, true);
                if (m_usingMountedWeapon)
                    m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                else
                    m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
            } else {
                if (m_usingMountedWeapon)
                    m_mountedWeapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
                else
                    m_weapons[m_currentWeapon]->Shoot((EWeaponShootType)1, 0);
            }
        }
        if (!m_weaponHidden) {
            if (g_inputMgr.GetValue(m_controller, 21))
                BSObjectTriggerEvent(m_script, 20, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 15))
                BSObjectTriggerEvent(m_script, 17, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 19))
                BSObjectTriggerEvent(m_script, 18, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 20))
                BSObjectTriggerEvent(m_script, 19, 0, 0, false);
            if (g_inputMgr.GetValue(m_controller, 13)) {
                if (!g_bInMultiplayerMode) {
                    if (m_triggerChecks && m_grenadeHoldTime < 0.0f && m_fireDelay < 0.0f)
                        TriggerActivateMessages(((PlayerScriptView*)m_script)->m_basic, false);
                } else if (g_Shell.PassPlayersMultiPlayerControllerValue(m_controller) != 2) {
                    BSObjectTriggerEvent(m_script, 18, 0, 0, false);
                }
            }
        }
        float speed = m_velocity.Length();
        if (speed > 0.07340675f) {
            if (m_speedState != 2) {
                BSObjectTriggerEvent(m_script, 130, (void*)2, 0, false);
                m_speedState = 2;
            }
        } else if (speed > 0.0091758426f) {
            if (m_speedState != 1) {
                BSObjectTriggerEvent(m_script, 130, (void*)1, 0, false);
                m_speedState = 1;
            }
        } else if (m_speedState != 0) {
            BSObjectTriggerEvent(m_script, 130, 0, 0, false);
            m_speedState = 0;
        }
    }
    m_position = m_tm.GetPos();
    m_crouchHeight = m_localCapsule.m_line.GetEnd().d.v[2];
    m_doodad.PreUpdate();
    PlaySounds(onGround, jump, fall, dt);
    if (g_inputMgr.GetValue(m_controller, 126) && !g_bInMultiplayerMode)
        DisplayHint();
}
