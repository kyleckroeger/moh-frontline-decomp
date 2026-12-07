// A fragment of objcreate.cpp (0x8003bf70): BSGO_Player's GetScriptData, GetSceneNode and GetProximityData: the script
// data at +16, the scene node at +44 and the proximity data at +48. They are
// weak copies of inlines emitted in this file, so BSGO_Player.h declares them and they are defined
// __declspec(weak) here (decision (y)); the members and result types are inferred. The classes
// and functions are named by the symbols. The rest of the file is in other
// units.
#include "game/BSGO_Player.h"
#include "game/CPlayerObject.h"

__declspec(weak) void* BSGO_Player::GetScriptData() {
    return m_scriptData;
}

__declspec(weak) ISceneNode* BSGO_Player::GetSceneNode() {
    return m_player;
}

__declspec(weak) _ProximityData* BSGO_Player::GetProximityData() {
    return (_ProximityData*)m_proximityData;
}
