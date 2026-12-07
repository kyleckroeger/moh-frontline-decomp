// CDmaPacket: the command packet a render bin writes into (Render__10CRenderBinFR10CDmaPacketPv and the other bins');
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (mangled names). Inferred: the write position at +8 and the inline Add (no symbol),
// as the bins' views have them; the first two words are not established.
#ifndef GAME_CDMAPACKET_H
#define GAME_CDMAPACKET_H

class CDmaPacket {
public:
    template <class T> void Add(const T& value) {
        *(T*)m_cur = value;
        m_cur += sizeof(T);
    }

    unsigned char unknown00[8];
    unsigned char* m_cur;                   // +0x08: the write position
};

#endif
