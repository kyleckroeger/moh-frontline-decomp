// A fragment of player.cpp (0x8009d9d4): CPlayerObject::ExitLightVolume and
// EnterLightVolume forward the light volume to each of the 45 objects held
// at +1120 (null entries skipped) through CStaticObject's virtual
// EnterLightVolume and ExitLightVolume (+280 and +284). The classes are
// named by the mangled symbols; CPlayerObject is a non-virtual view whose
// object table is inferred from offsets, and CStaticObject's table is padded
// to those slots with placeholder entries (as in bsbifunc_attach.cpp). The
// rest of the file is not part of this unit.
struct BPDLightVolume;

#include "game/CStaticObject.h"


class CPlayerObject {
public:
    void ExitLightVolume(BPDLightVolume*);
    void EnterLightVolume(BPDLightVolume*);

    unsigned char unknown000[1120];
    CStaticObject* m_objects[45];
};

void CPlayerObject::ExitLightVolume(BPDLightVolume* volume) {
    for (int i = 0; i < 45; i++) {
        if (m_objects[i])
            m_objects[i]->ExitLightVolume(volume);
    }
}

void CPlayerObject::EnterLightVolume(BPDLightVolume* volume) {
    for (int i = 0; i < 45; i++) {
        if (m_objects[i])
            m_objects[i]->EnterLightVolume(volume);
    }
}
