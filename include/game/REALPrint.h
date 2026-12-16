#ifndef GAME_REALPRINT_H
#define GAME_REALPRINT_H

/* EA's REAL library, printing (printstr.cpp, printn3.cpp): text goes to a channel, and to each enabled device. PRINTCHANNEL and the two
   tables are named by the symbols, the device and its members are inferred. */
enum PRINTCHANNEL {};

struct PrintDeviceView {
    const char* name;
    void (*print)(PRINTCHANNEL, const char*);
    unsigned char enabled : 1;
    unsigned char flags : 7;
    unsigned char unknown09[3];
};

extern PrintDeviceView PRINTdevicelist[8];

#endif
