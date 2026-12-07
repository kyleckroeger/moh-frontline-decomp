// CSoldierObject, the functions at the start of the file: the AI doodad
// accessor and identity casts, script destruction, head tracking, fading and
// SetBulletEmitter (with the current weapon's emitter: the named skeleton
// bone's index and, from the object's attachment point 0xE6E804D5, the emitter
// matrix; invalid without the weapon emitter or the attachment point). The
// class is game/CSoldierObject.h. The accessor and casts are weak in the
// original and lie here, ahead of Destroy, so the header only declares them
// and they are defined __declspec(weak) (decision (y)). The skeleton is read
// through the inline GetSkeleton accessor (register order, as in
// Soldier_object_attach.cpp) and the loop variables are declared in the order
// that gives the original's registers. The script object's user, the static
// object's mesh and its model are still local views.
extern "C" int stricmp(const char*, const char*);

class CStaticObject;
class CAIDoodad;

#include "game/CMatrix.h"


// The object at BSObject+12; only its first virtual slot is called here, and
// its name is unknown (as in bsmachin.cpp).
class BSObjectUserView {
    unsigned char unknown00[12];

public:
    virtual void unknownVirtual0();
};

struct BSObject {
    unsigned char unknown00[12];
    BSObjectUserView* user;
};

#include "game/CWeapon.h"


struct SoldierAttachPointView {
    CMatrix matrix;
    unsigned int id;
    unsigned char unknown44[12];
};

struct SoldierModelView {
    unsigned char unknown00[40];
    SoldierAttachPointView* attachPoints;
    int attachPointCount;
};

struct SoldierMeshView {
    unsigned char unknown00[4];
    SoldierModelView* model;
};

struct SoldierStaticObjectView {
    unsigned char unknown00[48];
    SoldierMeshView* mesh;
};

#include "game/CSoldierObject.h"

__declspec(weak) const CAIDoodad* CSoldierObject::GetAIDoodad() const {
    return &m_doodad;
}

__declspec(weak) const CSoldierObject* CSoldierObject::AsSoldierObject() const {
    return this;
}

__declspec(weak) CSoldierObject* CSoldierObject::AsSoldierObject() {
    return this;
}

void CSoldierObject::Destroy() {
    if (m_script && m_script->user)
        m_script->user->unknownVirtual0();
}

void CSoldierObject::SetHeadTrans(bool trans) {
    if (m_headTransState <= 1)
        m_headTransState = trans;
    else if (m_headTransState == 2 && !trans)
        m_headTransState = 3;
}

void CSoldierObject::SetHeadTrackPlayer(bool track, int target) {
    if (track != m_headTrackPlayer) {
        m_headTrackPlayer = track;
        m_headTrackTarget = target;
        m_headTrackChanged = 1;
    }
}

void CSoldierObject::FadeOut(float duration) {
    m_fading = true;
    m_fadeTime = 0.0f;
    m_fadeDuration = duration;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    m_weaponsRemoved = false;
}

void CSoldierObject::SetBulletEmitter(CStaticObject* object, char* name) {
    if (!m_weapons[m_currentWeapon]->m_muzzleFlash) {
        m_emitterValid = false;
        return;
    }
    int j;
    int count;
    CharSkel_t* table = GetSkeleton();
    unsigned int i;
    for (i = 0; i < table->bonecount; i++) {
        if (stricmp(table->bones[i].name, name) == 0)
            break;
    }
    SoldierModelView* model = ((SoldierStaticObjectView*)object)->mesh->model;
    count = model->attachPointCount;
    if (count > 0) {
        SoldierAttachPointView* point = model->attachPoints;
        for (j = 0; j < count; j++, point++) {
            if (point->id == 0xE6E804D5) {
                m_emitterIndex = i;
                m_emitterMatrix = point->matrix;
                m_emitterValid = true;
                break;
            }
        }
        if (j >= count) {
            m_emitterIndex = 0;
            m_emitterValid = false;
        }
    }
}
