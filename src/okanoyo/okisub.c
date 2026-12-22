#include "okanoyo/init.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okimain.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "nakano/main.h"
#include "take/object.h"
#include "take/motsys.h"
#include "hoshino/h_gamesnd.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 item;
    s32 out;
    s32 cnt;
    s32 type;
    s32 o_rno;
    s32 o_mcn;
    f32 o_yofs;
    s32 o_time;
    s32 t_rno;
    f32 t_yofs;
    s32 t_mcn;
    s32 t_time;
} ITEM_SUB00;

typedef struct {
    u8 unk0[0xBC];
    ITEM_SUB00 *item_sub00;
    u8 unkC0[0x20];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkSetRouteNo(RT_WRK *rtw, s32 rtn);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void func_0024AFD8(sceVu0FVECTOR pos, f32 x, f32 y);
extern void ItemDrawTestCoreTestT(OBJWORK *objw, sceVu0FVECTOR pos, s32 id);
extern void ItemDrawTestCoreTestTMir(OBJWORK *objw, sceVu0FVECTOR pos, s32 id);
extern f32 OkObjPolyHit2(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox);
extern s32 OkCylinderHitCheck2(sceVu0FVECTOR p0, HITTBL2 *hit0, sceVu0FVECTOR p1, HITTBL2 *hit1);
extern s32 OkKloDistCheckY(sceVu0FVECTOR pos, s64 dis);
extern s32 OkKloDistCheckXZ(sceVu0FVECTOR pos, s64 dis);
extern void OkFreeOBJWORK(OBJWORK *objw);
extern OBJWORK *OkGetKloPtr(void);
extern HERO_WORK *OkGetKloWork2(void);
extern HITTBL2 *OkZakoDefHITTBL2(s16 id);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *hit);
extern s32 OkZakoKLHitCheckKB(sceVu0FVECTOR pos, HITTBL2 *hit);
extern s32 OkAbeEffBupHit(sceVu0FVECTOR pos, HITTBL2 *hit);
extern OBJWORK *OkKazdHitChk(sceVu0FVECTOR pos, HITTBL2 *hit);
extern OBJWORK *OkBalloonHitCheck(sceVu0FVECTOR pos, HITTBL2 *hit, s32 mode);
extern void abSetItemptclB(sceVu0FVECTOR pos, s32 count);
extern void abSetItemptclC(sceVu0FVECTOR pos, s32 count);
extern void func_002B1138(sceVu0FVECTOR pos, s32 type);
extern s32 OkSeOnReqI(sceVu0FVECTOR pos, s32 se_no, s32 *sebuf, s32 bufc);
extern s32 OkSetPosition(OBJWORK *objw);
extern s32 OkLoopDiechk(s8 bake, s8 nbake, OBJWORK *objw, ZAKO_WORK *zakow);
extern void OkOutFlagDieSet(s32 index);
extern void OkROutFlagDieSet(s32 index);
extern OBJWORK *abSetShabonA(sceVu0FVECTOR pos, sceVu0FVECTOR scale);
extern void abDeleteShabonA(OBJWORK *objw);
// 0x001D54F4 and 0x001D555C pass t_rno in t0. The child call at 0x001D57E0 omits it.
extern void ItemDrawInitCoreT();
extern void OkM_ElfStdMot(OBJWORK *objw);
extern void gimInit(OBJWORK *objw, s32 mode);
extern void OkFreeSfxOBJ(OBJWORK *objw);
extern void func_0023C588(OBJWORK *objw);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern s32 OkGetKlorno(void);
extern s32 OkGetKlomcn(void);
extern void func_001CFE80(OBJWORK *objw, s32 item, s32 ret, s32 out);
extern void OkISe(OBJWORK *objw, s32 stat, s32 *sebuf, s32 bufc);

void getMichPosXYZ(s32 rno, s32 mcn, sceVu0FVECTOR pos) {
    RT_WRK rtw;

    OkSetRouteNo(&rtw, rno);
    SetMichinori(&rtw, mcn);
    MichiPosi(&rtw, pos);
}

s32 OkGetKeyID(void) {
    return okitemKeyID;
}

s32 OkgetKeyFlag(s32 id) {
    return (okitemKeyflag >> id) & 1;
}

void OkSetKeyID(s32 id) {
    okitemKeyflag |= 1 << id;
    okitemKeyID = id;
}

void OkSetKeyUsedID(s32 id) {
    okitemKeyusedflag |= 1 << id;
}

s32 func_001D3E18(OBJWORK *klo) {
    return klo->bun1 == 2 || klo->bun1 == 3 || klo->bun1 == 4;
}

s32 func_001D3E28(sceVu0FVECTOR pos, s32 type, s32 type2, s32 *sebuf, s32 bufc, s32 id) {
    HERO_WORK *herow = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr();
    s32 old = OkDebDPcnt;
    HITTBL2 *hit;
    OBJWORK *balloon;
    s32 ret;
    sceVu0FVECTOR v;

    if (GameGbl.kloLife[0] == 0) {
        return -1;
    }
    hit = OkZakoDefHITTBL2(0x100 | type);
    switch (type) {
        case 0:
            if (OkZakoKLHitCheckGeneral(pos, hit) || func_001D3E18(klo)) {
                if (OkDebM_Elf) {
                    abSetItemptclC(pos, 2);
                    hSeKeyOn(0x4B04B01CA00303L, pos, 0);
                    OkDebDPcnt += 2;
                    OkDebDPStcnt += 2;
                } else {
                    abSetItemptclB(pos, 2);
                    hSeKeyOn(0x4B04B01CA00302L, pos, 0);
                    OkDebDPcnt += 1;
                    OkDebDPStcnt += 1;
                }
                OkDebDPTrg = 1;
                if ((old < 100 && OkDebDPcnt >= 100) || (old < 200 && OkDebDPcnt >= 200)) {
                    s32 vision = GameGbl.vision >> 8;
                    if (vision != 18 && vision != 19) {
                        hSeKeyOn(0x4B04B01CA00306L, pos, 0);
                        GameGbl.kloZanki[0]++;
                    }
                }
                return 4;
            }
            break;
        case 1:
            if (OkZakoKLHitCheckGeneral(pos, hit) || func_001D3E18(klo)) {
                if (OkDebM_Elf) {
                    abSetItemptclC(pos, 4);
                    hSeKeyOn(0x4B04B01CA00304L, pos, 0);
                    OkDebDPcnt += 10;
                    OkDebDPStcnt += 10;
                } else {
                    abSetItemptclB(pos, 4);
                    hSeKeyOn(0x4B04B01CA00305L, pos, 0);
                    OkDebDPcnt += 5;
                    OkDebDPStcnt += 5;
                }
                OkDebDPTrg = 1;
                if ((old < 100 && OkDebDPcnt >= 100) || (old < 200 && OkDebDPcnt >= 200)) {
                    s32 vision = GameGbl.vision >> 8;
                    if (vision != 18 && vision != 19) {
                        hSeKeyOn(0x4B04B01CA00306L, pos, 0);
                        GameGbl.kloZanki[0]++;
                    }
                }
                return 4;
            }
            break;
        case 2:
            if (OkZakoKLHitCheckGeneral(pos, hit) || func_001D3E18(klo)) {
                OkSeOnReqI(pos, 2069, sebuf, bufc);
                OkDebHTTrg = 1;
                GameGbl.kloLife[0] += 1;
                if (GameGbl.kloLife[0] > 3) {
                    GameGbl.kloLife[0] = 3;
                }
                return 2;
            }
            break;
        case 3:
            if (OkZakoKLHitCheckGeneral(pos, hit) || func_001D3E18(klo)) {
                OkSeOnReqI(pos, 2068, sebuf, bufc);
                OkDebHTTrg = 1;
                GameGbl.kloLife[0] += 2;
                if (GameGbl.kloLife[0] > 3) {
                    GameGbl.kloLife[0] = 3;
                }
                return 2;
            }
            break;
        case 5:
        case 9:
            if (OkZakoKLHitCheckGeneral(pos, hit) || func_001D3E18(klo)) {
                hSeKeyOn(0x4B04B01CA00306L, pos, 0);
                OkDebKLTrg = 1;
                GameGbl.kloZanki[0]++;
                return 2;
            }
            break;
        case 6:
            OkSeOnReqI(pos, 2072, sebuf, bufc);
            return 2;
        case 4:
            OkSeOnReqI(pos, 2090, sebuf, bufc);
            OkDebEXTrg = 1;
            OkDebEXcnt++;
            if (id > 6) {
                return 2;
            }
            OkDebEXId |= 1 << id;
            return 2;
        case 7:
            OkSeOnReqI(pos, 2071, sebuf, bufc);
            OkSeOnReqI(pos, 2088, sebuf, bufc);
            OkDebM_Elf = 1;
            return 2;
        case 8:
            OkSeOnReqI(pos, 2086, sebuf, bufc);
            OkDebHTcnt++;
            return 2;
        case 17:
            if (OkZakoKLHitCheckGeneral(pos, hit)) {
                OkSeOnReqI(pos, 2077, sebuf, bufc);
                return 2;
            }
            break;
        case 32:
            if (OkBalloonHitCheck(pos, hit, 1)) {
                OkSeOnReqI(pos, 2074, sebuf, bufc);
                return 3;
            }
            if (OkZakoKLHitCheckGeneral(pos, hit)) {
                return 7;
            }
            if (OkKazdHitChk(pos, hit)) {
                return 7;
            }
            break;
        case 33:
            if (OkZakoKLHitCheckGeneral(pos, hit)) {
                return 5;
            }
            break;
        case 11:
        case 34:
            if (OkBalloonHitCheck(pos, hit, 1) || OkKazdHitChk(pos, hit)) {
                OkSeOnReqI(pos, 2076, sebuf, bufc);
                return 3;
            }
            if (func_001D3E18(klo) && OkZakoKLHitCheckGeneral(pos, hit)) {
                OkSeOnReqI(pos, 2076, sebuf, bufc);
                return 3;
            }
            if (OkZakoKLHitCheckGeneral(pos, hit)) {
                return 7;
            }
            break;
        case 12:
        case 35:
            if (OkBalloonHitCheck(pos, hit, 1)) {
                OkSeOnReqI(pos, 2092, sebuf, bufc);
                return 3;
            }
            if ((ret = OkZakoKLHitCheckKB(pos, hit)) && ret == 4096) {
                OkSeOnReqI(pos, 2092, sebuf, bufc);
                return 3;
            }
            break;
        case 24:
        case 25:
        case 26:
        case 27:
            if (OkAbeEffBupHit(pos, hit)) {
                return 6;
            }
            if (OkKazdHitChk(pos, hit)) {
                return 6;
            }
            if (OkBalloonHitCheck(pos, hit, 1)) {
                return 6;
            }
            break;
        case 37:
        case 38:
            if ((balloon = OkBalloonHitCheck(pos, hit, 2)) && type2 <= (s32)balloon->freg7) {
                balloon->hitram |= 2;
                SETVECTOR(v, pos[0], pos[1] - 40.0f, pos[2], 1.0f);
                OkSeOnReqI(v, 2096, sebuf, bufc);
                switch (type2) {
                    case 1:
                        func_002B1138(v, 0);
                        break;
                    case 2:
                        func_002B1138(v, 1);
                        break;
                    case 3:
                        func_002B1138(v, 2);
                        break;
                }
                return 3;
            }
            if ((ret = OkZakoKLHitCheckKB(pos, hit)) && ret != 4096) {
                SETVECTOR(v, pos[0], pos[1] - 40.0f, pos[2], 1.0f);
                OkSeOnReqI(v, 2096, sebuf, bufc);
                switch (type2) {
                    case 1:
                        func_002B1138(v, 0);
                        break;
                    case 2:
                        func_002B1138(v, 1);
                        break;
                    case 3:
                        func_002B1138(v, 2);
                        break;
                }
                return 3;
            }
            break;
        case 41:
            if (OkAbeEffBupHit(pos, hit)) {
                OkSeOnReqI(pos, 2095, sebuf, bufc);
                return 3;
            }
            break;
    }
    return -1;
}

void func_001D4658(sceVu0IVECTOR vi0, sceVu0IVECTOR vi1, u32 c0, u32 c1) {
    nkGifPacket pack;
    nkGifPacket *pp = &pack;

    vi0[2] = 0xFFFF;
    vi1[2] = 0xFFFF;
    pp->size = 0;
    pp->buf = nkSPR;
    pp->buf[pp->size].ul128 = 0;
    pp->buf[pp->size++].ul32[0] = 0x70000005;
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_LINE, 1, 0, 0, 0, 0, 0, 0, 0), 0, 2);
    pp->buf[pp->size++].ul64[1] = SCE_GS_RGBAQ | SCE_GS_XYZ2 << 4;
    pp->buf[pp->size].ul32[0] = c0 & 0xFF;
    pp->buf[pp->size].ul32[1] = (c0 >> 8) & 0xFF;
    pp->buf[pp->size].ul32[2] = (c0 >> 16) & 0xFF;
    pp->buf[pp->size].ul32[3] = c0 >> 24;
    pp->size++;
    pp->buf[pp->size].ul32[0] = vi0[0];
    pp->buf[pp->size].ul32[1] = vi0[1];
    pp->buf[pp->size].ul32[2] = vi0[2];
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = c1 & 0xFF;
    pp->buf[pp->size].ul32[1] = (c1 >> 8) & 0xFF;
    pp->buf[pp->size].ul32[2] = (c1 >> 16) & 0xFF;
    pp->buf[pp->size].ul32[3] = c1 >> 24;
    pp->size++;
    pp->buf[pp->size].ul32[0] = vi1[0];
    pp->buf[pp->size].ul32[1] = vi1[1];
    pp->buf[pp->size].ul32[2] = vi1[2];
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, (void *)0xF0000000);
    sceDmaSync(DmaChGIF, 0, 0);
}

void func_001D48C8(OBJWORK *objw, ZAKO_WORK *zakow) {
    SFXOBJ *pSfx;

    if (objw->_hOp != NULL) {
        pSfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
        if (pSfx != NULL) {
            EraseSfxObject(pSfx);
        }
        // Retail reloads pSfx at 0x001D4904 before the second erase.
        if (((tOBJECT2 *)objw->_hOp)->pSfx != NULL) {
            EraseSfxObject(((tOBJECT2 *)objw->_hOp)->pSfx);
        }
        freemem(objw->_hOp);
        objw->_hOp = NULL;
    }
    if (objw->gimmick != NULL) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        objw->hpo = NULL;
    }
    zakow->tekipic |= 0x100;
    OkModelSetT(objw, zakow->tekipic + 1, OkDrawGeneralT, OkDrawGeneralMirT);
    pSfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
    switch (zakow->tekipic) {
        case 0x123:
            SetActIp(pSfx, 2);
            break;
        case 0x129:
            func_0024AFD8(objw->posi, 200.0f, 200.0f);
            SetActIp(pSfx, 2);
            break;
    }
}

void func_001D4A00(OBJWORK *objw) {
    s32 id = objw->reg0;

    ItemDrawTestCoreTestT(objw, objw->posi, id);
}

void func_001D4A10(OBJWORK *objw) {
    s32 id = objw->reg0;

    ItemDrawTestCoreTestTMir(objw, objw->posi, id);
}

void Okgetv0Spd(s32 cnt, sceVu0FVECTOR start, sceVu0FVECTOR end, sceVu0FVECTOR spd, f32 gspd) {
    f32 div = cnt;

    spd[0] = (end[0] - start[0]) / div;
    spd[2] = (end[2] - start[2]) / div;
    spd[1] = -(gspd * div / 2.0f + (start[1] - end[1]) / div);
}

void OkItemChildSet(OBJWORK *org, ITEM_SUB00 *imov, s32 max) {
    OBJWORK *objw;
    ZAKO_WORK *zakow;
    s32 i;

    for (i = 0; i < max; i++) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (objw == NULL) {
            break;
        }
        InitObjWork(objw);
        objw->_hOp = NULL;
        objw->work = getmem(sizeof(ZAKO_WORK));
        zakow = objw->work;
        objw->stat0 = 3;
        objw->stat1 = 0x4100;
        objw->bun0 = 0;
        objw->htblid = 0xF0000000F0000000UL | imov->type;
        objw->reg0 = (imov->out >> (4 * i)) & 0xF;
        objw->option = org->option;
        if (imov->type == 1) {
            objw->reg6 = org->reg6;
        } else {
            objw->reg6 = -1;
        }
        objw->posi[1] = org->posi[1];
        objw->freg1 = imov->o_time;
        objw->freg4 = 4096.0f;
        objw->freg5 = 4096.0f;
        zakow->seno[0] = 0;
        zakow->seno[1] = 0;
        zakow->seno[2] = 0;
        zakow->seno[3] = 0;
        zakow->motno = 0;
        zakow->flag = 0;
        objw->spd[3] = 0.0f;
        if (org->reg6 != -1) {
            objw->reg7 = GetMichinori(&org->rtw);
        }
        if (imov->o_time == 0) {
            objw->reg1 = (i - max / 2) * 0x1C000;
        } else {
            objw->reg1 = (i - max / 2) * 0x1C000 / imov->o_time;
        }
        objw->spd[1] = -8.0f;
        sceVu0CopyVector(objw->posi, org->posi);
        objw->posi[3] = 1.0f;
        if ((imov->item & 0xFF) == 34) {
            objw->rot[1] = org->rot[1];
        }
        if ((imov->item & 0xFF) == 35) {
            objw->posi[1] -= 40.0f;
        }
    }
}

s32 OkItemRtHit(sceVu0FVECTOR pos, f32 *spd, s32 *mspd, s32 type) {
    s32 rnd;
    sceVu0FVECTOR nor;
    sceVu0FVECTOR dest;
    OBJWORK *movebox;
    f32 frd;
    f32 dis;
    f32 dist;
    f32 size;

    switch (type) {
        case 3:
            size = 24.0f;
            break;
        case 2:
        case 5:
        case 9:
            size = 20.0f;
            break;
        default:
            size = 10.0f;
            break;
    }
    if (*spd > 0.0f) {
        SETVECTOR(nor, 0.0f, *spd, 0.0f, 1.0f);
        dis = RayCrsJudgzN(pos, nor);
        sceVu0AddVector(dest, nor, pos);
        dist = OkObjPolyHit2(pos, dest, &movebox);
        if (dist < dis) {
            dis = dist;
        }
        if (dis < size) {
            frd = (rand() & 0x3FF) / 4096.0f;
            *spd /= 0.0 - (1.5 - frd);
            if (rand() & 0x80) {
                rnd = 2048 + (rand() & 0xFF);
            } else {
                rnd = -2048 - (rand() & 0xFF);
            }
            *mspd = rnd * *mspd / 4096;
            if (*spd >= -0.25f) {
                *mspd = 0;
                *spd = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

s32 OkItemItemHit(OBJWORK *objw, f32 *spd, s32 *mspd) {
    s32 i;
    OBJWORK *item;
    HITTBL2 hit = { 8.0f, -2.0f, 4.0f, 0.0f };

    i = 0;
    while ((item = OkGetOBJWORKD(3, 0x4100, i, &i)) != NULL) {
        if (objw != item && item->htblid <= 0 && OkCylinderHitCheck2(item->posi, &hit, objw->posi, &hit)) {
            *mspd *= -1;
            *spd *= -0.95f;
            return 1;
        }
    }
    return 0;
}

void OkItemMove(OBJWORK *objw, ITEM_SUB00 *imov) {
    f32 work;
    s32 mcn;

    work = sinf(M_PIf * (objw->pad0 - imov->t_time * 2) / (imov->t_time * 2));
    if (objw->reg6 != -1) {
        mcn = objw->reg4 * work;
        SetMichinori(&objw->rtw, objw->reg7);
        MichiMove(&objw->rtw, mcn);
        MichiPosi(&objw->rtw, objw->posi);
        objw->posi[1] = work * objw->muki[1] + objw->ang[1];
    } else {
        objw->posi[0] = work * objw->muki[0] + objw->ang[0];
        objw->posi[1] = work * objw->muki[1] + objw->ang[1];
        objw->posi[2] = work * objw->muki[2] + objw->ang[2];
    }
    if (++objw->pad0 >= imov->t_time << 2) {
        objw->pad0 = 0;
    }
}

s32 OkItemDistOut(OBJWORK *objw) {
    ZAKO_WORK *zakow = objw->work;

    if (OkKloDistCheckY(objw->posi, zakow->ydis) == -1 || OkKloDistCheckXZ(objw->posi, zakow->xzdis) == -1) {
        OkFreeOBJWORK(objw);
        return 1;
    }
    return 0;
}

s32 OkItemDistOut2(OBJWORK *objw) {
    if (OkKloDistCheckY(objw->posi, (s32)objw->freg4) == -1 || OkKloDistCheckXZ(objw->posi, (s32)objw->freg5) == -1) {
        OkFreeOBJWORK(objw);
        return 1;
    }
    return 0;
}

void I_Sub00(OBJWORK *objw) {
    ITEM_SUB00 *imov = &tekidata.item_sub00[objw->option];
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    ZAKO_WORK *zakow = objw->work;
    // Retail passes s5 on to the motion handler even when it skips the hit test.
    s32 ret;
    sceVu0FVECTOR nor;
    sceVu0FVECTOR pos;

    if (objw->bun0 && ((imov->item & 0xFF) == 35 || (imov->item & 0xFF) == 37 || (imov->item & 0xFF) == 38)) {
        if (klw->gimm_flag & 8) {
            if (objw->gimmick) {
                objw->reg5 = (s32)objw->gimmick;
                objw->gimmick = NULL;
            }
        } else if (objw->reg5) {
            objw->gimmick = (u32 *)objw->reg5;
            objw->reg5 = 0;
        }
    }

    if (objw->htblid >= 0) {
        switch (objw->bun0) {
            case 0:
                objw->spd[3] = 0.0f;
                objw->freg2 = 0.0f;
                objw->freg0 = 0.0f;
                zakow->prt = NULL;
                objw->pad1 = 0;
                objw->reg5 = 0;
                imov->item = zakow->tekipic;
                if (objw->reg6 != -1) {
                    OkSetPosition(objw);
                    COPYVECTOR(objw->ang, objw->posi);
                    objw->reg4 = objw->reg7 - (imov->t_mcn << 12);
                    objw->muki[1] = objw->posi[1] - imov->t_yofs;
                    objw->bun0 = 8;
                } else {
                    COPYVECTOR(objw->ang, objw->posi);
                    SETVECTOR(objw->muki, imov->t_rno, imov->t_yofs, imov->t_mcn, 1.0f);
                    objw->muki[0] = objw->ang[0] - objw->muki[0];
                    objw->muki[1] = objw->ang[1] - objw->muki[1];
                    objw->muki[2] = objw->ang[2] - objw->muki[2];
                    objw->bun0 = 8;
                }
                if (OkLoopDiechk(-1, imov->zgene.nbake, objw, zakow) != 1) {
                    return;
                }
                if (zakow->tekipic == 34 || zakow->tekipic == 35 || zakow->tekipic == 32 || zakow->tekipic == 33) {
                    s32 id = imov->o_yofs;
                    if ((imov->out & 0xF) == 4 && ((OkDebEXId >> id) & 1)) {
                        OkOutFlagDieSet(objw->htblid);
                        OkFreeOBJWORK(objw);
                        return;
                    }
                }
                if (zakow->tekipic == 34) {
                    sceVu0FVECTOR scale;
                    s32 id = imov->o_yofs;

                    if ((imov->out & 0xF) == 9 && GameGbl.kloZanki[0] > id) {
                        OkFreeOBJWORK(objw);
                        return;
                    }
                    SETVECTOR(scale, 40.0f, 40.0f, 40.0f, 1.0f);
                    zakow->prt = abSetShabonA(objw->posi, scale);
                    ItemDrawInitCoreT(objw, imov->out & 0xF, func_001D4A00, func_001D4A10, imov->t_rno);
                    if ((imov->out & 0xF) == 7) {
                        OkM_ElfStdMot(objw);
                    }
                } else {
                    if (zakow->tekipic == 9 && GameGbl.kloZanki[0] > imov->o_yofs) {
                        OkFreeOBJWORK(objw);
                        return;
                    }
                    ItemDrawInitCoreT(objw, zakow->tekipic, func_001D4A00, func_001D4A10, imov->t_rno);
                }
                objw->spd[1] = 0.0f;
                objw->reg0 = imov->item;
                objw->reg2 = imov->cnt;
                if (imov->t_time == 0) {
                    objw->bun0 = 4;
                }
                objw->pad0 = 0;
                if ((objw->reg0 & 0xFF) == 35 || (objw->reg0 & 0xFF) == 38 || (objw->reg0 & 0xFF) == 37 || (objw->reg0 & 0xFF) == 41) {
                    objw->ang[0] = 40.0f;
                    objw->ang[1] = 40.0f;
                    objw->ang[2] = 0.0f;
                    gimInit(objw, 0);
                }
                objw->freg7 = imov->t_rno;
                break;
            case 2:
                if ((objw->reg0 & 0xFF) == 34) {
                    abDeleteShabonA(zakow->prt);
                    OkFreeSfxOBJ(objw);
                }
                if ((objw->reg0 & 0xFF) == 35 || (objw->reg0 & 0xFF) == 41) {
                    objw->pad1 = 1;
                    func_001D48C8(objw, zakow);
                }
                if ((objw->reg0 & 0xFF) == 38 || (objw->reg0 & 0xFF) == 37) {
                    func_0023C588(objw);
                    OkOutFlagDieSet(objw->htblid);
                }
                OkItemChildSet(objw, imov, objw->reg2);
                objw->reg2 = 0;
                objw->bun0 = 3;
                if (objw->gimmick) {
                    freemem(objw->gimmick);
                    objw->reg5 = 0;
                    objw->gimmick = NULL;
                } else if (objw->reg5) {
                    freemem((void *)objw->reg5);
                    objw->reg5 = 0;
                    objw->gimmick = NULL;
                }
                break;
            case 8:
                OkItemMove(objw, imov);
                break;
        }
        if ((objw->reg0 & 0xFF) == 34) {
            objw->rot[1] += 0.024543688f;
            if (objw->rot[1] < -M_PIf) {
                objw->rot[1] += M_TWOPIf;
            } else if (objw->rot[1] > M_PIf) {
                objw->rot[1] -= M_TWOPIf;
            }
        }
        if (OkDisappearChk(objw) == -1) {
            if (objw->gimmick) {
                freemem(objw->gimmick);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            } else if (objw->reg5) {
                freemem((void *)objw->reg5);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            }
            if ((objw->reg0 & 0xFF) == 34) {
                abDeleteShabonA(zakow->prt);
            } else if ((objw->reg0 & 0xFF) == 37 || (objw->reg0 & 0xFF) == 38) {
                func_0023C588(objw);
            }
            OkKillObj(objw, NULL);
            return;
        }
    } else {
        switch (objw->bun0) {
            case 0:
                objw->pad1 = 0;
                zakow->tekipic = objw->reg0 | 0x100;
                ItemDrawInitCoreT(objw, objw->reg0, func_001D4A00, func_001D4A10);
                if (objw->reg6 != -1) {
                    OkSetRouteNo(&objw->rtw, objw->reg6);
                    SetMichinori(&objw->rtw, objw->reg7);
                    MichiPosiXZ(&objw->rtw, objw->posi);
                }
                objw->reg3 = 0;
                objw->reg2 = 0;
                if ((objw->reg0 & 0xFF) == 6) {
                    OkSaveforReStart(imov->t_rno, imov->t_mcn, imov->t_yofs, klo->bun1, imov->o_time);
                }
                switch (objw->htblid & 0xF) {
                    case 0:
                    default:
                        objw->bun0 = 6;
                        if (objw->reg6 != -1) {
                            getMichPosXYZ(OkGetKlorno(), OkGetKlomcn() + objw->reg1 * imov->o_time, nor);
                            Okgetv0Spd(60, objw->posi, nor, objw->spd, 0.25f);
                            OkSetRouteNo(&objw->rtw, OkGetKlorno());
                            SetMichinori(&objw->rtw, OkGetKlomcn());
                        } else {
                            getMichPosXYZ(OkGetKlorno(), OkGetKlomcn() + objw->reg1 * 60, nor);
                            Okgetv0Spd(60, objw->posi, nor, objw->spd, 0.25f);
                            OkSetRouteNo(&objw->rtw, OkGetKlorno());
                            SetMichinori(&objw->rtw, OkGetKlomcn());
                        }
                        objw->pad0 = 0;
                        break;
                    case 1:
                        MichiPosi(&objw->rtw, pos);
                        Okgetv0Spd(objw->freg1, objw->posi, pos, objw->spd, 0.25f);
                        objw->bun0 = 1;
                        break;
                    case 2:
                        objw->bun0 = 4;
                        break;
                }
                objw->pad0 = 0;
                break;
            case 6:
                objw->posi[0] += objw->spd[0];
                objw->posi[2] += objw->spd[2];
                objw->posi[1] += objw->spd[1];
                objw->spd[1] += 0.25f;
                if (objw->pad0 == 60) {
                    objw->spd[0] = objw->spd[2] = 0.0f;
                }
                objw->pad0++;
                break;
            case 1:
                objw->spd[1] += 0.25f;
                objw->posi[1] += objw->spd[1];
                MichiMove(&objw->rtw, objw->reg1);
                MichiPosiXZ(&objw->rtw, objw->posi);
                objw->pad0++;
                break;
        }
        if (objw->bun0 && OkItemRtHit(objw->posi, &objw->spd[1], &objw->reg1, objw->reg0)) {
            objw->reg3 |= 0x8000000;
            if (objw->bun0 == 1) {
                objw->bun0 = 4;
            }
            if (objw->bun0 == 6) {
                objw->spd[0] = objw->spd[2] = 0.0f;
            }
            if (objw->pad0 > 60) {
                OkItemItemHit(objw, &objw->spd[1], &objw->reg1);
            }
        }
        if (OkItemDistOut2(objw)) {
            if (objw->gimmick) {
                freemem(objw->gimmick);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            } else if (objw->reg5) {
                freemem((void *)objw->reg5);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            }
            return;
        }
    }

    if (objw->bun0 != 0 && objw->bun0 != 3 && objw->bun0 != 5) {
        if ((ret = func_001D3E28(objw->posi, objw->reg0, imov->t_rno, zakow->seno, 4, (s32)imov->o_yofs)) != -1) {
            if (ret == 2) {
                OkOutFlagDieSet(objw->htblid);
                objw->bun0 = 3;
            }
            if (ret == 3) {
                objw->bun0 = 2;
            }
            if (ret == 4) {
                objw->bun0 = 5;
            }
            objw->pad0 = 0;
            if (ret == 5) {
                objw->reg0 = (objw->reg0 & 0xFFFFFF00) | 0x20;
            }
            if ((objw->reg0 & 0xFF) == 17) {
                OkSetKeyID(imov->out);
            }
            if (ret == 2 || ret == 3 || ret == 4 || ret == 5) {
                objw->freg0 = 0.0f;
                objw->freg2 = 0.0f;
            }
            if (ret == 7 && objw->freg0 == 0.0f) {
                // Both sound paths use sp+0x10 (pos), even if the route setup never filled it.
                if ((objw->reg0 & 0xFF) == 32) {
                    OkSeOnReqI(pos, 2073, zakow->seno, 4);
                } else {
                    OkSeOnReqI(pos, 2075, zakow->seno, 4);
                }
                objw->freg0 = 60.0f;
                objw->freg2 = 0.0f;
            }
        }
    }
    func_001CFE80(objw, objw->reg0, ret, imov->out & 0xF);
    switch (objw->bun0) {
        case 4:
            if ((objw->reg3 & 0xFFF) > 120) {
                objw->reg0 = (objw->reg0 & 0x7FFFFFFF) | ((objw->reg3 & 1U) << 31);
                if ((objw->reg3 & 0xFFF) > 180) {
                    objw->bun0 = 5;
                }
            }
            if (objw->reg3 & 0x8000000) {
                objw->reg3++;
            }
            break;
        case 3:
            if ((objw->reg0 & 0xFF) == 7) {
                OkM_ElfCnt = 420 - objw->pad0 - 1;
                if (objw->pad0 > 420) {
                    OkDebM_Elf = 0;
                    objw->bun0 = 5;
                }
            } else if ((objw->reg0 & 0xFF) == 8) {
                if (objw->pad0 > 120) {
                    OkDebM_Elf = 0;
                    objw->bun0 = 5;
                }
            } else if ((objw->reg0 & 0xFF) == 41 || (objw->reg0 & 0xFF) == 42) {
                if (objw->pad0 > 25) {
                    objw->bun0 = 5;
                }
            } else if ((objw->reg0 & 0xFF) == 32) {
                if (objw->pad0 > 30) {
                    objw->reg0 = (objw->reg0 & 0x7FFFFFFF) | ((objw->reg3 & 1U) << 31);
                    if (objw->pad0 > 90) {
                        objw->bun0 = 5;
                    }
                    objw->reg3++;
                }
            } else if ((objw->reg0 & 0xFF) == 38 || (objw->reg0 & 0xFF) == 37) {
                if (objw->pad0 > 30) {
                    objw->bun0 = 5;
                }
            } else if (objw->pad0 > 60) {
                objw->bun0 = 5;
            }
            objw->pad0++;
            break;
        case 5:
            if (objw->gimmick) {
                freemem(objw->gimmick);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            } else if (objw->reg5) {
                freemem((void *)objw->reg5);
                objw->reg5 = 0;
                objw->gimmick = NULL;
            }
            OkOutFlagDieSet(objw->htblid);
            if (zakow->tekipic == 5 || (imov->out & 0xF) == 5 || zakow->tekipic == 9 || (imov->out & 0xF) == 9 || (imov->out & 0xF) == 6) {
                OkROutFlagDieSet(objw->htblid);
            }
            OkFreeOBJWORK(objw);
            return;
    }
    OkISe(objw, objw->stat1, zakow->seno, 4);
}
