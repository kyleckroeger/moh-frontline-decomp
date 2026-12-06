// A fragment of bsbifunc.cpp (0x8001e3ec): the scheduled buddy-player check
// (clears the second output; for a nonzero mode, 1 when the script object's AI
// does not have the target's scene-node position in line of sight within the
// distance, otherwise 1 when it does), the weak BSGO_Basic::GetSceneNode (0),
// emitted after its first use, then the scheduled corpse-search check: when
// the script object's AI sees a corpse, it stores the corpse's script object
// and 0 in the two outputs and returns 1, otherwise 0. The file name is this project's; the original record
// is bsbifunc.cpp and the functions around these are not reconstructed. The
// functions, classes and globals are named by the mangled symbols; ISceneNode
// is declared with its virtual functions in the order of __vt__10ISceneNode
// (GetAIDoodad at +204) and BSGO_Basic in the order of __vt__10BSGO_Basic;
// BSObject, the AI object, filter, doodad, owner, trigger and vector views and
// the script helper are inferred (members at their offsets,
// names not original; the position is passed to the AI as its real-position
// type).
class CCollision;
class CDrawContext;
class CMatrix;
#include "game/CVector3.h"

class CBullet;
class CLight;
class CPlayerObject;
struct CAIDoodad;

#include "game/ISceneNode.h"



class BSObject;

struct AIOwnerView {
    unsigned char unknown00[12];
    BSObject* script;
};

class CAIFilterRealPosition;

class CAIObject {
public:
    bool IsObjectInLineOfSight(CAIFilterRealPosition&, float, bool);
    CAIObject* CheckFieldOfViewCorpse();
    CAIObject* CheckFieldOfViewModeList();
    CAIObject* CheckLineOfSightModeList();

    unsigned char unknown00[8];
    AIOwnerView* m_owner;
};

struct CAIFilterView {
    unsigned char unknown00[8];
    CAIObject* object;
};

struct CAIDoodad {
    void* unknown00;
    CAIFilterView* filter;
};

#include "game/BSGO_Basic.h"


struct TriggerCoreView {
    unsigned char unknown00[121];
    unsigned char searchScale;
};

struct TriggerObject_struct {
    unsigned char unknown00[4];
    TriggerCoreView* core;
};

class BSObject {
public:
    unsigned char unknown00[8];
    TriggerObject_struct* trigger;
    BSGO_Basic* user;
};

inline BSObject* GetScript(CAIObject* ai) {
    if (ai)
        return ai->m_owner->script;
    return 0;
}

int DoBuddyPlayerCheck(BSObject* object, int mode, int distance, int target, int*, int* extra) {
    CAIFilterView* filter = object->user->GetSceneNode()->GetAIDoodad()->filter;
    CVector3 position;
    ((BSObject*)target)->user->GetSceneNode()->GetPosition(position);
    *extra = 0;
    if (mode)
        return filter->object->IsObjectInLineOfSight((CAIFilterRealPosition&)position, distance, false) ? 0 : 1;
    return filter->object->IsObjectInLineOfSight((CAIFilterRealPosition&)position, distance, false) != 0;
}



int DoCorpseSearch(BSObject* object, int, int, int, int* found, int* extra) {
    BSObject* script = GetScript(object->user->GetSceneNode()->GetAIDoodad()->filter->object->CheckFieldOfViewCorpse());
    if (!script)
        return 0;
    *extra = 0;
    *found = (int)script;
    return 1;
}
