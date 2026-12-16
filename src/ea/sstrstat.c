// SNDSTRM_requeststatus: a queued request's state (0 idle, 1 queued, 2 playing, 3 unknown) and its
// positions in milliseconds.
#include "game/SNDStream.h"

SINT64 iSNDmulu64(unsigned int, unsigned int);
unsigned int iSNDdivu64(SINT64, int);

extern "C" int SNDSTRM_requeststatus(int request, SSndStrmRequestStatus* status) {
    SNDSTREAMCHANNEL* record;
    SNDSTREAMREQUEST* entry;
    unsigned int rate;

    status->m_state = 0;
    status->m_played = 0;
    status->m_remaining = 0;
    status->m_buffered = 0;
    if (request < 0)
        return -8;
    record = SNDSTRMI_getstreamptr(request & 0xff);
    if (!record)
        return -8;
    entry = SNDSTRMI_getrequestptr(request);
    if (entry) {
        if (entry->started == 0) {
            status->m_state = 0;
        } else {
            if (record->active.head == entry) {
                status->m_state = 2;
                rate = record->format.rate;
            } else {
                status->m_state = 1;
                rate = record->newFormat.rate;
            }
            status->m_played = iSNDdivu64(iSNDmulu64(entry->done, 1000), rate);
            status->m_remaining = iSNDdivu64(iSNDmulu64(entry->total - entry->done, 1000), rate);
            status->m_buffered = entry->left * 1000 / rate;
        }
    } else {
        status->m_state = 3;
    }
    return 0;
}
