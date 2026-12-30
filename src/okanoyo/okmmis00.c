#include "hoshino/h_gamesnd.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzwk.h"
#include <ee_vu0.h>
#include <math.h>
#include <stdlib.h>

extern void DrawD(OBJWORK *objw);
extern void func_002C8440(sceVu0FVECTOR pos);
extern void func_002632C8(sceVu0FVECTOR pos, sceVu0FVECTOR area, f32 scale, s32 num);
extern void InitModelMisl(OBJWORK *objw, tOBJECT2 **hOp);
extern void DeleteModelMisl(OBJWORK *objw, tOBJECT2 *hOp);
extern OBJWORK *OkBalloonHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit);

void OkFreeOBJWORKMini(OBJWORK *objw) {
    freemem(objw->work);
    if (objw->prim != NULL) {
        freemem(objw->prim);
    }
    objw->stat0 = 0;
}

f32 getMoveTime(f32 v0, f32 y, f32 g) {
    f32 root = ee_sqrt_a2(v0 * v0 + (2.0f * g) * y);
    f32 t1 = (-v0 + root) / g;
    f32 t2 = (-v0 - root) / g;

    return fabs(t1 * g < t2 * g ? t2 : t1);
}

void getrouteRectangular(sceVu0FVECTOR vec, sceVu0FVECTOR ret) {
    sceVu0FVECTOR tmp;
    tmp[0] = vec[0];
    tmp[2] = vec[2];
    tmp[1] = 0.0f;
    tmp[3] = 1.0f;
    sceVu0Normalize(tmp, tmp);
    ret[0] = tmp[2];
    ret[2] = tmp[0];
}

// M_Msil00
void func_001D8BF8(OBJWORK *objw) {
    ZM_WORK *zmw;
    s32 i;
    s32 rnd0;
    sceVu0FVECTOR pos;
    f32 t;
    sceVu0FVECTOR tmp;
    RT_WRK rtw;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR loc;
    sceVu0FVECTOR ofs[12] = {
        { 28, -32, -6, 1 }, { -28, -32, -6, 1 },
        { 32, -32, -6, 1 }, { -32, -32, -6, 1 },
        { 28, -40, -4, 1 }, { -28, -24, -12, 1 },
        { 32, -40, -4, 1 }, { -32, -24, -12, 1 },
        { 28, -24, -12, 1 }, { -28, -40, -4, 1 },
        { 32, -24, -12, 1 }, { -32, -40, -4, 1 }
    };
    OBJWORK *klo = GameGbl.klonoa;
    s16 hitflag;

    if (!objw->bun0) {
        objw->draw = DrawD;
        objw->reg0 = 0;
        objw->reg4 = objw->bun1;
        objw->reg5 = (s32)getmem(sizeof(ZM_WORK) * objw->reg4);
        zmw = (ZM_WORK *)objw->reg5;
        if (objw->reg6 != -1) {
            for (i = 0; i < objw->reg4; i++, zmw++) {
                rnd0 = rand() % objw->reg1 - objw->reg1 / 2;
                sceVu0UnitMatrix(mat);
                sceVu0RotMatrixX(mat, mat, objw->rot[0]);
                sceVu0RotMatrixY(mat, mat, objw->rot[1]);
                sceVu0TransMatrix(mat, mat, objw->posi);
                SETVECTOR(loc, ofs[i][0], ofs[i][1], ofs[i][2], 1.0f);
                sceVu0ApplyMatrix(zmw->pos, mat, loc);
                if (i < 2) {
                    func_002C8440(zmw->pos);
                }
                zmw->rtw.rtp = GetMichiAdrs(objw->reg2);
                zmw->pad2 = rnd0;
                SetMichinori(&zmw->rtw, objw->reg3 + zmw->pad2);
                MichiPosi(&zmw->rtw, pos);
                zmw->vec[1] = objw->spd[1];
                sceVu0CopyVector(objw->ang, pos);
                if (objw->spd[1] < 0.0f) {
                    objw->spd[3] = 0.2f;
                } else {
                    objw->spd[3] = -0.2f;
                }
                t = getMoveTime(zmw->vec[1], pos[1] - zmw->pos[1], objw->spd[3]);
                zmw->pad1 = -i;
                zmw->pad2 += objw->reg3 - objw->reg7;
                zmw->pad2 /= t;
                SetMichinori(&zmw->rtw, objw->reg7);
                zmw->pad4 = (ofs[i][0] - (rand() % 960 / 10.0f - 48.0f)) / t;
                zmw->pad3 = 0.0f;
                zmw->pos[3] = M_PIf / 10.0f;
                zmw->vec[3] = 0.0f;
                NORMRAD(zmw->pos[3]);
            }
        } else {
            rtw.rtp = GetMichiAdrs(objw->reg2);
            SetMichinori(&rtw, objw->reg3);
            for (i = 0; i < objw->reg4; i++, zmw++) {
                sceVu0UnitMatrix(mat);
                sceVu0RotMatrixX(mat, mat, objw->rot[0]);
                sceVu0RotMatrixY(mat, mat, objw->rot[1]);
                sceVu0TransMatrix(mat, mat, objw->posi);
                COPYVECTOR(loc, ofs[i]);
                sceVu0ApplyMatrix(zmw->pos, mat, loc);
                if (i < 2) {
                    func_002C8440(zmw->pos);
                }
                zmw->pad2 = rand() % objw->reg1 - objw->reg1 / 2;
                zmw->vec[1] = objw->spd[1];
                MichiMove(&rtw, zmw->pad2);
                MichiPosi(&rtw, pos);
                MichiMove(&rtw, -zmw->pad2);
                if (objw->spd[1] < 0.0f) {
                    objw->spd[3] = 0.2f;
                } else {
                    objw->spd[3] = -0.2f;
                }
                t = getMoveTime(zmw->vec[1], pos[1] - zmw->pos[1], objw->spd[3]);
                zmw->pad1 = -i;
                zmw->vec[0] = (pos[0] - zmw->pos[0]) / t;
                zmw->vec[2] = (pos[2] - zmw->pos[2]) / t;
                zmw->pos[3] = M_PIf / 10.0f;
                zmw->vec[3] = 0.0f;
                NORMRAD(zmw->pos[3]);
            }
        }
        objw->dummy = t;
        zmw = (ZM_WORK *)objw->reg5;
        for (i = 0; i < objw->reg4; i++, zmw++) {
            zmw->hOp = NULL;
            InitModelMisl(objw, &zmw->hOp);
        }
        objw->rtw.rtp = GetMichiAdrs(objw->reg2);
        SetMichinori(&objw->rtw, objw->reg3);
        MichiPosi(&objw->rtw, pos);
        objw->freg0 = pos[0];
        objw->freg1 = pos[1] - 20.0f;
        objw->freg2 = pos[2];
        objw->bun0++;
    }

    zmw = (ZM_WORK *)objw->reg5;
    if (objw->reg0 == objw->dummy - 4) {
        sceVu0FVECTOR area;
        area[1] = 0.0f;
        area[0] = area[2] = 64.0f;
        pos[0] = objw->freg0;
        pos[1] = objw->freg1;
        pos[2] = objw->freg2;
        if (!objw->pad0) {
            func_002632C8(pos, area, 4.0f, 6);
        }
        hSeKeyOn(0xC80C802A0B401, pos, 0);
    }
    if (objw->reg0 > objw->dummy - 4 && objw->reg0 < objw->dummy + 4) {
        HITTBL2 misl_range = { 32.0f, 0.0f, 37.0f, 0.0f };

        OkBalloonHitCheckGeneral(objw->ang, &misl_range);
        if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, &misl_range))) {
            klo->hitram |= hitflag;
        }
    }

    {
        static const HITTBL2 missile = { 13.0f, -5.0f, 28.0f, 0.0f };

        // Each missile path has its own range and vector, as in okmmis01.c.
        // Only the route path tests a ray here. The last vector is inferred
        // from the gap between the world range at sp+0x180 and s0 at sp+0x1A0.
        HITTBL2 route_range;
        sceVu0FVECTOR route_vec;
        HITTBL2 world_range;
        sceVu0FVECTOR world_vec;

        if (objw->reg6 != -1) {
            i = 0;
            while (i < objw->reg4) {
                s16 hitflag;

                route_range = missile;
                if (zmw->pad1 >= 0) {
                    zmw->vec[0] = zmw->pos[0];
                    zmw->vec[2] = zmw->pos[2];
                    MichiMove(&zmw->rtw, zmw->pad2);
                    MichiPosiXZ(&zmw->rtw, zmw->pos);
                    GetMichiVec(&zmw->rtw, tmp);
                    getrouteRectangular(tmp, tmp);
                    zmw->pos[0] += tmp[0] * zmw->pad3;
                    zmw->pos[2] += tmp[2] * zmw->pad3;
                    zmw->pad3 += zmw->pad4;
                    zmw->pos[1] += zmw->vec[1];
                    zmw->vec[1] += objw->spd[3];
                    SETVECTOR(route_vec, tmp[0] * zmw->pad3, zmw->vec[1], tmp[2] * zmw->pad3, 1.0f);
                    if (objw->pad0 && RayCrsJudgzN(zmw->pos, route_vec) < 20.0f) {
                        zmw->vec[1] *= -0.75f;
                    }
                    OkBalloonHitCheckGeneral(zmw->pos, &route_range);
                    if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, &route_range))) {
                        klo->hitram |= hitflag;
                    }
                    zmw->vec[0] -= zmw->pos[0];
                    zmw->vec[2] -= zmw->pos[2];
                    zmw->vec[0] *= -1.0f;
                    zmw->vec[2] *= -1.0f;
                    zmw->vec[3] += zmw->pos[3];
                    NORMRAD(zmw->vec[3]);
                }
                i++;
                zmw->pad1++;
                zmw++;
            }
        } else {
            i = 0;
            while (i < objw->reg4) {
                s16 hitflag;
                OBJWORK *klo;

                world_range = missile;
                klo = GameGbl.klonoa;
                if (zmw->pad1 >= 0) {
                    zmw->pos[0] += zmw->vec[0];
                    zmw->pos[2] += zmw->vec[2];
                    zmw->pos[1] += zmw->vec[1];
                    zmw->vec[1] += objw->spd[3];
                    if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, &world_range))) {
                        klo->hitram |= hitflag;
                    }
                    zmw->vec[3] += zmw->pos[3];
                    NORMRAD(zmw->vec[3]);
                }
                i++;
                zmw->pad1++;
                zmw++;
            }
        }
    }

    if (objw->reg0 > 118) {
        zmw = (ZM_WORK *)objw->reg5;
        for (i = 0; i < objw->reg4; i++, zmw++) {
            DeleteModelMisl(objw, zmw->hOp);
            freemem(zmw->hOp);
            zmw->hOp = NULL;
        }
        OkFreeOBJWORKMini(objw);
        freemem((void *)objw->reg5);
    } else {
        OkZSe(objw, 130);
        objw->reg0++;
    }
}
