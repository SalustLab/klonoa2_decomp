#include "okanoyo/okmain.h"

s32 OkOutFlagChk(s32 index) {
    if ((teki_shutugen[index] & 0xF0) == 0x40) {
        return -1;
    }
    if (teki_shutugen[index] & 1) {
        return -1;
    }
    return 1;
}

void OkOutFlagSet(s32 index) {
    teki_shutugen[index] |= 1;
}

void OkOutFlagDieSet(s32 index) {
    if (!(index & 0xFFFF0000)) {
        teki_shutugen[index] |= 0x40;
    }
}

void OkROutFlagDieSet(s32 index) {
    if (!(index & 0xFFFF0000)) {
        teki_Rshutugen[index] |= 0x40;
    }
}

s32 OkOutFlagClean(s32 index) {
    if (!(teki_shutugen[index] & 0x40)) {
        teki_shutugen[index] &= ~1;
    }
    return 1;
}

s32 OkGetOutIdx(OBJWORK *objw) {
    if (objw->htblid & 0xFFFF0000) {
        return objw->dummy & 0xFF;
    }
    return objw->htblid;
}

void OkSetOutFlagStat(OBJWORK *objw, s16 flg) {
    s32 index = (objw->htblid & 0xFFFF0000) ? objw->dummy & 0xFF : objw->htblid;

    teki_shutugen[index] |= flg;
}

s32 OkGetOutFlagStat(OBJWORK *objw) {
    s32 index = (objw->htblid & 0xFFFF0000) ? objw->dummy & 0xFF : objw->htblid;

    return teki_shutugen[index];
}

void OkReSetOutFlagStat(s32 index, s16 flg) {
    teki_shutugen[index] &= ~flg;
}

void OkReSetOutFlagStatArea(s32 index, s16 flg, s32 area) {
    zoutflgBufp[area][index] &= ~flg;
}

void OkSetOutFlagStatArea(s32 index, s16 flg, s32 area) {
    zoutflgBufp[area][index] |= flg;
}

void OkOutFlagReset(OBJWORK *objw) {
    s32 index = objw->htblid;

    if (!(teki_shutugen[index] & 0x40)) {
        teki_shutugen[index] &= ~1;
    }
}
