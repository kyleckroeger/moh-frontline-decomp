// CDmaTag: a render-list tag: the next tag and the bin's data for it (the render bins' Link/Render take them); shared
// by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (Link__10CRenderBinFP7CDmaTagR10CDmaPacket and the other bins'). Inferred: the size and
// the members (renderlist.cpp's view; each bin's data is its own record, so the users cast m_data).
#ifndef GAME_CDMATAG_H
#define GAME_CDMATAG_H

class CDmaTag {
public:
    CDmaTag* m_next;
    void* m_data;
};

#endif
