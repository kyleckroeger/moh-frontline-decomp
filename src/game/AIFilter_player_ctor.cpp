// A fragment of AIFilter.cpp (0x8005ad6c): the CAIFilterPlayerObject
// constructor (a 1856-byte CAIPlayerObject for this filter kept at +8). The
// file name is this project's; the original record is AIFilter.cpp. The
// classes and functions are named by the mangled symbols; the views and
// members are inferred. CAIFilterObject's destructor (defined later in the
// original file, AIFilter_caifilterobject_dtor.cpp) is only declared, so the
// constructor's cleanup calls it.
extern "C" {
#include <math.h>
}

#include "game/CAIFilterObject.h"
struct aistatus_match;
#include "game/CAIFilterRealPosition.h"

class CAIFilterRealVector3;



#include "game/CVector3.h"

#include "game/BPDRecords.h"

#include "game/BSObject.h"


class CAIFilterObject;

class CAIObject {
public:
    virtual ~CAIObject();
    virtual void PreUpdate();
    virtual void Update(float);
    virtual bool IsCrouching() const;

    static CAIObject* GetGlobalListStart();
    void SetLocation(float, float, float);
    void SetCoordinateAxisDirection(float, float, float, float, float, float, float, float, float);
    bool IsObjectInFieldOfView(CAIFilterRealPosition&, float, float, bool);

    CAIObject* m_next;
    CAIFilterObject* m_filter;
    float m_unknown00c;
    unsigned char unknown010[4];
    char m_unknown014;
    unsigned char m_unknown015;
    short m_unknown016;
    CAIFilterRealPosition m_location;
};

/* Inferred: the player AI object's members by offset (1856 bytes, from the
   allocation). */
class CAIPlayerObject : public CAIObject {
public:
    CAIPlayerObject(void*);

    unsigned char unknown024[4];
    float m_previousLocation[4];
    unsigned char unknown038[104];
    float m_speed;
    unsigned char unknown0a4[4];
    float m_velocity[3];
    unsigned char unknown0b4[16];
    CAIObject* m_target;
    unsigned char unknown0c8[224];
    unsigned int m_flags;
    unsigned int m_previousFlags;
    unsigned char unknown1b0[100];
    int m_unknown214;
    unsigned char unknown218[1296];
    unsigned char unknown728[16];
    float m_unknown738;
    float m_unknown73c;
};

/* Inferred: the field-of-view values of an AI object (+1768 angle, +1840 a
   halving flag), as in AIObject_visionseek.cpp. */
struct BSObject;
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);

#include "game/CAIFilterGlobal.h"





#include "game/CAIFilterPlayerObject.h"

CAIFilterPlayerObject::CAIFilterPlayerObject() {
    m_aiObject = new CAIPlayerObject(this);
}
