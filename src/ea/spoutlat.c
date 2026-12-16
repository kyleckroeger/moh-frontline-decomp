// SNDPROFILE_outputlatency: the platform's output latency once the sound system is running.
#include "game/SNDSystem.h"

int SNDPLATFORM_outputlatency(void);

extern "C" int SNDPROFILE_outputlatency(void) {
    if (sndgs.running)
        return SNDPLATFORM_outputlatency();
    return 0;
}
