// Unknown filename
#include "hoshino/h_movie.h"

// hMovSync reads the status word at mV + 0x20. hMovRun sets it at 0x002DA1D8.
struct MovieState {
    hMOVDATA source;
    s32 cdStat;
};

MovieState MovData = {};
static s32 movieStep = 0;
MovieState *mV = NULL;

extern "C" {

void hMovInit() {
    mV = &MovData;
    sceCdDiskReady(0);
    while (!sceCdSearchFile(&mV->source.file, "\\SR.SMV;1"));
}

void hMovStart();
s32 hMovRun();

s32 hMovRunTest() {
    // Only this switch writes movieStep, which starts at zero.
    s32 frame;
    switch (movieStep) {
    case 0:
        hMovStart();
        movieStep++;
        frame = 0;
        break;
    case 1:
        while (!sceGsSyncV(0));
        movieStep++;
        // Fall through to the first frame.
    case 2:
        DPUT_T0_COUNT(0);
        frame = hMovRun();
        if (frame == -1) {
            movieStep = 0;
        }
        while (DGET_T0_COUNT() < 300);
        break;
    }
    return frame;
}

}
