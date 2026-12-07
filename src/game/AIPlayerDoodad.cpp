// AIPlayerDoodad.cpp: CAIPlayerDoodad, the AI doodad that drives a player
// object through a CAIFilterPlayerObject. The whole file: the weak
// GetSceneNode, Update, PreUpdate, CleanUp, Init, the destructor (its table
// pointer, then CAIDoodad's destructor) and the constructor (CAIDoodad's
// constructor, its table pointer, the filter pointer at +4 cleared), with
// the class's virtual table and RTTI record.
// The class names come from the mangled symbols; the table's slot order from
// __vt__15CAIPlayerDoodad (CAIDoodad's destructor, GetSceneNode and its two
// fire methods, defined in other files). Only the members these functions
// touch are declared, at their offsets. GetSceneNode is inline in the
// original (a weak symbol), so it is defined __declspec(weak) where the
// original places it; the destructor is the key function.
class ISceneNode;
class CPlayerObject;
class CStaticObject;

class CAIPlayerObject {
public:
    void Init();
};

#include "game/CAIFilterObject.h"


class CAIFilterPlayerObject : public CAIFilterObject {
public:
    CAIFilterPlayerObject();
    virtual ~CAIFilterPlayerObject();
    void Update(float);
    void PreUpdate();
    void SetOneTimeVars();
    void UpdateManualUpdateVars();

    unsigned char unknown14[4];
};



#include "game/CAIPlayerDoodad.h"
#include "game/CPlayerObject.h"


__declspec(weak) ISceneNode* CAIPlayerDoodad::GetSceneNode() const {
    return (ISceneNode*)m_player;
}

void CAIPlayerDoodad::Update(float time) {
    ((CAIFilterPlayerObject*)m_filter)->Update(time);
}

void CAIPlayerDoodad::PreUpdate() {
    ((CAIFilterPlayerObject*)m_filter)->PreUpdate();
}

void CAIPlayerDoodad::CleanUp() {
    delete (CAIFilterPlayerObject*)m_filter;
}

void CAIPlayerDoodad::Init(CPlayerObject* player) {
    if (!m_filter)
        m_filter = new CAIFilterPlayerObject;
    ((CAIFilterPlayerObject*)m_filter)->LinkGameObject(this);
    m_player = player;
    CAIDoodad::Init();
    CAIFilterPlayerObject* filter = (CAIFilterPlayerObject*)(m_filter);
    filter->SetOneTimeVars();
    filter->UpdateManualUpdateVars();
    ((CAIPlayerObject*)filter->m_aiObject)->Init();
}

CAIPlayerDoodad::~CAIPlayerDoodad() {
}

CAIPlayerDoodad::CAIPlayerDoodad() {
    m_filter = 0;
}
