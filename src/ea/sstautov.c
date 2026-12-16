// SNDSTRM_autovol: store a stream's volume and fade it on its voice (the time is given in tenths).
#include "game/SNDStream.h"

extern "C" int SNDautovol(int, int, int);

extern "C" int SNDSTRM_autovol(int stream, int time, int volume) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.volume = volume;
    SNDautovol(record->voice, time / 10, volume);
    return 0;
}
