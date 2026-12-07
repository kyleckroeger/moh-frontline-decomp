// A fragment of debug_prof.cpp (0x800f34f0): the SProfHistBin constructor
// (six halfwords set to -1, then 300 profile bins built by __construct_array)
// and the weak SProfileBin constructor, which sets the first word to -1 and
// clears the five after it. SProfHistBin and SProfileBin are named by the
// mangled symbols; their members are inferred. The SProfileBin constructor is a
// weak copy of a header inline emitted in this file, so it is defined
// __declspec(weak). The rest of the file is not part of this unit.
#include "game/SProfileBin.h"

#include "game/SProfHistBin.h"


SProfHistBin::SProfHistBin()
    : m_value0(-1), m_value2(-1), m_value4(-1), m_value6(-1), m_value8(-1), m_valueA(-1) {
}

__declspec(weak) SProfileBin::SProfileBin() : m_parent(-1) {
    m_name = 0;
    m_time = 0;
    m_field0c = 0;
    m_field10 = 0;
    m_count = 0;
}
