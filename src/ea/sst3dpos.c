// SNDSTRM_3dpos: store a stream's 3D position (azimuth and elevation) and apply it to its voice.
#include "game/SNDStream.h"

extern "C" int SND3dpos(int, int, int);

extern "C" int SNDSTRM_3dpos(int stream, int azimuth, int elevation) {
    SNDSTREAMCHANNEL* record = SNDSTRMI_getstreamptr(stream);

    if (!record)
        return -8;
    record->opts.azimuth = azimuth;
    record->opts.elevation = elevation;
    SND3dpos(record->voice, azimuth, elevation);
    return 0;
}
