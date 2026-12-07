// A fragment of objcreate.cpp (0x8003f8b0): CAnimObject::SetScript keeps the
// script object (m_script, +9104). The class is game/CAnimObject.h; the
// function is weak in the original and its copy lies here, so the header only
// declares it and it is defined __declspec(weak) (decision (y)). The rest of
// the file is in other units.
#include "game/CAnimObject.h"

__declspec(weak) void CAnimObject::SetScript(BSObject* script) {
    m_script = script;
}
