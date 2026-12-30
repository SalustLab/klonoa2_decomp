#include "okanoyo/okbman.h"
#include "harada/hr_pall.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/klmot.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "okanoyo/init.h"
#include "okanoyo/okio.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "take/hotaru.h"
#include "take/kurosuke.h"

typedef struct {
    s32 root1;
    s32 root2;
    s16 rootno0;
    s16 dummy;
    s32 pad2;
} HERO_ROOT_HANI;

typedef struct {
    HERO_ROOT_HANI area[2];
    s32 mcnbak[2];
    s32 rno[2];
    s32 idx[32];
    RT_WRK rtw;
    s32 wspd;
    s32 mcn;
} OKB_08;

typedef struct {
    u8 unk0[0x20];
    s16 roty0;
    s16 roty1;
    u8 unk24[0x3C];
} GIMM_BASE17;

typedef struct {
    u8 unk0[0x14];
    s16 tbl2;
    s16 ntbl2;
} GIMM_GRND00;

// BossMan0801Init and the stage 1110 handlers use tekidata + 0x64, 0x94 and 0x9C.
typedef struct {
    u8 unk0[0x64];
    HERO_ROOT_HANI *hero_root_hani;
    u8 unk68[0x2C];
    GIMM_BASE17 *gimm_base17;
    u8 unk98[4];
    GIMM_GRND00 *gimm_grnd00;
    u8 unkA0[0x40];
} TEKI_DATA;

typedef struct {
    u8 unk0[0xD8];
    s32 michinori;
} BOSS_GIMM_WORK;

extern TEKI_DATA tekidata;
extern s32 okRestart;
extern OBJWORK *OkGetKloPtr(void);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern void OkSetZRest(OBJWORK *objw);
extern void OkSetZBorn(OBJWORK *objw);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeRequset(s64 spt, f32 *pos, s32 pad, s32 type, s32 *rq);
extern s32 OkGetKlorno(void);
extern s32 OkGetKlomcn(void);
extern void func_0028EA10(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 width, f32 len);
extern void func_0028EA20(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 width, f32 len, s32 mode);
// Retail passes 22 at 0x001BD64C. The callee in okisw00.c ignores it.
extern s32 OkGetSwitchID();
extern s32 OkGetSwitchFlag2(s32 type, s32 id);
extern s32 OkgetSwitchFlag(s32 id);
extern void OkSwSwitchID(s32 id);
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern s32 OkVFireSet(sceVu0FVECTOR pos, s32 type);
extern void OkVFireRePos(sceVu0FVECTOR pos, s32 type, s32 index);
extern s32 htHitCheckPntLine(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR line_vec, f32 line_len, f32 hit_wid);

static void (*BossManSub1400[])(OBJWORK *);
static void (*BossManSub0505[])(OBJWORK *);
static void (*BossManSub040b[])(OBJWORK *);
static void (*BossManSub1302[])(OBJWORK *);
static void (*BossManSub0801[])(OBJWORK *);
static void (*BossManSub0701[])(OBJWORK *);
static void (*BossManSub1110[])(OBJWORK *);

static void func_001BBAD0(OBJWORK *objw) {
    s32 next = 0;

    objw->reg2 = (s32)OkGetOBJWORKD(3, 0x1000, next, &next);
    objw->reg4 = (s32)OkGetOBJWORKD(3, 0x1000, next, &next);
    objw->reg5 = (s32)OkGetOBJWORKD(3, 0x1000, next, &next);
    next = 0;
    objw->reg3 = (s32)OkGetOBJWORKD(3, 0x80B, next, &next);
    if (objw->reg2 && objw->reg3 && objw->reg4 && objw->reg5) {
        objw->bun0++;
    }
}

static void func_001BBB98(OBJWORK *objw) {
    OBJWORK *obj1 = (OBJWORK *)objw->reg2;
    OBJWORK *obj2 = (OBJWORK *)objw->reg4;
    OBJWORK *obj3 = (OBJWORK *)objw->reg5;
    OBJWORK *boss = (OBJWORK *)objw->reg3;

    obj1->posi[0] = boss->posi[0];
    obj1->posi[1] = boss->posi[1];
    obj1->posi[2] = boss->posi[2];
    obj2->posi[0] = boss->posi[0];
    obj2->posi[1] = boss->posi[1];
    obj2->posi[2] = boss->posi[2];
    obj3->posi[0] = boss->posi[0];
    obj3->posi[1] = boss->posi[1];
    obj3->posi[2] = boss->posi[2];
}

static void func_001BBBF8(OBJWORK *objw) {
    if (hr_pt_check() == 1) {
        objw->bun0++;
    }
    if (okRestart == 1) {
        objw->bun0 += 2;
    }
}

static void func_001BBC50(OBJWORK *objw) {
    if (hr_pt_check() == 0) {
        objw->bun0++;
    }
}

static void func_001BBC88(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();

    if (OkBossFlag == 1) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void func_001BBCC8(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();

    if (GameGbl.kloLife[0] != 0 && !(klo->hitram & 0x300)) {
        switch (objw->reg0) {
            case 0:
                hSeKeyOn(0xC80C80CA20112L, klo->posi, 0);
                break;
            case 12:
                hSeKeyOn(0xC80C80CA09900L, klo->posi, 0);
                break;
            case 60:
                OkSetSwitchFlag(4, 1);
                break;
        }
        objw->reg0++;
    }
}

static void func_001BBDA0(OBJWORK *objw) {
    s32 next = 0;
    OBJWORK *boss = OkGetOBJWORKD(3, 0x2010, next, &next);
    OBJWORK *obj;

    if (hr_pt_check() == 1) {
        ((BOSS_GIMM_WORK *)boss->work)->michinori = 0;
        boss->freg0 = 0.0f;
        boss->freg4 = 0.0f;
        boss->rot[1] = 3.141592f;
        objw->bun0++;
    }
    if (boss != NULL) {
        next = 0;
        while ((obj = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
            if (obj->htblid == 0) {
                OkSetZRest(obj);
                break;
            }
        }
    }
    objw->reg0 = 0;
}

static void func_001BBE60(OBJWORK *objw) {
    if (objw->reg0 > 2) {
        objw->bun0++;
    } else {
        objw->reg0++;
    }
}

static void func_001BBE90(OBJWORK *objw) {
    s32 next = 0;
    OBJWORK *obj;

    if (hr_pt_check() != 0) {
        return;
    }
    if (OkGetOBJWORKD(3, 0x2010, next, &next) != NULL) {
        next = 0;
        while ((obj = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
            if (obj->htblid == 0) {
                OkSetZBorn(obj);
                break;
            }
        }
    }
    objw->bun0++;
}

static void func_001BBF28(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();
    s32 next = 0;
    OBJWORK *obj;

    while ((obj = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
        if (obj->htblid == 0) {
            OkSetZRest(obj);
            break;
        }
    }
    if (GameGbl.kloLife[0] != 0 && !(klo->hitram & 0x300) && OkBossFlag == 1) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void func_001BBFD8(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();
    s32 next = 0;
    OBJWORK *obj;
    OBJWORK *balloon;

    while ((obj = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
        if (obj->htblid == 0) {
            OkSetZRest(obj);
            break;
        }
    }
    switch (objw->reg0) {
        case 0:
            hSeKeyOn(0xC80C80CA20112L, klo->posi, 0);
            break;
        case 12:
            hSeKeyOn(0xC80C80CA09900L, klo->posi, 0);
            break;
        case 60:
            if (GameGbl.kloLife[0] == 0 || (klo->hitram & 0x300)) {
                return;
            }
            OkSetSwitchFlag(4, 1);
            balloon = OkGetOBJWORKD(2, 0, next, &next);
            if (balloon != NULL) {
                balloon->hitram = 2;
            }
            break;
    }
    objw->reg0++;
}

static void func_001BC118(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();
    HERO_WORK *hero = klo->work;

    if (GameGbl.wipe.outtime == 64 || (GameGbl.flag & 0x20)) {
        objw->reg5 = 1;
    }
    if (OkFurorLightCount == 1860 && objw->reg6 != 0) {
        hSeKeyOff(objw->reg6);
        objw->reg6 = 0;
    }
    if (OkFurorLightCount == 1859) {
        objw->reg6 = hSeKeyOn(0xC80C80DA0C701L, klo->posi, 0);
    }
    if (OkFurorLightCount == 0 && objw->reg6 != 0) {
        hSeKeyOff(objw->reg6);
        objw->reg6 = 0;
    }
    if (OkFurorLightSetCount != 0) {
        if (OkFurorLightSetCount == 60) {
            if (OkFurorLightPtr == NULL) {
                goto countdown;
            }
            SetHotaruLightMode(OkFurorLightPtr, 1);
        }
        OkFurorLightSetCount--;
    }

countdown:
    if (!(hero->gimm_flag & 1) && OkFurorLightCount != 0 && objw->reg5 == 0) {
        OkFurorLightCount--;
    }
    if (OkFurorLightCount == 0 && OkFurorLightSetCount == 0 && OkFurorLightPtr != NULL) {
        SetHotaruLightMode(OkFurorLightPtr, 4);
        OkFurorLightPtr = NULL;
    }
}

static void func_001BC298(OBJWORK *objw) {
    ZAKO_WORK *wk;
    s32 i;

    if (objw->reg0 > 6) {
        objw->reg0 = 0;
        objw->reg1 = 0;
        objw->bun0 = 1;
        objw->work = getmem(0x100);
        wk = objw->work;
        for (i = 0; i < 4; i++) {
            wk->seno[i] = 0;
        }
    } else {
        objw->reg0++;
    }
}

static void BossMan1302Init(OBJWORK *objw) {
    objw->reg1 = (s32)SetKurosuke(nkGetKloPSFXOBJ());
    objw->reg0 = 0;
    objw->bun0 = 2;
    OkSeOnReq(objw, 48);
}

static void BossMan1302Wait(OBJWORK *objw) {
    SetKurosukeMode((OBJWORK *)objw->reg1, 1);
    if (OkFurorLightCount == 0) {
        objw->reg0 = 0;
        objw->reg2 = 0;
        objw->bun0 = 3;
    }
}

static void BossMan1302Main(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();
    HERO_WORK *hero = klo->work;

    if (objw->reg2 == 0 && (hero->gimm_flag & 0x11)) {
        SetKurosukeMode((OBJWORK *)objw->reg1, 0);
        objw->reg2 = 1;
    }
    if (OkFurorLightCount == 0) {
        if (hero->gimm_flag & 1) {
            if (objw->reg0 > 30) {
                objw->reg0 = 0;
                objw->bun0 = 2;
                OkSeOnReq(objw, 48);
                OkSeOffReq(objw, 49);
                return;
            }
            objw->reg0++;
        }
        switch (objw->reg0) {
            case 120:
                if (OkFurorLightSetCount == 0) {
                    SetKurosukeMode((OBJWORK *)objw->reg1, 2);
                    objw->reg0++;
                }
                break;
            case 360:
                if (OkFurorLightSetCount == 0) {
                    OkSeOnReq(objw, 49);
                    OkSeOffReq(objw, 48);
                    SetKurosukeMode((OBJWORK *)objw->reg1, 3);
                    objw->reg0++;
                }
                break;
            case 420:
                OkSeOffReq(objw, 49);
                OkSeOnReq(objw, 51);
                SetKurosukeMode((OBJWORK *)objw->reg1, 0);
                objw->bun0 = 4;
                klo->hitram |= 1;
                objw->reg0 = 0;
                break;
            default:
                if (objw->reg0 > 360 && objw->reg0 > 420) {
                    SetKurosukeMode((OBJWORK *)objw->reg1, 3);
                }
                objw->reg0++;
                break;
        }
    } else {
        SetKurosukeMode((OBJWORK *)objw->reg1, 0);
        if (objw->reg0 > 30) {
            objw->reg0 = 0;
            objw->bun0 = 2;
            OkSeOnReq(objw, 48);
            OkSeOffReq(objw, 49);
            OkSeOffReq(objw, 50);
        } else {
            objw->reg0++;
        }
    }
}

static void func_001BC5C8(OBJWORK *objw) {
    if (objw->reg0 > 30) {
        OkFurorLightCount = 300;
        objw->reg0 = 0;
        objw->bun0 = 2;
        OkSeOnReq(objw, 48);
        OkSeOffReq(objw, 49);
        OkSeOffReq(objw, 50);
    } else {
        objw->reg0++;
    }
}

static void BossMan0801DrEff(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg2;
    sceVu0FVECTOR dir = { 0.0f, 1.0f, 0.0f, 1.0f };
    sceVu0IVECTOR color = { 0, 0, 255, 128 };
    f32 width = 5.0f;
    f32 len = objw->freg1;
    sceVu0FVECTOR pos = { boss->posi[0], boss->posi[1] + 100.0f, boss->posi[2], 1.0f };

    func_0028EA10(pos, dir, color, width, len);
}

static s32 func_001BC6E8(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw, HERO_ROOT_HANI *hani) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 result = -1;
    RT_WRK rtw;
    sceVu0FVECTOR pos;
    s32 rno = OkGetKlorno();
    s32 mcn = OkGetKlomcn() >> 12;
    s32 i;

    hani += tbl;
    rtw = klo->rtw;
    for (i = 0; i < ntbl; i++, hani++) {
        if (hani->rootno0 == rno && hani->root1 <= mcn && mcn <= hani->root2) {
            SetMichinori(&rtw, klo->rtw.mcn);
            MichiPosi(&rtw, pos);
            if (pos[1] - hani->pad2 < klo->posi[1] && klo->posi[1] < pos[1] + 1.0f) {
                result = hani->dummy;
                break;
            }
        }
    }
    return result;
}

static void BossMan0801Init(OBJWORK *objw) {
    GIMM_GRND00 *grnd = tekidata.gimm_grnd00;
    HERO_ROOT_HANI *hani = tekidata.hero_root_hani;
    OBJWORK *klo = GameGbl.klonoa;
    ZAKO_COMMON *z;
    OBJWORK *boss;
    OKB_08 *wk;
    s32 next = 0;
    s32 i;

    while ((boss = OkGetOBJWORKD(3, 0x80B, next, &next)) != NULL) {
        z = boss->work;
        if (z->tekipic == 48) {
            objw->reg2 = (s32)boss;
            break;
        }
    }
    if (objw->reg2 != 0) {
        objw->dreff = BossMan0801DrEff;
        objw->work = getmem(0x100);
        objw->prim = getmem(sizeof(OKB_08));
        wk = objw->prim;
        for (i = 0; i < 4; i++) {
            z->seno[i] = 0;
        }
        sceVu0CopyVector(objw->posi, boss->posi);
        // Retail starts at -1, writing rno[1] before the stage-specific setup.
        for (next = -1; next < 32; next++) {
            wk->idx[next] = -1;
        }
        switch (objw->bun1) {
            case 0x801:
                wk->rno[0] = 1;
                wk->rno[1] = 3;
                wk->mcnbak[0] = 940;
                wk->mcnbak[1] = 940;
                break;
            case 0x803:
                wk->rno[0] = 1;
                wk->rno[1] = 2;
                wk->mcnbak[0] = 940;
                wk->mcnbak[1] = 7088;
                break;
        }
        for (next = 0; next < 2; next++) {
            wk->area[next].root1 = 848;
            wk->area[next].root2 = 940;
            wk->area[next].rootno0 = wk->rno[next];
            wk->area[next].pad2 = 90;
            wk->area[next].dummy = 0;
            wk->mcnbak[next] = 940;
        }
        if (objw->bun1 == 0x803) {
            wk->area[1].root1 = 7040;
            wk->area[1].root2 = 7088;
            wk->mcnbak[0] = 940;
            wk->mcnbak[1] = 7088;
        }
        COPYVECTOR(objw->spd, boss->posi);
        COPYVECTOR(objw->muki, boss->posi);
        objw->rot[3] = 1.0f;
        objw->reg3 = 0;
        objw->reg1 = 0;
        objw->reg4 = 0;
        objw->reg5 = 0;
        objw->freg1 = 400.0f;
        OkSeOnReqOnly(objw, 32);
        wk->wspd = 0;
        wk->mcn = GetMichinori(&klo->rtw);
        objw->bun0++;
    }

    switch (func_001BC6E8(grnd->tbl2, grnd->ntbl2, -1, objw, hani)) {
        case 0:
            klo->hitram |= 0x100;
            break;
        case 1:
            klo->hitram |= 1;
            break;
    }
}

static void func_001BCBA0(OBJWORK *objw) {
    GIMM_GRND00 *grnd = tekidata.gimm_grnd00;
    HERO_ROOT_HANI *hani = tekidata.hero_root_hani;
    OBJWORK *boss = (OBJWORK *)objw->reg2;
    OBJWORK *klo = GameGbl.klonoa;
    OKB_08 *wk = objw->prim;
    RT_WRK rtw;
    s32 rno[2];
    sceVu0FVECTOR offset;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR start;
    sceVu0FVECTOR end;
    sceVu0FVECTOR normal;
    sceVu0IVECTOR yellow = { 255, 255, 0, 127 };
    sceVu0IVECTOR white = { 255, 255, 255, 127 };
    f32 width = 32.0f;
    sceVu0FVECTOR up = { 0.0f, -width * 2.0f, 0.0f, 1.0f };
    sceVu0FVECTOR left = { -width, 0.0f, 0.0f, 1.0f };
    sceVu0FVECTOR right = { width, 0.0f, 0.0f, 1.0f };
    f32 dist;
    HERO_ROOT_HANI *area;
    s32 sign;
    s32 i;

    rno[0] = wk->rno[0];
    rno[1] = wk->rno[1];

    switch (func_001BC6E8(grnd->tbl2, grnd->ntbl2, -1, objw, hani)) {
        case 0:
            klo->hitram |= 0x100;
            break;
        case 1:
            klo->hitram |= 1;
            break;
    }

    if (boss->stat1 != 0x80B) {
        wk->wspd = 0;
        wk->mcn = GetMichinori(&klo->rtw);
        OkSeOffReq(objw, 32);
        objw->freg1 = 0.0f;
    }

    SETVECTOR(offset, 0.0f, 128.0f, 0.0f, 1.0f);
    objw->spd[0] = boss->posi[0];
    objw->spd[2] = boss->posi[2];
    objw->spd[3] = 1.0f;
    SETVECTOR(start, objw->spd[0], objw->spd[1], objw->spd[2], 1.0f);
    SETVECTOR(end, objw->spd[0], objw->spd[1] + offset[1], objw->spd[2], 1.0f);
    if (boss->stat1 == 0x80B) {
        u32 hitcolor;

        dist = RayCrsJudgzNLcol(start, end, &hitcolor, normal);
        if (dist != 65535.0f) {
            s32 route;

            SETVECTOR(pos, objw->spd[0], objw->spd[0], objw->spd[0], 1.0f);
            SETVECTOR(objw->muki, objw->spd[0], objw->spd[1] + dist, objw->spd[2], 1.0f);
            route = MichiBunki(&wk->rtw, objw->muki);
            wk->rtw.rtp = GetMichiAdrs(route);
            objw->spd[1] = boss->posi[1];
            objw->freg1 = fabs(boss->posi[1] + 50.0f - objw->muki[1]);
            if (hitcolor == 0xFFFFFF) {
                for (i = 0; i < 2; i++) {
                    area = &wk->area[i];

                    if (wk->rno[i] == route) {
                        s32 mcn;

                        objw->reg0 = route;
                        mcn = GetMichinori(&wk->rtw);
                        wk->wspd = mcn - wk->mcn;
                        wk->mcn = mcn;
                        if (wk->wspd < 0) {
                            area->root1 = mcn >> 12;
                        } else {
                            area->root2 = mcn >> 12;
                        }
                    }
                }
            }
        } else {
            objw->spd[1] += 64.0f;
            if (objw->reg3 > 60) {
                objw->reg3 = 0;
                objw->spd[1] = boss->posi[1];
            } else {
                objw->reg3++;
            }
        }
    }

    switch (func_001BC6E8(grnd->tbl2, grnd->ntbl2, -1, objw, wk->area)) {
        case 0:
            klo->hitram |= 0x100;
            break;
        case 1:
            klo->hitram |= 1;
            break;
    }

    if (boss->stat1 == 0x80B && dist != 65535.0f) {
        for (i = 0; i < 2; i++) {
            area = &wk->area[i];
            sign = wk->wspd >= 0 ? 1 : -1;

            if (objw->reg0 != area->rootno0) {
                continue;
            }
            if ((sign > 0 && area->root2 > wk->mcnbak[i] + 64 * sign) ||
                (sign < 0 && area->root1 < wk->mcnbak[i] + 64 * sign)) {
                sceVu0FVECTOR fire;
                s32 type;
                s32 delta;

                SETVECTOR(fire, objw->muki[0], objw->muki[1] - 15.0f, objw->muki[2], 1.0f);
                if (sign > 0) {
                    wk->mcnbak[i] = area->root2;
                } else {
                    wk->mcnbak[i] = area->root1;
                }
                type = 0;
                delta = sign * 64 * 4096;
                MichiMove(&wk->rtw, delta);
                MichiPosi(&wk->rtw, pos);
                if (fabs(pos[1] - objw->muki[1]) < 16.0) {
                    type = 1;
                    wk->mcnbak[i] += delta / 16384;
                    delta = sign * 64 * 4096;
                    MichiMove(&wk->rtw, delta);
                    MichiPosi(&wk->rtw, pos);
                    if (fabs(pos[1] - objw->muki[1]) < 16.0) {
                        wk->mcnbak[i] += delta / 16384;
                        type = 2;
                        delta = sign * 128 * 4096;
                        MichiMove(&wk->rtw, delta);
                        MichiPosi(&wk->rtw, pos);
                        if (fabs(pos[1] - objw->muki[1]) < 16.0) {
                            type = 2;
                            wk->mcnbak[i] += delta / 16384;
                        }
                    }
                }
                if (objw->reg4 < 32) {
                    wk->idx[objw->reg4] = OkVFireSet(fire, type);
                    objw->reg4++;
                    objw->reg5++;
                } else {
                    OkVFireRePos(fire, type, wk->idx[objw->reg5]);
                    objw->reg5 = (objw->reg5 + 1) % 32;
                }
            }
        }
    }
    start[0] = boss->posi[0];
    start[1] = boss->posi[1] + 100.0f;
    start[2] = boss->posi[2];
    SETVECTOR(normal, 0.0f, 1.0f, 0.0f, 1.0f);
    if (htHitCheckPntLine(klo->posi, start, normal, objw->freg1, 5.0f)) {
        klo->hitram |= 0x200;
    }
    sceVu0CopyVector(objw->posi, boss->posi);
    if (objw->freg1 != 0.0f) {
        OkSeOnReqOnly(objw, 32);
    }
}

static void func_001BD398(OBJWORK *objw) {
    GIMM_GRND00 *grnd = tekidata.gimm_grnd00;
    HERO_ROOT_HANI *hani = tekidata.hero_root_hani;
    OBJWORK *klo = GameGbl.klonoa;

    switch (func_001BC6E8(grnd->tbl2, grnd->ntbl2, -1, objw, hani)) {
        case 0:
            klo->hitram |= 0x100;
            break;
        case 1:
            klo->hitram |= 1;
            break;
    }
}

static void func_001BD418(OBJWORK *objw) {
    sceVu0FVECTOR dir = { 0.0f, -1.0f, 0.0f, 1.0f };
    sceVu0IVECTOR color[4] = {
        { 64, 64, 0, 128 },
        { 0, 0, 64, 128 },
        { 64, 0, 0, 128 },
        { 0, 64, 0, 128 }
    };
    f32 width = 20.0f;
    f32 len = objw->freg1;
    sceVu0FVECTOR pos = { 0.0f, -60.0f, 0.0f, 1.0f };

    func_0028EA20(pos, dir, color[0], width, len * 2.5, 0);
    func_0028EA20(pos, dir, color[1], width + 2.0f, len * 2.0, 0);
    func_0028EA20(pos, dir, color[2], width + 4.0f, len * 1.5, 0);
    func_0028EA20(pos, dir, color[3], width + 6.0f, len * 1.25, 0);
}

static void func_001BD5D0(OBJWORK *objw) {
    s32 next = 0;
    s32 i;
    s32 angle[2] = { 0, -90 };
    OBJWORK *boss;
    ZAKO_COMMON *z;
    GIMM_BASE17 *base;

    while ((boss = OkGetOBJWORKD(3, 0x2010, next, &next)) != NULL) {
        objw->work = getmem(0x100);
        objw->reg2 = (s32)boss;
        objw->dreff = func_001BD418;
        z = boss->work;
        z->flag2 = OkGetSwitchID(22);
        for (i = 0; i < 4; i++) {
            z->seno[i] = 0;
        }
        if (OkGetSwitchFlag2(2, 6)) {
            objw->reg3 = 1;
        } else {
            objw->reg3 = 0;
        }
        base = &tekidata.gimm_base17[boss->option];
        base->roty0 = angle[objw->reg3];
        base->roty1 = angle[objw->reg3];
        boss->freg1 = base->roty0 / 360.0f * 2.0f * 3.141592f;
        boss->freg2 = base->roty1 / 360.0f * 2.0f * 3.141592f;
        sceVu0CopyVector(objw->posi, boss->posi);
        objw->bun0++;
        break;
    }
}

static void func_001BD788(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *hero = klo->work;
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg2;
    s32 angle[2] = { 0, -90 };
    GIMM_BASE17 *base;
    f32 dist;

    SETVECTOR(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    dist = OkGetDistanceXZ(pos, klo->posi);
    if (hero->yuka_hit == 3 && dist < 20.0f) {
        if (objw->reg0 != 1) {
            OkSwSwitchID(22);
            OkSeOnReq(objw, 16);
            objw->reg0 = 1;
            objw->freg1 = 100.0f;
            if (objw->reg3 != 0) {
                objw->reg3 = 0;
            } else {
                objw->reg3 = 1;
            }
            base = &tekidata.gimm_base17[boss->option];
            base->roty0 = angle[objw->reg3];
            base->roty1 = angle[objw->reg3];
            boss->freg1 = base->roty0 / 360.0f * 2.0f * 3.141592f;
            boss->freg2 = base->roty1 / 360.0f * 2.0f * 3.141592f;
        }
    } else {
        objw->reg0 = 0;
    }
    if (objw->freg1 > 0.0f) {
        objw->freg1--;
    } else {
        objw->freg1 = 0.0f;
    }
}

// Retail returns a switch ID only for the seven stages dispatched below.
static s32 func_001BD940(s32 vision) {
    switch (vision) {
        case 0x905:
            return 48;
        case 0x906:
            return 50;
        case 0x907:
            return 49;
        case 0xF05:
            return 3;
        case 0xF06:
            return 2;
        case 0xF07:
            return 1;
        case 0xF08:
            return 96;
    }
}

static void func_001BD9E8(s32 vision) {
    switch (vision) {
        case 0x905:
            OkSaveforReStart(0, 1152, 1384.0f, 0, 4);
            break;
        case 0x906:
            OkSaveforReStart(0, 1360, 544.0f, 0, 4);
            break;
        case 0x907:
            OkSaveforReStart(2, 1184, 144.0f, 0, 4);
            break;
        case 0xF05:
            OkSaveforReStart(2, 1296, 1256.0f, 0, 4);
            break;
        case 0xF06:
            OkSaveforReStart(2, 1120, 163.0f, 0, 4);
            break;
        case 0xF07:
            OkSaveforReStart(2, 1184, 144.0f, 0, 4);
            break;
        case 0xF08:
            OkSaveforReStart(0, 256, -2448.0f, 0, 3);
            break;
    }
}

static void func_001BDB10(OBJWORK *objw) {
    s32 id = func_001BD940(GameGbl.vision);

    if (OkgetSwitchFlag(id) && objw->reg0 == 0) {
        func_001BD9E8(GameGbl.vision);
        objw->reg0 = 1;
    }
}

static void setBoss0801SndEff(OBJWORK *objw) {
    ZAKO_COMMON *z = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((z->seno[i] & 0xFFFF) == 32) {
            OkSeRequset(0xC80C801A0B702L, objw->posi, 0, 1, &z->seno[i]);
        }
    }
}

static void setBoss1110SndEff(OBJWORK *objw) {
    ZAKO_COMMON *z = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (z->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0xC80C80CA0C105L, objw->posi, 0, 0, &z->seno[i]);
                break;
            case 17:
                OkSeRequset(0xC80C80DA0C104L, objw->posi, 0, 1, &z->seno[i]);
                break;
            case 18:
                OkSeRequset(0xC80C80CA0C106L, objw->posi, 0, 0, &z->seno[i]);
                break;
        }
    }
}

static void setBoss1302SndEff(OBJWORK *objw) {
    ZAKO_COMMON *z = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (z->seno[i] & 0xFFFF) {
            case 48:
                OkSeRequset(0xC80C809A0C702L, klo->posi, 0, 1, &z->seno[i]);
                break;
            case 49:
                OkSeRequset(0xC80C80DA0C703L, klo->posi, 0, 1, &z->seno[i]);
                break;
            case 50:
                OkSeRequset(0xC80C80DA0C701L, klo->posi, 0, 1, &z->seno[i]);
                break;
            case 51:
                OkSeRequset(0xC80C80CA0C700L, klo->posi, 0, 0, &z->seno[i]);
                break;
        }
    }
}

static void OkBSe(OBJWORK *objw, s32 vision) {
    if (objw->work == NULL) {
        return;
    }
    switch (vision) {
        case 0x801:
        case 0x803:
            setBoss0801SndEff(objw);
            break;
        case 0xB10:
            setBoss1110SndEff(objw);
            break;
        case 0xD02:
        case 0xD03:
        case 0xD04:
            setBoss1302SndEff(objw);
            break;
    }
}

static void BossManMain(OBJWORK *objw) {
    switch (objw->bun1) {
        case 0x40B:
            BossManSub040b[objw->bun0](objw);
            break;
        case 0x505:
            BossManSub0505[objw->bun0](objw);
            break;
        case 0x403:
        case 0x701:
        case 0x702:
        case 0x703:
        case 0x705:
        case 0x800:
        case 0x802:
        case 0x805:
            BossManSub0701[objw->bun0](objw);
            break;
        case 0x801:
        case 0x803:
            BossManSub0801[objw->bun0](objw);
            break;
        case 0x905:
        case 0x906:
        case 0x907:
        case 0xF05:
        case 0xF06:
        case 0xF07:
        case 0xF08:
            func_001BDB10(objw);
            break;
        case 0xB10:
            BossManSub1110[objw->bun0](objw);
            break;
        case 0xD00:
        case 0xD01:
            func_001BC118(objw);
            break;
        case 0xD02:
            func_001BD398(objw);
            // fall through
        case 0xD03:
        case 0xD04:
            func_001BC118(objw);
            BossManSub1302[objw->bun0](objw);
            break;
        case 0xE00:
            BossManSub1400[objw->bun0](objw);
            break;
        default:
            objw->stat0 = 0;
            objw->stat1 = 0;
            break;
    }
    OkBSe(objw, objw->bun1);
}

void B_Man00(OBJWORK *objw) {
    if (objw->bun0 == 0) {
        objw->bun1 = GameGbl.vision;
    }
    BossManMain(objw);
}

static void (*BossManSub1400[])(OBJWORK *) = {
    func_001BBAD0, func_001BBB98
};

static void (*BossManSub0505[])(OBJWORK *) = {
    func_001BBBF8, func_001BBC50, func_001BBC88, func_001BBCC8
};

static void (*BossManSub040b[])(OBJWORK *) = {
    func_001BBDA0, func_001BBE60, func_001BBE90, func_001BBF28, func_001BBFD8
};

static void (*BossManSub1302[])(OBJWORK *) = {
    func_001BC298, BossMan1302Init, BossMan1302Wait, BossMan1302Main, func_001BC5C8
};

static void (*BossManSub0801[])(OBJWORK *) = {
    BossMan0801Init, func_001BCBA0
};

static void (*BossManSub0701[])(OBJWORK *) = {
    func_001BD398
};

static void (*BossManSub1110[])(OBJWORK *) = {
    func_001BD5D0, func_001BD788
};

s32 OkBossFlag = 0;
