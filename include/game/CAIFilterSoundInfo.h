// CAIFilterSoundInfo: a sound an AI can hear (CAIFilterGlobal::PropagateSoundToAllObjects), shared by every file that uses it.
//
// From the original: the name (mangled names). Inferred: the members, from bsbifunc.cpp, which fills one in,
// AIFilter.cpp, which remembers the source and the sound for a while, and AIObject.cpp, which turns it into the event
// the hearing objects get.
#ifndef GAME_CAIFILTERSOUNDINFO_H
#define GAME_CAIFILTERSOUNDINFO_H

#include "game/CAIFilterRealPosition.h"

class CAIFilterObject;

class CAIFilterSoundInfo {
public:
    void* m_source;                         // +0x00: what made it (its id in the list of sounds heard lately)
    CAIFilterObject* m_filter;              // +0x04: the AI it belongs to, if any
    CAIFilterRealPosition m_position;       // +0x08
    unsigned short m_sound;                 // +0x18: the noise type
    unsigned char unknown1a[2];
    void* m_object;                         // +0x1c: handed on in the event
    float m_radius;                         // +0x20
    float m_volume;
    bool m_status;                          // +0x28: handed on in the event
    int m_value;
};

#endif
