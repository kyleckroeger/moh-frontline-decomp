// SNDSTRMI_getrequestptr: find a queued request by id in its stream's request list (the stream
// index is the id's low byte).
#include "game/SNDStream.h"

SNDSTREAMREQUEST* SNDSTRMI_getrequestptr(int id) {
    SNDSTREAMCHANNEL* record;
    SNDSTREAMREQUEST* request;

    if (id < 0)
        return 0;
    record = SNDSTRMI_getstreamptr(id & 0xff);
    if (!record)
        return 0;
    for (request = (SNDSTREAMREQUEST*)record->active.head; request; request = (SNDSTREAMREQUEST*)request->next) {
        if (request->handle == id)
            break;
    }
    return request;
}
