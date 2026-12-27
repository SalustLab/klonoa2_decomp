#include "nakano/raycrs.h"
#include "okanoyo/okzwk.h"
#include "nakano/route.h"
#include <stdlib.h>
#include "okanoyo/okio.h"
#include <ee_vu0.h>

extern void DrawD2(OBJWORK *objw);
extern void DrawD2M(OBJWORK *objw);
extern void OkFreeOBJWORKMini(OBJWORK *objw);
extern ROUTE *OkGetMichiAdrs(s32 rno);
extern void func_002C8440(sceVu0FVECTOR pos);
extern void abSetShabonWave(sceVu0FVECTOR pos, f32 scale);
extern void InitModelMisl(OBJWORK *objw, tOBJECT2 **hOp);
extern void DeleteModelMisl(OBJWORK *objw, tOBJECT2 *hOp);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *hit);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);

void OkSetv0Speed(sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR spd, sceVu0FVECTOR gravity, s32 time, s32 width, f32 g) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR params;
    sceVu0IVECTOR values;
    sceVu0FMATRIX mat;
    f32 dy;

    values[0] = time;
    values[1] = width;
    values[2] = (s32)g;
    values[3] = 1;
    ee_itof0(params, values);
    spd[0] = (p1[0] - p0[0]) / time;
    spd[2] = (p1[2] - p0[2]) / values[0];
    if (width) {
        vec[0] = (params[1] * 2.0f) / (params[0] * 0.5f);
        vec[1] = 0.0f;
        vec[2] = 0.0f;
        rot[0] = -_atan2(p1[1] - p0[1], OkGetDistanceXZ(p1, p0));
        rot[1] = _atan2(p1[0] - p0[0], p1[2] - p0[2]);
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, rot[1]);
        sceVu0RotMatrixX(mat, mat, rot[0]);
        sceVu0ApplyMatrix(vec, mat, vec);
        gravity[0] = -vec[0] / (params[0] * 0.5f);
        gravity[2] = -vec[2] / (params[0] * 0.5f);
        spd[0] += vec[0];
        spd[2] += vec[2];
    } else {
        gravity[0] = 0.0f;
        gravity[2] = 0.0f;
    }
    dy = p1[1] - p0[1];
    spd[1] = -(g * params[0] * 0.5f) + dy / params[0];
    gravity[1] = g;
}

static f32 OkZakoMislYofs(s32 tekipic) {
    switch (tekipic) {
        case 49: return 60.0f;
        case 50: return 240.0f;
        case 51: return 20.0f;
        default: return 20.0f;
    }
}

// OkMislWorldInit
static void func_001D9928(ZM_WORK *zmw, OBJWORK *oya, s32 trno, s32 tmcn, s32 rndw, s32 time, f32 g, s32 cnt) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR gravity;
    RT_WRK rtw;
    ZAKO_COMMON *zakow = oya->work;

    rtw.rtp = OkGetMichiAdrs(trno);
    zmw->pos[0] = oya->posi[0];
    zmw->pos[2] = oya->posi[2];
    zmw->pos[1] = oya->posi[1] - OkZakoMislYofs(zakow->tekipic);
    zmw->pad2 = rand() % rndw - rndw / 2;
    SetMichinori(&rtw, (tmcn + zmw->pad2) << 12);
    MichiPosi(&rtw, pos);
    if (g == 0.0f) {
        pos[1] = zmw->pos[1];
    }
    if (zakow->tekipic == 51) {
        if (cnt == 0) {
            abSetShabonWave(zmw->pos, 40.0f);
        }
    } else if (cnt == 0) {
        func_002C8440(zmw->pos);
    }
    OkSetv0Speed(zmw->pos, pos, zmw->vec, gravity, time, 0, g);
}

// OkMislWorldMove
static void func_001D9A90(OBJWORK *objw, ZM_WORK *zmw, f32 g, s32 type, s32 time) {
    HITTBL2 misl_range = { 13.0f, -5.0f, 28.0f, 0.0f };
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pos;
    s32 pic;
    s16 hitflag;

    if (zmw->pad1 > 0) {
        if ((type & 0x20) && zmw->pad1 == time) {
            zmw->vec[0] *= -1.0f;
            zmw->vec[1] *= -1.0f;
            zmw->vec[2] *= -1.0f;
        }
        zmw->pos[0] += zmw->vec[0];
        zmw->pos[1] += zmw->vec[1];
        zmw->pos[2] += zmw->vec[2];
        SETVECTOR(vec, zmw->vec[0], zmw->vec[1], zmw->vec[2], 1.0f);
        SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
        zmw->vec[1] += g;
        if ((type & 0x10) && RayCrsJudgzN(pos, vec) < 20.0f) {
            zmw->vec[1] *= -0.75f;
            OkSeOnReq(objw, 65);
        }
        switch (objw->pad0 & 0xF0) {
            case 0x10: pic = 94; break;
            case 0x90: pic = 98; break;
            case 0x20: pic = 95; break;
            case 0x40: pic = 96; break;
            default: pic = 93; break;
        }
        if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, OkZakoDefHITTBL2(pic)))) {
            klo->hitram |= hitflag;
        }
        zmw->vec[3] += zmw->pos[3];
        zmw->rot[2] += zmw->rot[3];
        NORMRAD(zmw->rot[2]);
        NORMRAD(zmw->vec[3]);
    }
}

// OkMislRouteInit
static void func_001D9D18(ZM_WORK *zmw, OBJWORK *oya, s32 trno, s32 mcnofs, s32 rndw, s32 time, f32 g, s32 cnt) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR gravity;
    // The same three local slots as WorldInit, with the embedded route used here.
    RT_WRK rtw;
    ZAKO_COMMON *zakow = oya->work;
    s32 rnd = rand() % rndw - rndw / 2;

    zmw->pad2 = (mcnofs + rnd) / time << 12;
    zmw->rtw.rtp = GetMichiAdrs(trno);
    SetMichinori(&zmw->rtw, ((mcnofs + rnd) << 12) + oya->rtw.mcn);
    MichiPosi(&zmw->rtw, pos);
    SetMichinori(&zmw->rtw, oya->rtw.mcn);
    MichiPosiXZ(&zmw->rtw, zmw->pos);
    zmw->pos[1] = oya->posi[1] - OkZakoMislYofs(zakow->tekipic);
    if (g == 0.0f) {
        pos[1] = zmw->pos[1];
    }
    if (zakow->tekipic == 51) {
        if (cnt == 0) {
            abSetShabonWave(zmw->pos, 40.0f);
        }
    } else if (cnt == 0) {
        func_002C8440(zmw->pos);
    }
    OkSetv0Speed(zmw->pos, pos, zmw->vec, gravity, time, 0, g);
}

// OkMislRouteMove
static void func_001D9EA8(OBJWORK *objw, ZM_WORK *zmw, f32 g, s32 type, s32 time) {
    HITTBL2 misl_range = { 13.0f, -5.0f, 28.0f, 0.0f };
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pos;
    s32 pic;
    s16 hitflag;

    if (zmw->pad1 > 0) {
        SETVECTOR(vec, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
        if ((type & 0x20) && zmw->pad1 == time) {
            zmw->pad2 *= -1;
        }
        MichiMove(&zmw->rtw, zmw->pad2);
        MichiPosiXZ(&zmw->rtw, zmw->pos);
        zmw->pos[1] += zmw->vec[1];
        SETVECTOR(vec, zmw->pos[0] - vec[0], zmw->pos[1] - vec[1], zmw->pos[2] - vec[2], 1.0f);
        SETVECTOR(pos, zmw->pos[0], zmw->pos[1], zmw->pos[2], 1.0f);
        zmw->vec[1] += g;
        if (type & 0x10) {
            f32 dist = RayCrsJudgzN(pos, vec);
            if (dist < 20.0f) {
                zmw->vec[1] *= -0.5f;
                zmw->pos[1] += dist;
                OkSeOnReq(objw, 65);
            }
        }
        switch (objw->pad0 & 0xF0) {
            case 0x10: pic = 94; break;
            case 0x90: pic = 98; break;
            case 0x20: pic = 95; break;
            case 0x40: pic = 96; break;
            default: pic = 93; break;
        }
        if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, OkZakoDefHITTBL2(pic)))) {
            klo->hitram |= hitflag;
        }
        zmw->vec[3] += zmw->pos[3];
        zmw->rot[2] += zmw->rot[3];
        NORMRAD(zmw->rot[2]);
        NORMRAD(zmw->vec[3]);
    }
}

void M_Msil01(OBJWORK *objw) {
    ZM_WORK *zmw;
    OBJWORK *oya = *(OBJWORK **)&objw->freg2;
    ZAKO_COMMON *zakow = objw->work;
    s32 i, time;
    sceVu0FVECTOR pos;

    if (objw->bun0 == 0) {
        objw->draw = DrawD2;
        objw->drmir = DrawD2M;
        objw->reg0 = 0;
        objw->reg4 = objw->bun1;
        objw->reg5 = (s32)getmem(sizeof(ZM_WORK) * objw->reg4);
        zmw = (ZM_WORK *)objw->reg5;
        for (i = 0; i < objw->reg4; i++, zmw++) {
            zmw->pad1 = 0;
            zmw->hOp = NULL;
            zmw->vec[3] = 0.0f;
            if ((objw->pad0 & 0xF0) == 0x20) {
                zmw->pos[3] = M_PI_8f;
            }
        }
        *(s32 *)&objw->freg0 = *(s32 *)&objw->freg1;
        objw->bun0++;
    }

    time = objw->dummy;
    zmw = (ZM_WORK *)objw->reg5;
    if (*(s32 *)&objw->freg0 == *(s32 *)&objw->freg1 && oya && oya->stat0) {
        for (i = 0; i < objw->reg4; i++, zmw++) {
            if (!zmw->pad1) {
                if (objw->pad0 & 2) {
                    func_001D9928(zmw, oya, objw->reg2, objw->reg3, objw->reg1, time, objw->spd[3], i);
                } else {
                    func_001D9D18(zmw, oya, objw->reg2, objw->reg3, objw->reg1, time, objw->spd[3], i);
                }
                if (i == 0) {
                    sceVu0CopyVector(objw->posi, zmw->pos);
                }
                InitModelMisl(objw, &zmw->hOp);
                OkSeOnReq(objw, 64);
                zmw->pad1 = 1;
                *(s32 *)&objw->freg0 = 0;
                break;
            }
        }
    } else {
        (*(s32 *)&objw->freg0)++;
    }

    zmw = (ZM_WORK *)objw->reg5;
    for (i = 0; i < objw->reg4; i++, zmw++) {
        if (objw->pad0 & 2) {
            func_001D9A90(objw, zmw, objw->spd[3], objw->pad0, time);
        } else {
            func_001D9EA8(objw, zmw, objw->spd[3], objw->pad0, time);
        }
        if (i == 0) {
            sceVu0CopyVector(objw->posi, zmw->pos);
        }
        if (zmw->pad1 == objw->stat) {
            sceVu0FVECTOR effect_pos;
            sceVu0CopyVector(effect_pos, zmw->pos);
            effect_pos[3] = 1.0f;
            abSetShabonWave(effect_pos, 20.0f);
            zmw->pad1 = -1000;
        }
        if (zmw->pad1 > 0) {
            zmw->pad1++;
        }
    }

    if (objw->reg0 > objw->stat + 120 || ((objw->pad0 & 0x20) && objw->reg0 > objw->stat)) {
        zmw = (ZM_WORK *)objw->reg5;
        OkSeOffReq(objw, 64);
        OkZSe(objw, zakow->tekipic);
        for (i = 0; i < objw->reg4; i++, zmw++) {
            if (zmw->hOp) {
                DeleteModelMisl(objw, zmw->hOp);
                freemem(zmw->hOp);
                zmw->hOp = NULL;
            }
        }
        freemem((void *)objw->reg5);
        OkFreeOBJWORKMini(objw);
    } else {
        OkZSe(objw, zakow->tekipic);
        objw->reg0++;
    }
}
