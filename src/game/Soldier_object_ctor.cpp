// A fragment of Soldier_object.cpp (0x800ae72c): the CSoldierObject default
// constructor (CAnimObject's constructor, the table pointer, then the members
// in order: the AI soldier doodad at +0x30e0, the head (CAnimMorph) at +0x3170,
// the transforms, the hand transforms at +0x4080 (an array of eight), the four
// sphere volumes at +0x4320 to +0x4380 through their inline constructors, the
// character shadow at +0x43d0 and the jaw controller at +0x4440), on the
// shared game/CSoldierObject.h. The file name is this project's; the original
// record is Soldier_object.cpp. The compiler's weak array constructor for
// CMatrix (__defctor__7CMatrixFv) and its copies of IVolume's inline
// destructor and weak table are weak duplicates, linked to the original
// copies.
#include "game/CSoldierObject.h"

CSoldierObject::CSoldierObject() {
}
