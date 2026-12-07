// CoverPointTypes: a cover point's type bits (a mask wrapper with inline operators; no symbols, all inlined); shared by
// every file that uses it (PortReadiness step 3.3).
//
// Inferred: the name, the member and the operators (the CoverPoint files' views; the class form, rather than a plain
// int, is what reproduces the original's code).
#ifndef GAME_COVERPOINTTYPES_H
#define GAME_COVERPOINTTYPES_H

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
    CoverPointTypes operator|(const int& bits) const { CoverPointTypes t; t.m_bits = m_bits | bits; return t; }
};

#endif
