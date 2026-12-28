#include "okanoyo/okio.h"
#include "harada/hr_mapdr.h"
#include "nakano/k_math.h"
#include "nakano/route.h"

typedef struct { // 0x50
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 type;
    s16 scale;
    f32 rotx0;
    f32 rotx1;
    f32 rotz0;
    f32 rotz1;
    f32 ypos0;
    f32 ypos1;
    s16 target0;
    s16 target1;
    s16 wait;
    s16 gaccnt;
    s16 id;
    s16 swid;
    s16 spd;
    s16 pad;
    sceVu0FVECTOR rot;
} GIMM_BASE10;

// Retail indexes the platform table at tekidata + 0x78 in 0x50-byte steps.
typedef struct {
    u8 unk00[0x78];
    GIMM_BASE10 *gimm_base10;
    u8 unk7C[0x64];
} TEKI_DATA;

typedef struct {
    VPOINFO vpo;
    sceVu0FMATRIX hpo_mat;
    sceVu0FVECTOR scale;
    s32 tblidx;
    s32 time;
    u32 *hpo;
    ROUTE *rtp;
    s32 type;
    f32 ph_dist;
    s32 pad0;
    s32 pad1;
} GIMWORK;

// Retail's moving platform work extends past the demo's GIMM_COMMON.
typedef struct {
    u8 unk00[4];
    u16 ztimer;
    u8 unk06[4];
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    u8 unk10[8];
    s32 motno;
    u8 unk1C[0x2C];
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    s32 id;
    u8 unk84[8];
    s32 gtype;
    u8 unk90[0x10];
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR tmp1;
    f32 tr_x0;
    f32 tr_x1;
    f32 tr_z0;
    f32 tr_z1;
    s32 wspd;
    s32 zmcnbak;
    s32 zmichinori;
} BASE10_WORK;

extern TEKI_DATA tekidata;
// OkFrtMove passes the entire 64-bit distance from __fixsfdi in t0.
extern s32 OkRouteMove2();
extern f32 OkfMoveSetPos(s32 mcn0, s32 mcn1, s32 now);
extern f32 OkfGetDis(f32 xdis, f32 ydis);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern s32 gmRotMoveRtCnt(sceVu0FVECTOR ang, sceVu0FVECTOR dang, sceVu0FVECTOR pos);
extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern s32 OkgetSwitchFlag2(s32 id);
extern void SetKabeMode(OBJWORK *objw, s32 mode);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeCheck(OBJWORK *objw, s32 se_no);
extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern void OkGimPolyScale(OBJWORK *objw, sceVu0FVECTOR scale, s32 tekipic);

extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern s32 OkLoopDiechk(s8 start, s8 nbake, OBJWORK *objw, BASE10_WORK *zakow);
extern void OkgimInit(OBJWORK *objw, s32 tekipic);
extern void OkGimInitX(OBJWORK *objw, s32 tekipic);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralTG(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkDrawHrVpo(OBJWORK *objw);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern OBJWORK *SetKabe(sceVu0FMATRIX mat);
extern void EraseKabe(OBJWORK *objw);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern void OkHitKloFlick(OBJWORK *objw, HITTBL2 *hit);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *hit);
extern void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 tekipic, s32 spd);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE10_WORK *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

f32 OkFrtMove(OBJWORK *objw, BASE10_WORK *zakow, f32 pos, f32 spd) {
    f32 t0 = objw->reg0 * 4096.0f;
    f32 t1 = objw->reg5 * 4096.0f;
    s64 mcn;
    s64 mcnbak;

    pos += spd;
    mcn = t1 * pos + t0 * (1.0f - pos);
    mcnbak = zakow->zmichinori;
    zakow->zmichinori = mcn;
    if (objw->freg2 < 1.0f) {
        zakow->zmichinori = zakow->zmcnbak * (1.0f - objw->freg2) + zakow->zmichinori * objw->freg2;
    }
    if (GameGbl.kloLife[0] != 0) {
        // The retail jump table collapses these cases to a single destination.
        switch (zakow->tekipic) {
            case 2160:
            case 2180:
            case 2183:
            case 2187:
            case 2199:
                objw->reg3 = zakow->zmichinori - mcnbak + objw->pad1;
                break;
            default:
                objw->reg3 = zakow->zmichinori - mcnbak + objw->pad1;
                break;
        }
    }
    OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, mcn, 0, 0);
    return pos;
}

f32 OkfMoveInit(OBJWORK *objw, s32 mcn0, s32 mcn1, s32 now, f32 ypos0, f32 ypos1, s32 spd) {
    f32 xdis;
    f32 ydis;
    f32 dis;

    if (mcn0 == mcn1) {
        objw->freg1 = OkfMoveSetPos(ypos0, ypos1, objw->posi[1]);
    } else {
        objw->freg1 = OkfMoveSetPos(mcn0, mcn1, now);
    }
    xdis = (f32)mcn1 - (f32)mcn0;
    ydis = ypos1 - ypos0;
    dis = OkfGetDis(xdis, ydis);
    objw->freg6 = spd / 4096.0f / dis;
    return fabs(objw->freg6);
}

f32 OkGetMcnRadItp(s32 mcn0, s32 mcn1, s32 now, f32 rad0, f32 rad1) {
    f32 itp = (f32)(now - mcn0) / (mcn1 - mcn0);
    f32 ang = (1.0f - itp) * rad0 + itp * rad1;

    NORMRAD(ang);
    return ang;
}

void OkGimDel(OBJWORK *objw) {
    if (objw->gimmick != NULL) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
    }
}

void GimDraw(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

void GimDrawBS10(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

void func_001C3288(OBJWORK *objw, sceVu0FVECTOR ang) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;
    BASE10_WORK *zakow = objw->work;
    OBJWORK *klo;
    OBJWORK *zak;
    ZAKO_COMMON *zkw;
    s32 i;

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, objw->ang[2]);
    sceVu0RotMatrixX(gmw->hpo_mat, gmw->hpo_mat, objw->ang[0]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->ang[1]);
    objw->posi[3] = 1.0f;
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);

    if ((klo = OkGetGimRideKlo(objw)) != NULL) {
        HERO_WORK *klw = klo->work;
        sceVu0FVECTOR lpos;

        SETVECTOR(lpos, klo->posi[0] - objw->posi[0], klo->posi[1] - objw->posi[1], klo->posi[2] - objw->posi[2], 1.0f);
        klw->gimspd = objw->reg3 + gmRotMoveRtCnt(objw->ang, ang, lpos);
        if (zakow->gtype & 4) {
            objw->reg2 = 1;
        }
        if (zakow->gtype & 8) {
            objw->reg2 = 2;
        }
        objw->freg3 = objw->spd[1];
    }

    i = 0;
    while ((zak = OkGetOBJWORKS(3, i, &i)) != NULL) {
        sceVu0FVECTOR lpos;

        if (zak->bun0 == 0) {
            continue;
        }
        zkw = zak->work;
        if (zkw != NULL && (zkw->look & 0x30) && zkw->movebox == objw) {
            SETVECTOR(lpos, zak->posi[0] - objw->posi[0], zak->posi[1] - objw->posi[1], zak->posi[2] - objw->posi[2], 1.0f);
            zkw->gimspd = objw->reg3 + gmRotMoveRtCnt(objw->ang, ang, lpos);
            zak->posi[1] += objw->spd[1];
        }
    }
}

void func_001C34B0(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR rot, sceVu0FVECTOR ang) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;
    BASE10_WORK *zakow = objw->work;
    OBJWORK *klo;
    OBJWORK *zak;
    ZAKO_COMMON *zkw;
    s32 i;

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, rot[2]);
    sceVu0RotMatrixX(gmw->hpo_mat, gmw->hpo_mat, rot[0]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, rot[1]);
    pos[3] = 1.0f;
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, pos);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);

    if ((klo = OkGetGimRideKlo(objw)) != NULL) {
        HERO_WORK *klw = klo->work;
        sceVu0FVECTOR lpos;

        SETVECTOR(lpos, klo->posi[0] - pos[0], klo->posi[1] - pos[1], klo->posi[2] - pos[2], 1.0f);
        klw->gimspd = objw->reg3 + gmRotMoveRtCnt(rot, ang, lpos);
        if (zakow->gtype & 4) {
            objw->reg2 = 1;
        }
        if (zakow->gtype & 8) {
            objw->reg2 = 2;
        }
        objw->freg3 = objw->spd[1];
    }

    i = 0;
    while ((zak = OkGetOBJWORKS(3, i, &i)) != NULL) {
        sceVu0FVECTOR lpos;

        if (zak->bun0 == 0) {
            continue;
        }
        zkw = zak->work;
        if (zkw != NULL && (zkw->look & 0x30) && zkw->movebox == objw) {
            SETVECTOR(lpos, zak->posi[0] - pos[0], zak->posi[1] - pos[1], zak->posi[2] - pos[2], 1.0f);
            zkw->gimspd = objw->reg3 + gmRotMoveRtCnt(rot, ang, lpos);
            zak->posi[1] += objw->spd[1];
        }
    }
}

void func_001C36F0(OBJWORK *objw, BASE10_WORK *zakow) {
}

void func_001C36F8(OBJWORK *objw, BASE10_WORK *zakow) {
    s32 hit = 0;
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];
    s32 changed = 0;

    if (zakow->gtype & 0x20) {
        s32 sw = OkgetSwitchFlag2(gimv->swid);

        if (sw != objw->bun1) {
            objw->bun1 = sw;
            if (objw->stat == 1) {
                objw->bun0 = 8;
                SetKabeMode((OBJWORK *)objw->pers, 0);
            } else {
                objw->bun0 = 9;
                SetKabeMode((OBJWORK *)objw->pers, 1);
            }
            zakow->ztimer = 0;
            objw->stat ^= 1;
        }
    }
    if (zakow->gtype & 0x40) {
        s32 sw = OkgetSwitchFlag2(gimv->swid);

        if (sw != objw->bun1) {
            objw->bun1 = sw;
            objw->stat ^= 1;
            objw->freg6 *= -1.0f;
            changed = 1;
        }
    }
    if (objw->freg6 < 0.0f && objw->reg0 != -1 && objw->freg1 < 0.0f + objw->freg4) {
        hit = 1;
    } else if (objw->freg6 > 0.0f && objw->reg5 != -1 && objw->freg1 > 1.0f - objw->freg4) {
        hit = 1;
    }
    if (hit) {
        objw->bun0 = 4;
        zakow->ztimer = -1;
        OkSeOffReq(objw, 34);
        if (!changed) {
            OkSeOnReq(objw, 35);
        }
    }
    objw->freg1 = OkFrtMove(objw, zakow, objw->freg1, objw->freg6);
}

void func_001C38E8(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];
    s32 wait = gimv->wait;

    objw->freg1 = OkFrtMove(objw, zakow, objw->freg1, 0.0f);
    if (zakow->gtype & 0x40) {
        objw->bun0 = 1;
        objw->freg2 = 1.0f;
        objw->freg6 *= -1.0f;
        zakow->ztimer = -1;
    } else {
        if (zakow->ztimer <= wait) {
            return;
        }
        objw->bun0 = 5;
        zakow->ztimer = -1;
        objw->freg6 *= -1.0f;
        OkSeOnReq(objw, 33);
        if (zakow->gtype & 0x40) {
            if (OkSeCheck(objw, 34) != 1) {
                OkSeOnReq(objw, 34);
            }
        } else {
            OkSeOnReq(objw, 34);
        }
    }
}

void func_001C39F8(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];

    if (zakow->gtype & 0x42) {
        if ((zakow->gtype & 2) && OkGetGimRideKlo(objw) != NULL) {
            objw->bun0 = 6;
            zakow->ztimer = -1;
        }
        if (zakow->gtype & 0x40) {
            s32 sw;

            if (OkSeCheck(objw, 34) == 1) {
                if (OkSeCheck(objw, 33) != 1) {
                    OkSeOnReq(objw, 35);
                }
                OkSeOffReq(objw, 34);
            }
            sw = OkgetSwitchFlag2(gimv->swid);
            if (sw != objw->bun1) {
                objw->bun1 = sw;
                objw->stat ^= 1;
                objw->bun0 = 6;
                zakow->ztimer = -1;
            }
        }
    } else if (gimv->zgene.herootno < 0 || OkKLSwitchCheck(gimv->zgene.herootno, gimv->zgene.heroot)) {
        objw->bun0 = 6;
        zakow->ztimer = -1;
    }
}

void func_001C3B28(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];
    s32 accnt = gimv->gaccnt;
    f32 rate = cosf(M_PI_2f * zakow->ztimer / accnt);

    if (zakow->gtype & 0x40) {
        s32 sw = OkgetSwitchFlag2(gimv->swid);

        if (sw != objw->bun1) {
            objw->bun1 = sw;
            objw->stat ^= 1;
            objw->freg6 *= -1.0f;
            objw->bun0 = 5;
            zakow->ztimer = accnt - zakow->ztimer;
            OkSeOnReq(objw, 33);
            if (OkSeCheck(objw, 34) != 1) {
                OkSeOnReq(objw, 34);
            }
            return;
        }
    }
    objw->freg1 = OkFrtMove(objw, zakow, objw->freg1, objw->freg6 * rate);
    if (zakow->ztimer == accnt) {
        objw->bun0 = 3;
        zakow->ztimer = -1;
    }
}

void func_001C3C88(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];
    s32 accnt = gimv->gaccnt;
    f32 rate = sinf(M_PI_2f * zakow->ztimer / accnt);

    if (zakow->gtype & 0x40) {
        s32 sw = OkgetSwitchFlag2(gimv->swid);

        if (sw != objw->bun1) {
            objw->bun1 = sw;
            objw->stat ^= 1;
            objw->freg6 *= -1.0f;
            objw->bun0 = 4;
            zakow->ztimer = accnt - zakow->ztimer;
            OkSeOnReq(objw, 35);
            return;
        }
    }
    objw->freg1 = OkFrtMove(objw, zakow, objw->freg1, objw->freg6 * rate);
    if (zakow->ztimer == accnt) {
        objw->bun0 = 2;
        zakow->ztimer = -1;
    }
}

void func_001C3DD0(OBJWORK *objw, BASE10_WORK *zakow) {
    objw->posi[1] += cosf(zakow->ztimer * M_PIf * 20.0f / 30.0f) * (30 - zakow->ztimer) * 4.0f / 30.0f;
    if (zakow->ztimer == 30) {
        objw->bun0 = 5;
        zakow->ztimer = -1;
        OkSeOnReq(objw, 33);
        if (zakow->gtype & 0x40) {
            if (OkSeCheck(objw, 34) != 1) {
                OkSeOnReq(objw, 34);
            }
        } else {
            OkSeOnReq(objw, 34);
        }
    }
}

void func_001C3EF8(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;
    sceVu0FVECTOR scale;

    objw->muki[0] += (1.0f - objw->muki[0]) / 2.0f;
    if (zakow->ztimer > 30) {
        zakow->ztimer = 0;
        objw->muki[0] = 1.0f;
        objw->bun0 = 2;
    } else {
        zakow->ztimer++;
    }
    OkGimPolyScale(objw, scale, zakow->tekipic);
    gmw->scale[0] = scale[0] * objw->muki[0];
    gmw->scale[1] = scale[1] * objw->muki[0];
    gmw->scale[2] = scale[2] * objw->muki[0];
}

void func_001C3FB8(OBJWORK *objw, BASE10_WORK *zakow) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;
    sceVu0FVECTOR scale;

    objw->muki[0] += (0.0f - objw->muki[0]) / 2.0f;
    if (zakow->ztimer > 30) {
        zakow->ztimer = 0;
        objw->muki[0] = 0.0f;
        objw->bun0 = 2;
    } else {
        zakow->ztimer++;
    }
    OkGimPolyScale(objw, scale, zakow->tekipic);
    gmw->scale[0] = scale[0] * objw->muki[0];
    gmw->scale[1] = scale[1] * objw->muki[0];
    gmw->scale[2] = scale[2] * objw->muki[0];
}

void func_001C4078(OBJWORK *objw, BASE10_WORK *zakow) {
    zakow->ztimer = 0;
}

void func_001C4080(OBJWORK *objw) {
    static void (*tbl[])(OBJWORK *, BASE10_WORK *) = {
        NULL, func_001C39F8, func_001C36F8, func_001C38E8, func_001C3B28,
        func_001C3C88, func_001C3DD0, func_001C4078, func_001C3EF8, func_001C3FB8
    };
    GIMM_BASE10 *gimv = &tekidata.gimm_base10[objw->option];
    BASE10_WORK *zakow = objw->work;
    sceVu0FVECTOR ang;
    s32 i;
    f32 abspd;
    sceVu0FVECTOR pos;
    s32 mcnbak;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR spd;

    if (objw->bun0 == 0) {
        f32 dir;

        zakow->zmichinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        if (OkLoopDiechk(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow) != 1) {
            return;
        }
        zakow->flag2 = -1;
        zakow->gtype = gimv->type;
        objw->reg0 = gimv->target0;
        objw->reg5 = gimv->target1;
        dir = 1.0f;
        objw->muki[0] = 1.0f;
        if (zakow->tekipic == 0) {
            zakow->tekipic = 562;
            zakow->gtype = 8;
            gimv->type = 8;
        }
        if (zakow->gtype & 0x60) {
            objw->bun1 = OkgetSwitchFlag2(gimv->swid);
            if (zakow->gtype & 1) {
                objw->stat = 1;
            } else {
                objw->stat = 0;
            }
            if (zakow->gtype & 0x40) {
                if (!objw->stat) {
                    objw->posi[1] = gimv->ypos0;
                    dir = 1.0f;
                } else {
                    objw->posi[1] = gimv->ypos1;
                    dir = -1.0f;
                }
            }
            if (zakow->gtype & 0x20) {
                if (!objw->stat) {
                    objw->muki[0] = 1.0f;
                } else {
                    objw->muki[0] = 0.0f;
                }
            }
        }
        abspd = OkfMoveInit(objw, objw->reg0, objw->reg5, zakow->zmichinori >> 12, (s32)gimv->ypos0, (s32)gimv->ypos1, gimv->walkspd);
        objw->freg6 *= dir;
        objw->spd[1] = 0.0f;
        objw->prty = 129;
        objw->freg4 = 0.0f;
        for (i = 0; i < gimv->gaccnt; i++) {
            objw->freg4 += sinf(M_PI_2f * i / gimv->gaccnt) * abspd;
        }
        zakow->tr_x0 = gimv->rotx0 / 360.0f * 2.0f * M_PIf;
        zakow->tr_x1 = gimv->rotx1 / 360.0f * 2.0f * M_PIf;
        zakow->tr_z0 = gimv->rotz0 / 360.0f * 2.0f * M_PIf;
        zakow->tr_z1 = gimv->rotz1 / 360.0f * 2.0f * M_PIf;
        if (objw->draw == NULL) {
            if (zakow->gtype & 0x10) {
                gimv->scale = gimv->scale / 10.0f * 8.0f;
            } else if (zakow->gtype & 8) {
                gimv->scale = gimv->scale / 10.0f * 4.0f;
            }
            switch (zakow->tekipic) {
                case 90:
                    OkgimInit(objw, zakow->tekipic);
                    ZMOTSET(zakow, 240);
                    break;
                case 562:
                case 563:
                case 2144:
                case 2145:
                case 2146:
                case 2147:
                case 2150:
                case 2154:
                case 2160:
                case 2161:
                case 2168:
                case 2171:
                case 2172:
                case 2173:
                case 2174:
                case 2175:
                case 2180:
                case 2181:
                case 2182:
                case 2183:
                case 2187:
                case 2194:
                case 2198:
                case 2199:
                case 2208:
                case 2211:
                    OkGimInitX(objw, zakow->tekipic);
                    OkSetLight(objw, 0, 0, objw->reg6, objw->reg7, objw->posi[1], 1);
                    break;
                default:
                    if (zakow->gtype & 8) {
                        SETVECTOR(scale, 1.0f, 0.5f, gimv->scale / 4096.0f, 1.0f);
                    } else {
                        SETVECTOR(scale, 1.0f, 1.0f, gimv->scale / 4096.0f, 1.0f);
                    }
                    OkGimmInit(objw, 0, scale);
                    break;
            }

            // Retail dispatches to separate copies of the same rotation code.
            switch (zakow->tekipic) {
                case 2160:
                case 2180:
                case 2183:
                case 2187:
                case 2199:
                    GetMichiVec(&objw->rtw, spd);
                    objw->ang[1] = atan2(spd[0], spd[2]) + M_PIf;
                    NORMRAD(objw->ang[1]);
                    zakow->tmp[1] = atan2(spd[0], spd[2]) + M_PIf;
                    NORMRAD(zakow->tmp[1]);
                    break;
                default:
                    GetMichiVec(&objw->rtw, spd);
                    objw->ang[1] = atan2(spd[0], spd[2]) + M_PIf;
                    NORMRAD(objw->ang[1]);
                    zakow->tmp[1] = atan2(spd[0], spd[2]) + M_PIf;
                    NORMRAD(zakow->tmp[1]);
                    break;
            }
            zakow->tmp[0] = zakow->tr_x0;
            zakow->tmp[2] = zakow->tr_z0;
            if (zakow->tekipic != 0 && !(zakow->tekipic & 0x800)) {
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralTG, OkDrawGeneralMirT);
                ZMOTSET(zakow, 288);
                GetMichiVec(&objw->rtw, spd);
                objw->rot[1] = atan2(spd[0], spd[2]) + M_PI_2f;
            } else {
                OkVModelSet(objw, zakow->tekipic, OkDrawHrVpo, NULL);
            }
            objw->bun0 = 1;
            objw->freg2 = 1.0f;
        } else {
            zakow->zmcnbak = zakow->zmichinori;
            objw->freg5 = objw->posi[1];
            objw->freg2 = 0.0f;
            objw->bun0 = 2;
        }
        if (zakow->gtype & 0x20) {
            GIMWORK *gmw = (GIMWORK *)objw->gimmick;
            sceVu0FVECTOR scale;

            OkGimPolyScale(objw, scale, zakow->tekipic);
            gmw->scale[0] = scale[0] * objw->muki[0];
            gmw->scale[1] = scale[1] * objw->muki[0];
            gmw->scale[2] = scale[2] * objw->muki[0];
        }
        objw->reg2 = 0;
        objw->reg1 = 0;
        zakow->id = gimv->id;
        objw->reg4 = 0;
        SETVECTOR(zakow->tmp1, 0.0f, 0.0f, 0.0f, 1.0f);
        objw->freg0 = 0.0f;
        objw->freg7 = 1.0f;
        objw->pad1 = gimv->spd;
        if (zakow->gtype & 0x20) {
            sceVu0FMATRIX mat;

            sceVu0UnitMatrix(mat);
            sceVu0RotMatrixZ(mat, mat, objw->ang[2]);
            sceVu0RotMatrixX(mat, mat, objw->ang[0]);
            sceVu0RotMatrixY(mat, mat, objw->ang[1]);
            objw->posi[3] = 1.0f;
            sceVu0TransMatrix(mat, mat, objw->posi);
            // The wall object occupies the pers callback slot while this switch is active.
            objw->pers = (void (*)(OBJWORK *))SetKabe(mat);
            if (!objw->stat) {
                SetKabeMode((OBJWORK *)objw->pers, 0);
            } else {
                SetKabeMode((OBJWORK *)objw->pers, 1);
            }
        }
        if (zakow->gtype & 0x40) {
            GIMWORK *gmw = (GIMWORK *)objw->gimmick;

            gmw->type = 4;
        }
    }

    COPYVECTOR(pos, objw->posi);
    mcnbak = GetMichinori(&objw->rtw);
    objw->reg3 = 0;
    tbl[objw->bun0](objw, zakow);
    GetMichiVec(&objw->rtw, spd);
    ang[1] = OkAngDef(zakow->tmp[1], atan2(spd[0], spd[2]) + M_PIf) / 48.0f;
    ang[0] = OkAngDef(zakow->tmp[0], objw->freg1 * zakow->tr_x1 + (1.0f - objw->freg1) * zakow->tr_x0) / 32.0f;
    ang[2] = OkAngDef(zakow->tmp[2], objw->freg1 * zakow->tr_z1 + (1.0f - objw->freg1) * zakow->tr_z0) / 32.0f;
    zakow->tmp[0] += ang[0];
    zakow->tmp[1] += ang[1];
    zakow->tmp[2] += ang[2];
    NORMRAD(zakow->tmp[0]);
    NORMRAD(zakow->tmp[1]);
    NORMRAD(zakow->tmp[2]);
    zakow->tmp1[0] += M_TWOPIf * gimv->rot[0] / 360.0f;
    zakow->tmp1[1] += M_TWOPIf * gimv->rot[1] / 360.0f;
    zakow->tmp1[2] += M_TWOPIf * gimv->rot[2] / 360.0f;
    NORMRAD(zakow->tmp1[0]);
    NORMRAD(zakow->tmp1[1]);
    NORMRAD(zakow->tmp1[2]);
    objw->ang[0] = zakow->tmp[0] + zakow->tmp1[0];
    objw->ang[1] = zakow->tmp[1] + zakow->tmp1[1];
    objw->ang[2] = zakow->tmp[2] + zakow->tmp1[2];
    if (zakow->gmp != NULL) {
        objw->ang[1] += zakow->gmp->rot[1];
    }
    NORMRAD(objw->ang[0]);
    NORMRAD(objw->ang[1]);
    NORMRAD(objw->ang[2]);
    if (objw->reg2 == 1) {
        objw->reg1++;
        if (objw->reg1 >= 60) {
            objw->spd[1] += 0.25;
        }
        objw->posi[1] += objw->spd[1];
    } else {
        objw->spd[1] = objw->posi[1];
        objw->posi[1] = (1.0f - objw->freg1) * gimv->ypos0 + objw->freg1 * gimv->ypos1;
        if (objw->freg2 < 1.0f) {
            objw->posi[1] = (1.0f - objw->freg2) * objw->freg5 + objw->freg2 * objw->posi[1];
        }
        objw->spd[1] -= objw->posi[1];
        objw->spd[1] *= -1.0f;
    }
    if (objw->reg2 == 2) {
        GIMWORK *gmw = (GIMWORK *)objw->gimmick;
        s32 cnt;

        switch (objw->reg4) {
            case 0: {
                cnt = zakow->gtype & 0x10 ? 90 : 30;

                if (objw->reg1 < cnt - 6) {
                    ZMOTSET(zakow, 289);
                    objw->freg0 += 1.0f / (cnt - 18);
                } else if (objw->reg1 == cnt - 18) {
                    objw->freg0 = 0.0f;
                } else {
                    ZMOTSET(zakow, 290);
                    objw->freg0 += 1.0f / 6.0f;
                }
                if (objw->reg1 == cnt) {
                    OkSeOnReq(objw, 32);
                }
                if (objw->reg1 >= cnt) {
                    ZMOTSET(zakow, 291);
                    objw->freg0 = 0.0f;
                    objw->reg4 = 1;
                    objw->reg1 = 0;
                } else {
                    objw->reg1++;
                }
                break;
            }
            case 1: {
                sceVu0FVECTOR scale;

                objw->muki[0] += (0.0f - objw->muki[0]) / 2.0f;
                OkGimPolyScale(objw, scale, zakow->tekipic);
                gmw->scale[0] = scale[0] * objw->muki[0];
                gmw->scale[1] = scale[1] * objw->muki[0];
                gmw->scale[2] = scale[2] * objw->muki[0];
                objw->freg7 = objw->muki[0];
                if (objw->reg1 >= 30) {
                    objw->reg4 = 2;
                    objw->reg1 = 0;
                } else {
                    objw->reg1++;
                }
                break;
            }
            case 2: {
                cnt = zakow->gtype & 0x10 ? 90 : 30;

                if (objw->reg1 >= cnt) {
                    objw->reg4 = 3;
                    objw->reg1 = 0;
                } else {
                    objw->reg1++;
                }
                break;
            }
            case 3: {
                sceVu0FVECTOR scale;

                objw->muki[0] += (1.0f - objw->muki[0]) / 2.0f;
                OkGimPolyScale(objw, scale, zakow->tekipic);
                gmw->scale[0] = scale[0] * objw->muki[0];
                gmw->scale[1] = scale[1] * objw->muki[0];
                gmw->scale[2] = scale[2] * objw->muki[0];
                objw->freg7 = objw->muki[0];
                if (objw->reg1 >= 30) {
                    sceVu0FVECTOR scale;

                    ZMOTSET(zakow, 288);
                    objw->freg0 = 0.0f;
                    objw->reg4 = 0;
                    objw->reg1 = 0;
                    OkGimPolyScale(objw, scale, zakow->tekipic);
                    gmw->scale[0] = scale[0];
                    gmw->scale[1] = scale[1];
                    gmw->scale[2] = scale[2];
                    objw->reg2 = 0;
                    objw->freg7 = objw->muki[0];
                } else {
                    objw->reg1++;
                }
                break;
            }
        }
    }
    if (zakow->tekipic == 90) {
        HITTBL2 *hit = OkZakoDefHITTBL2(zakow->tekipic);

        OkHitKloFlick(objw, hit);
        OkBalloonHitCheck3(objw, hit);
    }
    if ((zakow->gtype & 8) || (zakow->gtype & 0x40)) {
        GetMichiVec(&objw->rtw, spd);
        objw->rot[1] = _atan2(spd[0], spd[2]) + M_PI_2f;
        NORMRAD(objw->rot[1]);
        objw->rot[3] = 1.0f;
    } else if (zakow->gtype & 0x20) {
        GetMichiVec(&objw->rtw, spd);
        objw->ang[1] = _atan2(spd[0], spd[2]) + M_PI_2f;
        NORMRAD(objw->ang[1]);
    }
    if (zakow->tekipic == 90) {
        if (objw->gimmick != NULL) {
            s32 mcn = GetMichinori(&objw->rtw);

            OkgimHit(objw, objw->posi, zakow->tekipic, mcn - mcnbak);
        }
    } else {
        func_001C3288(objw, ang);
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        if (zakow->gtype & 0x20) {
            EraseKabe((OBJWORK *)objw->pers);
            objw->pers = NULL;
        }
        OkKillObj(objw, OkGimDel);
        return;
    }
    if (objw->freg2 < 1.0f) {
        objw->freg2 += 0.01f;
    }
    OkZSe(objw, zakow->tekipic);
    if (!(zakow->tekipic & 0x800)) {
        OkZMot(objw, zakow->tekipic);
    }
    objw->spd[0] = objw->posi[0] - pos[0];
    objw->spd[2] = objw->posi[2] - pos[2];
    zakow->ztimer++;
}
