#include "nakano/raycrs.h"
#include "okanoyo/okzwk.h"
#include "nakano/route.h"
#include <stdlib.h>

extern ROUTE *OkGetMichiAdrs(s32 rno);
extern void OkSetv0Speed(sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR spd, sceVu0FVECTOR gravity, s32 time, s32 width, f32 g);
extern void func_002C8440(sceVu0FVECTOR pos);
extern void abSetShabonWave(sceVu0FVECTOR pos, f32 scale);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *hit);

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
