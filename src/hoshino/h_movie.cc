// Unknown filename
#include "hoshino/h_movie.h"

hMOVDATA MovData = {};
hMOVDATA *mV = NULL;

extern "C" {

void hMovInit() {
    mV = &MovData;
    sceCdDiskReady(0);
    while (!sceCdSearchFile(&mV->file, "\\SR.SMV;1"));
}

s32 hMovRunTest() {
    // TODO
}

}