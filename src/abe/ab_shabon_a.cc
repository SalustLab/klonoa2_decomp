#include "abe/ab_packet.h"
#include "abe/ab_object.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_drawenv.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "harada/hr_anmdt.h"
#include "nakano/main.h"
}

struct CShabonModel {
    u128 m_header;
    sceVu0FVECTOR m_point[6][16];
    struct CColor {
        s32 r, g, b, a;

        void Set(s32 red, s32 green, s32 blue, s32 alpha) {
            r = red;
            g = green;
            b = blue;
            a = alpha;
        }
    } m_color[6][16];
    unsigned long m_tex0;
    s16 m_texid;
    f32 m_size;

    bool Visible(s32 *v) {
        if (v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00) {
            return true;
        }
        return false;
    }
};

class CObjShabonA {
public:
    sceVu0FVECTOR m_scale;
    static CShabonModel *modelData;

    static void Initialize();
    void Init(CFVector &scale);

    static bool Create(OBJWORK *&objw, CObjShabonA *&work, f32 *posi) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjShabonA *)getmem(sizeof(CObjShabonA));
        objw->stat0 = 6;
        objw->stat1 = 62;
        objw->work = work;
        objw->bun0 = 0;
        if (posi) {
            ee_copy_qword(objw->posi, posi);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CShabonModel *CObjShabonA::modelData = NULL;

extern "C" void func_002B3168(CShabonModel *model, s32 id);
extern "C" void func_002B2718(CObjShabonA *work, CFVector &scale);

void CObjShabonA::Initialize() {
    modelData = (CShabonModel *)getBuff(1, sizeof(CShabonModel), NULL, NULL);
    func_002B3168(modelData, 256);
}

void CObjShabonA::Init(CFVector &scale) {
    func_002B2718(this, scale);
}

extern "C" void func_002B2718(CObjShabonA *work, CFVector &scale) {
    f32 t = CObjShabonA::modelData->m_size;
    ee_scale_xyzw(work->m_scale, &scale.x, t);
}

extern "C" void func_002B2740(CObjShabonA *work, OBJWORK *objw) {
    objw->bun0 = 1;
}

// CObjShabonA::OnMain returns immediately in retail.
extern "C" void func_002B2750(CObjShabonA *work, OBJWORK *objw) {
}

extern "C" void func_002B3778(CObjShabonA *work);

extern "C" void func_002B2758(CObjShabonA *work, OBJWORK *objw) {
    func_002B3778(work);
    abEraseObjwork(objw);
}

extern "C" {
extern sceVu0FMATRIX camrev;
bool func_002B3340(CShabonModel *model, CGifPacket *pp, sceVu0FMATRIX lsm, CIVector *color, s32 alpha);
}

static inline void ShabonLight(f32 *pos) {
    pos[0] = hrvlight->x;
    pos[1] = hrvlight->y;
    pos[2] = hrvlight->z;
    pos[3] = 1.0f;
}

// Each matrix constructs four vector rows before the stage lighting check.
struct ShabonMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

extern "C" void func_002B2780(CObjShabonA *work, OBJWORK *objw) {
    CGifPacket pack;
    pack.Init((void *)0x70000DA0);
    CGifPacket *pp = &pack;
    CShabonModel *src = CObjShabonA::modelData;
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0x70000180 | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = sizeof(CShabonModel) / 16;
    dma[0] = 0x100;
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(src->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(src->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    sceVu0IVECTOR color;
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = 128;
    ShabonMatrix lsm, scale;
    bool dark = (GameGbl.vision >> 8) == 13;
    if (dark) {
        ShabonLight((f32 *)0x70000000);
        f32 *pos = (f32 *)0x70000000;
        sceVu0FVECTOR delta, sq;
        ee_sub_xyzw(delta, objw->posi, pos);
        ee_mul_xyzw(sq, delta, delta);
        f32 d = _sqrt(sq[0] + sq[1] + sq[2]);
        if (d < hrvlight->n) {
            color[3] = 128;
        } else if (d > hrvlight->f) {
            color[3] = 0;
        } else {
            color[3] = (s32)((d - hrvlight->f) / (hrvlight->n - hrvlight->f) * 128.0f);
        }
    }
    ee_unit_matrix(scale.Get());
    scale.rows[0].v[0] = work->m_scale[0];
    scale.rows[1].v[1] = work->m_scale[1];
    scale.rows[2].v[2] = work->m_scale[2];
    ee_mul_matrix(lsm.Get(), scale.Get(), camrev);
    ee_translate_matrix(lsm.Get(), lsm.Get(), objw->posi);
    ee_mul_matrix(lsm.Get(), GameGbl.wsm, lsm.Get());
    sceDmaSync(DmaChtoSPR, 0, 0);
    if (func_002B3340((CShabonModel *)0x70000180, pp, lsm.Get(), (CIVector *)color, 64)) {
        sceDmaSync(DmaChGIF, 0, 0);
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

extern "C" void func_002B3768(OBJWORK *objw);

extern "C" OBJWORK *abSetShabonA(f32 *posi, f32 *scale) {
    OBJWORK *objw;
    CObjShabonA *work;
    if (!CObjShabonA::Create(objw, work, posi)) {
        return NULL;
    }
    objw->dreff = func_002B3768;
    objw->drmiref = func_002B3768;
    work->Init(*(CFVector *)scale);
    return objw;
}

extern "C" void func_002B30D0(OBJWORK *objw, f32 *scale) {
    func_002B2718((CObjShabonA *)objw->work, *(CFVector *)scale);
}

extern "C" void abSetShabonWave(f32 *posi, f32 scale);
extern "C" void func_0027C5E0(f32 *posi, f32 scale, s32 count);

extern "C" void abDeleteShabonA(OBJWORK *objw) {
    CObjShabonA *work = (CObjShabonA *)objw->work;
    f32 scale = (work->m_scale[0] + work->m_scale[1] + work->m_scale[2]) * (1.0f / 3.0f)
              / CObjShabonA::modelData->m_size;
    abSetShabonWave(objw->posi, scale);
    func_0027C5E0(objw->posi, scale, 16);
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void func_002B3168(CShabonModel *model, s32 id) {
    f32 scale = 1.0f;
    model->m_texid = id;
    model->m_tex0 = texinfo[CTexManager::m_instance.Index(id)].tex0;
    f32 angle = 0.0f;
    f32 radius;
    sceVu0FVECTOR (*points)[16] = model->m_point;
    s32 i, j;
    for (i = 0; i < 6; i++) {
        radius = _sin(angle) * scale;
        f32 z = -_cos(angle);
        f32 rot = -M_PIf;
        for (j = 0; j < 16; j++) {
            f32 x = _cos(rot) * radius;
            f32 y = _sin(rot) * radius;
            points[i][j][0] = x;
            points[i][j][1] = y;
            points[i][j][2] = z;
            points[i][j][3] = 1.0f;
            rot += M_TWOPIf / 16;
        }
        angle += M_PI_2f / 5;
    }
    model->m_size = 1.0f / radius;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 16; j++) {
            model->m_color[i][j].Set(127, 127, 127, 128 - (i + 1) * 21);
        }
    }
}

// Same object erase as 0x0024DF70, after the model initialiser and before the packet builder.
extern "C" void func_002B3338(OBJWORK *objw) {
    objw->stat0 = 0;
}

struct ShabonEnv {
    f32 x, y, w, h, tw, th;

    void Load(s32 id) {
        CTexManager *mgr = &CTexManager::m_instance;
        TEXINFO *info = &texinfo[mgr->Index(id)];
        tw = 1 << ((info->tex0 >> 26) & 15);
        th = 1 << ((info->tex0 >> 30) & 15);
        x = info->px / tw;
        y = info->py / th;
        s32 t = mgr->Index(id);
        w = Pw(t) / tw;
        h = Ph(t) / th;
    }
};

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002B3340(CShabonModel *model, CGifPacket *pp, sceVu0FMATRIX lsm, CIVector *color, s32 alpha) {
    bool visible = false;
    ShabonEnv env;
    env.Load(model->m_texid);
    struct REGS {
        f32 u, t, q, pad;
        sceVu0IVECTOR rgba;
        sceVu0IVECTOR xyz;
    };
    REGS *r = (REGS *)pp->m_end;
    for (s32 i = 0; i < 5; i++) {
        for (s32 j = 0; j <= 16; j++) {
            for (s32 k = 0; k < 2; k++) {
                f32 *point = model->m_point[i + k][j % 16];
                s32 *v = r->xyz;
                abVu0RotTransPers(v, lsm, point, 0);
                if (((v[0] | v[1] | (v[2] >> 4)) >> 16) != 0)
                    return false;
                if (model->Visible(v))
                    visible = true;
                f32 u = point[0] * model->m_size + 1.0f;
                f32 t = point[1] * model->m_size + 1.0f;
                f32 q = 16.0f / v[3];
                v[3] = 0;
                f32 sCoord = env.x + env.w * u * 0.475f * q;
                f32 tCoord = env.y + env.h * t * 0.475f * q;
                r->u = sCoord;
                r->t = tCoord;
                r->q = q;
                ee_copy_qword(r->rgba, color);
                r->rgba[3] = (r->rgba[3] * alpha) >> 7;
                r++;
            }
        }
    }
    if (visible) {
        pp->m_end = (CGifPacket::CData *)r;
        pp->Terminate(0x412, 3, 0x25C);
    }
    return visible;
}

extern "C" void func_002B3768(OBJWORK *objw) {
    func_002B2780((CObjShabonA *)objw->work, objw);
}

extern "C" void func_002B3778(CObjShabonA *work) {
    freemem(work);
}

extern "C" void func_002B3780(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002B3820(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002B3840(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
