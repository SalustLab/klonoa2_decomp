#include "okanoyo/okzdraw.h"
#include "harada/hr_mapdr.h"
#include "okanoyo.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzminit.h"
#include "okanoyo/okzbios.h"
#include "nakano/k_math.h"
#include "nakano/light.h"
#include "nakano/route.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "take/motsys.h"
#include "take/object.h"

// Both lighting routines pass the shifted mcn as s64 in $t0 (0x001E1780 and 0x001E1A80).
extern s32 OkRoute2World2();
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern void *abSetAuraA(OBJWORK *objw, s32 type);
extern void abSetShadow2(sceVu0FVECTOR pos, sceVu0FVECTOR vy, SFXOBJ *sfx);
extern s32 OkGetVmodelIdx(s32 p_id);
extern s32 func_001DCAF8(s32 p_id);
extern void GimDrawBS10(OBJWORK *objw);

// type_override: void* -> tOBJECT2*
SFXOBJ* OkGetSfx(tOBJECT2 *ptr) {
    return ptr->pSfx;
}

// type_override: void* -> tOBJECT2*
SFXOBJ* OkGetMir(tOBJECT2 *ptr) {
    return ptr->pMir;
}

void OkGetLight(SFXOBJ *sfx, RT_WRK *rtw, sceVu0FVECTOR pos, ZLT_WORK *zltw, sceVu0FMATRIX *nlx, sceVu0FMATRIX *lcx, s32 flag) {
    sceVu0FMATRIX *nlx2;
    sceVu0FMATRIX *lcx2;
    sceVu0FMATRIX mx;
    s32 set = 0;

    if (!flag || zltw == NULL) {
        set |= rtw->rtp != NULL ? 0x100 : 0x400;
    } else {
        if (rtw->rtp != NULL) {
            set |= 0x100;
        }
        if (zltw->rno & 0xFF00) {
            set &= ~0x100;
            set |= 0x200;
        }
        if (zltw->l0 & 0xC0) {
            set |= 0x200;
        }
        if (zltw->type & 2) {
            set |= 0x800;
        }
        if (!(zltw->type & 1)) {
            set |= 0x2;
        }
        if (set == 0) {
            set |= 0x400;
        }
    }
    if (sfx == NULL) {
        set |= 0x1;
    }

    switch (set & 0xFF00) {
        case 0x200:
        {
            LgtWorkF lgtw;
            LgtWorkF lgtw0;
            LgtWorkF lgtw1;

            nkGetLgtWorkF(&lgtw0, zltw->l0 & 0x3F);
            nkGetLgtWorkF(&lgtw1, zltw->l1 & 0x3F);
            nkLightIp(&lgtw, &lgtw0, &lgtw1, zltw->lip / 4096.0f);
            nkCalcMatLgtWork(*nlx, *lcx, &lgtw, pos);
            set |= 0x800;
            break;
        }
        case 0x300:
        {
            RT_WRK rtw2;
            LgtWorkF lgtw;
            LgtWorkF lgtw0;
            LgtWorkF lgtw1;
            sceVu0FVECTOR tmp;
            s64 mcn = zltw->mcn << 12;

            tmp[1] = zltw->ypos;
            OkRoute2World2(NULL, &rtw2, tmp, zltw->rno, mcn, 1);
            nkGetRouteLgtWork(&lgtw1, &rtw2, tmp);
            nkGetLgtWorkF(&lgtw0, zltw->l0 & 0x3F);
            nkLightIp(&lgtw, &lgtw0, &lgtw1, zltw->lip / 4096.0f);
            nkCalcMatLgtWork(*nlx, *lcx, &lgtw, pos);
            set |= 0x800;
            break;
        }
        case 0x100:
        case 0x500:
            nkSetLight2(rtw, pos, &nlx2, &lcx2);
            set |= 0x800;
            set |= 0x10;
            break;
        case 0x800:
            break;
    }

    if (set & 0x2) {
        zltw->type |= 2;
        set |= 0x800;
    }

    switch (set & 0x811) {
        case 0x811:
            hrDrawVpoLt(*nlx2, *lcx2);
            break;
        case 0x801:
            hrDrawVpoLt(*nlx, *lcx);
            break;
        case 0x1:
            sceVu0UnitMatrix(*nlx);
            sceVu0UnitMatrix(*lcx);
            hrDrawVpoLt(*nlx, *lcx);
            break;
        case 0x810:
            SetObjNormalLight(sfx, nlx2);
            SetObjLightColor(sfx, lcx2);
            break;
        case 0x800:
            SetObjNormalLight(sfx, nlx);
            SetObjLightColor(sfx, lcx);
            break;
    }
}

void OkGetLight2(SFXOBJ *sfx, RT_WRK *rtw, sceVu0FVECTOR pos, ZLT_WORK *zltw, sceVu0FMATRIX *nlx, sceVu0FMATRIX *lcx, s32 flag, sceVu0FVECTOR rot) {
    sceVu0FMATRIX *nlx2;
    sceVu0FMATRIX *lcx2;
    sceVu0FMATRIX mx;
    s32 set = 0;

    if (!flag || zltw == NULL) {
        set |= rtw->rtp != NULL ? 0x100 : 0x400;
    } else {
        if (rtw->rtp != NULL) {
            set |= 0x100;
        }
        if (zltw->rno & 0xFF00) {
            set &= ~0x100;
            set |= 0x200;
        }
        if (zltw->l0 & 0xC0) {
            set |= 0x200;
        }
        if (zltw->type & 2) {
            set |= 0x800;
        }
        if (!(zltw->type & 1)) {
            set |= 0x2;
        }
        if (set == 0) {
            set |= 0x400;
        }
    }
    if (sfx == NULL) {
        set |= 0x1;
    }

    switch (set & 0xFF00) {
        case 0x200:
        {
            LgtWorkF lgtw;
            LgtWorkF lgtw0;
            LgtWorkF lgtw1;

            nkGetLgtWorkF(&lgtw0, zltw->l0 & 0x3F);
            nkGetLgtWorkF(&lgtw1, zltw->l1 & 0x3F);
            nkLightIp(&lgtw, &lgtw0, &lgtw1, zltw->lip / 4096.0f);
            nkCalcMatLgtWork2(*nlx, *lcx, &lgtw, pos);
            set |= 0x800;
            break;
        }
        case 0x300:
        {
            RT_WRK rtw2;
            LgtWorkF lgtw;
            LgtWorkF lgtw0;
            LgtWorkF lgtw1;
            sceVu0FVECTOR tmp;
            s64 mcn = zltw->mcn << 12;

            tmp[1] = zltw->ypos;
            OkRoute2World2(NULL, &rtw2, tmp, zltw->rno, mcn, 1);
            nkGetRouteLgtWork(&lgtw1, &rtw2, tmp);
            nkGetLgtWorkF(&lgtw0, zltw->l0 & 0x3F);
            nkLightIp(&lgtw, &lgtw0, &lgtw1, zltw->lip / 4096.0f);
            nkCalcMatLgtWork2(*nlx, *lcx, &lgtw, pos);
            set |= 0x800;
            break;
        }
        case 0x100:
        case 0x500:
            nkSetLight3(rtw, pos, &nlx2, &lcx2);
            set |= 0x800;
            set |= 0x10;
            break;
        case 0x800:
            break;
    }

    if (set & 0x2) {
        zltw->type |= 2;
        set |= 0x800;
    }

    switch (set & 0x811) {
        case 0x811:
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixZ(mx, mx, rot[0]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0MulMatrix(*nlx2, *nlx2, mx);
            hrDrawVpoLt(*nlx2, *lcx2);
            break;
        case 0x801:
            hrDrawVpoLt(*nlx, *lcx);
            break;
        case 0x1:
            sceVu0UnitMatrix(*nlx);
            sceVu0UnitMatrix(*lcx);
            hrDrawVpoLt(*nlx, *lcx);
            break;
        case 0x810:
            SetObjNormalLight(sfx, nlx2);
            SetObjLightColor(sfx, lcx2);
            break;
        case 0x800:
            SetObjNormalLight(sfx, nlx);
            SetObjLightColor(sfx, lcx);
            break;
    }
}

void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type) {
	ZSUB_WORK *zsub = objw->prim;
	ZAKO_COMMON *zakow = objw->work;

    zsub->zltw.l0 = lno0;
    zsub->zltw.l1 = lno1;
    zsub->zltw.lip = 0.0f;
    zsub->zltw.rno = rno;
    zsub->zltw.mcn = mcn;
    zsub->zltw.ypos = ypos;
    
    if (lno0 & 0x80) {
        zakow->flag |= 0x80;
    } else {
        zakow->flag &= ~0x80;
    }

    zsub->zltw.type = type;
}

void OkSetShadow(SFXOBJ *sfx, sceVu0FVECTOR pos, f32 rot, f32 yofs, f32 depth) {
	sceVu0FVECTOR tmp;
	sceVu0FVECTOR rad;

    tmp[0] = pos[0];
    tmp[1] = pos[1];
    tmp[2] = pos[2];
    tmp[3] = 1.0f;
    rad[0] = 0.0f;
    rad[1] = 1.0f;
    rad[2] = 0.0f;
    rad[3] = 1.0f;
    abSetShadow2(tmp, rad, sfx);
}

s32 OkGetModelLevel(sceVu0FVECTOR pos, s32 pic) {
	f32 dis = OkGetDistanceXYZ(GameGbl.cam.posi, pos);
    
    switch (pic) {
        case 65:
        case 70:
        case 71:
        case 87:
        case 88:
        case 228:
        case 291:
        case 297:
        case 545:
        case 546:
        case 547:
            dis = 0.0f;
            break;
        case 29:
        case 31:
        case 32:
        case 47:
            dis /= 3.0f;
            break;
        case 33:
            dis = 100.0f;
            break;
    }

    if (dis < 200.0f) {
        return 1;
    } else if (dis < 512.0f) {
        return 2;
    } else {
        return 4;
    }
}

void GetMichiRotXY4(sceVu0FVECTOR vec, sceVu0FVECTOR rot) {
    sceVu0FVECTOR vf;

    ee_square(vf, vec);
    rot[0] = -_atan2(vec[1], ee_sqrt_xz_f13(vf)) + M_PI_2f;
    NORMRAD(rot[0]);
    rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
    NORMRAD(rot[1]);
}

void GetMichiRotXY2(sceVu0FVECTOR vec, sceVu0FVECTOR rot) {
    sceVu0FVECTOR vf;

    ee_square(vf, vec);
    rot[0] = atan2(vec[1], ee_sqrt_xz_f12_noreorder(vf));
    NORMRAD(rot[0]);
    rot[1] = _atan2(vec[0], vec[2]);
    NORMRAD(rot[1]);
}

void GetMichiRotXY21(sceVu0FVECTOR vec, sceVu0FVECTOR rot) {
    sceVu0FVECTOR vf;

    vf[0] = vec[0] * vec[0];
    vf[2] = vec[2] * vec[2];
    rot[0] = atan2(vec[1], ee_sqrt_xz_f12_noreorder(vf));
    NORMRAD(rot[0]);
    NORMRAD(rot[0]);
    rot[1] = _atan2(vec[0], vec[2]);
    NORMRAD(rot[1]);
}

// tarns hehe
void OkSfxTarns(OBJWORK *objw, s32 num, sceVu0FVECTOR pos) {
	tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;
    GetObjMatrixTrans(tOp->pSfx, num, pos);
}

void OkGetSfxScale(tOBJECT2 *hOp, sceVu0FVECTOR *ret) {
    SFXOBJ *sfx = hOp->pSfx;

    ret[0][0] = sfx->ScaleVector[0];
    ret[1][0] = sfx->ScaleVector[1];
    ret[2][0] = sfx->ScaleVector[2];
}

void OkFreeLightSet(SFXOBJ *sfx, sceVu0FVECTOR pos) {
    sceVu0FMATRIX nlm;
	sceVu0FMATRIX lcm;

    nkSetLightNo(nlm, lcm, 0, pos);
    // Pointing to a stack var..?
    sfx->pNormalLight = &nlm;
    sfx->pLightColor = &lcm;
}

void OkScaleSet(OBJWORK *objw, sceVu0FVECTOR scale) {
    tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;
    SetObjScale(tOp->pSfx, scale);
}

void OkhObjScaleUp(tOBJECT2 *hOp, f32 target, f32 div) {
    SFXOBJ *sfx = hOp->pSfx;
    f32 org = sfx->ScaleVector[0];
    sceVu0FVECTOR f;

    org += (target - org) / div;;
    SETVECTOR(f, org, org, org, 0.0f);
    SetObjScale(sfx,  f);
}

void OkhObjScaleUpXZ(tOBJECT2 *hOp, f32 target, f32 div) {
    SFXOBJ *sfx = hOp->pSfx;
    sceVu0FVECTOR org;
    sceVu0FVECTOR f;

    COPYVECTOR(org, sfx->ScaleVector);
    org[0] += (target - org[0]) / div;
    org[1] -= (target - org[1]) / (div * 4.0f);
    SETVECTOR(f, org[0], org[1], org[0], 0.0f);
    SetObjScale(sfx,  f);
}

void OkhObjScaleYxz(tOBJECT2 *hOp, f32 muly, f32 mulxz) {
    SFXOBJ *sfx = hOp->pSfx;
    sceVu0FVECTOR org;

    COPYVECTOR(org, sfx->ScaleVector);
    org[1] *= muly;
    org[0] *= mulxz;
    org[2] *= mulxz;
    SetObjScale(sfx,  org);
}

void OkhObjScaleUp0(tOBJECT2 *hOp, f32 add) {
    SFXOBJ *sfx = hOp->pSfx;
    f32 org = sfx->ScaleVector[0];
    sceVu0FVECTOR f;

    org += add;
    SETVECTOR(f, org, org, org, 0.0f);
    SetObjScale(sfx, f);
}

void OkTObjScaleff(SFXOBJ *sfx, f32 rad, f32 mult) {
	sceVu0FVECTOR f;

    f[1] = rad + M_2PI_3f;
    f[2] = rad + M_4PI_3f;
    f[0] = rad + M_TWOPIf;
    NORMRAD(f[0]);
    NORMRAD(f[1]);
    NORMRAD(f[2]);
    f[1] = 1.0f + sinf(f[1]) * mult;
    f[0] = 1.0f + sinf(f[0]) * mult;
    f[2] = 1.0f + sinf(f[2]) * mult;
    f[3] = 0.0f;
    SetObjScale(sfx, f);
}

void OkTObjScaleffo(sceVu0FVECTOR out, f32 rad, f32 mult, f32 org) {
	sceVu0FVECTOR f;

    f[1] = rad + M_2PI_3f;
    f[2] = rad + M_4PI_3f;
    f[0] = rad + M_TWOPIf;
    NORMRAD(f[0]);
    NORMRAD(f[1]);
    NORMRAD(f[2]);
    out[1] = org + sinf(f[1]) * mult;
    out[0] = org + sinf(f[0]) * mult;
    out[2] = org + sinf(f[2]) * mult;
    out[3] = 0.0f;
}

void OkTObjScaleffXZ(SFXOBJ *sfx, f32 rad, f32 mult) {
	sceVu0FVECTOR f;

    f[2] = 1.0f + sinf(rad) * mult;
    f[0] = 1.0f + cosf(rad) * mult;
    f[1] = f[0];
    f[3] = 0.0f;
    SetObjScale(sfx, f);
}

void OkTObjScaleffXZ21(tOBJECT2 *tOp, f32 mult) {
    SFXOBJ *sfx = tOp->pSfx;
	sceVu0FVECTOR f;

    f[2] = mult;
    f[1] = 1.0f;
    f[0] = mult;
    f[3] = 0.0f;
    SetObjScale(sfx, f);
}

void OkTObjScaleffXZ2(SFXOBJ *sfx, f32 rad, f32 mult, f32 base, f32 itp) {
	sceVu0FVECTOR f;

    f[2] = (base + sinf(rad) * mult) * itp + base * (1.0f - itp);
    f[0] = (base + cosf(rad) * mult) * itp + base * (1.0f - itp);
    f[1] = f[0];
    f[3] = 0.0f;
    SetObjScale(sfx, f);
}

void OkTObjScaleTest(SFXOBJ *sfx, OBJWORK *objw) {
    SetObjScale(sfx, objw->ang);
}

// look closely at the names of the next 2 functions and tell me there's a god

void OkhobjScaleSet(OBJWORK *objw, f32 scale) {
	SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
	sceVu0FVECTOR f;

    SETVECTOR(f, scale, scale, scale, 0.0f);
    SetObjScale(sfx, f);
}

void OkhObjScaleSet(tOBJECT2 *hOp, f32 scale) {
	SFXOBJ *sfx = hOp->pSfx;
	sceVu0FVECTOR f;

    SETVECTOR(f, scale, scale, scale, 0.0f);
    SetObjScale(sfx, f);
}

void OkhobjScaleUp(OBJWORK *objw, f32 target, f32 div) {
    OkhObjScaleUp((tOBJECT2 *)objw->_hOp, target, div);
}

void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx;

    OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, p_id, Draw, Draw2);
    sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
    switch (zakow->tekipic) {
        case 38:
            SetSfxVariationClut(sfx, 2, 2, 1.0f);
            break;
        case 17:
        case 68:
            SetSfxVariationClut(sfx, 1, 1, 1.0f);
            break;
        case 56:
            break;
    }
}

void OkModelSetNT(OBJWORK *objw, s32 p_id, tOBJECT2 **hOp) {
    OkTObjModelSetGeneral(objw, hOp, p_id, NULL, NULL);
}

void OkModelSet2T(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2) {
    ZAKO_COMMON *zakow = objw->work;

    OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, p_id, Draw, Draw2);
    switch (zakow->tekipic) {
        case 30:
            if (zakow->mp0 == NULL) {
                zakow->mp1 = NULL;
            }
            OkModelSetNT(objw, 128, (tOBJECT2 **)&zakow->mp1);
            OkModelSetNT(objw, 129, (tOBJECT2 **)&zakow->mp0);
            break;
        case 22:
            OkModelSetNT(objw, 128, (tOBJECT2 **)&zakow->mp0);
            break;
        case 12:
        case 13:
            OkModelSetNT(objw, 254, (tOBJECT2 **)&zakow->mp0);
            break;
    }
}

extern f32 OkZakoDefScale(s16 tekipic);
void OkModelSetBigT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2) {
    SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

    OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, p_id, Draw, Draw2);
    OkTObjScaleSet((tOBJECT2 *)objw->_hOp, OkZakoDefScale(p_id));
    SetObjCondition(sfx, 2);
    SetAct(sfx, 1);
}

void OkModelSetBlnT(/* s4 20 */ OBJWORK *objw, /* s5 21 */ s32 p_id, /* s1 17 */ void *Draw, /* s2 18 */ void *Draw2) {
    ZAKO_WORK4 *zakow = objw->work;
    /* s3 19 */ SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
    /* -0x80(sp) */ sceVu0FVECTOR scale;

    OkResetMotStat(zakow);
    OkModelSetT(objw, p_id, Draw, Draw2);
    switch (zakow->tekipic) {
        default:
            objw->draw = OkZSubstDraw;
            break;
        case 19:
            scale[1] = OkBallonDefScale(p_id);
            scale[0] = scale[1];
            scale[2] = scale[1];
            OkTObjScaleSet2((tOBJECT2 *)objw->_hOp, scale);
            zakow->scale[0] = zakow->scale[1] = scale[1];
            SetAct(sfx, 1);
            SetObjCondition(sfx, 8);
            break;
        case 1:
        case 7:
        case 8:
        case 12:
        case 13:
        case 14:
        case 17:
        case 18:
        case 22:
        case 23:
        case 30:
        case 34:
        case 36:
        case 43:
        case 44:
        case 45:
        case 46:
        case 49:
        case 51:
        case 56:
        case 57:
            SetAct(sfx, 1);
            SetObjCondition(sfx, 8);
            OkTObjScaleSet((tOBJECT2 *)objw->_hOp, 1.0f);
            zakow->scale[0] = zakow->scale[1] = 1.0f;
            break;
        case 37:
            SetSfxVariationClut(sfx, 1, 1, 1.0f);
            SetAct(sfx, 1);
            SetObjCondition(sfx, 8);
            OkTObjScaleSet((tOBJECT2 *)objw->_hOp, 1.0f);
            zakow->scale[0] = zakow->scale[1] = 1.0f;
            break;
        case 38:
            SetSfxVariationClut(sfx, 3, 3, 1.0f);
            SetAct(sfx, 1);
            SetObjCondition(sfx, 8);
            OkTObjScaleSet((tOBJECT2 *)objw->_hOp, 1.0f);
            zakow->scale[0] = zakow->scale[1] = 1.0f;
            break;
        case 29:
            scale[1] = OkBallonDefScale(p_id) * 1.2f;
            scale[0] = scale[1];
            scale[2] = scale[1];
            OkTObjScaleSet2((tOBJECT2 *)objw->_hOp, scale);
            zakow->scale[0] = zakow->scale[1] = scale[1];
        case 47:
            scale[1] = OkBallonDefScale(p_id) * 1.2f;
            scale[0] = scale[1];
            scale[2] = scale[1];
            OkTObjScaleSet2((tOBJECT2 *)objw->_hOp, scale);
            zakow->scale[0] = zakow->scale[1] = scale[1];
            SetObjCondition(sfx, 8);
            break;
        case 11:
            OkTObjScaleSet((tOBJECT2 *)objw->_hOp, 1.0f);
            zakow->scale[0] = zakow->scale[1] = 1.0f;
            SetObjCondition(sfx, 8);
            SetAct(sfx, 2);
            break;
        case 40:
            OkTObjScaleSet((tOBJECT2 *)objw->_hOp, OkZakoDefScale(zakow->tekipic));
            zakow->scale[0] = zakow->scale[1] = OkZakoDefScale(zakow->tekipic);
            if (GameGbl.vision / 256 == 4) {
                SetAct(sfx, 9);
            } else {
                SetAct(sfx, 12);
            }
            break;
    }

    objw->freg4 = M_PI_2f;
}



void OkSetOutLineOff(OBJWORK *objw) {
    if (objw->_hOp != NULL) {
        SetObjOutlineOff(OkGetSfx((tOBJECT2 *)objw->_hOp));
    }
}

void OkDrawGeneralT(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;

    if (objw->_hOp != NULL) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
        s32 ret;
        sceVu0FVECTOR pos;
        sceVu0FVECTOR rad;

        SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
        SETVECTOR(rad, 0.0f, 1.0f * zakow->gspd, 0.0f, 1.0f);
        SetBaseMatrix(sfx, objw->rot, pos, 1);
        ret = SfxObjBallClipCheck(sfx);
        if (!ret) {
            SetObjCondition(sfx, OkGetModelLevel(pos, zakow->tekipic));
            OkGetLight(sfx, &objw->rtw, pos, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80);
        }
        SetObjPause(sfx, GameGbl.pause_flag);
        ModelDraw(sfx);
        if (!ret) {
            abSetShadow2(pos, rad, sfx);
        }
    }
}

void OkDrawGeneralFT(OBJWORK *objw) {
    ZAKO_WORK4 *zkw = objw->work;
    SFXOBJ *sfx;
    sceVu0FVECTOR rot;
    static sceVu0FMATRIX nlx;
    static sceVu0FMATRIX lcx;
    sceVu0FVECTOR pos;

    if (objw->_hOp == NULL) {
        return;
    }

    sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
    pos[0] = objw->posi[0];
    pos[1] = objw->posi[1];
    pos[2] = objw->posi[2];
    pos[3] = 1.0f;

    switch (zkw->tekipic) {
        default:
            if (!GameGbl.pause_flag) {
                objw->freg4 += M_PI_32f;
                NORMRAD(objw->freg4);
                OkTObjScaleff(sfx, objw->freg4, 0.07f);
                OkhObjScaleYxz((tOBJECT2 *)objw->_hOp, zkw->scale[1], zkw->scale[0]);
            }
            break;
        case 29:
        case 47:
            pos[1] -= 40.0f;
            break;
        case 11:
        case 18:
        case 19:
        case 36:
            break;
    }

    SETVECTOR(rot, 0.0f, objw->rot[1], objw->rot[2], 1.0f);
    SetBaseMatrix(sfx, rot, pos, 0);
    OkGetLight(sfx, &objw->rtw, pos, NULL, &nlx, &lcx, 0);
    SetObjPause(sfx, GameGbl.pause_flag);
    ModelDraw(sfx);
}

void OkDrawGeneralTG(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;

    if (objw->_hOp != NULL) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
        s32 ret;
        sceVu0FVECTOR pos;
        sceVu0FVECTOR rad;

        SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
        SETVECTOR(rad, 0.0f, 1.0f, 0.0f, 1.0f);
        SetBaseMatrix(sfx, objw->rot, pos, 1);
        ret = SfxObjBallClipCheck(sfx);
        if (!ret) {
            SetObjCondition(sfx, OkGetModelLevel(pos, zakow->tekipic));
            OkGetLight2(sfx, &objw->rtw, pos, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, objw->rot);
        }
        SetObjPause(sfx, GameGbl.pause_flag);
        ModelDraw(sfx);
        if (!ret) {
            abSetShadow2(pos, rad, sfx);
        }
    }
}

void OkDrawHrVpo(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vf;
    
    rot[1] = objw->ang[1] + M_PI_2f;
    NORMRAD(rot[1]);
    rot[0] = objw->ang[0];
    vf[1] = objw->ang[1];
    NORMRAD(vf[1]);
    vf[1] = M_PIf;
    vf[0] = objw->ang[0];
    OkGetLight2(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, rot);

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixZ(mx, mx, rot[0]);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);

    switch (zakow->tekipic) {
        case 2160:
        case 2161:
        case 2162:
        case 2163:
        case 2164:
        case 2165:
        case 2166:
        case 2167:
        case 2168:
        case 2169:
        case 2170:
            break;
        case 2171:
        case 2172:
        case 2173:
        case 2174:
        case 2175:
            sceVu0ScaleVectorXYZ(mx[0], mx[0], objw->muki[0]);
            sceVu0ScaleVectorXYZ(mx[1], mx[1], objw->muki[0]);
            sceVu0ScaleVectorXYZ(mx[2], mx[2], objw->muki[0]);
            break;
        case 2176:
        case 2177:
        case 2178:
        case 2179:
        case 2180:
        case 2181:
        case 2182:
        case 2183:
        case 2184:
        case 2185:
        case 2186:
        case 2187:
        case 2188:
        case 2189:
        case 2190:
        case 2191:
        case 2192:
        case 2193:
        case 2194:
        case 2195:
        case 2196:
        case 2197:
        case 2198:
        case 2199:
            break;
    }

    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag), 0);   
}

void OkDrawHrVpoX(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;
    sceVu0FVECTOR rot;
    
    rot[1] = objw->rot[1];
    NORMRAD(rot[1]);
    rot[0] = objw->rot[0];
    OkGetLight2(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, rot);

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixZ(mx, mx, rot[0]);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag), 0);   
}

void OkDrawHrVpo2(OBJWORK *objw) {
    GIMM_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vf;
    
    rot[1] = objw->ang[1] + M_PI_2f;
    NORMRAD(rot[1]);
    rot[0] = objw->ang[0];
    OkGetLight2(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, rot);

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixZ(mx, mx, rot[0]);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag), 0);   

    SETVECTOR(vf, 0.0f, -45.0f, 0.0f, 1.0f);
    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixX(mx, mx, objw->ang[0]);
    sceVu0RotMatrixY(mx, mx, objw->ang[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);
    sceVu0ApplyMatrix(vf, mx, vf);

    _atan2(vf[1] - zakow->tmp[1], OkGetDistanceXZ(zakow->tmp, vf));
    rot[1] = objw->ang[1] + M_PI_2f;
    NORMRAD(rot[1]);
    rot[0] = objw->ang[0] * 2.0f + M_PIf;
    NORMRAD(rot[0]);
    OkGetLight2(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, rot);

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixZ(mx, mx, rot[0]);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0ScaleVectorXYZ(mx[1], mx[1], (vf[1] - zakow->tmp[1]) / 350.0f);
    sceVu0TransMatrix(mx, mx, vf);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag + 1), 0); 
}

// OkDrawHrVpo in the demo names nlx, lcx and mx at sp+0, +0x40 and +0x80.
// Retail Vpo2 and Vpo3 put mx and rot at +0x80 and +0xC0, with the first
// saved register at +0xE0. Only Vpo2 uses the vector at +0xD0.
void OkDrawHrVpo3(OBJWORK *objw) {
    GIMM_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vf;

    rot[1] = objw->ang[1] + M_PI_2f;
    NORMRAD(rot[1]);
    rot[2] = objw->ang[3];
    NORMRAD(rot[2]);
    rot[1] = 0.0f;
    OkGetLight2(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80, rot);

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->bun1), 0);

    rot[1] = objw->ang[1] + M_PI_2f;
    NORMRAD(rot[1]);
    rot[2] = -objw->ang[3];
    NORMRAD(rot[2]);
    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixZ(mx, mx, rot[2]);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    sceVu0TransMatrix(mx, mx, objw->muki);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag), 0);
}

void OkDrawHrVpo0(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;

    OkGetLight(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80);
    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixY(mx, mx, objw->rot[1]);
    sceVu0TransMatrix(mx, mx, objw->posi);
    sceVu0ScaleVectorXYZ(mx[0], mx[0], objw->freg0);
    sceVu0ScaleVectorXYZ(mx[1], mx[1], objw->freg1);
    sceVu0ScaleVectorXYZ(mx[2], mx[2], objw->freg2);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->reg0), 0);
}

void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2) {
    objw->sflag = OkGetVmodelIdx(p_id);
    if (objw->sflag == -1) {
        objw->draw = GimDrawBS10;
        return;
    }
    if (Draw != NULL) {
        objw->draw = Draw;
    }
    if (Draw2 != NULL) {
        objw->drmir = Draw2;
    }
}

void OkModelSetV(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2) {
    if (Draw != NULL) {
        objw->draw = OkDrawHrVpo0;
    }
    if (Draw2 != NULL) {
        objw->drmir = Draw2;
    }
    if (objw->_hOp == NULL) {
        objw->_hOp = getmem(sizeof(tOBJECT2));
        if ((s32)objw->_hOp == -1) {
            objw->_hOp = NULL;
        }
        if (objw->_hOp != NULL) {
            ((tOBJECT2 *)objw->_hOp)->pSfx = NULL;
            ((tOBJECT2 *)objw->_hOp)->pMir = NULL;
            objw->reg0 = func_001DCAF8(p_id);
            objw->freg0 = 1.2f;
            objw->freg1 = 1.2f;
            objw->freg2 = 1.2f;
        }
    }
}

void GetMichiRotXYi(sceVu0FVECTOR vec, sceVu0FVECTOR rot) {
    f32 sa = vec[1];

    rot[0] = -_atan2(GetVectorLenXZ(vec), sa) + M_PI_2f;
    NORMRAD(rot[0]);
    rot[1] = _atan2(vec[0], vec[2]);
    NORMRAD(rot[1]);
}

// At 0x001E3DD8 and 0x001E40B0 only the W lane at sp+0x1C is set
// before the first transform. Both paths also write rot[0] twice,
// first with the projected length and then with the squared input length.
void func_001E3DD8(OBJWORK *objw, sceVu0FVECTOR *work, sceVu0FMATRIX matrix) {
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR dir;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mx;

    SETVECTOR(work[5], work[1][0], work[1][1] - 80.0f, work[1][2], 1.0f);
    SETVECTOR(work[6], work[1][0], work[1][1] + 80.0f, work[1][2], 1.0f);
    vec[3] = 1.0f;
    sceVu0UnitMatrix(matrix);
    SETVECTOR(rot, work[2][0], work[2][1], work[2][2], work[2][3]);
    rot[1] -= M_PI_2f;
    NORMRAD(rot[1]);
    sceVu0RotMatrixY(matrix, matrix, rot[1]);
    sceVu0ApplyMatrix(dir, matrix, vec);
    sceVu0UnitMatrix(matrix);
    sceVu0ScaleVectorXYZ(matrix[0], matrix[0], 100.0f);
    sceVu0ScaleVectorXYZ(matrix[1], matrix[1], 100.0f);
    sceVu0ScaleVectorXYZ(matrix[2], matrix[2], 100.0f);
    sceVu0TransMatrix(matrix, matrix, work[1]);
    sceVu0ApplyMatrix(pos, matrix, dir);

    dir[3] = ee_sqrt_f1(dir[0] * dir[0] + dir[2] * dir[2]);
    rot[0] = -atan2(vec[1], dir[3]) + M_PI_2f;
    dir[3] = vec[0] * vec[0] + vec[2] * vec[2];
    rot[0] = -atan2(vec[1], dir[3]) + M_PI_2f;
    rot[1] = _atan2(vec[0], vec[2]) + M_PIf;

    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixX(mx, mx, work[2][0]);
    sceVu0RotMatrixY(mx, mx, work[2][1]);
    sceVu0UnitMatrix(matrix);
    sceVu0RotMatrixX(matrix, matrix, work[2][0]);
    sceVu0RotMatrixY(matrix, matrix, work[2][1]);
    sceVu0TransMatrix(matrix, matrix, work[1]);
}

void func_001E40B0(OBJWORK *objw, sceVu0FVECTOR *work, sceVu0FMATRIX matrix) {
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR dir;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mx;

    SETVECTOR(work[5], work[1][0], work[1][1] - 80.0f, work[1][2], 1.0f);
    SETVECTOR(work[6], work[1][0], work[1][1] + 80.0f, work[1][2], 1.0f);
    vec[3] = 1.0f;
    sceVu0UnitMatrix(matrix);
    SETVECTOR(rot, work[2][0], work[2][1], work[2][2], work[2][3]);
    rot[1] -= M_PI_2f;
    NORMRAD(rot[1]);
    sceVu0RotMatrixY(matrix, matrix, rot[1]);
    sceVu0ApplyMatrix(dir, matrix, vec);
    sceVu0UnitMatrix(matrix);
    sceVu0ScaleVectorXYZ(matrix[0], matrix[0], 100.0f);
    sceVu0ScaleVectorXYZ(matrix[1], matrix[1], 100.0f);
    sceVu0ScaleVectorXYZ(matrix[2], matrix[2], 100.0f);
    sceVu0TransMatrix(matrix, matrix, work[1]);
    sceVu0ApplyMatrix(pos, matrix, dir);

    dir[3] = ee_sqrt_f1(dir[0] * dir[0] + dir[2] * dir[2]);
    rot[0] = -atan2(vec[1], dir[3]) + M_PI_2f;
    sceVu0UnitMatrix(matrix);
    dir[3] = vec[0] * vec[0] + vec[2] * vec[2];
    rot[0] = -atan2(vec[1], dir[3]) + M_PI_2f;
    rot[1] = _atan2(vec[0], vec[2]) + M_PIf;

    sceVu0RotMatrixY(matrix, matrix, rot[1]);
    sceVu0RotMatrixX(matrix, matrix, rot[0]);
    sceVu0UnitMatrix(mx);
    sceVu0MulMatrix(matrix, matrix, mx);
    sceVu0TransMatrix(matrix, matrix, work[1]);
}

// Retail only allocates and releases the frame. The demo names both locals.
void drawJL(OBJWORK *objw, ZM_WORK *zmw) {
    sceVu0FVECTOR test;
    sceVu0FMATRIX mx;
}

// OkDrawGeneralNT advances by 0x80 and passes the matrix at +0x30.
typedef struct {
    RT_WRK rtw;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    sceVu0FMATRIX mx;
    tOBJECT2 *hOp;
    s32 tekipic;
    s32 pad1;
    s32 pad2;
} ZM_WORK2;

void OkDrawGeneralNT(OBJWORK *objw) {
    ZM_WORK2 *zmw = (ZM_WORK2 *)objw->reg5;
    s32 i;
    SFXOBJ *sfx;
    static sceVu0FMATRIX nlx;
    static sceVu0FMATRIX lcx;

    for (i = 0; i < objw->reg4; i++, zmw++) {
        sfx = OkGetSfx(zmw->hOp);
        SetBaseMatrix2(sfx, zmw->mx);
        OkGetLight(sfx, &zmw->rtw, zmw->pos, NULL, &nlx, &lcx, 0);
        SetObjPause(sfx, GameGbl.pause_flag);
        ModelDraw(sfx);
    }
}

void OkDrawGeneralsT(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx0;
    SFXOBJ *sfx1;
    f32 dis;
    static sceVu0FMATRIX nlx;
    static sceVu0FMATRIX lcx;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR rad;

    if (objw->_hOp == NULL) {
        return;
    }
    sfx0 = OkGetSfx((tOBJECT2 *)objw->_hOp);
    sfx1 = OkGetSfx((tOBJECT2 *)zakow->mp0);
    objw->rot[3] = 1.0f;
    objw->posi[3] = 1.0f;
    COPYVECTOR(pos, objw->posi);
    if (zakow->tekipic == 12 || zakow->tekipic == 13) {
        pos[1] -= 16.0f;
    }
    SetBaseMatrix(sfx0, objw->rot, pos, 0);
    SetBaseMatrix(sfx1, objw->rot, pos, 0);
    if (SfxObjBallClipCheck(sfx0)) {
        return;
    }
    dis = OkGetDistanceXYZ(GameGbl.cam.posi, pos);
    if (dis < 200.0f) {
        SetObjCondition(sfx0, 1);
        SetObjCondition(sfx1, 1);
    } else if (dis < 512.0f) {
        SetObjCondition(sfx0, 2);
        SetObjCondition(sfx1, 2);
    } else {
        SetObjCondition(sfx0, 4);
        SetObjCondition(sfx1, 4);
    }
    OkGetLight(sfx0, &objw->rtw, pos, NULL, &nlx, &lcx, 0);
    OkGetLight(sfx1, &objw->rtw, pos, NULL, &nlx, &lcx, 0);
    SetObjPause(sfx0, GameGbl.pause_flag);
    SetObjPause(sfx1, GameGbl.pause_flag);
    ModelDraw(sfx0);
    ModelDraw(sfx1);
    if (zakow->tekipic == 30) {
        SFXOBJ *sfx2 = OkGetSfx((tOBJECT2 *)zakow->mp1);

        SetBaseMatrix(sfx2, objw->rot, objw->posi, 0);
        dis = OkGetDistanceXYZ(GameGbl.cam.posi, pos);
        if (dis < 200.0f) {
            SetObjCondition(sfx2, 1);
        } else if (dis < 512.0f) {
            SetObjCondition(sfx2, 2);
        } else {
            SetObjCondition(sfx2, 4);
        }
        OkGetLight(sfx2, &objw->rtw, objw->posi, NULL, &nlx, &lcx, 0);
        SetObjPause(sfx2, GameGbl.pause_flag);
        ModelDraw(sfx2);
    } else if (SfxObjBallClipCheck(sfx0)) {
        return;
    }

    SETVECTOR(tmp, pos[0], pos[1], pos[2], 1.0f);
    SETVECTOR(rad, 0.0f, 1.0f, 0.0f, 1.0f);
    if (zakow->tekipic == 12 || zakow->tekipic == 13) {
        abSetShadow2(tmp, rad, sfx1);
    } else {
        abSetShadow2(tmp, rad, sfx0);
    }
}

void OkDrawGeneralMirT(OBJWORK *objw) {
    SFXOBJ *sfx;
    SFXOBJ *mir;
    sceVu0FVECTOR scale;
    static sceVu0FMATRIX nlx;
    static sceVu0FMATRIX lcx;

    if (objw->_hOp != NULL) {
        sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
        mir = OkGetMir((tOBJECT2 *)objw->_hOp);
        sceVu0CopyVector(scale, sfx->ScaleVector);
        SetObjScale(mir, scale);
        SetSfxMotionSync(mir, sfx);
        SetObjCondition(mir, 4);
        OkGetLight(mir, &objw->rtw, objw->posi, NULL, &nlx, &lcx, 0);
        SetObjPause(mir, 1);
        SetObjOutlineOff(mir);
        ModelDraw(mir);
    }
}

void OkDrawGeneralMirFT(OBJWORK *objw) {
    SFXOBJ *sfx;
    SFXOBJ *mir;
    sceVu0FVECTOR scale;
    static sceVu0FMATRIX nlx;
    static sceVu0FMATRIX lcx;

    if (objw->_hOp != NULL) {
        sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
        mir = OkGetMir((tOBJECT2 *)objw->_hOp);
        sceVu0CopyVector(scale, sfx->ScaleVector);
        SetObjScale(mir, scale);
        SetSfxMotionSync(mir, sfx);
        SetObjCondition(mir, 8);
        OkGetLight(mir, &objw->rtw, objw->posi, NULL, &nlx, &lcx, 0);
        SetObjPause(mir, 1);
        SetObjOutlineOff(mir);
        ModelDraw(mir);
    }
}

static sceVu0FMATRIX OkDrawGeneralN2T_nlx;
static sceVu0FMATRIX OkDrawGeneralN2T_lcx;

void OkDrawGeneralN2T(OBJWORK *objw) {
    ZM_WORK *zmw = (ZM_WORK *)objw->reg5;
    s32 i;
    SFXOBJ *sfx;
    sceVu0FVECTOR tmp;

    for (i = 0; i < objw->reg4; i++, zmw++) {
        sfx = OkGetSfx(zmw->hOp);
        SETVECTOR(tmp, zmw->rot[0], zmw->rot[1], zmw->rot[2], 1.0f);
        SetBaseMatrix(sfx, tmp, zmw->pos, 1);
        OkGetLight(sfx, &objw->rtw, objw->posi, NULL, &OkDrawGeneralN2T_nlx, &OkDrawGeneralN2T_lcx, 0);
        ModelDraw(sfx);
    }
}

void ItemDrawInitCoreT(OBJWORK *objw, s32 type, void *Draw, void *Draw2, s32 type2) {
    type |= 0x100;
    switch (type) {
        case 256:
        case 257:
        case 258:
        case 259:
        case 260:
        case 273:
        case 291:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            break;
        case 263:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            break;
        case 264:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            break;
        case 262:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            break;
        case 261:
        case 265:
        case 288:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            break;
        case 289:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, 288, Draw, Draw2);
            break;
        case 293:
        case 294:
        {
            SFXOBJ *sfx;

            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, type, Draw, Draw2);
            sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
            switch (type2) {
                case 1:
                    abSetAuraA(objw, 0);
                    SetSfxVariationClut(sfx, 0, 0, 1.0f);
                    break;
                case 2:
                    abSetAuraA(objw, 1);
                    SetSfxVariationClut(sfx, 1, 1, 1.0f);
                    break;
                case 3:
                    abSetAuraA(objw, 2);
                    SetSfxVariationClut(sfx, 2, 2, 1.0f);
                    break;
            }
            break;
        }
        case 297:
            OkTObjModelSetGeneral(objw, (tOBJECT2 **)&objw->_hOp, 297, Draw, Draw2);
            break;
        default:
            objw->draw = Draw;
            break;
    }
}

// ItemDrawTestCoreTestT and its mirror pass these matrix pairs to OkGetLight
// at 0x001E4DD8 and 0x001E5088, between the N2T and switch matrices.
static sceVu0FMATRIX ItemDrawTestCoreTestT_nlx;
static sceVu0FMATRIX ItemDrawTestCoreTestT_lcx;
static sceVu0FMATRIX ItemDrawTestCoreTestTMir_nlx;
static sceVu0FMATRIX ItemDrawTestCoreTestTMir_lcx;

// The demo names the four vectors at sp+0..0x30. The retail mirror
// keeps tmp and rad at the same +0x50 and +0x60, then scale at +0x70.
void ItemDrawTestCoreTestT(OBJWORK *objw, sceVu0FVECTOR pos, s32 type) {
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;
    sceVu0FVECTOR vf2;
    sceVu0IVECTOR rgba;
    SFXOBJ *sfx;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR rad;

    switch (type) {
        case 35:
        case 41:
        {
            f32 weight;

            objw->freg6 += M_PI_32f / 2.0f;
            NORMRAD(objw->freg6);
            if (objw->_hOp == NULL) {
                break;
            }
            weight = (sinf(objw->freg6) + 1.0f) / 2.0f;
            SetSfxVariationClut(OkGetSfx((tOBJECT2 *)objw->_hOp), 0, 1, weight);
            // Fall through to draw the model.
        }
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 17:
        case 32:
        case 34:
        case 42:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                SetBaseMatrix(sfx, objw->rot, objw->posi, 0);
                OkGetLight(sfx, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTestT_nlx, &ItemDrawTestCoreTestT_lcx, 0);
                SetObjPause(sfx, GameGbl.pause_flag);
                ModelDraw(sfx);
                SETVECTOR(tmp, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
                SETVECTOR(rad, 0.0f, 1.0f, 0.0f, 1.0f);
                abSetShadow2(tmp, rad, sfx);
            }
            break;
        case 33:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                SetBaseMatrix(sfx, objw->rot, objw->posi, 0);
                SETVECTOR(tmp, pos[0], pos[1], pos[2], 1.0f);
                SETVECTOR(rad, 0.0f, 1.0f, 0.0f, 1.0f);
                abSetShadow2(tmp, rad, sfx);
            }
            break;
        case 37:
        case 38:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                SETVECTOR(rot, 0.0f, 0.0f, 0.0f, 1.0f);
                OkGetLight(sfx, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTestT_nlx, &ItemDrawTestCoreTestT_lcx, 0);
                SetBaseMatrix(sfx, rot, objw->posi, 0);
                SetObjPause(sfx, GameGbl.pause_flag);
                ModelDraw(sfx);
            }
            break;
    }
}

void ItemDrawTestCoreTestTMir(OBJWORK *objw, sceVu0FVECTOR pos, s32 type) {
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;
    sceVu0FVECTOR vf2;
    sceVu0IVECTOR rgba;
    SFXOBJ *sfx;
    SFXOBJ *mir;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR rad;
    sceVu0FVECTOR scale;

    switch (type) {
        case 33:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                mir = OkGetMir((tOBJECT2 *)objw->_hOp);
                sceVu0CopyVector(scale, sfx->ScaleVector);
                SetObjScale(mir, scale);
                SetBaseMatrix(sfx, objw->rot, objw->posi, 0);
                SETVECTOR(tmp, pos[0], pos[1], pos[2], 1.0f);
                SETVECTOR(rad, 0.0f, 1.0f, 0.0f, 1.0f);
                abSetShadow2(tmp, rad, sfx);
            }
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 17:
        case 32:
        case 34:
        case 35:
        case 41:
        case 42:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                mir = OkGetMir((tOBJECT2 *)objw->_hOp);
                sceVu0CopyVector(scale, sfx->ScaleVector);
                SetObjScale(mir, scale);
                SetSfxMotionSync(mir, sfx);
                SetObjCondition(mir, 4);
                OkGetLight(mir, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTestTMir_nlx, &ItemDrawTestCoreTestTMir_lcx, 0);
                SetObjPause(mir, 1);
                SetObjOutlineOff(mir);
                ModelDraw(mir);
            }
            break;
        case 37:
        case 38:
            if (objw->_hOp != NULL) {
                sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);
                mir = OkGetMir((tOBJECT2 *)objw->_hOp);
                sceVu0CopyVector(scale, sfx->ScaleVector);
                SetObjScale(mir, scale);
                SetSfxMotionSync(mir, sfx);
                SetObjCondition(mir, 4);
                OkGetLight(mir, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTestTMir_nlx, &ItemDrawTestCoreTestTMir_lcx, 0);
                SetObjPause(mir, 1);
                SetObjOutlineOff(mir);
                ModelDraw(mir);
            }
            break;
    }
}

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
extern f32 OkGetViewAngY(sceVu0FVECTOR pos);

void ItemSwitchDrawInitT(OBJWORK *objw, void *Draw) {
    ITEM_WORKS *itemw = objw->work;
    SW_WORK *swp = itemw->swd;
    ITEM_SWIT00 *imov = &tekidata.item_swit00[objw->option];
    s32 i;

    for (i = 0; i < imov->cnt; i++, swp++) {
        swp->dsp = swp->dbp = NULL;
        if (swp->type == 283) {
            OkTObjModelSetGeneral(objw, &swp->dsp, 286, NULL, NULL);
        } else {
            OkTObjModelSetGeneral(objw, &swp->dsp, 287, NULL, NULL);
        }
        OkTObjModelSetGeneral(objw, &swp->dbp, swp->type, Draw, NULL);
    }
}

static sceVu0FMATRIX ItemDrawTestCoreTest2T_nlx;
static sceVu0FMATRIX ItemDrawTestCoreTest2T_lcx;

void ItemDrawTestCoreTest2T(OBJWORK *objw) {
    ITEM_WORKS *itemw = objw->work;
    SW_WORK *swp = itemw->swd;
    ITEM_SWIT00 *imov = &tekidata.item_swit00[objw->option];
    s32 i;
    sceVu0FVECTOR tmp;

    for (i = 0; i < imov->cnt; i++, swp++) {
        f32 angy = OkGetViewAngY(swp->pos);
        tOBJECT2 *tOp0 = swp->dsp;
        tOBJECT2 *tOp1 = swp->dbp;

        if (tOp0 != NULL && tOp1 != NULL) {
            SFXOBJ *sfx0 = tOp0->pSfx;
            SFXOBJ *sfx1 = tOp1->pSfx;

            SETVECTOR(tmp, 0.0f, angy, swp->rot[2], 1.0f);
            SetBaseMatrix(tOp0->pSfx, tmp, swp->pos, 0);
            SETVECTOR(tmp, swp->rot[0], swp->rot[1], swp->rot[2], 1.0f);
            SetBaseMatrix(tOp1->pSfx, tmp, swp->pos, 0);
            OkGetLight(sfx0, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTest2T_nlx, &ItemDrawTestCoreTest2T_lcx, 0);
            OkGetLight(sfx1, &objw->rtw, objw->posi, NULL, &ItemDrawTestCoreTest2T_nlx, &ItemDrawTestCoreTest2T_lcx, 0);
            SetObjPause(sfx0, GameGbl.pause_flag);
            SetObjPause(sfx1, GameGbl.pause_flag);
            ModelDraw(sfx0);
            ModelDraw(sfx1);
        }
    }
}

void ItemSwitchDrawDieT(OBJWORK *objw) {
    ITEM_WORKS *itemw = objw->work;
    SW_WORK *swp = itemw->swd;
    ITEM_SWIT00 *imov = &tekidata.item_swit00[objw->option];
    s32 i;

    for (i = 0; i < imov->cnt; i++, swp++) {
        tOBJECT2 *tOp;

        if (swp->dsp != NULL) {
            tOp = swp->dsp;
            if (tOp->pSfx != NULL) {
                EraseSfxObject(tOp->pSfx);
            }
            if (tOp->pMir != NULL) {
                EraseSfxObject(tOp->pMir);
            }
            freemem(swp->dsp);
            swp->dsp = NULL;
        }
        if (swp->dbp != NULL) {
            tOp = swp->dbp;
            if (tOp->pSfx != NULL) {
                EraseSfxObject(tOp->pSfx);
            }
            if (tOp->pMir != NULL) {
                EraseSfxObject(tOp->pMir);
            }
            freemem(swp->dbp);
            swp->dbp = NULL;
        }
    }
    freemem(itemw->swd);
}

void OkZSubstDraw(OBJWORK *objw) {
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;
    sceVu0FVECTOR vf2;
    sceVu0IVECTOR rgba;
    ZAKO_COMMON *zakow = objw->work;

    switch (objw->stat0) {
        case 3:
            switch (objw->stat1) {
                default:
                    SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                    switch (zakow->tekipic) {
                        default:
                            SETVECTOR(rgba, 255, 255, 255, 127);
                            break;
                        case 11:
                            SETVECTOR(rgba, 0, 127, 0, 127);
                            break;
                        case 7:
                            SETVECTOR(rgba, 255, 207, 0, 127);
                            break;
                        case 1:
                            SETVECTOR(rgba, 255, 48, 0, 127);
                            break;
                        case 9:
                            SETVECTOR(rgba, 0, 255, 0, 127);
                            break;
                    }
                    break;
                case 0x2002:
                    SETVECTOR(vf0, 0.0f, 8.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -8.0f, -8.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 8.0f, -8.0f, 0.0f, 1.0f);
                    SETVECTOR(rgba, 255, 255, 255, 127);
                    break;
                case 0x2000:
                    SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(rgba, 127, 127, 127, 127);
                    break;
                case 0x2001:
                    SETVECTOR(vf0, 0.0f, 32.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -24.0f, -32.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 24.0f, -32.0f, 0.0f, 1.0f);
                    SETVECTOR(rgba, 0, 0, 255, 127);
                    break;
            }
            break;
        case 2:
            if (objw->stat1 == 0x3400) {
                SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                SETVECTOR(rgba, rand() & 0xFF, rand() & 0xFF, rand() & 0xFF, 127);
            }
            break;
    }
    objw->rot[1] += M_PIf / 36.0f;
    NORMRAD(objw->rot[1]);
    objw->rot[3] = 1.0f;
    objw->posi[3] = 1.0f;
}

void func_001E5878(OBJWORK *objw) {
    sceVu0IVECTOR rgba;
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;
    sceVu0FVECTOR vf2;
    sceVu0FVECTOR pos;
    ZAKO_COMMON *zakow = objw->work;

    switch (objw->stat0) {
        case 3:
            switch (objw->stat1) {
                default:
                    SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                    switch (zakow->tekipic) {
                        default:
                            SETVECTOR(rgba, 255, 255, 255, 1);
                            break;
                        case 11:
                            SETVECTOR(rgba, 0, 127, 0, 1);
                            break;
                        case 7:
                            SETVECTOR(rgba, 255, 207, 0, 1);
                            break;
                        case 1:
                            SETVECTOR(rgba, 255, 48, 0, 1);
                            break;
                        case 9:
                            SETVECTOR(rgba, 0, 255, 0, 1);
                            break;
                        case 64:
                            SETVECTOR(rgba, 0, 0, 255, 1);
                            break;
                    }
                    break;
                case 0x2002:
                    SETVECTOR(vf0, 0.0f, 8.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -8.0f, -8.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 8.0f, -8.0f, 0.0f, 1.0f);
                    SETVECTOR(rgba, 255, 255, 255, 1);
                    break;
                case 0x2000:
                    SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                    SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                    SETVECTOR(rgba, 127, 127, 127, 1);
                    break;
            }
            break;
        case 2:
            if (objw->stat1 == 0x3400) {
                SETVECTOR(vf0, 0.0f, 0.0f, 0.0f, 1.0f);
                SETVECTOR(vf1, -24.0f, -48.0f, 0.0f, 1.0f);
                SETVECTOR(vf2, 24.0f, -48.0f, 0.0f, 1.0f);
                SETVECTOR(rgba, rand() & 0xFF, rand() & 0xFF, rand() & 0xFF, 1);
            }
            break;
    }
    SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
}

void InitModelMisl(OBJWORK *objw, tOBJECT2 **hOp) {
    s32 tekipic;

    switch (objw->pad0 & 0xF0) {
        default:
            tekipic = 93;
            break;
        case 0x10:
            tekipic = 94;
            break;
        case 0x90:
            tekipic = 98;
            break;
        case 0x20:
            tekipic = 95;
            break;
        case 0x40:
            tekipic = 96;
            break;
    }
    OkTObjModelSetGeneral(objw, hOp, tekipic, NULL, NULL);
    switch (objw->pad0 & 0xF0) {
        default:
            OkhObjScaleSet(*hOp, 2.0f);
            break;
        case 0x10:
            OkhObjScaleSet(*hOp, 3.0f);
            break;
        case 0x20:
            OkhObjScaleSet(*hOp, 1.5f);
            break;
        case 0x40:
            OkhObjScaleSet(*hOp, 2.0f);
            break;
        case 0x90:
            OkhObjScaleSet(*hOp, 8.0f);
            break;
    }
}

void DeleteModelMisl(OBJWORK *objw, tOBJECT2 *hOp) {
    EraseSfxObject(hOp->pSfx);
    hOp->pSfx = NULL;
    if (hOp->pMir != NULL) {
        EraseSfxObject(hOp->pMir);
    }
    hOp->pMir = NULL;
}

// All three draws keep pos at sp+0x40 and mx at sp+0x50. DrawD2 also
// reserves the space used for the second matrix in DrawD2M and DrawD.
// A skipped slot advances i alone. The 0x90-byte step follows ModelDraw.
void DrawD2(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mx;
    sceVu0FMATRIX my;
    ZM_WORK *zmw = (ZM_WORK *)objw->reg5;
    SFXOBJ *sfx;
    s32 i;

    if ((objw->pad0 & 0xF0) == 0x20) {
        if (zmw->pad1 > 0) {
            sfx = zmw->hOp->pSfx;
            sceVu0Normalize(vec, zmw->vec);
            rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
            NORMRAD(rot[1]);
            SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
            NORMRAD(zmw->vec[3]);
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixX(mx, mx, zmw->vec[3]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0TransMatrix(mx, mx, pos);
            SetBaseMatrix2(sfx, mx);
            ModelDraw(sfx);
        }
        return;
    }

    for (i = 0; i < objw->reg4; i++) {
        if (zmw->pad1 > 0) {
            sfx = zmw->hOp->pSfx;
            sceVu0CopyVector(vec, zmw->vec);
            vec[3] = 1.0f;
            sceVu0Normalize(vec, vec);
            ee_square(pow, vec);
            vec[3] = ee_sqrt_xz_f13(pow);
            rot[0] = _atan2(vec[1], vec[3]) + M_PI_2f;
            rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
            NORMRAD(rot[0]);
            NORMRAD(rot[1]);
            SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixX(mx, mx, rot[0]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0TransMatrix(mx, mx, pos);
            SetBaseMatrix2(sfx, mx);
            ModelDraw(sfx);
            zmw++;
        }
    }
}

void DrawD2M(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mx;
    sceVu0FMATRIX my;
    ZM_WORK *zmw = (ZM_WORK *)objw->reg5;
    SFXOBJ *sfx;
    s32 i;

    if ((objw->pad0 & 0xF0) == 0x20) {
        if (zmw->pad1 > 0) {
            sfx = zmw->hOp->pSfx;
            sceVu0Normalize(vec, zmw->vec);
            rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
            NORMRAD(rot[1]);
            SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
            NORMRAD(zmw->vec[3]);
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixX(mx, mx, zmw->vec[3]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0TransMatrix(mx, mx, pos);
            SetBaseMatrix2(sfx, mx);
            SetObjOutlineOff(sfx);
            SetObjEffDraw(sfx);
            ModelDraw(sfx);
        }
        return;
    }

    for (i = 0; i < objw->reg4; i++) {
        if (zmw->pad1 > 0) {
            sfx = zmw->hOp->pSfx;
            sceVu0UnitMatrix(my);
            sceVu0RotMatrixY(my, my, zmw->vec[3]);
            sceVu0Normalize(vec, zmw->vec);
            ee_square(pow, vec);
            vec[3] = ee_sqrt_xz_f13(pow);
            rot[0] = _atan2(vec[1], vec[3]) + M_PI_2f;
            rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
            NORMRAD(rot[0]);
            NORMRAD(rot[1]);
            SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixX(mx, mx, rot[0]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0TransMatrix(mx, mx, pos);
            sceVu0MulMatrix(mx, mx, my);
            SetObjOutlineOff(sfx);
            SetObjEffDraw(sfx);
            SetBaseMatrix2(sfx, mx);
            ModelDraw(sfx);
            zmw++;
        }
    }
}

void DrawD(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mx;
    sceVu0FMATRIX my;
    ZM_WORK *zmw = (ZM_WORK *)objw->reg5;
    SFXOBJ *sfx;
    s32 i;

    for (i = 0; i < objw->reg4; i++) {
        if (zmw->pad1 >= 0) {
            sfx = zmw->hOp->pSfx;
            sceVu0UnitMatrix(my);
            sceVu0RotMatrixY(my, my, zmw->vec[3]);
            sceVu0Normalize(vec, zmw->vec);
            ee_square(pow, vec);
            vec[3] = ee_sqrt_xz_f13(pow);
            rot[0] = _atan2(vec[1], vec[3]) + M_PI_2f;
            rot[1] = _atan2(vec[0], vec[2]) + M_PIf;
            NORMRAD(rot[0]);
            NORMRAD(rot[1]);
            SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
            sceVu0UnitMatrix(mx);
            sceVu0RotMatrixX(mx, mx, rot[0]);
            sceVu0RotMatrixY(mx, mx, rot[1]);
            sceVu0TransMatrix(mx, mx, pos);
            sceVu0MulMatrix(mx, mx, my);
            SetBaseMatrix2(sfx, mx);
            ModelDraw(sfx);
            zmw++;
        }
    }
}

extern f32 OkAngDef(f32 ang0, f32 ang1);

void func_001E65D0(OBJWORK *objw) {
    sceVu0FVECTOR rot;
    ZAKO_COMMON *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    f32 tmp;
    f32 camx, camz;
    sceVu0FVECTOR vec, pow;
    sceVu0IVECTOR vi;
    ROUTE *rtp = &objw->rtw.rtp[objw->rtw.plc];

    if (zakow->look & 1) {
        camx = GameGbl.cam.ang[0] * 2.0f;
        camz = GameGbl.cam.ang[2] * 2.0f;
        tmp = atan2(klo->posi[0] - objw->posi[0] + camx, klo->posi[2] - objw->posi[2] + camz) + M_PIf;
        NORMRAD(tmp);
        rot[1] = tmp;
    } else {
        rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf;
        NORMRAD(rot[1]);
    }

    if (rtp != NULL) {
        vi[0] = rtp->vec.x;
        vi[1] = -rtp->vec.y;
        vi[2] = rtp->vec.z;
        ee_itof12(vec, vi);
        sceVu0Normalize(vec, vec);
        ee_square(pow, vec);
        vec[3] = ee_sqrt(pow[0] + pow[2]);
        rot[0] = atan2(vec[1], vec[3]);
        NORMRAD(rot[0]);
    }
    objw->rot[0] = OkAngDef(objw->rot[0], rot[0]) / 16.0f;
    objw->rot[1] = OkAngDef(objw->rot[1], rot[1]) / 16.0f;
}

void OkZWalkSetRot(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    ROUTE *rtp = &objw->rtw.rtp[objw->rtw.plc];
    sceVu0FVECTOR rot;
    f32 div;
    f32 camx;
    f32 camz;

    switch (zakow->tekipic) {
        case 24:
        case 25:
        case 26:
            div = 2.0f;
            // Fall through. Retail reads tekipic but always divides by 16.
        default:
            div = 16.0f;
            break;
    }
    if (rtp != NULL) {
        GetMichiRotXY(objw->muki, rot);
    }
    if (zakow->look & 1) {
        camx = GameGbl.cam.ang[0] * 2.0f;
        camz = GameGbl.cam.ang[2] * 2.0f;
        rot[1] = atan2(klo->posi[0] - objw->posi[0] + camx, klo->posi[2] - objw->posi[2] + camz) + M_PIf;
    }
    NORMRAD(rot[0]);
    NORMRAD(rot[1]);
    if (rtp != NULL) {
        objw->rot[0] += (rot[0] - objw->rot[0]) / div;
    }
    objw->rot[1] += (rot[1] - objw->rot[1]) / div;
}

void OkZWalkSetRot21(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ROUTE *rtp = &objw->rtw.rtp[objw->rtw.plc];
    sceVu0FVECTOR rot;
    f32 div;
    f32 camx;
    f32 camz;

    switch (zakow->tekipic) {
        case 24:
        case 25:
        case 26:
            div = 2.0f;
            // Fall through. Retail reads tekipic but always divides by 16.
        default:
            div = 16.0f;
            break;
    }
    if (rtp != NULL) {
        GetMichiRotXY(objw->muki, rot);
    }
    NORMRAD(rot[0]);
    NORMRAD(rot[1]);
    if (rtp != NULL) {
        objw->rot[0] += (rot[0] - objw->rot[0]) / div;
    }
    if (objw->bun0 != 3) {
        if (zakow->look & 1) {
            OBJWORK *klo = GameGbl.klonoa;

            camx = GameGbl.cam.ang[0] * 2.0f;
            camz = GameGbl.cam.ang[2] * 2.0f;
            rot[1] = atan2(klo->posi[0] - objw->posi[0] + camx, klo->posi[2] - objw->posi[2] + camz) + M_PIf;
        }
        objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / div;
        NORMRAD(objw->rot[1]);
    }
    if (zakow->juryoku < 0.0f) {
        objw->rot[2] = M_PIf;
    }
}

void OkZWalkSetRot21a(OBJWORK *objw, RT_WRK *rtw) {
    ZAKO_COMMON *zakow = objw->work;
    ROUTE *rtp = &rtw->rtp[rtw->plc];
    sceVu0FVECTOR rot;
    f32 div;
    f32 camx;
    f32 camz;

    switch (zakow->tekipic) {
        case 24:
        case 25:
        case 26:
            div = 2.0f;
            break;
        case 12:
        case 13:
            div = 32.0f;
            break;
        default:
            div = 16.0f;
            break;
    }
    if (objw->bun0 == 6) {
        if (zakow->look & 1) {
            OBJWORK *klo = GameGbl.klonoa;

            GetMichiRotXY(objw->muki, rot);
            camx = GameGbl.cam.ang[0] * 2.0f;
            camz = GameGbl.cam.ang[2] * 2.0f;
            rot[1] = atan2(klo->posi[0] - objw->posi[0] + camx, klo->posi[2] - objw->posi[2] + camz) + M_PIf;
            objw->rot[0] += OkAngDef(objw->rot[0], rot[0]) / div;
            NORMRAD(objw->rot[0]);
            objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / div;
            NORMRAD(objw->rot[1]);
        }
    } else {
        if (rtp != NULL) {
            GetMichiRotXY(objw->muki, rot);
        }
        NORMRAD(rot[0]);
        NORMRAD(rot[1]);
        if (rtp != NULL && zakow->tekipic != 97) {
            objw->rot[0] += OkAngDef(objw->rot[0], rot[0]) / div;
        }
        if (objw->bun0 != 3) {
            objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / div;
            NORMRAD(objw->rot[1]);
        }
    }
    if (zakow->juryoku < 0.0f) {
        objw->rot[2] = M_PIf;
    }
}

void OkZWalkSetRot3(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR vec;
    /* Demo 0x001BDF30 names ret in f0. Retail adds Z to X in f0 at
     * 0x001E7030 before passing the sum to VU0 via a2. */
    register f32 ret __asm__("$f0");
    f32 div = 16.0f;
    f32 angle = 0.0f;

    switch (zakow->tekipic) {
        case 24:
        case 25:
        case 26:
            div = 2.0f;
            break;
        case 28:
            ret = objw->spd[0];
            vec[0] = ret;
            vec[1] = objw->spd[1];
            vec[2] = objw->spd[2];
            ret += vec[2];
            vec[3] = ee_sqrt(ret);
            vec[0] = atan2(vec[1], vec[3]);
            if (zakow->look & 8) {
                div = 64.0f;
            } else {
                div = 4.0f;
            }
            if (objw->bun0 >= 3) {
                objw->rot[2] += objw->spd[3];
                NORMRAD(objw->rot[2]);
            }
            objw->rot[0] += (vec[0] - objw->rot[0]) / div;
            div = 1.0f;
            break;
    }
    if (objw->spd[0] != 0.0f || objw->spd[2] != 0.0f) {
        angle = atan2(objw->spd[0], objw->spd[2]) + M_PIf;
    }
    NORMRAD(angle);
    objw->rot[1] += (angle - objw->rot[1]) / div;
}
