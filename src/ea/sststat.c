// SNDSTRM_status: a stream's state, current request and buffered time (ms, from the packet player
// or, when that is empty, the file stream).
#include "game/SNDStream.h"

extern "C" {
unsigned int SNDPKTPLAY_framesoutstanding(int);
unsigned int STREAM_gettable(int);
}

extern "C" int SNDSTRM_status(int stream, SSndStreamStatus* status) {
    SNDSTREAMCHANNEL* record;

    status->m_buffered = 0;
    status->m_request = 0;
    status->m_requests = 0;
    record = SNDSTRMI_getstreamptr(stream);
    if (!record)
        return -8;
    status->m_requests = record->active.count;
    if (status->m_requests) {
        status->m_request = ((SNDSTREAMREQUEST*)record->active.head)->handle;
        if (record->format.rate) {
            status->m_buffered = SNDPKTPLAY_framesoutstanding(record->player) * 1000 / record->format.rate;
            if (status->m_buffered == 0) {
                SNDSTREAMREQUEST* request = SNDSTRMI_getrequestptr(status->m_request);

                if (request->rate) {
                    unsigned int available = STREAM_gettable(record->handle);

                    if (available > 4000000)
                        available = 4000000;
                    status->m_buffered = available * 1000 / request->rate;
                }
            }
        }
    }
    return 0;
}
