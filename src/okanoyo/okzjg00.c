#include "okanoyo/okalc.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"

typedef struct {
    s16 xzdis;
    s16 ydis;
    u16 timer;
    u16 count;
    s16 flag;
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    void *movetbl;
    s16 look;
    s16 bomtimer;
    s32 motno;
    OBJWORK *prt;
    s32 seno[4];
    s32 sedat[4];
    OBJWORK *movebox;
    f32 gspd;
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    s16 tstatA;
    s16 tekipicA;
    s16 res0;
    s16 res1;
    s64 jumpspd; // Remaining child count for this enemy.
    s64 juryoku;
    s64 otoM;
    s32 wspd;
    s32 michinori;
    s32 furimuki;
    void *walkpa;
    HITTBL2 hittbl2;
    s32 dum;
    s32 test0;
    s32 testA;
    s32 testB;
} ZAKO_WORK2;

typedef struct {
    ZAKO_BORN zgene;
    s16 tbl;
    s16 ntbl;
    s16 nage;
    s16 wait;
    s16 time;
    s16 res0;
    s16 tbl2;
    s16 ntbl2;
    s32 res1;
    s32 dummy;
} ZAKO_WALK34;

typedef struct {
    s16 stat;
    s16 option;
    s16 index;
    s16 tekipic;
    s16 dummy;
    s16 res0;
    s16 res1;
    s16 pad2;
} ZAKO_SHUTUGEN2;

typedef struct {
    s16 bun0;
    s16 m_clip;
    f32 m_count;
    void *m_pwork;
} JIGEN_WORK;

extern struct {
    u8 unk00[0x14];
    ZAKO_JALC00 *zako_jalc00;
    ZAKO_FALC00 *zako_falc00;
    u8 unk1c[0x2C];
    ZAKO_WALK34 *zako_walk34;
    u8 unk4c[0x10];
    ZAKO_SHUTUGEN2 *zakoshutugen2;
} tekidata;

extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern s32 OkKloDistCheckY(sceVu0FVECTOR pos, s64 dis);
extern s32 OkKloDistCheckXZ(sceVu0FVECTOR pos, s64 dis);
extern s32 OkGetOutFlagStat(OBJWORK *objw);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern s32 OkCheckKlonoaScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw, OBJWORK *klo);
extern void OkPoseZako(OBJWORK *objw, s16 bakeid);
extern void abJigenDraw(OBJWORK *objw, JIGEN_WORK *jgnw);
extern void func_00283D90(JIGEN_WORK *jgnw);
extern void abJigenAnime(OBJWORK *objw, JIGEN_WORK *jgnw);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern s32 OkLoopDiechk(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK2 *zakow);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK2 *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));

#define CHILD_ID(o) ((-(u64)((o)->option + 1) << 16) | (o)->reg2)

static s32 CheckMyChildlen(OBJWORK *objw) {
    s32 i;
    s32 j;
    OBJWORK *teki;

    i = j = 0;
    while ((teki = OkGetOBJWORKS(3, i, &i)) != NULL) {
        if (teki->stat1 != 0x1000 && teki->stat1 != 0x4000 &&
            (teki->htblid & 0xFFFF0000) == (((u32)~objw->option << 16) & 0xFFFF0000)) {
            j++;
        }
    }
    i = 0;
    while ((teki = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        if ((teki->htblid & 0xFFFF0000) == (((u32)~objw->option << 16) & 0xFFFF0000)) {
            j++;
        }
    }
    return j;
}

void GetZBornInfo(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    s32 i;
    s32 flag;
    ZAKO_WALK34 *zakom = zakow->movetbl;
    ZAKO_SHUTUGEN2 *shutu;
    OBJWORK *zak;
    ZAKO_JALC00 *jalc;
    sceVu0FVECTOR bak;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR vec;

    COPYVECTOR(bak, objw->spd);
    if (zakow->jumpspd) {
        i = flag = 0;
        while ((zak = OkGetOBJWORKS(3, i, &i)) != NULL) {
            if (zak->htblid == CHILD_ID(objw)) {
                flag = 1;
            }
        }
        i = 0;
        while ((zak = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
            if (zak->htblid == CHILD_ID(objw)) {
                flag = 1;
            }
        }
        if (!flag) {
            shutu = tekidata.zakoshutugen2 + zakom->tbl + objw->reg2 % zakom->ntbl;
            switch (shutu->stat) {
                case 0x803:
                    jalc = &tekidata.zako_jalc00[shutu->option];
                    SetTekiJump2(objw, jalc->posi, jalc, tmp);
                    break;
                case 0x804:
                    SetTekiSpd(objw, &tekidata.zako_falc00[shutu->option], tmp);
                    break;
                default:
                    // Retail adds to the uninitialised vector but normalises spd.
                    jalc = &tekidata.zako_jalc00[shutu->option];
                    vec[0] += jalc->posi[0] - objw->posi[0];
                    vec[1] += jalc->posi[1] - objw->posi[1];
                    vec[2] += jalc->posi[2] - objw->posi[2];
                    break;
            }
            sceVu0Normalize(objw->ang, objw->spd);
            objw->ang[3] = 1.0f;
        }
    }
    bak[0] += (objw->ang[0] - bak[0]) / 32.0f;
    bak[1] += (objw->ang[1] - bak[1]) / 32.0f;
    bak[2] += (objw->ang[2] - bak[2]) / 32.0f;
    COPYVECTOR(objw->spd, bak);
}

void GetZBornInfoAll(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    s32 i;
    ZAKO_WALK34 *zakom = zakow->movetbl;
    ZAKO_SHUTUGEN2 *shutu;
    ZAKO_JALC00 *jalc;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR tmp;

    vec[0] = vec[1] = vec[2] = 0.0f;
    for (i = 0; i < zakom->ntbl; i++) {
        shutu = tekidata.zakoshutugen2 + zakom->tbl + i;
        switch (shutu->stat) {
            case 0x803:
                jalc = &tekidata.zako_jalc00[shutu->option];
                SetTekiJump2(objw, jalc->posi, jalc, tmp);
                vec[0] += objw->spd[0];
                vec[1] += objw->spd[1];
                vec[2] += objw->spd[2];
                break;
            case 0x804:
                SetTekiSpd(objw, &tekidata.zako_falc00[shutu->option], tmp);
                vec[0] += objw->spd[0];
                vec[1] += objw->spd[1];
                vec[2] += objw->spd[2];
                break;
            default:
                jalc = &tekidata.zako_jalc00[shutu->option];
                vec[0] += jalc->posi[0] - objw->posi[0];
                vec[1] += jalc->posi[1] - objw->posi[1];
                vec[2] += jalc->posi[2] - objw->posi[2];
                break;
        }
    }
    sceVu0Normalize(objw->spd, vec);
    objw->spd[3] = 1.0f;
    COPYVECTOR(objw->ang, objw->spd);
}

static void Walk34_SetZako(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    OBJWORK *teki;
    ZAKO_COMMON *tekiw;
    ZAKO_WALK34 *zakom = zakow->movetbl;
    ZAKO_SHUTUGEN2 *shutu = tekidata.zakoshutugen2 + zakom->tbl + objw->reg2 % zakom->ntbl;

    if (zakom->ntbl < 0) {
        return;
    }
    if (OkKloDistCheckY(objw->posi, 8192) == -1 || OkKloDistCheckXZ(objw->posi, 4096) == -1) {
        return;
    }
    teki = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (teki == NULL) {
        return;
    }
    InitObjWork(teki);
    teki->stat0 = 3;
    teki->stat1 = shutu->stat;
    teki->work = getmem(0xC0);
    teki->prim = getmem(0x100);
    tekiw = teki->work;
    if (objw->reg6 == -1) {
        teki->reg6 = -1;
    } else {
        teki->reg6 = objw->reg6;
        teki->reg7 = objw->reg7;
    }
    teki->posi[0] = objw->posi[0];
    teki->posi[2] = objw->posi[2];
    teki->posi[1] = objw->posi[1];
    teki->posi[3] = 1.0f;
    teki->option = shutu->option;
    teki->htblid = CHILD_ID(objw);
    teki->dummy = objw->htblid;
    tekiw->flag2 = -1;
    tekiw->flag3 = 0;
    tekiw->tekipic = shutu->tekipic;
    if (OkGetOutFlagStat(objw) & 4) {
        switch (tekiw->tekipic) {
            case 29:
            case 31:
            case 32:
            case 35:
            case 47:
                teki->sflag = 1;
                break;
        }
    }
    tekiw->res0 = shutu->res0;
    tekiw->res1 = shutu->res1;
    if (GameGbl.vision == 0x505) {
        tekiw->xzdis = zakow->xzdis;
        tekiw->ydis = zakow->ydis;
    } else {
        tekiw->xzdis = 4096;
        tekiw->ydis = 8192;
    }
    tekiw->mp0 = NULL;
    tekiw->flag = 0;
    tekiw->seno[0] = 0;
    tekiw->seno[1] = 0;
    tekiw->seno[2] = 0;
    tekiw->seno[3] = 0;
    tekiw->motno = 0;
    if (objw->reg6 != -1 && (objw->reg6 & 0x2000)) {
        tekiw->gmp = OkGetGimOBJWORK(objw->reg6);
    } else {
        tekiw->gmp = NULL;
    }
    teki->pad1 = 1;
}

void Born00ZBornCore(OBJWORK *objw) {
    s32 childlen;
    ZAKO_WORK2 *zakow = objw->work;
    ZAKO_WALK34 *zakom = zakow->movetbl;

    if (objw->bun0 != 0) {
        childlen = CheckMyChildlen(objw);
        if (childlen < zakom->res1) {
            objw->bun0 = 3;
            zakow->timer = 0;
            zakow->jumpspd = zakom->res1 - childlen;
            objw->reg1 = zakom->time;
            zakow->count = zakom->wait;
        }
    }
}

s32 Born00ChkChildCore(OBJWORK *objw) {
    ZAKO_WORK2 *zakow = objw->work;
    ZAKO_WALK34 *zakom = zakow->movetbl;

    return zakom->res1 - CheckMyChildlen(objw);
}

void SetNextChildTarget(OBJWORK *objw, s32 stat, s32 rno, s32 mcn) {
    ZAKO_WORK2 *zakow = objw->work;
    ZAKO_WALK34 *zakom = zakow->movetbl;
    ZAKO_SHUTUGEN2 *shutu = tekidata.zakoshutugen2 + zakom->tbl + objw->reg2 % zakom->ntbl;

    if (zakom->ntbl < 0) {
        return;
    }
    switch (stat) {
        case 0x803: {
            ZAKO_JALC00 *jalc = &tekidata.zako_jalc00[shutu->option];
            if (jalc->pad0 != -1) {
                jalc->pad1 = mcn;
                jalc->pad0 = rno;
            }
            break;
        }
        case 0x804: {
            ZAKO_FALC00 *falc = &tekidata.zako_falc00[shutu->option];
            if (falc->pad2 != -1) {
                falc->pad3 = mcn;
                falc->pad2 = rno;
            }
            break;
        }
    }
}

void Born00ZStopCore(OBJWORK *objw) {
    if (objw->bun0 != 0) {
        objw->bun0 = 5;
    }
}

static void func_001F4628(OBJWORK *objw, ZAKO_WORK2 *zakow) {
}

static void Born00WaitSub(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    s32 childlen;
    ZAKO_WALK34 *zakom = zakow->movetbl;

    if (OkCheckKlonoaScope(zakom->tbl2, zakom->ntbl2, -1, objw, GameGbl.klonoa) && !(OkGetOutFlagStat(objw) & 2)) {
        childlen = CheckMyChildlen(objw);
        if (childlen < zakom->res1) {
            objw->bun0 = 2;
            zakow->timer = 0;
            zakow->jumpspd = zakom->res1 - childlen;
            objw->reg5 = 0;
            objw->reg4 = 30;
        }
    } else {
        OkPoseZako(objw, zakow->flag2);
    }
}

static void func_001F4700(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    ZAKO_WALK34 *zakom = zakow->movetbl;

    objw->reg5++;
    if (zakow->timer >= 30 || zakow->flag != 1) {
        objw->bun0 = 3;
        zakow->timer = 0;
        zakow->count = zakom->wait;
        objw->reg1 = 0;
    }
}

static void Born00BornSub(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    s32 i;
    s32 childlen;
    s32 flag;
    ZAKO_WALK34 *zakom = zakow->movetbl;
    OBJWORK *teki;

    if (objw->reg1 >= zakom->time) {
        if (zakow->count >= zakom->wait) {
            if (zakow->jumpspd) {
                i = flag = 0;
                while ((teki = OkGetOBJWORKS(3, i, &i)) != NULL) {
                    if (teki->htblid == CHILD_ID(objw)) {
                        flag = 1;
                    }
                }
                i = 0;
                while ((teki = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
                    if (teki->htblid == CHILD_ID(objw)) {
                        flag = 1;
                    }
                }
                if (!flag) {
                    Walk34_SetZako(objw, zakow);
                    zakow->count = 0;
                    zakow->jumpspd--;
                }
                if (++objw->reg2 >= zakom->nage) {
                    objw->reg2 = 0;
                }
            } else {
                if (!(OkGetOutFlagStat(objw) & 2)) {
                    childlen = CheckMyChildlen(objw);
                    if (childlen < zakom->res1) {
                        zakow->jumpspd = zakom->res1 - childlen;
                        return;
                    }
                }
                objw->bun0 = 4;
                objw->reg4 = 30;
                objw->reg5 = 30;
                zakow->timer = 0;
            }
        } else {
            zakow->count++;
        }
    } else {
        objw->reg1++;
    }
}

static void func_001F4910(OBJWORK *objw, ZAKO_WORK2 *zakow) {
    objw->reg5--;
    if (objw->bun0 == 4 && zakow->timer >= 30) {
        objw->reg5 = 0;
        objw->bun0 = 1;
    }
}

void func_001F4950(OBJWORK *objw) {
    abJigenDraw(objw, (JIGEN_WORK *)objw->reg0);
}

void func_001F4960(OBJWORK *objw) {
    if (objw->reg0) {
        func_00283D90((JIGEN_WORK *)objw->reg0);
        freemem((void *)objw->reg0);
        objw->reg0 = 0;
    }
}

static void (*Zako_Move_Sub[])(OBJWORK *, ZAKO_WORK2 *) = {
    NULL, Born00WaitSub, func_001F4700, Born00BornSub, func_001F4910, func_001F4628
};

void func_001F49A0(OBJWORK *objw) {
    ZAKO_WORK2 *zakow = objw->work;
    ZAKO_WALK34 *zakom = zakow->movetbl;

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        zakow->movetbl = &tekidata.zako_walk34[objw->option];
        zakom = zakow->movetbl;
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        if (OkLoopDiechk(zakom->zgene.bake, zakom->zgene.nbake, objw, zakow) != 1) {
            return;
        }
        zakow->flag = zakom->res0;
        if (zakow->flag) {
            objw->reg0 = (s32)getmem(0x10);
            ((JIGEN_WORK *)objw->reg0)->bun0 = 0;
            objw->dreff = func_001F4950;
            objw->drmiref = func_001F4950;
        }
        if (objw->reg6 != -1) {
            zakow->michinori = objw->reg7;
        }
        objw->bun0 = 1;
        objw->reg2 = 0;
        objw->pad0 = 0;
        zakow->flag2 = -1;
        zakow->timer = 0;
        objw->ang[0] = objw->ang[1] = objw->ang[2] = objw->ang[3] = 0.0f;
        GetZBornInfoAll(objw, zakow);
        if (zakow->flag & 2) {
            Born00ZStopCore(objw);
        }
        objw->reg4 = 30;
        objw->reg5 = 0;
    }
    if (objw->pad0 == 1 && (zakow->flag & 2)) {
        Born00ZBornCore(objw);
        objw->pad0 = -1;
    }
    GetZBornInfo(objw, zakow);
    Zako_Move_Sub[objw->bun0](objw, zakow);
    zakow->timer++;
    if (zakow->flag) {
        abJigenAnime(objw, (JIGEN_WORK *)objw->reg0);
    }
    OkZakoPoseCheck(zakom->zgene.bake, zakom->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        if (zakow->flag) {
            OkKillObj(objw, func_001F4960);
            return;
        } else {
            OkKillObj(objw, NULL);
        }
    }
}
