// A fragment of bsbifunc.cpp (0x8002bb64): MakeNoise(ISceneNode*, ...) takes
// the node's AI filter (through its AI doodad, slot +204) and position (slot
// +64) and inlines the general MakeNoise after it (the file is compiled with
// deferred inlining, so the source is in reverse image order). That MakeNoise propagates a sound to
// all AI objects: its source, filter object (and that filter's object at
// +12), position, type, loudness clamped to 0..6, a radius of 10 (inferred),
// a flag and a value. Sounds of type 51 are dropped while the player's script
// data has both values at +16 and +20 set. The functions, classes and globals
// are named by the symbols; the player's GetScriptObject slot (0x60) follows
// the ISceneNode views (placeholders named by offset before it), the script
// object and BSGO_Basic views follow bsbifunc_soundbank.cpp, and the sound
// info layout, the script data view and the parameter meanings are inferred.
// The ISceneNode slot names and the doodad view are inferred. The rest of the
// file is in other units.
#include "game/CVector3.h"

#include "game/CAIFilterRealPosition.h"


/* inferred: the script data's two values at +16 and +20 */
struct ScriptDataView {
    unsigned char unknown00[16];
    int m_value10;
    int m_value14;
};

#include "game/BSGO_Basic.h"


#include "game/BSObject.h"

class CAIFilterObject;

#include "game/ISceneNode.h"
#include "game/CAIDoodad.h"
#include "game/CPlayerObject.h"
#include "game/CScene.h"


extern CScene g_scene;

/* inferred: the filter object's object at +12 */
#include "game/CAIFilterObject.h"


/* inferred layout */
struct CAIFilterSoundInfo {
    void* m_source;
    CAIFilterObject* m_filter;
    CAIFilterRealPosition m_position;
    short m_type;
    unsigned char unknown1a[2];
    void* m_object;
    float m_radius;
    float m_loudness;
    bool m_flag;
    int m_value;
};

#include "game/CAIFilterGlobal.h"


void MakeNoise(void* source, CAIFilterObject* filter, const CVector3& position, int type, float loudness, bool flag,
               int value) {
    if (type == 51) {
        ScriptDataView* data = (ScriptDataView*)g_scene.GetPlayer(0)->GetScriptObject()->basic->GetScriptData();
        if (data->m_value10 != 0 && data->m_value14 != 0)
            return;
    }
    if (loudness < 0.0f)
        loudness = 0.0f;
    if (loudness > 6.0f)
        loudness = 6.0f;
    CAIFilterSoundInfo info;
    info.m_source = source;
    info.m_filter = filter;
    info.m_type = type;
    // the copy with the header's (fff) constructor, z and y read first (decision (cz))
    // copied through CAIFilterRealPosition's operator= (the original's float-by-float copy order; the shared
    // CVector3 copies its union): x, y, z at the same offsets in both classes (pc-hazards.md)
    CVector3 p;
    *(CAIFilterRealPosition*)&p = *(const CAIFilterRealPosition*)&position;
    info.m_position = *(CAIFilterRealPosition*)&p;
    if (filter && filter->m_script)
        info.m_object = filter->m_script;
    else
        info.m_object = 0;
    info.m_loudness = loudness;
    info.m_radius = 10.0f;
    info.m_flag = flag;
    info.m_value = value;
    CAIFilterGlobal::PropagateSoundToAllObjects(info);
}

void MakeNoise(ISceneNode* node, int type, float loudness, int value) {
    CAIFilterObject* filter = 0;
    if (node && node->GetAIDoodad())
        filter = node->GetAIDoodad()->m_filter;
    CVector3 position;
    if (node)
        node->GetPosition(position);
    const CVector3& pos = position;
    MakeNoise(node, filter, pos, type, loudness, true, value);
}
