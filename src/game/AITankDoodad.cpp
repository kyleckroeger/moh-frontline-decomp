// AITankDoodad.cpp: CAITankDoodad, the AI doodad that drives a tank through a CAIFilterTankObject placed in the
// tank's memory. The whole file: the weak GetSceneNode, Update, PreUpdate, CleanUp, Init, the destructor (its table
// pointer; the filter object at +4 deleted through its virtual destructor and cleared; then CAIDoodad's destructor)
// and the constructor (CAIDoodad's constructor, then its table pointer), with the class's virtual table and RTTI
// record. The class names come from the mangled symbols; the table's slot order from __vt__13CAITankDoodad
// (CAIDoodad's two fire methods are defined in another file). GetSceneNode is inline in the original (a weak
// symbol), so it is defined __declspec(weak) where the original places it; the destructor is the key function.

#include "game/CAITankObject.h"

#include "game/CAIFilterObject.h"


#include "game/CAIFilterTankObject.h"

#include "game/CTankObject.h"

__declspec(weak) ISceneNode* CAITankDoodad::GetSceneNode() const {
    return m_tank;
}

void CAITankDoodad::Update(float time) {
    ((CAIFilterTankObject*)m_filter)->Update(time);
}

void CAITankDoodad::PreUpdate() {
    ((CAIFilterTankObject*)m_filter)->PreUpdate();
}

void CAITankDoodad::CleanUp() {
    delete (CAIFilterTankObject*)m_filter;
    m_filter = 0;
}

void CAITankDoodad::Init(CTankObject* tank) {
    m_filter = new (tank->m_aiFilterStorage) CAIFilterTankObject;
    m_filter->LinkGameObject(this);
    m_tank = tank;
    CAIDoodad::Init();
    CAIFilterTankObject* filter = (CAIFilterTankObject*)m_filter;
    filter->SetOneTimeVars();
    filter->UpdateManualUpdateVars();
    ((CAITankObject*)filter->m_aiObject)->Init();
}

CAITankDoodad::~CAITankDoodad() {
    delete (CAIFilterTankObject*)m_filter;
    m_filter = 0;
}

CAITankDoodad::CAITankDoodad() {
}
