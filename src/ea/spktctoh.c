// SNDPKTPLAYI_voicetopackethandle: the packet player that owns a voice, or -1.
#include "game/SNDPacketPlayer.h"
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);

int SNDPKTPLAYI_voicetopackethandle(int voice) {
    int i;

    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        SNDPKTPLAYER* player = sndpps.players[i];

        if (player && voice == SNDVOICEI_get(player->handle))
            return i;
    }
    return -1;
}
