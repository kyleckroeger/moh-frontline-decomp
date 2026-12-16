// TibLibraryObject: what the shell's text and polygon code deletes a library entry's font or sprite through: the virtual table
// follows 28 bytes, as in CRenderBin, the base of CFont and CSprite. Name and class inferred.
#ifndef GAME_TIBLIBRARYOBJECT_H
#define GAME_TIBLIBRARYOBJECT_H

class TibLibraryObject {
public:
    unsigned char unknown00[28];

    virtual ~TibLibraryObject();
};

#endif
