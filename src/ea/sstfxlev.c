// SNDSTRM_fxlevel: store a stream's effect level and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDfxlevel(int, int, int);

extern "C" int SNDSTRM_fxlevel(int stream, int bus, int level) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.fxLevel = level;
    SNDfxlevel(record->voice, bus, level);
    return 0;
}
