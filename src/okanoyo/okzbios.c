#include "okanoyo/okzbios.h"
#include "nakano/klmot.h"
#include "nakano/objfunc.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "okanoyo/okmain.h"
#include "take/berny.h"
#include "take/hotaru.h"
#include "take/object.h"
#include <ee_vu0.h>
#include <eekernel.h>

typedef struct {
    s32 root1;
    s32 root2;
    s16 rootno0;
    s16 dummy;
    s32 pad2;
} HERO_ROOT_HANI;

typedef struct {
    s16 ba_stat;
    s16 ba_option;
    s16 ba_def;
    s16 ba_herootno;
    s16 ba_myrootno;
    s16 ba_gimmno;
    s32 ba_heroot;
    s32 ba_myroot;
    s32 pad1;
    s32 pad2;
    s32 pad3;
} BAKE_PARA;

// Retail uses tekidata + 0x60 in OkZakoPoseCheckMini and + 0x64 in OkCheckKlonoaScope.
typedef struct {
    u8 unk0[0x60];
    BAKE_PARA *bake;
    HERO_ROOT_HANI *hero_root_hani;
    u8 unk68[0x78];
} TEKI_DATA;

// Fields used by OkReflectWall and OkPoseZako1 in retail.
typedef struct {
    u8 unk0[0xA0];
    s32 wspd;
    u8 unkA4[6];
    s16 rtn;
    s32 mcn;
    u8 unkB0[0x28];
    RT_WRK rtw;
} ZAKO_ROUTE_WORK;

extern TEKI_DATA tekidata;
extern HERO_WORK *OkGetKloWork2(void);
extern void OkResetMotStat(ZAKO_COMMON *zakow);
extern void abSetEnemyBreak(OBJWORK *teki);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void OkOutFlagDieSet(s32 index);
extern void abSetBuppyA(sceVu0FVECTOR pos);
extern void OkSetOutFlagStat(OBJWORK *objw, s16 flag);
extern s32 OkGetOutIdx(OBJWORK *objw);
extern void func_00248640(OBJWORK *objw);
extern void func_00257638(OBJWORK *objw);
extern s32 OkGetMichiNo(RT_WRK *rtw);
extern OBJWORK *OkGetKloPtr(void);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkOutFlagClean(s32 index);
extern s32 OkSeLoopClr(s32 *sebuf, s32 bufc);
extern void abDetachPoolA_Sfxobj(SFXOBJ *sfxobj, s32 num);
extern s32 OkgetKeyFlag(s32 id);
extern s32 OkgetSwitchFlag2(s32 id);
extern s32 OkGetKlorno(void);
extern s32 OkGetKlomcn(void);
extern s32 OkjumpTrg;
extern s32 htHitCheckPntLine(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR line_vec, f32 line_len, f32 hit_wid);

void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *zakow);

HITTBL2 okdefhittbl2[59] = {
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 20.0f, 0.0f, 42.0f, 0.0f },
    { 19.0f, -4.0f, 30.0f, 0.0f },
    { 14.0f, -8.0f, 40.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 12.0f, 0.0f, 25.0f, 0.0f },
    { 9.0f, -3.0f, 35.0f, 0.0f },
    { 23.0f, 0.0f, 38.0f, 0.0f },
    { 16.0f, 20.0f, 34.0f, 0.0f },
    { 12.0f, -8.0f, 25.0f, 0.0f },
    { 15.0f, 15.0f, 28.0f, 0.0f },
    { 19.0f, -18.0f, 38.0f, 0.0f },
    { 19.0f, -18.0f, 38.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 14.0f, 0.0f, 26.0f, 0.0f },
    { 13.0f, -4.0f, 25.0f, 0.0f },
    { 7.0f, 25.0f, 31.0f, 0.0f },
    { 7.0f, 25.0f, 31.0f, 0.0f },
    { 7.0f, 12.0f, 31.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 11.0f, 17.0f, 38.0f, 0.0f },
    { 56.0f, 0.0f, 38.0f, 0.0f },
    { 46.0f, 0.0f, 38.0f, 0.0f },
    { 46.0f, 0.0f, 38.0f, 0.0f },
    { 24.0f, -5.0f, 35.0f, 0.0f },
    { 85.0f, 84.0f, 172.0f, 0.0f },
    { 51.0f, 0.0f, 101.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 51.0f, 0.0f, 101.0f, 0.0f },
    { 51.0f, 0.0f, 101.0f, 0.0f },
    { 48.0f, 0.0f, 98.0f, 0.0f },
    { 21.0f, 0.0f, 38.0f, 0.0f },
    { 89.0f, 0.0f, 128.0f, 0.0f },
    { 14.0f, -4.0f, 30.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 42.0f, 35.0f, 59.0f, 0.0f },
    { 20.0f, -15.0f, 39.0f, 0.0f },
    { 40.0f, 40.0f, 76.0f, 0.0f },
    { 72.0f, 75.0f, 128.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 14.0f, -14.0f, 32.0f, 0.0f },
    { 16.0f, -21.0f, 32.0f, 0.0f },
    { 11.0f, -8.0f, 24.0f, 0.0f },
    { 48.0f, 0.0f, 98.0f, 0.0f },
    { 36.0f, 114.0f, 242.0f, 0.0f },
    { 23.0f, 0.0f, 38.0f, 0.0f },
    { 45.0f, 0.0f, 176.0f, 0.0f },
    { 23.0f, 0.0f, 38.0f, 0.0f },
    { 14.0f, 16.0f, 26.0f, 0.0f },
    { 86.0f, 74.0f, 128.0f, 0.0f },
    { 104.0f, 80.0f, 1104.0f, 0.0f },
    { 13.0f, -5.0f, 28.0f, 0.0f },
    { 8.0f, -16.0f, 48.0f, 0.0f },
    { 14.0f, 8.0f, 32.0f, 0.0f },
    { 44.0f, -25.0f, 217.0f, 0.0f },
    { -1.0f, -1.0f, -1.0f, -1.0f },
};

HITTBL2 okdefhittbl2G[36] = {
    { 40.0f, 14.0f, 56.0f, 0.0f },
    { 28.0f, -3.0f, 37.0f, 1.0f },
    { 66.0f, 60.0f, 80.0f, 0.0f },
    { 55.0f, 51.0f, 94.0f, 0.0f },
    { 16.0f, 20.0f, 38.0f, 0.0f },
    { 16.0f, 20.0f, 38.0f, 0.0f },
    { 46.0f, -31.0f, 45.0f, 0.0f },
    { 30.0f, -37.0f, 17.0f, 0.0f },
    { 48.0f, 7.0f, 319.0f, 2.0f },
    { 48.0f, 7.0f, 319.0f, 4.0f },
    { 29.0f, 2.0f, 227.0f, 3.0f },
    { 29.0f, 2.0f, 227.0f, 5.0f },
    { 29.0f, 2.0f, 384.0f, 2.0f },
    { 29.0f, 2.0f, 384.0f, 4.0f },
    { 29.0f, 2.0f, 341.0f, 3.0f },
    { 29.0f, 2.0f, 341.0f, 5.0f },
    { 48.0f, 7.0f, 319.0f, 0.0f },
    { 29.0f, 2.0f, 227.0f, 0.0f },
    { 29.0f, 2.0f, 384.0f, 0.0f },
    { 29.0f, 2.0f, 341.0f, 0.0f },
    { 48.0f, 744.0f, 664.0f, 0.0f },
    { 29.0f, 2.0f, 227.0f, 0.0f },
    { 48.0f, 744.0f, 664.0f, 0.0f },
    { 119.0f, -1.0f, 62.0f, 4.0f },
    { 62.0f, -1.0f, 62.0f, 5.0f },
    { 36.0f, -5.0f, 66.0f, 0.0f },
    { 36.0f, -5.0f, 66.0f, 0.0f },
    { 14.0f, -5.0f, 26.0f, 0.0f },
    { 14.0f, -5.0f, 26.0f, 0.0f },
    { 14.0f, -5.0f, 26.0f, 0.0f },
    { 14.0f, -5.0f, 26.0f, 0.0f },
    { 14.0f, -5.0f, 26.0f, 0.0f },
    { 14.0f, 14.0f, 26.0f, 0.0f },
    { 40.0f, 37.0f, 74.0f, 0.0f },
    { 61.0f, 38.0f, 85.0f, 0.0f },
    { -1.0f, -1.0f, -1.0f, -1.0f },
};

HITTBL2 okdefhittbl2I[22] = {
    { 24.0f, 9.0f, 48.0f, 0.0f },
    { 30.0f, 11.0f, 56.0f, 0.0f },
    { 27.0f, 22.0f, 48.0f, 0.0f },
    { 39.0f, 35.0f, 75.0f, 0.0f },
    { 14.0f, -4.0f, 30.0f, 2.0f },
    { 28.0f, 27.0f, 53.0f, 0.0f },
    { 14.0f, -4.0f, 30.0f, 4.0f },
    { 14.0f, -4.0f, 30.0f, 5.0f },
    { 18.0f, 16.0f, 31.0f, 0.0f },
    { 28.0f, 17.0f, 36.0f, 1.0f },
    { 14.0f, 12.0f, 24.0f, 0.0f },
    { 14.0f, 12.0f, 24.0f, 0.0f },
    { 14.0f, 12.0f, 24.0f, 2.0f },
    { 14.0f, -4.0f, 30.0f, 3.0f },
    { 34.0f, 31.0f, 64.0f, 0.0f },
    { 34.0f, 31.0f, 64.0f, 0.0f },
    { 39.0f, 35.0f, 75.0f, 0.0f },
    { 48.0f, 0.0f, 77.0f, 5.0f },
    { 54.0f, 0.0f, 95.0f, 5.0f },
    { 48.0f, 0.0f, 66.0f, 5.0f },
    { 48.0f, 0.0f, 66.0f, 5.0f },
    { -1.0f, -1.0f, -1.0f, -1.0f },
};

HITTBL2 okdefhittbl2I2[22] = {
    { 32.0f, 14.0f, 64.0f, 0.0f },
    { 35.0f, 14.0f, 67.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 2.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 4.0f },
    { 48.0f, 40.0f, 85.0f, 5.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 1.0f },
    { 14.0f, 12.0f, 24.0f, 0.0f },
    { 14.0f, 12.0f, 24.0f, 0.0f },
    { 14.0f, 12.0f, 24.0f, 2.0f },
    { 14.0f, -4.0f, 30.0f, 3.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 40.0f, 85.0f, 0.0f },
    { 48.0f, 0.0f, 77.0f, 5.0f },
    { 54.0f, 0.0f, 95.0f, 5.0f },
    { 48.0f, 0.0f, 66.0f, 5.0f },
    { 48.0f, 0.0f, 66.0f, 5.0f },
    { -1.0f, -1.0f, -1.0f, -1.0f },
};

HITTBL2 okkldmhitN = { 0.0f, -17.0f, 13.0f, 0.0f };
HITTBL2 okkldmhitR = { 0.0f, 17.0f, -13.0f, 0.0f };
HITTBL2 okkldmhitB = { 3.0f, -27.0f, 17.0f, 0.0f };
HITTBL2 okkzathitN = { 15.0f, 20.0f, 42.0f, 0.0f };
HITTBL2 okkzathitB = { 32.0f, 20.0f, 40.0f, 0.0f };
HITTBL2 *okkldmhit = NULL;
HITTBL2 *okkzathit = NULL;
HITTBL2 *okitgthit = NULL;
f32 func_001DD630(f32 target, f32 val, f32 div) {
    return val + (target - val) / div;
}

f32 OkfloatConvergeT(f32 target, f32 val, f32 div) {
    f32 tmp = target - val;

    if (tmp / div < 0.0001 && tmp / div > -0.0001)
        return target;
    return val + tmp / div;
}

s32 OkfloatConvergeFV(sceVu0FVECTOR target, sceVu0FVECTOR current, f32 div) {
    s32 i;
    s32 flag = 0;
    f32 tmp;

    for (i = 0; i < 4; i++) {
        tmp = (target[i] - current[i]) / div;
        if (tmp < 0.0001 && tmp > -0.0001) {
            current[i] = target[i];
            flag++;
        }
        current[i] = tmp + current[i];
    }
    return flag;
}

f32 OkAngSupplement(f32 org, f32 target, f32 div) {
    f32 tmp0;

    if (org < 0.0f)
        org += M_TWOPIf;
    if (target < 0.0f)
        target += M_TWOPIf;
    tmp0 = target - org;
    if (fabs(tmp0) < M_PIf)
        return tmp0 / div;
    return (tmp0 - M_TWOPIf) / div;
}

f32 OkAngSupplementX(f32 org, f32 target, f32 div) {
    f32 tmp0;

    if (org < 0.0f)
        org += M_TWOPIf;
    if (target < 0.0f)
        target += M_TWOPIf;
    tmp0 = target - org;
    if (fabs(tmp0) < M_PIf)
        return tmp0 / div;
    return -(M_PIf - tmp0) / div;
}

f32 OkAngDef(f32 ang0, f32 ang1) {
    f32 tmp0;
    f32 tmp1;

    NORMRAD(ang0);
    NORMRAD(ang1);
    if (ang0 * ang1 > 0.0f) {
        ang1 -= ang0;
    } else {
        if (ang1 < 0.0f)
            tmp0 = ang1 + M_TWOPIf - ang0;
        else
            tmp0 = ang1 - (ang0 + M_TWOPIf);
        tmp1 = ang1 - ang0;
        ang1 = fabs(tmp0) < fabs(tmp1) ? tmp0 : tmp1;
    }
    NORMRAD(ang1);
    return ang1;
}

void OkFreeSfxOBJ(OBJWORK *objw) {
    if (objw->_hOp != NULL) {
        tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;

        if (tOp->pSfx != NULL)
            EraseSfxObject(tOp->pSfx);
        if (tOp->pMir != NULL)
            EraseSfxObject(tOp->pMir);
        freemem(objw->_hOp);
        objw->_hOp = NULL;
    }
}

void OkFreeOBJWORK(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    OkSeLoopClr(zakow->seno, 4);
    if (objw->_hOp != NULL) {
        tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;

        if (zakow != NULL) {
            tOBJECT2 *mp;

            switch (zakow->tekipic) {
                case 1:
                    abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 13);
                    abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 17);
                    break;
                case 30:
                    mp = zakow->mp1;
                    if (mp != NULL) {
                        if (mp->pSfx != NULL)
                            EraseSfxObject(mp->pSfx);
                        if (mp->pMir != NULL)
                            EraseSfxObject(mp->pMir);
                        freemem(zakow->mp1);
                        zakow->mp1 = NULL;
                    }
                    // fall through
                case 12:
                case 13:
                case 22:
                    mp = zakow->mp0;
                    if (mp != NULL) {
                        if (mp->pSfx != NULL)
                            EraseSfxObject(mp->pSfx);
                        if (mp->pMir != NULL)
                            EraseSfxObject(mp->pMir);
                        freemem(zakow->mp0);
                        zakow->mp0 = NULL;
                    }
                    break;
            }
        }
        if (tOp->pSfx != NULL)
            EraseSfxObject(tOp->pSfx);
        if (tOp->pMir != NULL)
            EraseSfxObject(tOp->pMir);
        freemem(objw->_hOp);
        objw->_hOp = NULL;
    }
    if (objw->work != NULL) {
        freemem(objw->work);
        objw->work = NULL;
    }
    if (objw->prim != NULL) {
        freemem(objw->prim);
        objw->prim = NULL;
    }
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = NULL;
    if (objw->gimmick != NULL) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
    }
    if ((objw->htblid & 0xFFFF0000) != 0 || OkOutFlagClean(objw->htblid))
        objw->stat0 = 0;
}

void func_001DDD90(OBJWORK *objw) {
    if (objw->_hOp != NULL) {
        tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;

        if (tOp->pSfx != NULL)
            EraseSfxObject(tOp->pSfx);
        if (tOp->pMir != NULL)
            EraseSfxObject(tOp->pMir);
        freemem(objw->_hOp);
        objw->_hOp = NULL;
    }
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = NULL;
}

OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next) {
    OBJWORK *objw = &SysGbl.objwork[start];

    while (start < 128) {
        if (objw->stat0 == stat0)
            break;
        objw++;
        start++;
    }
    *next = start + 1;
    if (start >= 128)
        objw = NULL;
    return objw;
}

OBJWORK *OkGetOBJWORKD(s16 stat0, s16 stat1, s32 start, s32 *next) {
    OBJWORK *objw = &SysGbl.objwork[start];

    while (start < 128) {
        if (objw->stat0 == stat0 && objw->stat1 == stat1)
            break;
        objw++;
        start++;
    }
    *next = start + 1;
    if (start >= 128)
        objw = NULL;
    return objw;
}

OBJWORK *OkGetOBJWORKIDS(s16 stat0, s16 index, s32 start, s32 *next) {
    OBJWORK *objw = &SysGbl.objwork[start];

    while (start < 128) {
        if (objw->stat0 == stat0 && (u16)objw->htblid == (u16)index)
            break;
        objw++;
        start++;
    }
    *next = start + 1;
    if (start >= 128)
        objw = NULL;
    return objw;
}

s64 func_001DDF38(OBJWORK *objwork, s64 n_objw) {
    s64 lp1;
    OBJWORK *objw = objwork;

    for (lp1 = 0; lp1 < n_objw; lp1++, objw++) {
        if (!objw->stat0)
            return lp1;
    }
    return -1;
}

f32 OkGetDistanceY(sceVu0FVECTOR p0, sceVu0FVECTOR p1) {
    return (s32)fabs(p0[1] - p1[1]);
}

f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1) {
    sceVu0FVECTOR v, sq;

    v[0] = p0[0] - p1[0];
    v[2] = p0[2] - p1[2];
    v[1] = 0.0f;
    ee_square(sq, v);
    return ee_sqrt_a2(sq[0] + sq[2]);
}

f32 OkGetDistanceXYZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1) {
    sceVu0FVECTOR v;

    v[0] = p0[0] - p1[0];
    v[1] = p0[1] - p1[1];
    v[2] = p0[2] - p1[2];
    FlushCache(0);
    ee_square(v, v);
    return ee_sqrt_a2(v[0] + v[1] + v[2]);
}

s32 OkDistCheckY(sceVu0FVECTOR p0, sceVu0FVECTOR p1, s64 dis) {
    s32 ret = (s64)OkGetDistanceY(p0, p1);

    if (dis <= ret)
        return -1;
    return ret;
}

s32 OkDistCheckXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1, s64 dis) {
    s32 ret = (s64)OkGetDistanceXZ(p0, p1);

    if (dis <= ret)
        return -1;
    return ret;
}

s32 OkKloDistCheckY(sceVu0FVECTOR pos, s64 dis) {
    s32 ret = (s32)OkGetDistanceY(pos, GameGbl.klonoa->posi);

    if (dis <= ret)
        return -1;
    return ret;
}

s32 OkKloDistCheckXZ(sceVu0FVECTOR pos, s64 dis) {
    s32 ret = (s32)OkGetDistanceXZ(pos, GameGbl.klonoa->posi);

    if (dis <= ret)
        return -1;
    return ret;
}

s32 OkDistOutCheckY(OBJWORK *objw, s64 dis) {
    s32 ret = OkKloDistCheckY(objw->posi, dis);

    if (ret == -1) {
        OkFreeOBJWORK(objw);
        return -1;
    }
    return ret;
}

s32 OkDistOutCheckXZ(OBJWORK *objw, s64 dis) {
    s32 ret = OkKloDistCheckXZ(objw->posi, dis);

    if (ret == -1) {
        OkFreeOBJWORK(objw);
        return -1;
    }
    return ret;
}

s32 OkDisappearChk(OBJWORK *objw) {
    ZAKO_WORK *zakow = objw->work;

    if (OkKloDistCheckY(objw->posi, zakow->ydis) == -1 ||
        OkKloDistCheckXZ(objw->posi, zakow->xzdis) == -1 || objw->stat0 == 0)
        return -1;
    return 1;
}

void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *)) {
    if (ini != NULL)
        ini(objw);
    OkFreeOBJWORK(objw);
}

s32 OkDistOutChk(OBJWORK *objw) {
    ZAKO_WORK *zakow = objw->work;

    if (OkKloDistCheckY(objw->posi, zakow->ydis) == -1 ||
        OkKloDistCheckXZ(objw->posi, zakow->xzdis) == -1)
        return -1;
    return 1;
}

s32 OkDistOut(OBJWORK *objw, void (*ini)(OBJWORK *)) {
    ZAKO_WORK *zakow = objw->work;

    if (OkKloDistCheckY(objw->posi, zakow->ydis) == -1 ||
        OkKloDistCheckXZ(objw->posi, zakow->xzdis) == -1) {
        if (ini != NULL)
            ini(objw);
        OkFreeOBJWORK(objw);
        return 1;
    }
    return 0;
}

s32 OkGetItemHitID(s32 pic) {
    switch (pic) {
        case 0:
            return 0;
        case 1:
            return 1;
        case 2:
            return 2;
        case 3:
            return 3;
        case 4:
            return 4;
        case 5:
        case 9:
            return 5;
        case 6:
            return 6;
        case 7:
            return 7;
        case 8:
            return 8;
        case 17:
            return 9;
        case 24:
        case 27:
            return 10;
        case 25:
            return 11;
        case 26:
            return 12;
        case 31:
            return 13;
        case 32:
            return 14;
        case 33:
            return 15;
        case 34:
            return 16;
        case 35:
        case 38:
        case 41:
            return 17;
        case 37:
            return 18;
        case 39:
        case 40:
            return 20;
        default:
            return 0;
    }
}

HITTBL2 *OkZakoDefHITTBL2(s16 tekipic) {
    HITTBL2 *ret = NULL;

    if (tekipic >= 1 && tekipic < 60 && okdefhittbl2[tekipic - 1].len != 0.0f)
        ret = &okdefhittbl2[tekipic - 1];
    else if (tekipic >= 64 && tekipic < 99 && okdefhittbl2G[tekipic - 64].len != 0.0f)
        ret = &okdefhittbl2G[tekipic - 64];
    else if (tekipic >= 256 && okitgthit[OkGetItemHitID(tekipic & 0xFF)].len != 0.0f)
        ret = &okitgthit[OkGetItemHitID(tekipic & 0xFF)];
    return ret;
}

s32 OkCylinderHitCheck2(sceVu0FVECTOR p0, HITTBL2 *hit0, sceVu0FVECTOR p1, HITTBL2 *hit1) {
    f32 y0;
    f32 y1;
    f32 y2;
    f32 y3;

    if (hit0 == NULL || hit1 == NULL)
        return 0;
    if (OkGetDistanceXZ(p0, p1) > (f32)fabs(hit0->len + hit1->len))
        return 0;
    y0 = p0[1] + hit0->yoff;
    y1 = p1[1] + hit1->yoff;
    y2 = y0 - hit0->ysize;
    y3 = y1 - hit1->ysize;
    if (y0 < y2) {
        f32 tmp = y0;
        y0 = y2;
        y2 = tmp;
    }
    if (y1 < y3) {
        f32 tmp = y1;
        y1 = y3;
        y3 = tmp;
    }
    FlushCache(0);
    if (y0 >= y1 && y2 <= y1)
        return 1;
    if (y0 >= y3 && y2 <= y3)
        return 1;
    // Retail repeats the same inclusion test.
    if (y0 <= y1 && y2 >= y3)
        return 1;
    if (y0 <= y1 && y2 >= y3)
        return 1;
    return 0;
}

s32 okradK(f32 a0, f32 s0) {
    f32 t0;
    f32 t1;
    f32 ts;
    f32 a1 = a0 + M_PIf;

    NORMRAD(a1);
    t0 = fabs(a0);
    t1 = fabs(a1);
    ts = fabs(s0);
    if (fabs(t0 - ts) < fabs(t1 - ts))
        return 1;
    return -1;
}

s16 OkKLSwitchCheck(s16 rno, s64 mcn) {
    if (rno < 0)
        return 1;
    mcn <<= 12;
    if (rno == OkGetKlorno() && abs(OkGetKlomcn() - mcn) <= 0x18000)
        return 1;
    return 0;
}

s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit) {
    f32 Rang;
    f32 Mang;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR kpos;
    OBJWORK *klo = GameGbl.klonoa;
    s32 ret;

    kpos[0] = klo->posi[0];
    kpos[1] = klo->posi[1];
    kpos[2] = klo->posi[2];
    if (klo->bun1 == 4) {
        HERO_WORK *klw = klo->work;
        f32 yoff = okkldmhit->yoff;
        sceVu0FVECTOR mpos;
        sceVu0FVECTOR kpos2;

        SETVECTOR(vec, 0.0f, -1.0f, 0.0f, 1.0f);
        sceVu0CopyVector(mpos, pos);
        mpos[1] += zhit->yoff;
        sceVu0CopyVector(kpos, klo->posi);
        kpos[0] += klw->slant[0] * yoff;
        kpos[1] += klw->slant[1] * yoff;
        kpos[2] += klw->slant[2] * yoff;
        ret = htHitCheckPntLine(kpos, mpos, vec, zhit->ysize, zhit->len);
        yoff -= okkldmhit->ysize;
        sceVu0CopyVector(kpos2, klo->posi);
        kpos2[0] += klw->slant[0] * yoff;
        kpos2[1] += klw->slant[1] * yoff;
        kpos2[2] += klw->slant[2] * yoff;
        ret |= htHitCheckPntLine(kpos2, mpos, vec, zhit->ysize, zhit->len);
    } else {
        ret = OkCylinderHitCheck2(kpos, okkldmhit, pos, zhit);
    }
    if (ret) {
        // Retail subtracts each component from itself here.
        Rang = atan2(pos[2] - pos[2], pos[0] - pos[0]);
        GetMichiVec(&GameGbl.klonoa->rtw, vec);
        Mang = atan2(vec[2], vec[0]) + M_PIf;
        NORMRAD(Mang);
        if (okradK(Mang, Rang) == 1)
            return 2;
        return 1;
    }
    return 0;
}

s32 OkZakoKLHitCheckKB(sceVu0FVECTOR pos, HITTBL2 *zhit) {
    HERO_WORK *herow = GameGbl.klonoa->work;
    s32 ret = OkZakoKLHitCheckGeneral(pos, zhit);

    if (ret) {
        s32 flag;
        if (herow->gimm_flag & 8)
            return 0x1000;
        flag = herow->gimm_flag & 4;
        if (flag)
            return 0x1000;
        ret = flag;
    }
    return ret;
}

s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *zhit) {
    HERO_WORK *klw = GameGbl.klonoa->work;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR mpos;
    sceVu0FVECTOR vec;
    f32 Rang;
    f32 Mang;

    pos[0] = GameGbl.klonoa->posi[0];
    pos[1] = GameGbl.klonoa->posi[1];
    pos[2] = GameGbl.klonoa->posi[2];
    pos[3] = 1.0f;
    mpos[0] = objw->posi[0];
    mpos[1] = objw->posi[1];
    mpos[2] = objw->posi[2];
    mpos[3] = 1.0f;
    if (OkCylinderHitCheck2(pos, okkldmhit, mpos, zhit)) {
        if (klw->gimm_flag & 8) {
            objw->hitram |= 1;
            return 0;
        }
        Rang = atan2(objw->posi[2] - pos[2], objw->posi[0] - pos[0]);
        GetMichiVec(&GameGbl.klonoa->rtw, vec);
        Mang = atan2(vec[2], vec[0]) + M_PIf;
        NORMRAD(Mang);
        if (okradK(Mang, Rang) == 1)
            return 2;
        return 1;
    }
    return 0;
}

OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *zhit) {
    OBJWORK *kazd = GameGbl.kazd;
    sceVu0FVECTOR pos;

    if (!kazd->hitram && !(kazd->reg1 & 2)) {
        pos[0] = kazd->posi[0] + kazd->muki[0] * 8.0f;
        pos[1] = kazd->posi[1] + kazd->muki[1] * 8.0f;
        pos[2] = kazd->posi[2] + kazd->muki[2] * 8.0f;
        pos[3] = 1.0f;
        if (OkCylinderHitCheck2(pos, okkzathit, objw->posi, zhit))
            return kazd;
    }
    return NULL;
}

OBJWORK *OkKazdHitChk(sceVu0FVECTOR pos, HITTBL2 *zhit) {
    OBJWORK *kazd = GameGbl.kazd;

    if (!kazd->hitram && !(kazd->reg1 & 2) && OkCylinderHitCheck2(kazd->posi, okkzathit, pos, zhit)) {
        kazd->hitram = 2;
        return kazd;
    }
    return NULL;
}

s32 OkHitTameZako(OBJWORK *objw) {
    ZAKO_WORK *zkw = objw->work;

    switch (zkw->tekipic) {
        default:
            return 0;
        case 1:
        case 7:
        case 8:
        case 11:
        case 12:
        case 13:
        case 14:
        case 17:
        case 18:
        case 19:
        case 22:
        case 23:
        case 27:
        case 29:
        case 30:
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 44:
        case 45:
        case 49:
        case 51:
        case 56:
        case 57:
            return 1;
    }
}

OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *zhit) {
    static HITTBL2 bhit = { 15.0f, 15.0f, 30.0f, 0.0f };
    s32 i = 0;
    ZAKO_WORK *zkw = objw->work;
    OBJWORK *bln;
    ZAKO_WORK *blw;

    while ((bln = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        if (objw == bln)
            continue;
        blw = bln->work;
        if (blw->flag && !(bln->hitram & 2) &&
            OkCylinderHitCheck2(bln->posi, &bhit, objw->posi, zhit) && zkw->tekipic != 41) {
            bln->hitram |= 2;
            if (blw->tekipic == 36 && OkHitTameZako(objw))
                bln->hitram |= 0x80;
            return bln;
        }
    }
    i = 0;
    while ((bln = OkGetOBJWORKD(2, 1, i, &i)) != NULL) {
        if (objw == bln)
            continue;
        blw = bln->work;
        if (blw->flag && !(bln->hitram & 2) &&
            OkCylinderHitCheck2(bln->posi, &bhit, objw->posi, zhit) && zkw->tekipic != 41) {
            bln->hitram |= 2;
            if (blw->tekipic == 36 && OkHitTameZako(objw))
                bln->hitram |= 0x80;
            return bln;
        }
    }
    return NULL;
}

OBJWORK *OkBalloonHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit) {
    static HITTBL2 bhit = { 15.0f, 15.0f, 30.0f, 0.0f };
    s32 i = 0;
    OBJWORK *bln;
    ZAKO_WORK *blw;

    while ((bln = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        blw = bln->work;
        if (blw->flag && !(bln->hitram & 2) && OkCylinderHitCheck2(bln->posi, &bhit, pos, zhit)) {
            bln->hitram |= 2;
            return bln;
        }
    }
    return NULL;
}

OBJWORK *OkBalloonHitCheck(sceVu0FVECTOR pos, HITTBL2 *zhit, s32 type) {
    static HITTBL2 bhit = { 15.0f, 15.0f, 30.0f, 0.0f };
    s32 i = 0;
    OBJWORK *bln;
    ZAKO_WORK *blw;

    while ((bln = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        blw = bln->work;
        if (blw->flag && !(bln->hitram & 2) && OkCylinderHitCheck2(bln->posi, &bhit, pos, zhit)) {
            switch (type) {
                case 1:
                    if (bln->bun0 >= 4) {
                        bln->hitram |= 2;
                        return bln;
                    }
                    break;
                case 2:
                    if (bln->bun0 >= 4)
                        bln->hitram |= 2;
                    return bln;
                default:
                    bln->hitram |= 2;
                    return bln;
            }
        }
    }
    return NULL;
}

OBJWORK *OkBpyHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit, s32 type) {
    static HITTBL2 bhit = { 15.0f, 15.0f, 30.0f, 0.0f };
    s32 i = 0;
    OBJWORK *bln;
    ZAKO_WORK *blw;

    if (type & 1) {
        while ((bln = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
            blw = bln->work;
            if (blw->flag && !(bln->hitram & 2) && (blw->tekipic == 37 || blw->tekipic == 38)) {
                if (OkCylinderHitCheck2(bln->posi, &bhit, pos, zhit)) {
                    bln->hitram |= 2;
                    return bln;
                }
                if ((type & 2) && (bln->hitram & 0x100))
                    return bln;
            }
        }
    }
    if (type & 2) {
        i = 0;
        while ((bln = OkGetOBJWORKS(3, i, &i)) != NULL) {
            blw = bln->work;
            if ((blw->tekipic == 37 || blw->tekipic == 38) && (bln->hitram & 0x100))
                return bln;
        }
    }
    return NULL;
}

s32 OkFire00HitCheck(OBJWORK *objw) {
    HITTBL2 hit = { 13.0f, 0.0f, 114.0f, 0.0f };
    OBJWORK *klo = GameGbl.klonoa;
    s16 flag;

    if ((flag = OkZakoKLHitCheck4(objw, &hit)) != 0)
        klo->hitram |= flag;
    OkBalloonHitCheck3(objw, &hit);
    return flag;
}

s32 OkFire00HitCheckPos(sceVu0FVECTOR pos) {
    HITTBL2 hit = { 13.0f, -5.0f, 114.0f, 0.0f };
    OBJWORK *klo = GameGbl.klonoa;
    s16 flag;

    if ((flag = OkZakoKLHitCheckGeneral(pos, &hit)) != 0)
        klo->hitram |= flag;
    OkBalloonHitCheckGeneral(pos, &hit);
    return flag;
}

OBJWORK *OkBalloonHitCheckAll(OBJWORK *objw, ZAKO_COMMON *zakow, HITTBL2 *hittbl) {
    OBJWORK *balloon = OkBalloonHitCheck3(objw, hittbl);

    if (balloon == NULL)
        return NULL;
    OkInitBalloonHitDead(objw, zakow);
    return balloon;
}

f32 NoriHitCheck4X(sceVu0FVECTOR posi, OBJWORK *teki) {
    static HITTBL2 ashihit = { 11.0f, 0.0f, 13.0f, 0.0f };
    OBJWORK *klo = GameGbl.klonoa;
    ZAKO_COMMON *zakow = teki->work;
    f32 dy = 28672.0f;
    sceVu0FVECTOR pos;
    HITTBL2 hit;
    HITTBL2 *hittbl;

    COPYVECTOR(pos, klo->posi);
    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize + teki->freg2;
    if (hittbl->len <= 0.0f)
        return 28672.0f;
    if (teki->bun0 <= 0)
        return 28672.0f;
    if (OkCylinderHitCheck2(pos, &ashihit, teki->posi, &hit)) {
        dy = teki->posi[1] - (hit.ysize - hit.yoff - 5.0f);
        teki->reg2 |= 1;
        OkjumpTrg = 1;
    }
    return dy;
}

s32 OkRouteHitEZ(OBJWORK *objw, s32 tekipic, s32 zwspd, s64 mcn) {
    RT_WRK rtw;
    HITTBL2 *hittbl = OkZakoDefHITTBL2(tekipic);
    s32 ofs = zwspd >= 0 ? hittbl->len * 4096.0f : hittbl->len * -4096.0f;
    f32 cy;

    rtw.rtp = objw->rtw.rtp;
    SetMichinori(&rtw, mcn + zwspd);
    cy = MichiPosiY(&rtw);
    SetMichinori(&rtw, mcn + zwspd + ofs);
    if (MichiPosiY(&rtw) < objw->posi[1] - 16.0f)
        return 1;
    if (objw->posi[1] + 16.0f < cy)
        return 2;
    return 0;
}

s32 OkPolHit(OBJWORK *objw, s64 mcn, u32 *col, f32 *dy) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR nor;

    if (objw->spd[1] > 0.0f) {
        pos[0] = objw->posi[0];
        pos[1] = objw->posi[1] - 11.25f;
        pos[2] = objw->posi[2];
        pos[3] = 1.0f;
        vec[0] = pos[0] + objw->spd[0];
        vec[1] = pos[1] + objw->spd[1];
        vec[2] = pos[2] + objw->spd[2];
        vec[3] = 1.0f;
        *dy = RayCrsJudgzNLcol(pos, vec, col, nor);
        if (*dy != 65535.0f)
            *dy += pos[1];
        if (objw->posi[1] > *dy)
            return 1;
    }
    return 0;
}

f32 OkZakoDefScale(s16 tekipic) {
    switch (tekipic) {
        case 261:
        case 265:
        case 293:
        case 294:
            return 1.5f;
        case 23:
        case 28:
        case 57:
        case 89:
        case 90:
        case 260:
        case 262:
        case 288:
            return 1.5f * 1.1f;
        case 67:
        case 256:
        case 257:
        case 264:
        case 295:
        case 296:
            return 2.75f;
        case 263:
            return 2.5f;
        case 66:
            return 1.75f * 1.1f;
        case 273:
        case 280:
        case 281:
        case 282:
        case 283:
        case 286:
        case 287:
            return 2.2f;
        case 259:
            return 1.1f;
        case 258:
            return 0.75f * 1.1f;
        case 29:
        case 31:
        case 32:
        case 35:
        case 50:
            return 3.0f * 1.1f;
        case 24:
        case 25:
        case 26:
            return 1.75f * 1.1f;
        case 47:
        case 48:
        case 58:
            return 1.75f * 1.1f;
        case 33:
            return 3.0f * 1.1f;
        case 39:
            return 2.2f;
        case 42:
            return 4.4f;
        case 228:
        case 512:
        case 513:
        case 514:
        case 515:
        case 517:
        case 518:
        case 519:
        case 520:
        case 521:
        case 522:
        case 523:
        case 524:
        case 525:
        case 526:
        case 527:
        case 544:
        case 545:
        case 546:
        case 547:
        case 548:
        case 560:
        case 562:
        case 563:
        case 564:
        case 576:
        case 2188:
        case 2190:
        case 2191:
        case 2224:
        case 2225:
        case 2226:
        case 2227:
            return 20.0f / 3.0f;
        case 72:
        case 73:
        case 74:
        case 75:
        case 76:
        case 77:
        case 78:
        case 79:
        case 84:
        case 85:
            return 8.0f;
        case 80:
        case 81:
        case 82:
        case 83:
            return 8.0f;
        case 291:
        case 292:
            return 1.3333333f;
        case 87:
        case 88:
            return 6.0f * 1.1f;
        case 19:
        case 38:
        case 40:
            return 1.375f;
        case 97:
            return 8.8f;
        case 37:
            return 1.25f;
        case 41:
            return 1.0f;
        default:
            return 1.1f;
    }
}

s32 OkZakoDefOLine(s16 tekipic) {
    switch (tekipic) {
        case 24:
        case 25:
        case 26:
        case 33:
        case 48:
        case 72:
        case 73:
        case 74:
        case 75:
        case 76:
        case 77:
        case 78:
        case 79:
        case 80:
        case 81:
        case 82:
        case 83:
        case 84:
        case 85:
        case 130:
        case 131:
        case 132:
        case 133:
        case 228:
        case 256:
        case 257:
        case 258:
        case 259:
        case 273:
        case 280:
        case 281:
        case 282:
        case 283:
        case 287:
        case 293:
        case 294:
        case 295:
        case 296:
        case 512:
        case 513:
        case 514:
        case 515:
        case 517:
        case 518:
        case 519:
        case 520:
        case 521:
        case 522:
        case 523:
        case 524:
        case 525:
        case 526:
        case 527:
        case 544:
        case 545:
        case 546:
        case 547:
        case 548:
        case 560:
        case 561:
        case 562:
        case 563:
        case 2188:
        case 2190:
        case 2191:
        case 2224:
        case 2225:
        case 2226:
        case 2227:
            return 0;
        default:
            return 1;
    }
}

f32 OkBallonDefScale(s16 tekipic) {
    switch (tekipic) {
        case 11:
        case 17:
        case 18:
            return 1.5f;
        case 29:
            return 2.0f;
        case 47:
            return 1.25f;
        case 19:
        case 37:
        case 38:
            return 1.1f;
        default:
            return 1.0f;
    }
}

void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *zakow) {
    HERO_WORK *klw = OkGetKloWork2();

    if (zakow->tekipic == 23 && objw == klw->mochifuku)
        klw->gimm_flag &= ~4;
    if (zakow->tekipic == 37 || zakow->tekipic == 38) {
        if (objw->bun0 != 62) {
            objw->bun0 = 62;
            objw->reg0 = 0;
            abSetBuppyA(objw->posi);
        }
    } else {
        objw->hitram |= 1;
        abSetEnemyBreak(objw);
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
    }
}

void OkInitBalloonHitDead2(OBJWORK *objw, ZAKO_COMMON *zakow, OBJWORK *bln) {
    ZAKO_WORK4 *blw;
    s32 i;
    HERO_WORK *klw = OkGetKloWork2();

    if (zakow->tekipic == 23 && objw == klw->mochifuku)
        klw->gimm_flag &= ~4;
    OkResetMotStat(zakow);
    if (bln != NULL && bln != (OBJWORK *)-1) {
        blw = bln->work;
        if (blw->tekipic == 36) {
            abSetEbWaveA(objw->posi, 1.0f);
            for (i = 0; i < 4; i++) {
                if (blw->bnd[i] == NULL) {
                    OkSetOutFlagStat(objw, 2);
                    blw->bnd[i] = (OBJWORK *)(OkGetOutIdx(objw) | ((GameGbl.vision & 0xFF) << 8));
                    break;
                }
            }
            if (zakow->tekipic == 37 || zakow->tekipic == 38)
                func_00248640(objw);
            if (objw->stat0 == 2) {
                OkOutFlagDieSet(objw->htblid);
                objw->hitram |= 1;
            } else {
                OkOutFlagDieSet(objw->htblid);
                OkFreeOBJWORK(objw);
            }
        } else if (zakow->tekipic == 37 || zakow->tekipic == 38) {
            objw->bun0 = 62;
            objw->reg0 = 0;
            abSetBuppyA(objw->posi);
            return;
        } else {
            if (zakow->tekipic == 23)
                func_00257638(objw);
            objw->hitram |= 1;
            abSetEnemyBreak(objw);
            OkOutFlagDieSet(objw->htblid);
            OkFreeOBJWORK(objw);
        }
    } else if (zakow->tekipic == 37 || zakow->tekipic == 38) {
        objw->bun0 = 62;
        objw->reg0 = 0;
        abSetBuppyA(objw->posi);
        return;
    } else {
        if (zakow->tekipic == 23)
            func_00257638(objw);
        objw->hitram |= 1;
        abSetEnemyBreak(objw);
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
    }
}

s32 OkCheckKlonoaScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw, OBJWORK *klo) {
    s32 flag = 0;
    s32 i;
    HERO_ROOT_HANI *hani;

    if (ntbl < 0) {
        if (res0 > OkGetDistanceXZ(objw->posi, klo->posi))
            flag = 1;
    } else {
        hani = tekidata.hero_root_hani;
        hani += tbl;
        for (i = 0; i < ntbl; i++, hani++) {
            if (hani->rootno0 == OkGetKlorno() && hani->root1 * 4096 <= OkGetKlomcn() &&
                OkGetKlomcn() <= hani->root2 * 4096) {
                flag = 1;
                break;
            }
        }
    }
    return flag;
}

void OkSetZakoNomJumpSpd(s16 jumphigh, s16 jumptime, f32 *jumpspd, f32 *juryoku) {
    f32 time = jumptime / 2.0f;
    f32 pos = jumphigh;
    f32 g = 2.0f * pos / (time * time);
    f32 v0 = g * time;

    *jumpspd = v0;
    *juryoku = g;
}

s32 OkZakoPoseCheckMini(s8 start, s8 nbake, OBJWORK *objw) {
    s32 i;
    s16 rootno;
    BAKE_PARA *bake;

    if (start < 0)
        return -1;
    rootno = OkGetKlorno();
    bake = &tekidata.bake[start];
    for (i = start; i < start + nbake; i++, bake++) {
        if (bake->ba_def == 0 && rootno >= 0 && bake->ba_herootno == rootno &&
            abs(OkGetKlomcn() - (bake->ba_heroot << 12)) <= 0x18000)
            return 1;
    }
    return -1;
}

s16 OkZakoPoseCheck(s32 start, s32 nbake, OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 i;
    s32 mcn;
    s16 flag2 = -1;
    s16 rootno;
    s32 brflag = 0;
    OBJWORK *hero = GameGbl.klonoa;
    BAKE_PARA *bake;
    sceVu0FVECTOR pos;
    RT_WRK rtw;
    RT_WRK rtw2;

    start = (s8)start;
    nbake = (s8)nbake;
    if (start < 0)
        return -1;
    bake = &tekidata.bake[start];
    rootno = OkGetKlorno();
    for (i = start; i < start + nbake; i++, bake++) {
        if (bake->ba_def == 0 || bake->ba_def == 2) {
            if (rootno < 0) {
                if (bake->ba_gimmno < 0)
                    continue;
            } else if (bake->ba_gimmno >= 0) {
                continue;
            }
        }
        switch (bake->ba_def) {
            case 0:
                if (bake->ba_herootno == rootno && abs(OkGetKlomcn() - (bake->ba_heroot << 12)) <= 0x18000) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 1:
                if (zakow->flag2 < 0) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 2:
                if (rootno >= 0 && bake->ba_herootno == rootno && abs(hero->rtw.mcn - (bake->ba_heroot << 12)) <= 0x18000)
                    zakow->flag2 = flag2 = i;
                break;
            case 3:
                if (zakow->flag3 & 1) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                    zakow->flag3 = 0;
                }
                break;
            case 4: {
                if (objw->stat1 != 0x80B) {
                    rootno = OkGetMichiNo(&objw->rtw);
                    mcn = GetMichinori(&objw->rtw);
                } else {
                    rootno = objw->reg6;
                    mcn = GetMichinori(&((ZAKO_ROUTE_WORK *)zakow)->rtw);
                }
                if (rootno != -1 && bake->ba_herootno == rootno && abs(mcn - (bake->ba_heroot << 12)) <= 0x18000) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            }
            case 5:
                if (OkgetSwitchFlag2(bake->ba_herootno)) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 6:
                if (OkgetKeyFlag(bake->ba_herootno)) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 7:
                if (bake->ba_herootno == OkGetKlorno() && bake->ba_heroot * 4096 < OkGetKlomcn() &&
                    OkGetKlomcn() < bake->ba_myroot * 4096) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 8:
                SETVECTOR(pos, bake->pad1, bake->pad2, bake->pad3, 1.0f);
                if (OkKloDistCheckY(pos, bake->ba_heroot) != -1 && OkKloDistCheckXZ(pos, bake->ba_herootno) != -1) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            case 9: {
                if (objw->stat1 != 0x80B)
                    mcn = GetMichinori(&objw->rtw);
                else
                    mcn = GetMichinori(&((ZAKO_ROUTE_WORK *)zakow)->rtw);
                if (abs(OkGetKlomcn() - mcn) <= (bake->ba_heroot << 12)) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
            }
            case 10: {
                s32 kmcn = OkGetKlomcn();
                s32 mcn = GetMichinori(&objw->rtw);
                s32 len = bake->ba_herootno;
                s32 best = 0x7FFFFFFF;
                s32 offset;
                s32 d;
                s32 dist;

                rtw = hero->rtw;

                if (MichiBunki1(&rtw, hero->posi, GetMichiAdrs(8)) != -1) {
                    kmcn = GetMichinori(&rtw);
                    rtw = objw->rtw;
                    MichiBunki1(&rtw, objw->posi, GetMichiAdrs(8));
                    mcn = GetMichinori(&rtw);
                    d = mcn - kmcn;
                    dist = abs(d);
                    if (dist < best) {
                        best = dist;
                        offset = d;
                    }
                    d = mcn + len - kmcn;
                    dist = abs(d);
                    if (dist < best) {
                        best = dist;
                        offset = d;
                    }
                    d = mcn - (kmcn + len);
                    dist = abs(d);
                    if (dist < best) {
                        best = dist;
                        offset = d;
                    }
                    if (best < (bake->ba_heroot << 12) && offset > 0) {
                        zakow->flag2 = flag2 = i;
                        brflag = 1;
                    }
                }
                break;
            }
            case 11: {
                s32 kmcn = OkGetKlomcn();
                s32 mcn = GetMichinori(&objw->rtw);
                s32 len = -bake->ba_herootno;
                s32 best = 0x80000000;
                s32 offset;
                s32 d;
                s32 dist;

                rtw2 = hero->rtw;

                if (MichiBunki1(&rtw2, hero->posi, GetMichiAdrs(8)) != -1) {
                    kmcn = GetMichinori(&rtw2);
                    rtw2 = objw->rtw;
                    MichiBunki1(&rtw2, objw->posi, GetMichiAdrs(8));
                    mcn = GetMichinori(&rtw2);
                    d = mcn - kmcn;
                    dist = abs(d);
                    if (dist > best) {
                        best = dist;
                        offset = d;
                    }
                    d = mcn + len - kmcn;
                    dist = abs(d);
                    if (dist > best) {
                        best = dist;
                        offset = d;
                    }
                    d = mcn - (kmcn + len);
                    dist = abs(d);
                    if (dist > best) {
                        best = dist;
                        offset = d;
                    }
                    if (best < (bake->ba_heroot << 12) && offset < 0) {
                        zakow->flag2 = flag2 = i;
                        brflag = 1;
                    }
                }
                break;
            }
            case 12:
                if (!OkgetSwitchFlag2(bake->ba_herootno)) {
                    zakow->flag2 = flag2 = i;
                    brflag = 1;
                }
                break;
        }
        if (brflag)
            break;
    }
    return flag2;
}

void OkPoseZako(OBJWORK *objw, s16 bakeid) {
    BAKE_PARA *bake;

    if (bakeid < 0 || objw->stat0 != 3)
        return;
    bake = &tekidata.bake[bakeid];
    if (bake->ba_stat == 0) {
        objw->bun0 = 0;
        OkFreeOBJWORK(objw);
        return;
    }
    objw->stat1 = bake->ba_stat;
    objw->option = bake->ba_option;
    objw->bun0 = 0;
    if (bake->ba_myrootno >= 0) {
        objw->reg6 = bake->ba_myrootno;
        objw->reg7 = bake->ba_myroot << 12;
    } else if (bake->ba_myrootno == -2) {
        objw->reg6 = GetMichiNo(objw->rtw.rtp);
        objw->reg7 = GetMichinori(&objw->rtw);
    }
}

void OkPoseZako1(OBJWORK *objw, s16 bakeid) {
    ZAKO_COMMON *zakow;
    BAKE_PARA *bake;

    if (bakeid < 0 || objw->stat0 != 3)
        return;
    zakow = objw->work;
    bake = &tekidata.bake[bakeid];
    if (bake->ba_stat == 0) {
        objw->stat0 = 0;
        return;
    }
    objw->option = bake->ba_option;
    if (bake->ba_myrootno >= 0) {
        objw->reg6 = bake->ba_myrootno;
        objw->reg7 = bake->ba_myroot << 12;
        objw->bun0 = 0;
        objw->stat1 = bake->ba_stat;
    } else {
        switch (bake->ba_myrootno) {
            case -2:
                if (zakow->gmp == NULL) {
                    switch (objw->stat1) {
                        default:
                            objw->reg6 = OkGetMichiNo(&objw->rtw);
                            objw->reg7 = GetMichinori(&objw->rtw);
                            break;
                        case 0x80B:
                            objw->reg6 = OkGetMichiNo(&((ZAKO_ROUTE_WORK *)zakow)->rtw);
                            objw->reg7 = GetMichinori(&((ZAKO_ROUTE_WORK *)zakow)->rtw);
                            break;
                        case 0x200E:
                            break;
                    }
                } else {
                    switch (objw->stat1) {
                        case 0x803:
                        case 0x804:
                            objw->posi[1] -= zakow->gmp->posi[1];
                            objw->reg6 = ((ZAKO_ROUTE_WORK *)zakow)->rtn;
                            objw->reg7 = ((ZAKO_ROUTE_WORK *)zakow)->mcn;
                            break;
                    }
                }
                objw->bun0 = 0;
                objw->stat1 = bake->ba_stat;
                break;
            case -3:
                if (objw->pad0 != -1)
                    objw->pad0 = bake->ba_myroot;
                break;
            case -1:
                objw->bun0 = 0;
                objw->stat1 = bake->ba_stat;
                break;
        }
    }
}

s32 OkLoopDiechk(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 flag = 1;

    if (start != -1) {
        s16 bakeid = OkZakoPoseCheck(start, nbake, objw, zakow);
        if (bakeid != -1) {
            BAKE_PARA *bake = &tekidata.bake[bakeid];
            if (!bake->ba_stat)
                flag = -1;
        }
    }
    if (OkKloDistCheckY(objw->posi, zakow->ydis) == -1 || OkKloDistCheckXZ(objw->posi, zakow->xzdis) == -1)
        flag = -1;
    if (flag == 1)
        return 1;
    freemem(objw->work);
    if (objw->prim != NULL)
        freemem(objw->prim);
    if (objw->htblid & 0xFFFF0000)
        objw->stat0 = 0;
    if (OkOutFlagClean(objw->htblid))
        objw->stat0 = 0;
    return -1;
}

s64 OkZakoWalk(OBJWORK *objw, WALK_COMMON *walkpa) {
    sceVu0FVECTOR hitposi;
    sceVu0FVECTOR muki;
    sceVu0FVECTOR vec;
    f32 dis;
    ZAKO_COMMON *zakow = objw->work;
    s64 ret = -1;

    if (objw->spd[1] != 0.0f) {
        hitposi[0] = objw->posi[0];
        hitposi[1] = objw->posi[1] - 11.25f;
        hitposi[2] = objw->posi[2];
        muki[0] = objw->muki[0];
        muki[1] = 0.0f;
        muki[2] = objw->muki[2];
        sceVu0Normalize(vec, muki);
        dis = RayCrsJudgzN(hitposi, vec);
        if (dis >= 0.0f && dis <= 20.0f) {
            zakow->flag |= 1;
            ret = 1;
        }
    }
    return ret;
}

void OkReflectWall(OBJWORK *objw, ZAKO_ROUTE_WORK *zakow) {
    zakow->wspd = -zakow->wspd;
}

void OkInitBalloon(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    OkSeLoopClr(zakow->seno, 4);
    OkResetMotStat(zakow);
    objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
    switch (klo->bun1) {
        case 2:
        case 3:
            objw->stat0 = 2;
            objw->stat1 = 1;
            break;
        default:
            objw->stat0 = 2;
            objw->stat1 = 0;
            break;
    }
    switch (zakow->tekipic) {
        case 1:
            abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 13);
            abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 17);
            break;
        case 56:
            if (objw->reg5) {
                EraseBernyFire((OBJWORK *)objw->reg5);
                objw->reg5 = 0;
            }
            break;
    }
    objw->bun0 = 0;
    zakow->flag = 0;
    objw->hitram = 0;
    if (zakow->tekipic != 52)
        klw->mochifuku = objw;
}

void OkInitBalloon2(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    OkResetMotStat(zakow);
    objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
    if (zakow->tekipic % 100 < 101) {
        switch (klo->bun1) {
            case 2:
            case 3:
                objw->stat0 = 2;
                objw->stat1 = 1;
                break;
            default:
                objw->stat0 = 2;
                objw->stat1 = 0;
                break;
        }
        if (zakow->tekipic == 1) {
            abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 13);
            abDetachPoolA_Sfxobj(((tOBJECT2 *)objw->_hOp)->pSfx, 17);
        }
    }
    objw->bun0 = 0;
    zakow->flag = 0;
    objw->hitram = 0;
    klw->mochifuku = objw;
}

OBJWORK *func_001E1210(OBJWORK *objw, s32 tekipic) {
    OBJWORK *klo = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;
    ZAKO_COMMON *zakow;

    if (objw == NULL)
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw != NULL) {
        InitObjWork(objw);
        objw->stat0 = 3;
        objw->stat1 = 0x800;
        objw->work = getmem(0xC0);
        objw->prim = getmem(0x100);
        COPYVECTOR(objw->posi, klo->posi);
        zakow = objw->work;
        objw->option = 0xFF;
        objw->htblid = 0xFF;
        zakow->tekipic = tekipic;
        zakow->mp0 = NULL;
        zakow->mp1 = NULL;
        zakow->gmp = NULL;
        zakow->flag = 0;
        zakow->motno = 0;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        kazd->hitram = 1;
        if (LastBalloonPic != -1)
            kazd->hitram = 8;
        OkInitBalloon(objw);
    }
    return objw;
}

void OkInitBalloonMT(OBJWORK *objw) {
    ZAKO_WORK4 *zakow = objw->work;
    OBJWORK *klo = OkGetKloPtr();

    OkResetMotStat((ZAKO_COMMON *)zakow);
    objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
    if (zakow->tekipic % 100 < 101) {
        switch (klo->bun1) {
            case 2:
            case 3:
                objw->stat0 = 2;
                objw->stat1 = 1;
                break;
            default:
                objw->stat0 = 2;
                objw->stat1 = 0;
                break;
        }
    }
    objw->bun0 = 0;
    zakow->flag = 0;
    objw->hitram = 0;
    zakow->pad0 = 0;
    zakow->bnd[0] = NULL;
    zakow->bnd[1] = NULL;
    zakow->bnd[2] = NULL;
    zakow->bnd[3] = NULL;
    zakow->idx[0] = -1;
    zakow->idx[1] = -1;
    zakow->idx[2] = -1;
    zakow->idx[3] = -1;
    objw->freg0 = 0.0f;
    objw->prty = 16;
    objw->option = -1;
    zakow->bomtimer = objw->reg3;
    objw->reg1 = 0;
    objw->reg2 = 0;
    objw->reg5 = 0;
    zakow->timer = 0;
    zakow->count = 0;
    objw->reg6 = 0;
    zakow->nageint = 60;
    zakow->nagespd = 8.0f;
    objw->freg7 = 0.0f;
    objw->bun0 = 1;
}

void OkSetBalloonMT(s32 tekipic) {
    OBJWORK *klo = OkGetKloPtr();
    OBJWORK *kazd = GameGbl.kazd;
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    ZAKO_WORK4 *zakow;

    if (objw != NULL) {
        InitObjWork(objw);
        objw->stat0 = 3;
        objw->stat1 = 0x800;
        objw->work = getmem(0xC0);
        objw->prim = getmem(0x100);
        COPYVECTOR(objw->posi, klo->posi);
        zakow = objw->work;
        objw->option = 0xFF;
        objw->htblid = 0xFF;
        zakow->tekipic = tekipic;
        zakow->mp0 = NULL;
        zakow->gmp = NULL;
        zakow->motno = 0;
        zakow->flag = 0;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        kazd->hitram = 1;
        OkInitBalloonMT(objw);
    }
}

void func_001E15A0(OBJWORK *objw) {
    objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
    objw->stat0 = 2;
    objw->stat1 = 0;
    objw->bun0 = 0;
    objw->hitram = 1;
}

void func_001E15D0(OBJWORK *objw) {
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
    ZAKO_WORK *zakow = objw->work;

    zakow->prt = SetHotaruLight(sfx, nkGetKloPSFXOBJ());
    SetHotaruLightMode(zakow->prt, 0);
}
