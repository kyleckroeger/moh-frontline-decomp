// CScene's deferred modifications: while the scene is being updated, adding
// or removing a node, setting the camera or world and adding a player are
// queued as commands (a pointer to the matching _now member function and the
// node) and run later; otherwise they run at once. CScene, ISceneNode,
// SModCommand and fast_vec are named by the mangled symbols; the scene, the
// command and the vector layouts are inferred, and CScene is a non-virtual
// view. The member-function pointers are the file's .data constants.
// Compiled with deferred inlining, so the functions appear in reverse.
class ISceneNode;
class CCamera;
class CWorldObject;
class CPlayerObject;

#include "game/DwiContainers.h"

#include "game/CScene.h"
#include "game/CPlayerObject.h"
#include "game/CCamera.h"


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
        command.node = (ISceneNode*)world;
        m_commands.push_back(command);
    } else {
        SetWorld_now((ISceneNode*)world);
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
