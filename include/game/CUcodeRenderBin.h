// CUcodeRenderBin: a render bin whose primitives are linked as display-list microcode, the base of the
// compartment, mesh and particle bins; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__15CUcodeRenderBin (weak, 0x80183c40): the destructor, CRenderBin's Render
// and Init, Link, CRenderBin's IsUsed. Both of its own members are weak copies (the destructor at
// 0x80074304, Link at 0x80076e14, an empty body as compartment_bins.cpp places it), so both are
// inline here. No data of its own: 0x20 bytes, as CRenderBin.
#ifndef GAME_CUCODERENDERBIN_H
#define GAME_CUCODERENDERBIN_H

#include "game/CRenderBin.h"

class CUcodeRenderBin : public CRenderBin {
public:
    virtual ~CUcodeRenderBin() {}
    virtual void Link(CDmaTag*, CDmaPacket&) {}
};

#endif
