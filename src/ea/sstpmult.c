// SNDSTRM_pitchmult: store a stream's pitch multiplier and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDpitchmult(int, int);

extern "C" int SNDSTRM_pitchmult(int stream, int multiplier) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.pitchMult = multiplier;
    SNDpitchmult(record->voice, multiplier);
    return 0;
}
