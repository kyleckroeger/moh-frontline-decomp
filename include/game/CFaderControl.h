// CFaderControl: a fade the screen fader runs (from one colour to another over a duration; CFader::SetControl);
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the constructor, Update (virtual: __vt__13CFaderControl) and IsFading (mangled names).
// Inferred: the members and the inlines SetFrom and SetTo (fader.cpp, which defines the functions; Moh2's SetFrom;
// the screen-flash built-in, whose stack slots need both colours passed by value).
#ifndef GAME_CFADERCONTROL_H
#define GAME_CFADERCONTROL_H

#include "game/CColor.h"

class CFaderControl {
public:
    CFaderControl(CColor, CColor, float);
    virtual void Update(float);
    bool IsFading() const;
    void SetFrom(CColor c) { m_from = c; }
    void SetTo(CColor c) { m_to = c; }

    CColor m_from;                          // +0x04
    CColor m_to;
    float m_duration;
    float m_time;                           // +0x10
};

#endif
