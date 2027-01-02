#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "harada/hr_pall.h"
#include "hoshino/h_gamesnd.h"
#include <stdlib.h>

extern OBJWORK *abSetFlaerC(sceVu0FVECTOR pos, f32 inner, f32 outer, s32 n, sceVu0IVECTOR c0, sceVu0IVECTOR c1);

// Retail 0x003BC3F0..0x003BC4AF contains three area lists followed by
// the two dispatch entries at 0x003BC4B0.
static sceVu0FVECTOR area1[] = {
    {-658, 48, -1595, 1},
    {-192, -65, -465, 1},
    {-428, -830, -616, 1}
};
static sceVu0FVECTOR area3[] = {
    {-422, 48, -752, 1},
    {117, 48, 76, 1},
    {-911, -420, -84, 1},
    {42, -729, 466, 1}
};
static sceVu0FVECTOR area5[] = {
    {278, -29, 243, 1},
    {1432, -409, 818, 1},
    {1528, -409, 818, 1},
    {1624, -409, 818, 1},
    {286, -1013, 1069, 1}
};

static void func_00221C00(OBJWORK *objw) {
    sceVu0IVECTOR inner = {192, 224, 255, 128};
    sceVu0IVECTOR outer = {32, 96, 128, 0};
    sceVu0FVECTOR *pos;
    s32 i;

    objw->draw = NULL;
    switch (GameGbl.vision & 0xFF) {
        case 1:
            objw->reg0 = 3;
            objw->reg1 = (s32)area1;
            break;
        case 3:
            objw->reg0 = 4;
            objw->reg1 = (s32)area3;
            break;
        case 5:
            objw->reg0 = 5;
            objw->reg1 = (s32)area5;
            break;
    }
    objw->reg2 = 0;
    GameGbl.gus_timer = 1.0f;
    GameGbl.gus_cnt = 0.0f;
    pos = (sceVu0FVECTOR *)objw->reg1;
    for (i = 0; i < objw->reg0; i++, pos++) {
        abSetFlaerC(*pos, 60.0f, 75.0f, 120, inner, outer);
    }
    objw->reg3 = -1;
    objw->bun0++;
}

static void func_00221D50(OBJWORK *objw) {
    OBJWORK *kl = GameGbl.klonoa;
    HERO_WORK *hero = (HERO_WORK *)kl->work;
    sceVu0FVECTOR *pos;
    sceVu0FVECTOR d;
    s32 i;
    f32 nearest;
    f32 angle;

    if (hr_pt_check() == 1)
        return;

    pos = (sceVu0FVECTOR *)objw->reg1;
    nearest = 160.0f;
    for (i = 0; i < objw->reg0; i++, pos++) {
        f32 distance;

        sceVu0SubVector(d, kl->posi, *pos);
        ee_square_noreorder(d, d);
        distance = ee_sqrt(d[0] + d[1] + d[2]);
        if (nearest > distance)
            nearest = distance;
    }
    if (nearest < 128.0f) {
        if (objw->reg3 == -1) {
            objw->reg3 = hSeKeyOn(0xC80C80CA0C400L, NULL, 0);
        }
        if (GameGbl.gus_timer < 1.0f) {
            GameGbl.gus_timer += 1.0f / 60.0f;
        } else if (GameGbl.gus_timer > 1.0f) {
            GameGbl.gus_timer = 1.0f;
        }
        if (GameGbl.gus_cnt > M_PIf / 60.0f) {
            GameGbl.gus_cnt -= M_PIf / 60.0f;
        } else if (GameGbl.gus_cnt < -M_PIf / 60.0f) {
            GameGbl.gus_cnt += M_PIf / 60.0f;
        } else {
            GameGbl.gus_cnt = 0.0f;
        }
    } else {
        if (objw->reg3 != -1)
            objw->reg3 = -1;
        GameGbl.gus_cnt += M_PIf / 60.0f;
        angle = GameGbl.gus_cnt;
        if (angle <= -M_PIf) {
            angle += M_TWOPIf;
        } else if (angle > M_PIf) {
            angle -= M_TWOPIf;
        }
        GameGbl.gus_cnt = angle;
        if (GameGbl.gus_timer > 0.0f) {
            GameGbl.gus_timer -= 1.0f / 2400.0f;
            if (GameGbl.gus_timer < 1.0f / 3.0f && SysGbl.irqc % 60 == 0) {
                hSeKeyOn(0xC80C80CA0C401L, NULL, 0);
            }
            if (SysGbl.irqc % 50 == 0) {
                hSeKeyOn(0xC80C80CA0C402L, NULL, 0);
            }
        } else {
            GameGbl.gus_timer = 0.0f;
            if (objw->reg2 > 0) {
                objw->reg2--;
            } else {
                objw->reg2 = 180;
                if (GameGbl.kloLife[hero->con] > 0) {
                    if (rand() & 1)
                        kl->hitram |= 1;
                    else
                        kl->hitram |= 2;
                }
            }
        }
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    func_00221C00,
    func_00221D50
};

void ObjGusSystem(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGusSystem(void) {
    OBJWORK *objw;
    s32 area = GameGbl.vision & 0xFF;
    if (area == 1 || area == 3 || area == 5) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        objw->stat0 = 1;
        objw->stat1 = 21;
    }
}
