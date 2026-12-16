// SNDSTRM_lowpass: store a stream's low-pass setting and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDCTRL_lowpass(int, int);

extern "C" int SNDSTRM_lowpass(int stream, int frequency) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.lowpass = frequency;
    SNDCTRL_lowpass(record->voice, frequency);
    return 0;
}
