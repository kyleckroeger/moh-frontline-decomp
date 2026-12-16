// SNDSTRM_drylevel: store a stream's dry level and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDCTRL_drylevel(int, int);

extern "C" int SNDSTRM_drylevel(int stream, int level) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.dryLevel = level;
    SNDCTRL_drylevel(record->voice, level);
    return 0;
}
