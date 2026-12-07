// A fragment of Soldier_object.cpp (0x800a9d04): CSoldierObject's floating
// bone controls (detach and attach set the attached flag when a floating
// object exists; detaching the object clears the flag and the object),
// AttachObjectToFloatingBone (when the named emitter exists and no object is
// floating, stores the object and the floating matrix: the emitter's matrix,
// or, given an attachment id, the inverse of the object's matching
// attachment point) and GetAttachPointMatrix (copies the named emitter's
// matrix; both return whether the emitter was found). The emitter table is
// the skinned animation's skeleton (CharSkel_t), read through the inline
// GetSkeleton accessor, which keeps it in one register across the search, as
// in Soldier_object_attach.cpp. The file name is this project's; the original
// record is Soldier_object.cpp and the functions around these are not
// reconstructed. CSoldierObject is the shared game/CSoldierObject.h (decision
// (s)); the static mesh's model view is inferred.
extern "C" int stricmp(const char*, const char*);

class CStaticObject;
class CAIDoodad;

#include "game/CMatrix.h"


#include "game/CSoldierObject.h"
#include "game/CStaticMesh.h"
#include "game/CStaticObject.h"

// inferred: a static mesh's model (its attach points at +0x28)
struct SoldierAttachPointView {
    CMatrix matrix;
    int id;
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

void CSoldierObject::DetachFloatingBone() {
    if (m_floatingObject)
        m_floatingBoneAttached = false;
}

void CSoldierObject::AttachFloatingBone() {
    if (m_floatingObject)
        m_floatingBoneAttached = true;
}

void CSoldierObject::DetachObjectFromFloatingBone() {
    m_floatingBoneAttached = false;
    m_floatingObject = 0;
}



bool CSoldierObject::AttachObjectToFloatingBone(CStaticObject* object, char* name, int id) {
    CharSkel_t* table = GetSkeleton();
    unsigned int i;

    if (!object)
        return false;
    for (i = 0; i < table->bonecount; i++) {
        if (!stricmp(table->bones[i].name, name))
            break;
    }
    if (i == table->bonecount)
        return false;
    if (m_floatingObject)
        return false;
    m_floatingObject = object;
    CMatrix matrix;
    if (id) {
        SoldierModelView* model = ((SoldierMeshView*)object->m_mesh)->model;
        int j;
        int count = model->attachPointCount;
        SoldierAttachPointView* point = model->attachPoints;
        for (j = 0; j < count; j++, point++) {
            if (point->id == id) {
                j = count;
                matrix.Inverse(point->matrix);
            }
        }
        m_floatingMatrix = matrix;
    } else {
        m_floatingMatrix = *table->bones[i].matrix;
    }
    return true;
}

bool CSoldierObject::GetAttachPointMatrix(char* name, CMatrix* matrix) {
    CharSkel_t* table = GetSkeleton();
    unsigned int i;

    for (i = 0; i < table->bonecount; i++) {
        if (!stricmp(table->bones[i].name, name))
            break;
    }
    if (i == table->bonecount)
        return false;
    *matrix = *table->bones[i].matrix;
    return true;
}
