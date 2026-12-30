extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
}

#include <ee_vu0.h>
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"

static inline f32 abFRand(f32 min, f32 max) {
    return min + abFRand() * (max - min);
}

struct EXP_DATA_EXP00 {
    sceVu0FVECTOR m_posi;
    f32 m_area;
    s16 m_num;
};

struct EXP_DATA_SPARC {
    sceVu0IVECTOR m_color;
    f32 m_gravity;
    s16 m_num;
    s16 m_alpha;
};

struct EXP_DATA_FLAER {
    sceVu0FVECTOR m_posi;
    f32 m_scale;
    s16 m_time;
};

struct EXP_DATA {
    s8 m_core;
    s8 m_sonic;
    s32 m_kind;
    EXP_DATA_EXP00 m_exp[8];
    s16 m_expnum;
    EXP_DATA_SPARC m_sparc[1];
    EXP_DATA_FLAER m_flaer[4];
    s16 m_flaernum;
};

struct CVectorF {
    CVectorF() {}
    sceVu0FVECTOR v;
};

#define abSetVector(v, x, y, z, w) { \
    (v)[0] = (x); \
    (v)[1] = (y); \
    (v)[2] = (z); \
    (v)[3] = (w); \
}

class CObjLightningA {
public:
    static CObjLightningA *m_instance;
};

extern "C" void func_00293050(CObjLightningA *, f32 *, f32 *);
extern "C" void func_00268E40(f32 *);
extern "C" void _abSetSmokeC2(f32 *, f32 *, f32, s32, s32 *, s32, s32);

extern "C" void func_00265998(void *);
extern "C" void func_002C97B8(f32 *);
extern "C" void abSetCoreA(f32 *);
extern "C" void func_002CA6F0(f32 *, s32, s32, s32 *, f32);
extern "C" void func_0025FB00(f32 *, f32, f32, s32, s32, s32);
extern "C" OBJWORK *func_0026DCD0(f32 *, f32, f32, f32, f32, f32, s32 *, s32 *, s32, s32, s32);

static s32 smoke_count = 0;

extern void (*AbExpcntA_ObjFuncTbl[3])(OBJWORK *);

namespace AbExpcntA {
void ObjInit(OBJWORK *) {}

void ObjMain(OBJWORK *objw) {
    EXP_DATA *objw2 = (EXP_DATA *)objw->work;
    s32 &time = objw->reg0;

    // Retail continues to the flare loop even after freeing the work on frame 16.
    if (time == 16) {
        func_00265998(objw2);
        abEraseObjwork(objw);
    }
    if (time == 8) {
        if (objw2->m_sonic)
            func_002C97B8(objw->posi);
    } else if (time == 0) {
        smoke_count++;
        if (objw2->m_core) {
            abSetCoreA(objw->posi);
            CSound::On(0x12C12C02A00500LL, objw->posi, 0);
        }
        for (s32 i = 0; i < 2; i++) {
            func_002CA6F0(objw->posi, objw2->m_sparc[0].m_num, objw2->m_sparc[0].m_alpha,
                          objw2->m_sparc[0].m_color, objw2->m_sparc[0].m_gravity);
        }
        for (s32 i = 0; i < objw2->m_expnum; i++) {
            EXP_DATA_EXP00 &expl = objw2->m_exp[i];
            sceVu0FVECTOR posi;
            ee_add_xyzw(posi, objw->posi, expl.m_posi);
            posi[3] = 1.0f;
            func_0025FB00(posi, expl.m_area, 10.0f, expl.m_num, 0, objw2->m_kind);
        }
    }

    // Retail indexes the work base, then reads each flare at +0x140.
    struct FlaerView {
        u8 prefix[0x140];
        EXP_DATA_FLAER flaer;
    };
    for (s32 i = 0; i < objw2->m_flaernum; i++) {
        FlaerView *row = (FlaerView *)((u8 *)objw2 + i * sizeof(EXP_DATA_FLAER));
        if (time == row->flaer.m_time) {
            sceVu0IVECTOR inner, outer;
            abSetVector(inner, 128, 112, 96, 0);
            abSetVector(outer, 64, 48, 16, 0);
            func_0026DCD0(row->flaer.m_posi, row->flaer.m_scale, 0.0f, 0.0f, 0.0f, 0.0f,
                          inner, outer, 0, 6, 0);
        }
    }
    time++;
}

void ObjDelete(OBJWORK *) {}
}

extern "C" void abObjExpcntA(OBJWORK *objw) {
    AbExpcntA_ObjFuncTbl[objw->bun0](objw);
}

void abSetExpcntA(f32 *vf, EXP_DATA *objw2) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw != NULL) {
        objw->work = objw2;
        objw->stat0 = 6;
        objw->stat1 = 9;
        objw->bun0 = 1;
        objw->reg0 = 0;
        objw->posi[0] = vf[0];
        objw->posi[1] = vf[1];
        objw->posi[2] = vf[2];
        objw->posi[3] = vf[3];
        objw->spd[0] = objw->spd[1] = objw->spd[2] = objw->spd[3] = 0.0f;
        objw->rot[0] = objw->rot[1] = objw->rot[2] = objw->rot[3] = 0.0f;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
    }
}

extern "C" void abSetExplosion(s32 exp_id, f32 *posi) {
    switch (exp_id) {
    case 0: {
        EXP_DATA *objw2 = (EXP_DATA *)getmem(sizeof(EXP_DATA));
        objw2->m_expnum = 5;
        abSetVector(objw2->m_exp[0].m_posi, -5.0f, 44.0f, 56.0f, 1.0f);
        objw2->m_exp[0].m_num = 32;
        objw2->m_exp[0].m_area = 160.0f;
        abSetVector(objw2->m_exp[1].m_posi, 9.0f, 244.0f, 0.0f, 1.0f);
        objw2->m_exp[1].m_num = 16;
        objw2->m_exp[1].m_area = 160.0f;
        abSetVector(objw2->m_exp[2].m_posi, 14.0f, 284.0f, 100.0f, 1.0f);
        objw2->m_exp[2].m_num = 24;
        objw2->m_exp[2].m_area = 160.0f;
        abSetVector(objw2->m_exp[3].m_posi, 10.0f, 500.0f, -50.0f, 1.0f);
        objw2->m_exp[3].m_num = 16;
        objw2->m_exp[3].m_area = 160.0f;
        abSetVector(objw2->m_exp[4].m_posi, -180.0f, -22.0f, 27.0f, 1.0f);
        objw2->m_exp[4].m_num = 8;
        objw2->m_exp[4].m_area = 160.0f;
        abSetVector(objw2->m_sparc[0].m_color, 128, 96, 32, 128);
        objw2->m_sparc[0].m_num = 32;
        objw2->m_sparc[0].m_gravity = 0.2f;
        objw2->m_sparc[0].m_alpha = 1;
        objw2->m_core = true;
        objw2->m_sonic = true;
        objw2->m_kind = 1;
        objw2->m_flaernum = 0;
        abSetExpcntA(posi, objw2);
        break;
    }
    case 2: {
        EXP_DATA *objw2 = (EXP_DATA *)getmem(sizeof(EXP_DATA));
        objw2->m_expnum = 5;
        abSetVector(objw2->m_exp[0].m_posi, 285.0f, 41.0f, 364.0f, 1.0f);
        objw2->m_exp[0].m_num = 32;
        objw2->m_exp[0].m_area = 160.0f;
        abSetVector(objw2->m_exp[1].m_posi, 294.0f, -130.0f, 128.0f, 1.0f);
        objw2->m_exp[1].m_num = 16;
        objw2->m_exp[1].m_area = 160.0f;
        abSetVector(objw2->m_exp[2].m_posi, 387.0f, 34.0f, 278.0f, 1.0f);
        objw2->m_exp[2].m_num = 24;
        objw2->m_exp[2].m_area = 160.0f;
        abSetVector(objw2->m_exp[3].m_posi, 178.0f, -110.0f, 270.0f, 1.0f);
        objw2->m_exp[3].m_num = 16;
        objw2->m_exp[3].m_area = 160.0f;
        abSetVector(objw2->m_exp[4].m_posi, 72.0f, -14.0f, 88.0f, 1.0f);
        objw2->m_exp[4].m_num = 8;
        objw2->m_exp[4].m_area = 160.0f;
        abSetVector(objw2->m_sparc[0].m_color, 128, 96, 32, 128);
        objw2->m_sparc[0].m_num = 32;
        objw2->m_sparc[0].m_gravity = 0.2f;
        objw2->m_sparc[0].m_alpha = 1;
        objw2->m_core = true;
        objw2->m_sonic = true;
        objw2->m_kind = 1;
        objw2->m_flaernum = 0;
        abSetExpcntA(posi, objw2);
        break;
    }
    case 1: {
        EXP_DATA *objw2 = (EXP_DATA *)getmem(sizeof(EXP_DATA));
        objw2->m_expnum = 3;
        abSetVector(objw2->m_exp[0].m_posi, -22.0f, -125.0f, 142.0f, 1.0f);
        objw2->m_exp[0].m_num = 12;
        objw2->m_exp[0].m_area = 160.0f;
        abSetVector(objw2->m_exp[1].m_posi, -60.0f, -30.0f, -300.0f, 1.0f);
        objw2->m_exp[1].m_num = 16;
        objw2->m_exp[1].m_area = 160.0f;
        abSetVector(objw2->m_exp[2].m_posi, 170.0f, -50.0f, 67.0f, 1.0f);
        objw2->m_exp[2].m_num = 8;
        objw2->m_exp[2].m_area = 160.0f;
        abSetVector(objw2->m_exp[3].m_posi, -23.0f, -205.0f, 2.0f, 1.0f);
        objw2->m_exp[3].m_num = 16;
        objw2->m_exp[3].m_area = 160.0f;
        abSetVector(objw2->m_exp[4].m_posi, -75.0f, -81.0f, -100.0f, 1.0f);
        objw2->m_exp[4].m_num = 8;
        objw2->m_exp[4].m_area = 160.0f;
        abSetVector(objw2->m_sparc[0].m_color, 128, 96, 32, 128);
        objw2->m_sparc[0].m_num = 32;
        objw2->m_sparc[0].m_gravity = 0.2f;
        objw2->m_sparc[0].m_alpha = 1;
        objw2->m_core = true;
        objw2->m_sonic = true;
        objw2->m_kind = 1;
        objw2->m_flaernum = 0;
        abSetExpcntA(posi, objw2);
        break;
    }
    case 512: {
        CVectorF p[2];
        abSetVector(p[0].v, -1294.88f, -994.0f, 1611.36f, 1.0f);
        abSetVector(p[1].v, -1294.88f, -294.0f, 1611.36f, 1.0f);
        if (CObjLightningA::m_instance)
            func_00293050(CObjLightningA::m_instance, p[0].v, p[1].v);
        func_00268E40(p[1].v);
        break;
    }
    case 14: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 64, 64, 32, 128);
        f32 scale = 4.0f;
        abSetVector(vec, 8315.0f, 760.0f, 3609.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 8696.0f, 770.0f, 3556.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 9103.0f, 780.0f, 3524.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 9478.0f, 790.0f, 3488.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 8330.0f, 760.0f, 3187.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 8714.0f, 770.0f, 3166.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 9117.0f, 780.0f, 3158.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 9528.0f, 790.0f, 3419.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        break;
    }
    case 15: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 64, 64, 32, 128);
        f32 scale = 4.0f;
        abSetVector(vec, 10331.0f, 920.0f, 3193.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 11673.0f, 920.0f, 3223.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        break;
    }
    case 16: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 64, 64, 32, 128);
        f32 scale = 4.0f;
        abSetVector(vec, 13259.0f, 1000.0f, 3079.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        abSetVector(vec, 12621.0f, 1000.0f, 3064.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 120, 0);
        break;
    }
    case 17: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 64, 64, 32, 128);
        f32 scale = 4.0f;
        abSetVector(vec, 3012.0f, 2110.0f, -1905.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2372.0f, 2110.0f, -1790.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2710.0f, 2110.0f, -1804.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 3545.0f, 2110.0f, -1855.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2220.0f, 2030.0f, -2045.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2571.0f, 2030.0f, -2066.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2242.0f, 2110.0f, -2045.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 2862.0f, 2110.0f, -2044.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 3095.0f, 2110.0f, -2017.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 3583.0f, 2110.0f, -2102.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        break;
    }
    case 18: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 64, 64, 32, 128);
        f32 scale = 4.0f;
        abSetVector(vec, 4363.0f, 2110.0f, -1956.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 5084.0f, 2110.0f, -2001.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 4447.0f, 2110.0f, -2114.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 4772.0f, 2110.0f, -2074.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        abSetVector(vec, 5554.0f, 2110.0f, -2185.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 2, col, 228, 0);
        break;
    }
    case 19: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 128);
        f32 scale = 6.0f;
        abSetVector(vec, 8356.0f, 3798.0f, 503.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 20: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 128);
        f32 scale = 6.0f;
        abSetVector(vec, 8190.0f, 3777.0f, 1401.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 21: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 128);
        f32 scale = 6.0f;
        abSetVector(vec, 7660.0f, 3862.0f, 1923.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 22: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 128);
        f32 scale = 6.0f;
        abSetVector(vec, 6821.0f, 3957.0f, 2205.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 42: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 64);
        f32 scale = 6.0f;
        abSetVector(vec, 7912.0f, 3389.0f, 486.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7910.0f, 3494.0f, 540.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7871.0f, 3574.0f, 482.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7953.0f, 3646.0f, 534.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7917.0f, 3821.0f, 486.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 43: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 64);
        f32 scale = 6.0f;
        abSetVector(vec, 7836.0f, 3370.0f, 1076.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7811.0f, 3486.0f, 1116.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7822.0f, 3615.0f, 1073.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7837.0f, 3697.0f, 1106.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7811.0f, 3841.0f, 1118.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 44: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 64);
        f32 scale = 6.0f;
        abSetVector(vec, 7395.0f, 3370.0f, 1482.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7384.0f, 3490.0f, 1512.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7414.0f, 3613.0f, 1478.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7395.0f, 3683.0f, 1543.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 7403.0f, 3835.0f, 1473.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    case 45: {
        sceVu0FVECTOR vec, speed;
        sceVu0IVECTOR color;
        s32 *col = color;
        f32 *spd = speed;
        abSetVector(speed, 0.0f, -0.25f, 0.0f, 0.0f);
        abSetVector(color, 48, 48, 48, 64);
        f32 scale = 6.0f;
        abSetVector(vec, 6829.0f, 3359.0f, 1597.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 6819.0f, 3470.0f, 1618.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 6825.0f, 3580.0f, 1626.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 6816.0f, 3714.0f, 1662.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        abSetVector(vec, 6813.0f, 3855.0f, 1654.0f, 1.0f);
        _abSetSmokeC2(vec, spd, scale, 4, col, 228, 0);
        break;
    }
    default: {
        EXP_DATA *objw2 = (EXP_DATA *)getmem(sizeof(EXP_DATA));
        objw2->m_expnum = 3;
        for (s32 i = 0; i < objw2->m_expnum; i++) {
            EXP_DATA_EXP00 &expl = objw2->m_exp[i];
            f32 x = abFRand(-150.0f, 150.0f);
            f32 y = abFRand(-150.0f, 150.0f);
            f32 z = abFRand(-150.0f, 150.0f);
            abSetVector(expl.m_posi, x, y, z, 1.0f);
            expl.m_num = 8;
            expl.m_area = 160.0f;
        }
        abSetVector(objw2->m_sparc[0].m_color, 128, 96, 32, 128);
        objw2->m_sparc[0].m_num = 32;
        objw2->m_sparc[0].m_gravity = 0.2f;
        objw2->m_sparc[0].m_alpha = 1;
        objw2->m_core = true;
        objw2->m_sonic = true;
        objw2->m_kind = 1;
        objw2->m_flaernum = 0;
        abSetExpcntA(posi, objw2);
        break;
    }
    }
}

struct FlareRotation {
    static void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *axis = rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(axis, cs, -sn, sn);
        ee_mul_matrix(dst, axis, src);
    }

    static void RotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *axis = rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(axis, cs, -sn, sn);
        ee_mul_matrix(dst, axis, src);
    }
};

extern "C" void func_00265368() {
    sceVu0FVECTOR pos;
    EXP_DATA *work = (EXP_DATA *)getmem(sizeof(EXP_DATA));
    work->m_expnum = 1;
    for (s32 i = 0; i < work->m_expnum; i++) {
        EXP_DATA_EXP00 &expl = work->m_exp[i];
        abSetVector(expl.m_posi, 0.0f, 0.0f, 0.0f, 1.0f);
        expl.m_num = 2048;
        expl.m_area = 200.0f;
    }
    work->m_sparc[0].m_num = 0;
    work->m_core = false;
    work->m_sonic = false;
    work->m_kind = 0;

    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    FlareRotation::RotateX(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, -GameGbl.cam.ang[0]);
    FlareRotation::RotateY(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, -GameGbl.cam.ang[1]);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);

    sceVu0FVECTOR offsets[4];
    {
        f32 x = -abFRand(72.0f, 120.0f);
        f32 y = -abFRand(72.0f, 120.0f);
        abSetVector(offsets[0], x, y, 240.0f, 1.0f);
    }
    {
        f32 x = abFRand(72.0f, 120.0f);
        f32 y = -abFRand(72.0f, 120.0f);
        abSetVector(offsets[1], x, y, 240.0f, 1.0f);
    }
    {
        f32 x = -abFRand(72.0f, 120.0f);
        f32 y = abFRand(72.0f, 120.0f);
        abSetVector(offsets[2], x, y, 240.0f, 1.0f);
    }
    {
        f32 x = abFRand(72.0f, 120.0f);
        f32 y = abFRand(72.0f, 120.0f);
        abSetVector(offsets[3], x, y, 240.0f, 1.0f);
    }

    s32 i;
    sceVu0FVECTOR *src = offsets;
    for (i = 0; i < 4; src++, i++) {
        EXP_DATA_FLAER &flare = work->m_flaer[i];
        ee_apply_matrix(flare.m_posi, *(sceVu0FMATRIX *)0x70000080, *src);
        flare.m_scale = 240.0f;
        flare.m_time = abRand() % 16;
    }
    work->m_flaernum = i;
    abSetVector(pos, 0.0f, 0.0f, 240.0f, 1.0f);
    abSetExpcntA(pos, work);
}

extern "C" void func_00265990(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_00265998(void *ptr) {
    freemem(ptr);
}

void CSound::On(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}
