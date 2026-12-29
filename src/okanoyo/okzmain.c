#include "okanoyo/okzmain.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include <stdlib.h>
#include <stdio.h>

extern OBJWORK *OkGetKloPtr(void);
extern HITTBL2 okkldmhitR;
extern s32 OkjumpTrg;
extern s32 klmcn;
extern void OkHandyCamMan(void);
extern void OkCamDispTest(void);

sceVu0FVECTOR klspd = {};
sceVu0FVECTOR klposb = {};

typedef struct {
    u16 heroot;
    u16 stat;
    s32 myroot;
    s16 dis;
    s16 ydis;
    s16 option;
    s16 index;
    sceVu0FVECTOR posi;
    s16 tekipic;
    s16 myrootno;
    s16 stage;
    s16 res0;
    s16 res1;
    s16 rev;
    s16 mode;
    s16 reflag;
} ZAKO_SHUTUGEN;

typedef struct {
    u8 zgene[0x10];
    f32 fire_w0;
    f32 fire_w1;
    f32 ang_x;
    f32 ang_y;
    s32 wait;
    s32 time;
    s32 stop;
    s32 pad;
} EFCT_FIRE00;

extern struct {
    u8 unk0[0x58];
    ZAKO_SHUTUGEN *zakoshutugen;
    u8 unk5c[0x58];
    EFCT_FIRE00 *efct_fire00;
} tekidata;

extern s32 OkGetKlorno(void);
extern s32 OkGetKlomcn(void);
extern s32 OkOutFlagChk(s32 index);
extern void OkOutFlagSet(s32 index);
extern s32 OkGetOutPos(ZAKO_SHUTUGEN *ztbl, sceVu0FVECTOR pos);
extern s32 OkGetOutPos2(ZAKO_SHUTUGEN *ztbl);
extern s32 OkKloDistCheckY(sceVu0FVECTOR pos, s64 dis);
extern s32 OkKloDistCheckXZ(sceVu0FVECTOR pos, s64 dis);
extern void GetOkFire10PoseStat(OBJWORK *objw);
extern void GetOkFire10Data(OBJWORK *objw);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);

void ZAKO_Out(void) {
    ZAKO_SHUTUGEN *ztbl;
    ZAKO_COMMON *zakow;
    s16 *zid;
    s32 rno;
    s32 mcn;
    OBJWORK *objw;
    sceVu0FVECTOR outpos;
    u16 ydis;
    u16 xzdis;
    s32 i;

    rno = OkGetKlorno();
    mcn = OkGetKlomcn() >> 12;
    zid = *(shutu + rno);
    for (i = 0; i < 2; i++) {
        if (zid == NULL) {
            continue;
        }
        while (*zid != -1) {
            ztbl = &tekidata.zakoshutugen[*zid++];
            if (OkOutFlagChk(ztbl->index) == -1) {
                continue;
            }
            if (abs(ztbl->heroot - mcn) > 24 && i == 0) {
                continue;
            }
            if (OkGetOutPos(ztbl, outpos) == -2 || OkGetOutPos2(ztbl) == -2) {
                continue;
            }
            if (ztbl->dis == -1) {
                xzdis = 4096;
            } else {
                xzdis = ztbl->dis;
            }
            if (ztbl->ydis == -1) {
                ydis = 4096;
            } else {
                ydis = ztbl->ydis;
            }
            if (OkKloDistCheckY(outpos, ydis) == -1 || OkKloDistCheckXZ(outpos, xzdis) == -1) {
                continue;
            }
            objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
            if (objw == NULL) {
                continue;
            }
            InitObjWork(objw);
            objw->stat0 = 3;
            objw->stat1 = ztbl->stat;
            objw->work = getmem(0xC0);
            if (ztbl->myrootno != -1) {
                objw->reg6 = ztbl->myrootno;
                objw->reg7 = ztbl->myroot << 12;
            } else {
                objw->reg6 = -1;
                objw->posi[0] = ztbl->posi[0];
                objw->posi[2] = ztbl->posi[2];
            }
            objw->posi[1] = ztbl->posi[1];
            objw->posi[3] = 1.0f;
            zakow = objw->work;
            objw->option = ztbl->option;
            objw->htblid = ztbl->index;
            zakow->xzdis = xzdis;
            zakow->ydis = ydis;
            switch (ztbl->stat) {
                case 0x4000: {
                    EFCT_FIRE00 *fire = &tekidata.efct_fire00[objw->option];
                    SETVECTOR(objw->muki, 0.0f, 1.0f, 0.0f, 1.0f);
                    objw->freg0 = fire->fire_w0;
                    objw->freg1 = fire->fire_w1;
                    objw->reg0 = 1;
                    break;
                }
                case 0x4001:
                    objw->stat0 = 6;
                    objw->stat1 = 24;
                    objw->bun0 = 0;
                    GetOkFire10PoseStat(objw);
                    GetOkFire10Data(objw);
                    break;
                default:
                    objw->prim = getmem(0x100);
                    ((ZSUB_WORK *)objw->prim)->zltw.flag = 0;
                    zakow->seno[0] = 0;
                    zakow->seno[1] = 0;
                    zakow->seno[2] = 0;
                    zakow->seno[3] = 0;
                    zakow->motno = 0;
                    zakow->flag2 = -1;
                    zakow->flag3 = 0;
                    zakow->tekipic = ztbl->tekipic;
                    zakow->res0 = ztbl->res0;
                    zakow->res1 = ztbl->res1;
                    zakow->xzdis = xzdis;
                    zakow->ydis = ydis;
                    zakow->mp0 = NULL;
                    zakow->flag = 0;
                    if (ztbl->myrootno != -1 && (ztbl->myrootno & 0x2000)) {
                        zakow->gmp = OkGetGimOBJWORK(ztbl->myrootno);
                        if ((s32)zakow->gmp == -2) {
                            printf("gim Error! %x\n", ztbl->myrootno);
                        }
                    } else {
                        zakow->gmp = NULL;
                    }
                    break;
            }
            OkOutFlagSet(ztbl->index);
        }
        zid = *(shutu + 64);
    }
}

void OkZakoJobInit(void) {
}

void OkZakoJobMain(void) {
    OBJWORK *klo = OkGetKloPtr();

    if (OkZakoFuncOn) {
        OkjumpTrg = 0;
        klspd[0] = klo->posi[0] - klposb[0];
        klspd[1] = klo->posi[1] - klposb[1];
        klspd[2] = klo->posi[2] - klposb[2];
        klposb[0] = klo->posi[0];
        klposb[1] = klo->posi[1];
        klposb[2] = klo->posi[2];
        klposb[3] = klo->posi[3];
        klmcn = GetMichinori(&klo->rtw);
        switch (klo->bun1) {
            case 2:
            case 3:
                okkldmhit = &okkldmhitB;
                okkzathit = &okkzathitB;
                okitgthit = okdefhittbl2I2;
                break;
            default:
                okkldmhit = &okkldmhitN;
                okkzathit = &okkzathitN;
                okitgthit = okdefhittbl2I;
                if (klo->reg0 & 0x400) {
                    okkldmhit = &okkldmhitR;
                }
                break;
        }
        if (zakodataflag == -1) {
            return;
        } else {
            if (!GameGbl.pause_flag) {
                OkHandyCamMan();
                ZAKO_Out();
            }
            OkCamDispTest();
        }
    }
}

extern void Z_Walk00(OBJWORK *objw);
extern void func_001F1658(OBJWORK *objw);
extern void func_001F21A8(OBJWORK *objw);
extern void func_001F2C90(OBJWORK *objw);
extern void func_001BA500(OBJWORK *objw);
extern void func_001B98A0(OBJWORK *objw);
extern void func_001BB600(OBJWORK *objw);
extern void func_001F49A0(OBJWORK *objw);
extern void Z_Walk10(OBJWORK *objw);
extern void Z_Flic00(OBJWORK *objw);
extern void func_001CC9F0(OBJWORK *objw);
extern void G_Wnd00(OBJWORK *objw);
extern void func_001CECC0(OBJWORK *objw);
extern void func_001CA690(OBJWORK *objw);
extern void G_Gun00(OBJWORK *objw);
extern void G_Base00(OBJWORK *objw);
extern void func_001C4080(OBJWORK *objw);
extern void func_001C5F38(OBJWORK *objw);
extern void func_001C6D18(OBJWORK *objw);
extern void func_001C71F0(OBJWORK *objw);
extern void func_001C7998(OBJWORK *objw);
extern void func_001C8A80(OBJWORK *objw);
extern void Z_Walk04(OBJWORK *objw);
extern void Z_Walk05(OBJWORK *objw);
extern void Z_Walk06(OBJWORK *objw);
extern void Z_Walk07(OBJWORK *objw);
extern void Z_Walk08(OBJWORK *objw);
extern void func_001D70B8(OBJWORK *objw);
extern void func_001D7408(OBJWORK *objw);
extern void func_001D7CA8(OBJWORK *objw);
extern void M_Snd00(OBJWORK *objw);
extern void Z_Walk02(OBJWORK *objw);
extern void Z_Walk03(OBJWORK *objw);
extern void Z_Walk01(OBJWORK *objw);
extern void func_001D8BF8(OBJWORK *objw);
extern void M_Msil01(OBJWORK *objw);
extern void abObjFireB(OBJWORK *objw);
extern void I_Sub00(OBJWORK *objw);
extern void I_Swit00(OBJWORK *objw);
extern void func_001D6C50(OBJWORK *objw);
extern void func_001C9720(OBJWORK *objw);
extern void func_001F33C8(OBJWORK *objw);
extern void func_001F39B8(OBJWORK *objw);
extern void func_001C9508(OBJWORK *objw);

void ObjOFunc(OBJWORK *objw) {
    switch (objw->stat1) {
        case 0x800:
            Z_Walk00(objw);
            break;
        case 0x801:
            func_001F1658(objw);
            break;
        case 0x802:
            func_001F21A8(objw);
            break;
        case 0x811:
            func_001F2C90(objw);
            break;
        case 0x803:
            func_001BA500(objw);
            break;
        case 0x804:
            func_001B98A0(objw);
            break;
        case 0x805:
            func_001BB600(objw);
            break;
        case 0x1000:
            func_001F49A0(objw);
            break;
        case 0x80B:
            Z_Walk10(objw);
            break;
        case 0x80A:
            Z_Flic00(objw);
            break;
        case 0x2000:
            func_001CC9F0(objw);
            break;
        case 0x2001:
            G_Wnd00(objw);
            break;
        case 0x2008:
            func_001CECC0(objw);
            break;
        case 0x2002:
            func_001CA690(objw);
            break;
        case 0x2003:
            G_Gun00(objw);
            break;
        case 0x2004:
            G_Base00(objw);
            break;
        case 0x2005:
            func_001C4080(objw);
            break;
        case 0x2006:
            func_001C5F38(objw);
            break;
        case 0x2007:
            func_001C6D18(objw);
            break;
        case 0x200C:
            func_001C71F0(objw);
            break;
        case 0x200E:
            func_001C7998(objw);
            break;
        case 0x2010:
            func_001C8A80(objw);
            break;
        case 0x808:
            Z_Walk04(objw);
            break;
        case 0x80C:
            Z_Walk05(objw);
            break;
        case 0x80D:
            Z_Walk06(objw);
            break;
        case 0x80E:
            Z_Walk07(objw);
            break;
        case 0x80F:
            Z_Walk08(objw);
            break;
        case 0x3000:
            func_001D70B8(objw);
            break;
        case 0x3001:
            func_001D7408(objw);
            break;
        case 0x3002:
            func_001D7CA8(objw);
            break;
        case 0x3007:
            M_Snd00(objw);
            break;
        case 0x806:
            Z_Walk02(objw);
            break;
        case 0x810:
            Z_Walk03(objw);
            break;
        case 0x807:
            Z_Walk01(objw);
            break;
        case 0x3800:
            func_001D8BF8(objw);
            break;
        case 0x3801:
            M_Msil01(objw);
            break;
        case 0x4000:
            abObjFireB(objw);
            break;
        case 0x4100:
            I_Sub00(objw);
            break;
        case 0x4101:
            I_Swit00(objw);
            break;
        case 0x4102:
            func_001D6C50(objw);
            break;
        case 0x2009:
            func_001C9720(objw);
            break;
        case 0x200A:
            func_001F33C8(objw);
            break;
        case 0x200F:
            func_001F39B8(objw);
            break;
        case 0x200B:
            func_001C9508(objw);
            break;
    }
}

extern void Z_Balloon00(OBJWORK *objw);
extern void Z_Balloon01(OBJWORK *objw);
extern void Z_BalloonXX(OBJWORK *objw);
extern void B_Man00(OBJWORK *objw);
extern void D_Csr00(OBJWORK *objw);
extern void I_Main(OBJWORK *objw);
extern void M_Chip00(OBJWORK *objw);

void ObjOTest(OBJWORK *objw) {
    switch (objw->stat1) {
        case 0:
            Z_Balloon00(objw);
            break;
        case 1:
            Z_Balloon01(objw);
            break;
        case 2:
            Z_BalloonXX(objw);
            break;
        case 3:
            B_Man00(objw);
            break;
        case 0x3400:
            D_Csr00(objw);
            break;
        case 0x1000:
            I_Main(objw);
            break;
        case 0x4080:
            M_Chip00(objw);
            break;
    }
}
