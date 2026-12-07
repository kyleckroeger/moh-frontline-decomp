// AISoldierDoodad.cpp: CAISoldierDoodad, the AI doodad that drives a soldier
// through a CAIFilterSoldierObject placed in the soldier's memory. The whole
// file, with the class's virtual table and RTTI record (slot order from
// __vt__16CAISoldierDoodad; the destructor is the key function).
// GetSceneNode returns the soldier at +80; it is inline in the original (a
// weak symbol), so it is defined __declspec(weak) where the original places
// it. Both fire functions take the filter's target guess position, finish a
// pending reload of the soldier's current weapon (20 rounds added), fire (the
// MMG at the target, or the current weapon from the bullet emitter's
// position towards the target) and, when a shot was fired, set bit 0 of the
// AI soldier's flags (+432). Update, PreUpdate, CleanUp and Init follow, then
// the destructor (its table pointer; the filter object at +4 deleted through
// its virtual destructor; then CAIDoodad's destructor) and the constructor
// (CAIDoodad's constructor, then its table pointer). The class names come
// from the mangled symbols. Only the members these functions touch are
// declared, at their offsets (their names are not original); the reload,
// weapon-slot and translation helpers are inferred inlines (the translation
// returned by value gives the original's dead stack copy).
class ISceneNode;
class CStaticObject;
struct BSObject;



#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CWeapon.h"
#include "game/CSoldierObject.h"






bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

class CAISoldierObject {
public:
    void Init();

    unsigned char unknown000[432];
    unsigned int m_flags;
};

#include "game/CAIFilterObject.h"


#include "game/CAIFilterSoldierObject.h"




#include "game/CAISoldierDoodad.h"


__declspec(weak) ISceneNode* CAISoldierDoodad::GetSceneNode() const {
    return (ISceneNode*)m_soldier;
}

void CAISoldierDoodad::FireMMGAtCurrentTarget(CStaticObject* gun) {
    CAIFilterSoldierObject* filter = (CAIFilterSoldierObject*)(m_filter);
    CAIFilterRealPosition target;

    filter->GetTargetGuessPosition(target);
    if (m_soldier->IsReloading())
        m_soldier->FinishReloading(m_soldier->m_currentWeapon);
    if (m_soldier->FireMMG((CVector3&)target, gun))
        ((CAISoldierObject*)filter->m_aiObject)->m_flags |= 1;
}

void CAISoldierDoodad::FireAtCurrentTarget(float spread) {
    CAIFilterSoldierObject* filter = (CAIFilterSoldierObject*)(m_filter);
    CAIFilterRealPosition target;

    filter->GetTargetGuessPosition(target);
    if (m_soldier->IsReloading())
        m_soldier->FinishReloading(m_soldier->m_currentWeapon);
    CMatrix emitter;
    m_soldier->GetBulletEmitterMatrix(emitter);
    CVector3 origin;
    origin = emitter.GetPos();
    CVector3 direction;
    direction.d.v[0] = target.x - origin.d.v[0];
    direction.d.v[1] = target.y - origin.d.v[1];
    direction.d.v[2] = target.z - origin.d.v[2];
    if (m_soldier->FireWeapon(m_soldier->m_currentWeapon, origin, direction, spread))
        ((CAISoldierObject*)filter->m_aiObject)->m_flags |= 1;
}

void CAISoldierDoodad::Update(float time) {
    CAIFilterSoldierObject* filter = (CAIFilterSoldierObject*)(m_filter);

    filter->Update(time);
    if ((m_flags & 1) && !(m_previousFlags & 1))
        BSObjectTriggerEvent(filter->m_script, 124, 0, 0, false);
}

void CAISoldierDoodad::PreUpdate() {
    ((CAIFilterSoldierObject*)m_filter)->PreUpdate();
}

void CAISoldierDoodad::CleanUp() {
    delete (CAIFilterSoldierObject*)m_filter;
}

void CAISoldierDoodad::Init(CSoldierObject* soldier) {
    m_filter = new ((char*)soldier + 17584) CAIFilterSoldierObject;
    ((CAIFilterSoldierObject*)m_filter)->LinkGameObject(this);
    m_soldier = soldier;
    CAIDoodad::Init();
    CAIFilterSoldierObject* filter = (CAIFilterSoldierObject*)(m_filter);
    filter->SetOneTimeVars();
    filter->UpdateManualUpdateVars();
    ((CAISoldierObject*)filter->m_aiObject)->Init();
}

CAISoldierDoodad::~CAISoldierDoodad() {
    delete (CAIFilterSoldierObject*)m_filter;
}

CAISoldierDoodad::CAISoldierDoodad() {
}
