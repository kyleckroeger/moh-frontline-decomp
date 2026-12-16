// SNDSTRM_vol: store a stream's volume and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDvol(int, int);

extern "C" int SNDSTRM_vol(int stream, int volume) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.volume = volume;
    SNDvol(record->voice, volume);
    return 0;
}
