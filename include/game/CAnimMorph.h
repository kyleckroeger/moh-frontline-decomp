// CAnimMorph: a morphing animated mesh (CAnimated subclass: the soldier's head), shared by every file that uses it
// (PortReadiness step 3.3). CSoldierObject holds one at +0x3170.
//
// From the original: __vt__10CAnimMorph (0x801838e4): the destructor, UpdateAnimation, Draw and AsAnimMorph
// overridden. AsAnimMorph is weak but declared only here: its copy comes first in animmorph.cpp, which defines it
// (0x80064c9c); every other member is out of line there too (0x80065198..0x8006567c). Member functions and parameter types from the mangled names.
//
// Inferred, not in any mangled name: the data members as animmorph.cpp (the class's own file) lays them out: the DM
// morph record (game/DMRender.h) at +0xcd0, bound to the render record by Init, and the flag at +0xde0 that marks the
// weights as set. 0xdf0 bytes (16-aligned).
#ifndef GAME_CANIMMORPH_H
#define GAME_CANIMMORPH_H

#include "game/CAnimated.h"

struct CharFrame_t;

class CAnimMorph : public CAnimated {
public:
    virtual ~CAnimMorph();
    virtual void UpdateAnimation(float);
    virtual void Draw(CDrawContext&);
    virtual CAnimMorph* AsAnimMorph();       // weak: its copy is placed first by animmorph.cpp
    CAnimMorph();
    void SetBlendTargetWeight(unsigned long, float);
    void Init(CAnimObject*, unsigned short, CharFrame_t*);

    DMMorphObject_T m_morph;                // +0xcd0
    unsigned char unknown0dd8[8];
    bool m_weightsSet;                      // +0xde0
};

#endif
