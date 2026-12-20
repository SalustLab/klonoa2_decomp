#include "okanoyo/okmain.h"
#include "okanoyo/okimain.h"
#include "okanoyo/okio.h"
#include "nakano/route.h"

typedef struct { // 0x40
    ZAKO_BORN zgene;
    s32 rdat;
    s32 out;
    s32 cnt;
    s32 x_time;
    s32 o_rno;
    f32 o_yofs;
    s32 o_mcn;
    s32 o_time;
    s32 t_rno;
    f32 t_yofs;
    s32 t_mcn;
    s32 t_time;
} ITEM_SWIT00;

// I_Swit00 and ItemSwitchDrawInitT both index the pointer at tekidata + 0xC0.
typedef struct {
    u8 unk0[0xC0];
    ITEM_SWIT00 *item_swit00;
    u8 unkC4[0x1C];
} TEKI_DATA;

typedef struct { // 0x50
    tOBJECT2 *dsp;
    tOBJECT2 *dbp;
    s32 type;
    s32 pad1;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    OBJWORK *eff;
} SW_WORK;

typedef struct {
    u8 unk0[0xE];
    s16 tekipic;
    u8 unk10[0x40];
    SW_WORK *swd;
} ITEM_WORKS;

extern TEKI_DATA tekidata;
extern void ItemSwitchDrawInitT(OBJWORK *objw, void *Draw);
extern void ItemSwitchDrawDieT(OBJWORK *objw);
extern void func_001D0CB8(OBJWORK *objw, ITEM_SWIT00 *imov, SW_WORK *swp, s32 ret, s32 id);
extern void func_001D0B30(OBJWORK *objw, SW_WORK *swp);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void func_002CD9A0(OBJWORK *objw, s32 time);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkISe(OBJWORK *objw, s32 stat, s32 *sebuf, s32 bufc);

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

void I_Swit00(OBJWORK *objw) {
    ITEM_SWIT00 *imov = &tekidata.item_swit00[objw->option];
    ITEM_WORKS *itemw = objw->work;
    SW_WORK *swp;
    // At 0x001D6954 retail passes s7 even if no hit test has set it yet.
    s32 ret;
    s32 flag;
    s32 i;
    ZAKO_WORK *zakow = objw->work;

    if (zakow->bomtimer) {
        zakow->bomtimer--;
    }

    switch (objw->bun0) {
        case 0:
            // Retail requests 0xC0 even though the switch records have a 0x50 stride.
            itemw->swd = getmem(0xC0);
            swp = itemw->swd;
            zakow->bomtimer = 0;
            for (i = 0; i < imov->cnt; i++) {
                swp[i].eff = NULL;
            }

            SETVECTOR(swp->rot, 0.0f, 0.0f, 0.0f, 1.0f);
            objw->reg1 = 0;
            if (objw->reg6 != -1) {
                objw->rtw.rtp = GetMichiAdrs(objw->reg6);
                SetMichinori(&objw->rtw, objw->reg7);
                MichiPosiXZ(&objw->rtw, swp->pos);
                swp->pos[1] = objw->posi[1];
                COPYVECTOR(objw->posi, swp->pos);
            }
            swp->type = (s16)(itemw->tekipic | 0x100);
            swp->tmp[3] = imov->x_time;
            swp->pad1 = 0;
            swp++;

            if (imov->cnt >= 2) {
                SETVECTOR(swp->rot, 0.0f, 0.0f, 0.0f, 1.0f);
                swp->type = 0x119;
                if (!(imov->rdat & 0x100)) {
                    objw->rtw.rtp = GetMichiAdrs(imov->o_rno);
                    SetMichinori(&objw->rtw, imov->o_mcn << 12);
                    MichiPosiXZ(&objw->rtw, swp->pos);
                    swp->pos[1] = imov->o_yofs;
                } else {
                    swp->pos[0] = imov->o_rno;
                    swp->pos[1] = imov->o_yofs;
                    swp->pos[2] = imov->o_mcn;
                }
                swp->tmp[3] = imov->o_time;
                swp->pad1 = 0;
                swp++;
            }

            if (imov->cnt >= 3) {
                SETVECTOR(swp->rot, 0.0f, 0.0f, 0.0f, 1.0f);
                swp->type = 0x119;
                if (!(imov->rdat & 0x10000)) {
                    objw->rtw.rtp = GetMichiAdrs(imov->t_rno);
                    SetMichinori(&objw->rtw, imov->t_mcn << 12);
                    MichiPosiXZ(&objw->rtw, swp->pos);
                    swp->pos[1] = imov->t_yofs;
                } else {
                    swp->pos[0] = imov->t_rno;
                    swp->pos[1] = imov->t_yofs;
                    swp->pos[2] = imov->t_mcn;
                }
                swp->tmp[3] = imov->t_time;
                swp->pad1 = 0;
            }

            ItemSwitchDrawInitT(objw, func_001D6418);
            objw->pad0 = 0;
            objw->spd[1] = 0.0f;
            objw->bun0++;
            flag = OkgetSwitchFlag2(imov->out);
            swp = itemw->swd;
            if (flag == 1) {
                if ((swp->type & 0xFF) != 26) {
                    for (i = 0; i < imov->cnt; i++, swp++) {
                        func_001D0CB8(objw, imov, swp, 8, i);
                    }
                }
            }
            objw->live = 0;
            break;
        case 1:
            objw->bun0++;
            return;
        case 2:
            swp = itemw->swd;
            for (i = 0; i < imov->cnt; i++, swp++) {
                func_001D0B30(objw, swp);
            }
            objw->bun0++;
            return;
        default:
            swp = itemw->swd;
            break;
    }

    if (objw->live == 1) {
        return;
    }
    if (OkDisappearChk(objw) == -1 && objw->live == 0) {
        for (i = 0; i < imov->cnt; i++) {
            func_002CD9A0(objw, 0);
        }
        OkKillObj(objw, ItemSwitchDrawDieT);
        objw->live = 1;
        return;
    }

    if (objw->bun0 != 0 && objw->bun0 != 5) {
        for (i = 0; i < imov->cnt; i++, swp++) {
            if (swp->pad1 < 32) {
                ret = ItemSwitchHitJob(objw, swp->pos, swp->type & 0xFF);
                if (ret != -1) {
                    objw->pad0 = 0;
                }
            }
            func_001D0CB8(objw, imov, swp, ret, i);
        }
    }
    if (imov->cnt != 1 && OkgetSwitchFlag2(imov->out) == 1) {
        swp = itemw->swd;
        if (swp->pad1 < 32) {
            for (i = 0; i < imov->cnt; i++, swp++) {
                func_002CD9A0(objw, 1);
                swp->pad1 = 32;
            }
        }
    }
    OkISe(objw, objw->stat1, zakow->seno, 4);
}
