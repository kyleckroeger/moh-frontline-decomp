// ShellSoundEvent: the event block AEMS_SendEvent takes to play one of the shell's sounds (GameMessage.cpp, ShellMenu.cpp).
// The name and the members are inferred from those two files; every sender uses event 11.
#ifndef GAME_SHELLSOUNDEVENT_H
#define GAME_SHELLSOUNDEVENT_H

struct ShellSoundEvent {
    int event;
    int sound;
};

#endif
