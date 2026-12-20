#include "okanoyo/okmain.h"
#include "okanoyo/okimain.h"

s32 OkgetSwitchFlag2(s32 id);
extern void ItemDrawTestCoreTest2T(OBJWORK *objw);
extern HITTBL2 *OkZakoDefHITTBL2(s16 id);
extern s32 OkAbeEffBupHit(sceVu0FVECTOR pos, HITTBL2 *hit);
extern OBJWORK *OkKazdHitChk(sceVu0FVECTOR pos, HITTBL2 *hit);
extern OBJWORK *OkBalloonHitCheck(sceVu0FVECTOR pos, HITTBL2 *hit, s32 mode);

s32 OkGetSwIDTop(s32 type) {
    s32 top[9] = { 0, 0, 64, 16, 32, 48, 96, 96, 96 };
    s32 id;
    s32 *p;

    // Retail accepts index 9 even though the fallback table has nine entries.
    if (type >= 10) {
        return -1;
    }
    if (OkDebSIDflag != -1) {
        p = OkDebSIDTop;
        id = p[type];
    } else {
        id = top[type];
    }
    return id;
}

void oksetBitFlag(s32 id, s32 *buf, s32 bit) {
    s32 index = id / (32 / bit);
    s32 shift = id % (32 / bit);

    buf[index] |= 1 << shift;
}

void okresetBitFlag(s32 id, s32 *buf, s32 bit) {
    s32 index = id / (32 / bit);
    s32 shift = id % (32 / bit);

    buf[index] &= ~(1 << shift);
}

s32 okgetBitFlag(s32 id, s32 *buf, s32 bit) {
    s32 index = id / (32 / bit);
    s32 shift = id % (32 / bit);

    return (buf[index] >> shift) & 1;
}

s32 okgetBitFlag2(s32 id, s32 *buf, s32 bit) {
    s32 index = id / (32 / bit);
    s32 shift = (id % (32 / bit)) * bit;

    return (buf[index] >> shift) & 0xF;
}

void OkSetSwitchID(s32 id) {
    oksetBitFlag(id, OkSIDBufp, 1);
    oksetBitFlag(id, OkSTGBufp, 1);
    okitemSwitchID = id | 0x1000;
}

void OkReSetSwitchID(s32 id) {
    okresetBitFlag(id, OkSIDBufp, 1);
    okresetBitFlag(id, OkSTGBufp, 1);
    okitemSwitchID = id;
}

void OkSwSwitchID(s32 id) {
    if (OkgetSwitchFlag2(id)) {
        okresetBitFlag(id, OkSIDBufp, 1);
        okresetBitFlag(id, OkSTGBufp, 1);
        okitemSwitchID = id;
    } else {
        oksetBitFlag(id, OkSIDBufp, 1);
        oksetBitFlag(id, OkSTGBufp, 1);
        okitemSwitchID = id | 0x1000;
    }
}

void OkSetCSwitchID(s32 id, s32 *flag, s32 count, s32 bit) {
    s32 mask = 1 << bit;
    s32 all[4] = { 1, 3, 7, 15 };

    *flag |= mask;
    if (*flag == all[count - 1]) {
        OkSetSwitchID(id);
    }
}

void OkReSetCSwitchID(s32 id, s32 *flag, s32 count, s32 bit) {
    s32 mask = 1 << bit;

    *flag &= ~mask;
    if (*flag == 0) {
        okresetBitFlag(id, OkSIDBufp, 1);
        okresetBitFlag(id, OkSTGBufp, 1);
        okitemSwitchID = id;
    }
}

s32 OkGetSwitchID(void) {
    return okitemSwitchID;
}

s32 OkgetSwitchID(void) {
    return okitemSwitchID;
}

s32 OkgetSwitchFlag(s32 id) {
    return okgetBitFlag(id, OkSIDBufp, 1);
}

s32 OkgetSwitchFlag2(s32 id) {
    return okgetBitFlag(id, OkSTGBufp, 1);
}

s32 OkGetSwitchFlag(s32 type, s32 id) {
    return OkgetSwitchFlag(id + OkGetSwIDTop(type));
}

s32 OkGetSwitchFlag2(s32 type, s32 id) {
    return OkgetSwitchFlag2(id + OkGetSwIDTop(type));
}

void OkSetSwitchFlag(s32 type, s32 id) {
    s32 index = OkGetSwIDTop(type) | id;

    oksetBitFlag(index, OkSIDBufp, 1);
    oksetBitFlag(index, OkSTGBufp, 1);
    okitemSwitchID = id | 0x1000;
}

void OkReSetSwitchFlag(s32 type, s32 id) {
    s32 index = OkGetSwIDTop(type) | id;

    okresetBitFlag(index, OkSIDBufp, 1);
    okresetBitFlag(index, OkSTGBufp, 1);
    okitemSwitchID = id;
}

void func_001D6418(OBJWORK *objw) {
    ItemDrawTestCoreTest2T(objw);
}

s32 ItemSwitchHitJob(OBJWORK *objw, sceVu0FVECTOR pos, s32 id) {
    ZAKO_WORK *zakow = objw->work;
    HITTBL2 *hit;

    if (GameGbl.kloLife[0] == 0) {
        // Retail jumps straight to the epilogue with the life count still in v0.
        return;
    }
    hit = OkZakoDefHITTBL2(id | 0x100);
    switch (id) {
    case 24:
    case 25:
    case 26:
    case 27:
        if (OkAbeEffBupHit(pos, hit) && zakow->bomtimer == 0) {
            zakow->bomtimer = 120;
            return 6;
        }
        if (OkKazdHitChk(pos, hit)) {
            return 6;
        }
        if (OkBalloonHitCheck(pos, hit, 1)) {
            return 6;
        }
    }
    return -1;
}
