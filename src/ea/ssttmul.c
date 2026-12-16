// SNDSTRM_timemult: store a stream's time multiplier and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDCTRL_timemult(int, int);

extern "C" int SNDSTRM_timemult(int stream, int multiplier) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.timeMult = multiplier;
    SNDCTRL_timemult(record->voice, multiplier);
    return 0;
}
