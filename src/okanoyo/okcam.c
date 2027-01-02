#include "okanoyo/okmain.h"
#include "nakano/camera.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"

extern void abSetKiryuA(void);
extern void abDeleteKiryuA(void);
extern void CamCCD(OBJWORK *objw);
extern void CamAngFollow(OBJWORK *objw);

// Demo testJL (0x19E828) lists the vector locals. Retail writes only vec.w.
void func_001BE188(OBJWORK *objw, ZM_WORK *zmw) {
    sceVu0FMATRIX mx;
    sceVu0FVECTOR vec, tmp, rot, p0, p1;
    sceVu0FVECTOR a0, a1, a2, a3, a4, a5;
    s32 i;

    for (i = 0; i < objw->reg4; i++, zmw++) {
        zmw->p0[0] = zmw->pos[0];
        zmw->p0[1] = zmw->pos[1] - 80.0f;
        zmw->p0[2] = zmw->pos[2];
        zmw->p0[3] = 1.0f;
        zmw->p1[0] = zmw->pos[0];
        zmw->p1[1] = zmw->pos[1] + 80.0f;
        zmw->p1[2] = zmw->pos[2];
        zmw->p1[3] = 1.0f;
        vec[3] = 1.0f;
        sceVu0UnitMatrix(mx);
        sceVu0ScaleVectorXYZ(mx[0], mx[0], 100.0f);
        sceVu0ScaleVectorXYZ(mx[1], mx[1], 100.0f);
        sceVu0ScaleVectorXYZ(mx[2], mx[2], 100.0f);
        sceVu0TransMatrix(mx, mx, zmw->pos);
        sceVu0ApplyMatrix(vec, mx, vec);
    }
}


f32 OkfMoveSetPos(s32 mcn0, s32 mcn1, s32 now) {
    return (f32)(now - mcn0) / (mcn1 - mcn0);
}

/* The partial sum and the result share f0. The return at 0x001BE31C
 * uses the first instruction of oktest at 0x001BE320 as its delay slot. */
f32 OkfGetDis(f32 x, f32 y) {
    register f32 sum __asm__("$f0");

    sum = x * x;
    sum += y * y;
    return ee_sqrt_a2_noreorder(sum);
}

f32 oktest(void) {
    f32 xdis = 10.0f;
    xdis = ee_sqrt_a2(xdis);
    return xdis;
}

void OkCamDisp2(void) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR div;

    CamGetPrm(pos, ang, div);
}

void OkCamDisp(void) {
    sceVu0FVECTOR COpos;
    sceVu0FVECTOR COang;
    sceVu0FVECTOR COdiv;

    CamGetPrm(COpos, COang, COdiv);
}

void OkCamDispI(void) {
}

f32 OkGetViewAngY(sceVu0FVECTOR pos) {
    f32 ang;
    sceVu0FVECTOR COpos;
    sceVu0FVECTOR COang;
    sceVu0FVECTOR COdiv;
    sceVu0FVECTOR vec;

    CamGetPrm(COpos, COang, COdiv);
    vec[0] = COpos[0] - pos[0];
    vec[2] = COpos[2] - pos[2];
    ang = atan2(vec[0], vec[2]) + M_PIf;
    ang = COang[1];
    NORMRAD(ang);
    return ang;
}

void OkCamDispTest(void) {
    if (okCwork.camJobMode == 20 || okCwork.camJobMode == 24) {
        OkCamDispI();
    }
}

void CamCCD2(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR spd;

    if (okCwork.ftz >= 0.0f) {
        if (okCwork.preflag == 1) {
            vec[0] = okCwork.spd[0];
            vec[1] = okCwork.spd[1];
            vec[2] = okCwork.spd[2];
        } else {
            vec[0] = objw->spd[0];
            vec[1] = objw->spd[1];
            vec[2] = objw->spd[2];
        }
    } else {
        if (okCwork.preflag == 1) {
            vec[0] = -okCwork.spd[0];
            vec[1] = -okCwork.spd[1];
            vec[2] = -okCwork.spd[2];
        } else {
            vec[0] = -objw->spd[0];
            vec[1] = -objw->spd[1];
            vec[2] = -objw->spd[2];
        }
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * okCwork.fdir[0] / 180.0f;
    ang[1] += M_PIf * okCwork.fdir[1] / 180.0f;
    ang[2] -= M_PIf * okCwork.fdir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, okCwork.fofs[0], okCwork.fofs[1], fabs(okCwork.fofs[2]), 1.0f);
    sceVu0ApplyMatrix(pos, mat, loc);
    spd[0] = pos[0] - GameGbl.cam.posi[0];
    spd[1] = pos[1] - GameGbl.cam.posi[1];
    spd[2] = pos[2] - GameGbl.cam.posi[2];
    spd[0] /= okCwork.posdiv[0];
    spd[1] /= okCwork.posdiv[1];
    spd[2] /= okCwork.posdiv[2];
    GameGbl.cam.posi[0] += spd[0];
    GameGbl.cam.posi[1] += spd[1];
    GameGbl.cam.posi[2] += spd[2];
    vec[0] = objw->posi[0] - GameGbl.cam.posi[0];
    vec[1] = objw->posi[1] - GameGbl.cam.posi[1];
    vec[2] = objw->posi[2] - GameGbl.cam.posi[2];
    ang[1] = ang[2];
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    spd[0] = ang[0] - GameGbl.cam.ang[0];
    spd[1] = ang[1] - GameGbl.cam.ang[1];
    NORMRAD(spd[0]);
    NORMRAD(spd[1]);
    spd[0] /= okCwork.angdiv[0];
    spd[1] /= okCwork.angdiv[1];
    GameGbl.cam.ang[0] += spd[0];
    GameGbl.cam.ang[1] += spd[1];
    NORMRAD(GameGbl.cam.ang[0]);
    NORMRAD(GameGbl.cam.ang[1]);
}

void CamCCD4(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR spd;
    OBJWORK *klo = GameGbl.klonoa;

    if (okCwork.ftz >= 0.0f) {
        if (okCwork.preflag == 1) {
            vec[0] = okCwork.spd[0];
            vec[1] = okCwork.spd[1];
            vec[2] = okCwork.spd[2];
        } else {
            vec[0] = objw->spd[0];
            vec[1] = objw->spd[1];
            vec[2] = objw->spd[2];
        }
    } else {
        if (okCwork.preflag == 1) {
            vec[0] = -okCwork.spd[0];
            vec[1] = -okCwork.spd[1];
            vec[2] = -okCwork.spd[2];
        } else {
            vec[0] = -objw->spd[0];
            vec[1] = -objw->spd[1];
            vec[2] = -objw->spd[2];
        }
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = 0.0f;
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * okCwork.fdir[0] / 180.0f;
    ang[1] += M_PIf * okCwork.fdir[1] / 180.0f;
    ang[2] -= M_PIf * okCwork.fdir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    NORMRAD(ang[2]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, okCwork.fofs[0], okCwork.fofs[1], fabs(okCwork.fofs[2]), 1.0f);
    sceVu0ApplyMatrix(pos, mat, loc);
    spd[0] = pos[0] - GameGbl.cam.posi[0];
    spd[1] = pos[1] - GameGbl.cam.posi[1];
    spd[2] = pos[2] - GameGbl.cam.posi[2];
    spd[0] /= okCwork.posdiv[0];
    spd[1] /= okCwork.posdiv[1];
    spd[2] /= okCwork.posdiv[2];
    GameGbl.cam.posi[0] += spd[0];
    GameGbl.cam.posi[1] += spd[1];
    GameGbl.cam.posi[2] += spd[2];
    vec[0] = klo->posi[0] - GameGbl.cam.posi[0];
    vec[1] = klo->posi[1] - GameGbl.cam.posi[1];
    vec[2] = klo->posi[2] - GameGbl.cam.posi[2];
    ee_square(pow, vec);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = 0.0 - atan2(vec[0], vec[2]);
    GameGbl.cam.ang[0] = ang[0];
    GameGbl.cam.ang[1] = ang[1];
    NORMRAD(GameGbl.cam.ang[0]);
    NORMRAD(GameGbl.cam.ang[1]);
    NORMRAD(GameGbl.cam.ang[2]);
}

void CamCCDCorePos(sceVu0FVECTOR spd, sceVu0FVECTOR base, sceVu0FVECTOR dir, sceVu0FVECTOR ofs) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;

    if (okCwork.ftz >= 0.0f) {
        vec[0] = spd[0];
        vec[1] = spd[1];
        vec[2] = spd[2];
    } else {
        vec[0] = -spd[0];
        vec[1] = -spd[1];
        vec[2] = -spd[2];
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, base[0], base[1], base[2], 1.0f);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * dir[0] / 180.0f;
    ang[1] += M_PIf * dir[1] / 180.0f;
    ang[2] -= M_PIf * dir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, ofs[0], ofs[1], fabs(ofs[2]), 1.0f);
    sceVu0ApplyMatrix(okCwork.getpos, mat, loc);
}

void CamCCDCorePos1(sceVu0FVECTOR spd, sceVu0FVECTOR base, sceVu0FVECTOR dir, sceVu0FVECTOR ofs) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;

    if (okCwork.ftz >= 0.0f) {
        vec[0] = spd[0];
        vec[1] = spd[1];
        vec[2] = spd[2];
    } else {
        vec[0] = -spd[0];
        vec[1] = -spd[1];
        vec[2] = -spd[2];
    }
    vec[0] = spd[0];
    vec[1] = spd[1];
    vec[2] = spd[2];
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, base[0], base[1], base[2], 1.0f);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = 0.0f;
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[0] += M_PIf * dir[0] / 180.0f;
    ang[1] += M_PIf * dir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    COPYVECTOR(okCwork.getang, ang);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    loc[0] = ofs[0];
    loc[1] = ofs[1];
    loc[2] = fabs(ofs[2]);
    loc[2] = ofs[2];
    loc[3] = 1.0f;
    sceVu0ApplyMatrix(okCwork.getpos, mat, loc);
}

void CamCCDCoreAng1(sceVu0FVECTOR spd, sceVu0FVECTOR dir) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR ang;

    if (okCwork.ftz >= 0.0f) {
        vec[0] = spd[0];
        vec[1] = spd[1];
        vec[2] = spd[2];
    } else {
        vec[0] = -spd[0];
        vec[1] = -spd[1];
        vec[2] = -spd[2];
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[1] = ang[2];
    ang[0] += M_PIf * dir[0] / 180.0f;
    ang[1] -= M_PIf * dir[1] / 180.0f;
    ang[2] = 0.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    COPYVECTOR(okCwork.getang, ang);
}

void func_001BF908(sceVu0FVECTOR base, sceVu0FVECTOR dir) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR ang;

    vec[0] = okCwork.getpos[0] - base[0];
    vec[1] = okCwork.getpos[1] - base[1];
    vec[2] = okCwork.getpos[2] - base[2];
    vec[3] = 1.0f;
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = atan2(vec[0], vec[2]);
    ang[2] = 0.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    COPYVECTOR(okCwork.getang, ang);
}

void func_001BFAB8(sceVu0FVECTOR spd, sceVu0FVECTOR base, sceVu0FVECTOR dir, sceVu0FVECTOR ofs) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;

    if (okCwork.ftz >= 0.0f) {
        vec[0] = spd[0];
        vec[1] = spd[1];
        vec[2] = spd[2];
    } else {
        vec[0] = -spd[0];
        vec[1] = -spd[1];
        vec[2] = -spd[2];
    }
    vec[1] = 0.0f;
    vec[3] = 1.0f;
    sceVu0Normalize(vec, vec);
    SETVECTOR(trs, base[0], base[1], base[2], 1.0f);
    ang[0] = 0.0f;
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * dir[0] / 180.0f;
    ang[1] += M_PIf * dir[1] / 180.0f;
    ang[2] -= M_PIf * dir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    NORMRAD(ang[2]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, ofs[0], ofs[1], fabs(ofs[2]), 1.0f);
    sceVu0ApplyMatrix(okCwork.getpos, mat, loc);
    ang[1] = ang[2];
    ang[2] = 0.0f;
    ang[3] = 0.0f;
    COPYVECTOR(okCwork.getang, ang);
}

void func_001BFDE8(sceVu0FVECTOR spd, sceVu0FVECTOR dir) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR ang;

    if (okCwork.ftz >= 0.0f) {
        vec[0] = spd[0];
        vec[1] = spd[1];
        vec[2] = spd[2];
    } else {
        vec[0] = -spd[0];
        vec[1] = -spd[1];
        vec[2] = -spd[2];
    }
    vec[1] = 0.0f;
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = 0.0f;
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * dir[0] / 180.0f;
    ang[1] += M_PIf * dir[1] / 180.0f;
    ang[2] -= M_PIf * dir[1] / 180.0f;
    ang[3] = 1.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    NORMRAD(ang[2]);
    ang[2] = 0.0f;
}

void CamCCDCore(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR spd;

    if (okCwork.ftz >= 0.0f) {
        if (okCwork.preflag == 1) {
            vec[0] = okCwork.spd[0];
            vec[1] = okCwork.spd[1];
            vec[2] = okCwork.spd[2];
        } else {
            vec[0] = objw->spd[0];
            vec[1] = objw->spd[1];
            vec[2] = objw->spd[2];
        }
    } else {
        if (okCwork.preflag == 1) {
            vec[0] = -okCwork.spd[0];
            vec[1] = -okCwork.spd[1];
            vec[2] = -okCwork.spd[2];
        } else {
            vec[0] = -objw->spd[0];
            vec[1] = -objw->spd[1];
            vec[2] = -objw->spd[2];
        }
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * okCwork.fdir[0] / 180.0f;
    ang[1] += M_PIf * okCwork.fdir[1] / 180.0f;
    ang[2] -= M_PIf * okCwork.fdir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, okCwork.fofs[0], okCwork.fofs[1], fabs(okCwork.fofs[2]), 1.0f);
    sceVu0ApplyMatrix(pos, mat, loc);
    COPYVECTOR(okCwork.getpos, pos);
    vec[0] = objw->posi[0] - GameGbl.cam.posi[0];
    vec[1] = objw->posi[1] - GameGbl.cam.posi[1];
    vec[2] = objw->posi[2] - GameGbl.cam.posi[2];
    ang[1] = ang[2];
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    spd[0] = ang[0] - GameGbl.cam.ang[0];
    spd[1] = ang[1] - GameGbl.cam.ang[1];
    spd[2] = 0.0f;
    NORMRAD(spd[0]);
    NORMRAD(spd[1]);
    COPYVECTOR(okCwork.getang, spd);
}

void CamAngFollow2(OBJWORK *objw) {
    sceVu0FVECTOR ang;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR spd;

    GameGbl.cam.posi[0] += (okCwork.tpos[0] - GameGbl.cam.posi[0]) / okCwork.posdiv[0];
    GameGbl.cam.posi[1] += (okCwork.tpos[1] - GameGbl.cam.posi[1]) / okCwork.posdiv[1];
    GameGbl.cam.posi[2] += (okCwork.tpos[2] - GameGbl.cam.posi[2]) / okCwork.posdiv[2];
    vec[0] = objw->posi[0] - GameGbl.cam.posi[0];
    vec[1] = objw->posi[1] - GameGbl.cam.posi[1];
    vec[2] = objw->posi[2] - GameGbl.cam.posi[2];
    ee_square(pow, vec);
    vec[3] = pow[0] + pow[2];
    vec[3] = ee_sqrt(vec[3]);
    ang[0] = atan2(vec[1], vec[3]);
    ang[1] = 0.0 - atan2(vec[0], vec[2]);
    ang[0] += M_PIf * okCwork.fdir[0] / 180.0f;
    ang[1] += M_PIf * okCwork.fdir[1] / 180.0f;
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    spd[0] = ang[0] - GameGbl.cam.ang[0];
    spd[1] = ang[1] - GameGbl.cam.ang[1];
    NORMRAD(spd[0]);
    NORMRAD(spd[1]);
    spd[0] /= okCwork.angdiv[0];
    spd[1] /= okCwork.angdiv[1];
    GameGbl.cam.ang[0] += spd[0];
    GameGbl.cam.ang[1] += spd[1];
    NORMRAD(GameGbl.cam.ang[0]);
    NORMRAD(GameGbl.cam.ang[1]);
}

void OkHandyCamMan(void) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *herow = klo->work;
    sceVu0FVECTOR COposi;
    sceVu0FVECTOR COang;
    sceVu0FVECTOR COdiv;
    static f32 ang;
    static f32 zoom;
    static f32 zoom2;
    static s32 time;
    f32 tmp;
    static f32 posofs;

    if (okCwork.trgptr != NULL) {
        switch (*(s32 *)okCwork.trgptr) {
            case 1:
                GameGbl.cam.mode = 7;
                okCwork.count = 0;
                abSetKiryuA();
                switch (okCwork.camJobMode) {
                    case 17:
                    case 20:
                    case 24:
                        CamCCDCore(klo);
                        okCwork.getpos[0] = (okCwork.getpos[0] - GameGbl.cam.posi[0]) / okCwork.time1;
                        okCwork.getpos[1] = (okCwork.getpos[1] - GameGbl.cam.posi[1]) / okCwork.time1;
                        okCwork.getpos[2] = (okCwork.getpos[2] - GameGbl.cam.posi[2]) / okCwork.time1;
                        okCwork.getang[0] = (okCwork.getang[0] - GameGbl.cam.ang[0]) / okCwork.time1;
                        okCwork.getang[1] = (okCwork.getang[1] - GameGbl.cam.ang[1]) / okCwork.time1;
                        okCwork.getang[2] = (okCwork.getang[2] - GameGbl.cam.ang[2]) / okCwork.time1;
                        // fall through
                    case 18:
                        if (!(okCwork.camSetFlag & 0x4000)) {
                            SETVECTOR(okCwork.posdiv, 16.0f, 16.0f, 16.0f, 0.0f);
                        }
                        if (!(okCwork.camSetFlag & 0x8000)) {
                            SETVECTOR(okCwork.angdiv, 16.0f, 16.0f, 16.0f, 0.0f);
                        }
                        if (!(okCwork.camSetFlag & 0x400)) {
                            SETVECTOR(okCwork.fofs, 0.0f, 0.0f, 300.0f, 1.0f);
                        }
                        if (!(okCwork.camSetFlag & 0x2000)) {
                            SETVECTOR(okCwork.tofs, 0.0f, 0.0f, 300.0f, 1.0f);
                        }
                        break;
                    default:
                        if (okCwork.camSetFlag & 2) {
                            COPYVECTOR(GameGbl.cam.posi, okCwork.fpos);
                        }
                        if (okCwork.camSetFlag & 1) {
                            COPYVECTOR(GameGbl.cam.ang, okCwork.fang);
                        }
                        if (!(okCwork.camSetFlag & 4)) {
                            SETVECTOR(okCwork.posdiv, 16.0f, 16.0f, 16.0f, 0.0f);
                        }
                        if (!(okCwork.camSetFlag & 8)) {
                            SETVECTOR(okCwork.angdiv, 16.0f, 16.0f, 16.0f, 0.0f);
                        }
                        if (!(okCwork.camSetFlag & 0x10)) {
                            SETVECTOR(okCwork.ofs, 0.0f, 0.0f, 300.0f, 1.0f);
                        }
                        break;
                }
                okCwork.act_mode = 0;
                // fall through
            default:
                if (okCwork.camJobMode == 32) {
                    return;
                }
                GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
                switch (okCwork.camJobMode) {
                    case 17:
                    case 18:
                        if (okCwork.time1 > okCwork.count) {
                            if (okCwork.camSetFlag & 0x100) {
                                GameGbl.cam.posi[0] += okCwork.fpspd[0];
                                GameGbl.cam.posi[1] += okCwork.fpspd[1];
                                GameGbl.cam.posi[2] += okCwork.fpspd[2];
                            }
                            if (okCwork.camSetFlag & 0x200) {
                                GameGbl.cam.ang[0] += okCwork.faspd[0];
                                GameGbl.cam.ang[1] += okCwork.faspd[1];
                                GameGbl.cam.ang[2] += okCwork.faspd[2];
                            }
                            break;
                        }
                        if (okCwork.time3 <= okCwork.count) {
                            okCwork.fofs[0] += okCwork.ospd[0];
                            okCwork.fofs[1] += okCwork.ospd[1];
                            okCwork.fofs[2] += okCwork.ospd[2];
                            okCwork.fdir[0] += okCwork.dspd[0];
                            okCwork.fdir[1] += okCwork.dspd[1];
                            okCwork.fdir[2] += okCwork.dspd[2];
                        }
                        if (okCwork.camJobMode == 17) {
                            CamCCD2(klo);
                        }
                        break;
                    case 20:
                    case 24:
                        switch (okCwork.act_mode) {
                            case 0:
                                if (okCwork.time0 > okCwork.count) {
                                    break;
                                }
                                okCwork.act_mode++;
                                // fall through
                            case 1:
                                if (okCwork.camSetFlag & 0x100) {
                                    GameGbl.cam.posi[0] += okCwork.fpspd[0];
                                    GameGbl.cam.posi[1] += okCwork.fpspd[1];
                                    GameGbl.cam.posi[2] += okCwork.fpspd[2];
                                }
                                if (okCwork.camSetFlag & 0x200) {
                                    GameGbl.cam.ang[0] += okCwork.faspd[0];
                                    GameGbl.cam.ang[1] += okCwork.faspd[1];
                                    GameGbl.cam.ang[2] += okCwork.faspd[2];
                                }
                                if (okCwork.time0 + okCwork.time1 <= okCwork.count) {
                                    okCwork.act_mode++;
                                }
                                break;
                            case 2:
                                if (okCwork.time2 > okCwork.count) {
                                    break;
                                }
                                okCwork.act_mode++;
                                // fall through
                            case 3:
                                okCwork.fofs[0] += okCwork.ospd[0];
                                okCwork.fofs[1] += okCwork.ospd[1];
                                okCwork.fofs[2] += okCwork.ospd[2];
                                okCwork.fdir[0] += okCwork.dspd[0];
                                okCwork.fdir[1] += okCwork.dspd[1];
                                okCwork.fdir[2] += okCwork.dspd[2];
                                if (okCwork.time3 + okCwork.time2 <= okCwork.count) {
                                    okCwork.act_mode++;
                                }
                                break;
                            case 4:
                                if (okCwork.time4 > okCwork.count) {
                                    break;
                                }
                                okCwork.act_mode++;
                                // fall through
                            case 5:
                                okCwork.fofs[0] += okCwork.ospd[0];
                                okCwork.fofs[1] += okCwork.ospd[1];
                                okCwork.fofs[2] += okCwork.ospd[2];
                                okCwork.fdir[0] += okCwork.dspd[0];
                                okCwork.fdir[1] += okCwork.dspd[1];
                                okCwork.fdir[2] += okCwork.dspd[2];
                                if (okCwork.time4 + okCwork.time5 <= okCwork.count) {
                                    okCwork.act_mode++;
                                }
                                break;
                        }
                        switch (okCwork.act_mode) {
                            case 0:
                            case 1:
                                break;
                            default:
                                switch (okCwork.camJobMode) {
                                    case 20:
                                        CamCCD2(klo);
                                        break;
                                    case 24:
                                        CamCCD4(klo);
                                        break;
                                }
                                break;
                        }
                        break;
                }
                if (okCwork.time <= okCwork.count) {
                    switch (okCwork.camJobMode) {
                        case 1:
                            CamCCD(klo);
                            break;
                        case 2:
                            CamAngFollow(klo);
                            break;
                        case 3:
                            break;
                        case 18:
                            CamAngFollow2(klo);
                            break;
                    }
                }
                okCwork.count++;
                break;
            case 2:
                abDeleteKiryuA();
                CamInitThr(klo);
                CamRelease(okCwork.retdiv);
                okCwork.trgptr = NULL;
                break;
        }
        return;
    }

    CamGetPrm(COposi, COang, COdiv);
    switch (okCwork.DirectCam) {
        case 1:
            time = 0;
            abSetKiryuA();
            GameGbl.cam.mode = 6;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[2] = 170.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            okCwork.DirectCam = 2;
            break;
        case 2:
            GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[1] = -12.0f;
            COposi[2] = 170.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            herow->jumpspd_limit = 20.0f;
            if (herow->yuka_hit && time > 6) {
                herow->jumpspd_limit = 8.0f;
                CamRelease(32.0f);
                okCwork.DirectCam = -1;
                abDeleteKiryuA();
            }
            time++;
            break;
        case 3:
            time = 0;
            abSetKiryuA();
            GameGbl.cam.mode = 6;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[2] = 220.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 8.0f;
            CamExtCtrl(COposi, COang, COdiv);
            okCwork.DirectCam = 4;
            break;
        case 4:
            GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[1] = -12.0f;
            COposi[2] = 220.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 8.0f;
            CamExtCtrl(COposi, COang, COdiv);
            herow->jumpspd_limit = 20.0f;
            if (herow->yuka_hit && time > 6) {
                herow->jumpspd_limit = 8.0f;
                CamRelease(32.0f);
                okCwork.DirectCam = -1;
                abDeleteKiryuA();
            }
            time++;
            break;
        case 5:
            time = 0;
            abSetKiryuA();
            GameGbl.cam.mode = 6;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[2] = 200.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            okCwork.DirectCam = 6;
            break;
        case 6:
            GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[1] = -12.0f;
            COposi[2] = 200.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            herow->jumpspd_limit = 20.0f;
            if (herow->yuka_hit && time > 6) {
                herow->jumpspd_limit = 8.0f;
                CamRelease(32.0f);
                okCwork.DirectCam = -1;
                abDeleteKiryuA();
            }
            time++;
            break;
        case 7:
            time = 0;
            abSetKiryuA();
            GameGbl.cam.mode = 6;
            if (COang[0] < 1.2217302f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.2217302f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[2] = 250.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            okCwork.DirectCam = 8;
            break;
        case 8:
            GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
            if (COang[0] < 1.2217302f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.2217302f;
            }
            COposi[0] = COposi[1] = 0.0f;
            COposi[1] = -12.0f;
            COposi[2] = 250.0f;
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            herow->jumpspd_limit = 20.0f;
            if (herow->yuka_hit && time > 6) {
                herow->jumpspd_limit = 8.0f;
                CamRelease(32.0f);
                okCwork.DirectCam = -1;
                abDeleteKiryuA();
            }
            time++;
            break;
        case 11:
            ang = 0.0f;
            zoom = 0.0f;
            GameGbl.cam.mode = 6;
            COposi[0] = COposi[1] = 0.0f;
            // fall through
        case 12:
            GameGbl.cam.scr_z += (480.0f - GameGbl.cam.scr_z) / 16.0f;
            ang += -0.002;
            zoom += -0.9f;
            if (COang[0] > -1.3744465f) {
                COang[0] += ang;
            } else {
                COang[0] = -1.3744465f;
            }
            if (COposi[2] > 100.0f) {
                COposi[2] += zoom;
            } else {
                COposi[2] = 65.0f;
            }
            COposi[0] = 0.0f;
            COposi[1] -= 0.25f;
            if (COposi[1] < -20.0f) {
                COposi[1] = -20.0f;
            }
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            zoom2 = 1.0f;
            break;
        case 13:
            if (COposi[2] > 50.0f) {
                COposi[2] -= zoom2;
            }
            COposi[0] = 0.0f;
            COposi[1] = -20.0f;
            zoom2 -= 0.035f;
            CamExtCtrl(COposi, COang, COdiv);
            zoom = 0.0f;
            ang = 0.0f;
            break;
        case 14:
            ang += -0.001;
            if (COang[0] > -1.4726212f) {
                COang[0] += ang;
            }
            COposi[2] += zoom;
            zoom += 0.1f;
            COposi[0] = 0.0f;
            COposi[1] += 0.75f;
            if (COposi[1] > 0.0f) {
                COposi[1] = 0.0f;
            }
            CamExtCtrl(COposi, COang, COdiv);
            time = 0;
            break;
        case 15:
            if (COang[0] < 1.3744465f) {
                COang[0] += 0.032724917f;
            } else {
                COang[0] = 1.3744465f;
            }
            if (COposi[2] < 200.0f) {
                COposi[2] += 2.0f;
            } else {
                COposi[2] = 200.0f;
            }
            COposi[0] = COposi[1] = 0.0f;
            tmp = -64.0f * sinf(M_PIf * ((COang[0] - -1.3744465f) / 2.748893f));
            COposi[1] += (tmp - COposi[1]) / 1.2f;
            posofs = COposi[1];
            COdiv[0] = COdiv[1] = COdiv[2] = 4.0f;
            CamExtCtrl(COposi, COang, COdiv);
            time++;
            break;
        case 16:
            if (COang[0] < 1.1868237f) {
                COang[0] += M_PI_32f;
            } else {
                COang[0] = 1.1868237f;
            }
            COposi[0] = COposi[1] = 0.0f;
            if (COposi[2] < 200.0f) {
                COposi[2] += 2.0f;
            } else {
                COposi[2] = 200.0f;
            }
            COdiv[0] = COdiv[1] = COdiv[2] = 16.0f;
            CamExtCtrl(COposi, COang, COdiv);
            herow->jumpspd_limit = 20.0f;
            if (herow->yuka_hit) {
                herow->jumpspd_limit = 8.0f;
                CamRelease(32.0f);
                okCwork.DirectCam = -1;
                abDeleteKiryuA();
            }
            break;
    }
}

void CamCCD(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR trs;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR spd;

    if (okCwork.ofs[2] >= 0.0f) {
        vec[0] = objw->spd[0];
        vec[1] = objw->spd[1];
        vec[2] = objw->spd[2];
    } else {
        vec[0] = -objw->spd[0];
        vec[1] = -objw->spd[1];
        vec[2] = -objw->spd[2];
    }
    sceVu0Normalize(vec, vec);
    ee_square(pow, vec);
    SETVECTOR(trs, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    ang[0] = atan2(vec[1], ee_sqrt_xz_f12_noreorder(pow));
    ang[1] = atan2(vec[0], vec[2]) + M_PIf;
    ang[2] = 0.0 - atan2(vec[0], vec[2]);
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixX(mat, mat, ang[0]);
    sceVu0RotMatrixY(mat, mat, ang[1]);
    sceVu0TransMatrix(mat, mat, trs);
    SETVECTOR(loc, okCwork.ofs[0], okCwork.ofs[1], fabs(okCwork.ofs[2]), 1.0f);
    sceVu0ApplyMatrix(pos, mat, loc);
    spd[0] = pos[0] - GameGbl.cam.posi[0];
    spd[1] = pos[1] - GameGbl.cam.posi[1];
    spd[2] = pos[2] - GameGbl.cam.posi[2];
    spd[0] /= okCwork.posdiv[0];
    spd[1] /= okCwork.posdiv[1];
    spd[2] /= okCwork.posdiv[2];
    GameGbl.cam.posi[0] += spd[0];
    GameGbl.cam.posi[1] += spd[1];
    GameGbl.cam.posi[2] += spd[2];
    vec[0] = objw->posi[0] - GameGbl.cam.posi[0];
    vec[1] = objw->posi[1] - GameGbl.cam.posi[1];
    vec[2] = objw->posi[2] - GameGbl.cam.posi[2];
    ang[1] = ang[2];
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    spd[0] = ang[0] - GameGbl.cam.ang[0];
    spd[1] = ang[1] - GameGbl.cam.ang[1];
    NORMRAD(spd[0]);
    NORMRAD(spd[1]);
    spd[0] /= okCwork.angdiv[0];
    spd[1] /= okCwork.angdiv[1];
    GameGbl.cam.ang[0] += spd[0];
    GameGbl.cam.ang[1] += spd[1];
    NORMRAD(GameGbl.cam.ang[0]);
    NORMRAD(GameGbl.cam.ang[1]);
}

void CamAngFollow(OBJWORK *objw) {
    sceVu0FVECTOR ang;
    sceVu0FVECTOR pow;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR spd;

    vec[0] = objw->posi[0] - GameGbl.cam.posi[0];
    vec[1] = objw->posi[1] - GameGbl.cam.posi[1];
    vec[2] = objw->posi[2] - GameGbl.cam.posi[2];
    // Retail executes the move into s0 in the delay slot of fptodp at 0x1C2190.
    ee_square_noreorder(pow, vec);
    ang[0] = atan2(vec[1], ee_sqrt_xz_f12(pow));
    ang[1] = 0.0 - atan2(vec[0], vec[2]);
    NORMRAD(ang[0]);
    NORMRAD(ang[1]);
    spd[0] = ang[0] - GameGbl.cam.ang[0];
    spd[1] = ang[1] - GameGbl.cam.ang[1];
    NORMRAD(spd[0]);
    NORMRAD(spd[1]);
    spd[0] /= okCwork.angdiv[0];
    spd[1] /= okCwork.angdiv[1];
    GameGbl.cam.ang[0] += spd[0];
    GameGbl.cam.ang[1] += spd[1];
    NORMRAD(GameGbl.cam.ang[0]);
    NORMRAD(GameGbl.cam.ang[1]);
}
