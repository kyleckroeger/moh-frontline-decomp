// SNDSTRM_getprogvol: a stream's program volume, from its voice or else the value stored in the
// stream record.
#include "game/SNDStream.h"

extern "C" int SNDCTRL_getprogvol(int);

extern "C" int SNDSTRM_getprogvol(int stream) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);
    int volume;

    if (!record)
        return -8;
    volume = SNDCTRL_getprogvol(record->voice);
    if (volume < 0)
        volume = record->opts.volume;
    return volume;
}
