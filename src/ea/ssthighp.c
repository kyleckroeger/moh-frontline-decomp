// SNDSTRM_highpass: store a stream's high-pass setting and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SNDCTRL_highpass(int, int);

extern "C" int SNDSTRM_highpass(int stream, int frequency) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.highpass = frequency;
    SNDCTRL_highpass(record->voice, frequency);
    return 0;
}
