// A fragment of CoverPoint.cpp (0x80052f5c): CCoverPoint::FlagAsUnoccupied clears the type's bits in
// the occupancy word (+0); CCoverPoint::FlagAsOccupied (0x80052f6c) reads the point's types with the
// GetTypes body CoverPoint_peek and CoverPoint_modified share, reports a type the point does not
// offer, and otherwise sets its bits. CCoverPoint and COVERPOINT_TYPE are named by the mangled
// symbols; members and helpers are inferred. The rest of the file is in other units.
void DebugMsg(const char*, ...);

inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

struct CoverPointTypes {
    int m_bits;
    CoverPointTypes() {}
    CoverPointTypes(const int& bits) : m_bits(bits) {}
    CoverPointTypes& operator&=(const int& bits) { m_bits &= bits; return *this; }
    CoverPointTypes& operator&=(const CoverPointTypes& o) { m_bits &= o.m_bits; return *this; }
    CoverPointTypes operator&(const int& bits) const { return CoverPointTypes(m_bits & bits); }
    CoverPointTypes operator&(const CoverPointTypes& o) const { return CoverPointTypes(m_bits & o.m_bits); }
    CoverPointTypes& operator|=(const int& bits) { m_bits |= bits; return *this; }
    CoverPointTypes& operator=(const CoverPointTypes& o) { m_bits = o.m_bits; return *this; }
    CoverPointTypes operator|(const CoverPointTypes& o) const { CoverPointTypes t; t.m_bits = m_bits | o.m_bits; return t; }
};
inline CoverPointTypes Mask(unsigned int v) { CoverPointTypes t; t.m_bits = v; return t; }
enum COVERPOINT_TYPE {};
struct CoverPointObjectView {
    unsigned char unknown00[112];
    int m_flags;
};
class CCoverPoint {
public:
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    bool FlagAsOccupied(COVERPOINT_TYPE);
    void GetTypes(CoverPointTypes& out) const {
        CoverPointTypes types;
        types.m_bits = m_object->m_flags;
        ChangeEndian(*(int*)&types.m_bits);
        struct { unsigned int mask; unsigned int type; } table[8] = {
            {0x01, 1}, {0x02, 2}, {0x04, 4}, {0x08, 4}, {0x10, 1}, {0x20, 2}, {0x40, 1}, {0x80, 2}};
        unsigned int bits = 0;
        for (int i = 0; i < 8; i++) {
            if (types.m_bits & table[i].mask)
                bits |= table[i].type;
        }
        types.m_bits = bits;
        types &= 0xff;
        out.m_bits = types.m_bits & (CoverPointTypes(1) | 2 | 4).m_bits;
        types.m_bits = out.m_bits;
    }
    unsigned int m_occupied;
    CoverPointObjectView* m_object;
};

void CCoverPoint::FlagAsUnoccupied(COVERPOINT_TYPE type) {
    m_occupied &= ~type;
}

bool CCoverPoint::FlagAsOccupied(COVERPOINT_TYPE type) {
    CoverPointTypes types;
    GetTypes(types);
    if (type & ~types.m_bits) {
        DebugMsg("Coverpoint flag error! cptTypes = %x cptPosition = %x\n", types.m_bits, type);
        return false;
    }
    m_occupied |= type;
    return true;
}
