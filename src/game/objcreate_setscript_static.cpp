// A fragment of objcreate.cpp (0x8003d128): CStaticObject::SetScript keeps the script object (+280). It is a weak copy of a
// header inline emitted in this file, so it is defined __declspec(weak); the
// member is inferred. The classes
// and functions are named by the symbols. The rest of the file is in other
// units.
class BSObject;

#include "game/CStaticObject.h"

__declspec(weak) void CStaticObject::SetScript(BSObject* script) {
    m_script = script;
}
