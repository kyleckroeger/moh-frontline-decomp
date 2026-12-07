// A fragment of AIFilter.cpp (0x8005be5c): the CAIFilterObject destructor (its virtual
// table pointer, then the object freed when asked). The file name is this
// project's; the original record is AIFilter.cpp. The class and the destructor
// are named by the mangled symbols; CAIFilterObject is the shared header's. The
// destructor is the class's key function there, so this fragment compiles
// AIFilter.cpp's __vt__15CAIFilterObject too: a file duplicate linked to the
// original table (0x80183800), with the empty inline SetMoveTarget and
// GetLookDirection it references as weak duplicates.
#include "game/CAIFilterObject.h"


CAIFilterObject::~CAIFilterObject() {
}
