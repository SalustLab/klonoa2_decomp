#include "ab_util.h"
#include "abe/ab_packet.h"
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_drawenv.h"
#include "abe/ab_particle_env.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "nakano/main.h"
}

class CDomeModel {
    u128 m_header;
    // The demo projects each dome vertex through CVector<float>::operator float *().
    struct Point : CFVector {
        operator f32 *() { return &x; }
    } m_point[8][16];
    // The four colour components are stored as integers at 0x0024DEF0..0x0024DF00.
    struct CColor {
        s32 r, g, b, a;

        void Set(s32 red, s32 green, s32 blue, s32 alpha) {
            r = red;
            g = green;
            b = blue;
            a = alpha;
        }
    } m_color[8][16];
    u64 m_tex0;
    s16 m_texid;
    f32 m_size;

public:
    void Init(s32 id);
    bool MakePacket(CGifPacket *pp, sceVu0FMATRIX m, s32 alpha, f32 offset);

    struct Env {
        f32 x, y, w, h, tw, th;

        void Load(s32 id) {
            CTexManager *mgr = &CTexManager::m_instance;
            TEXINFO *info = &texinfo[mgr->Index(id)];
            tw = 1 << ((info->tex0 >> 26) & 15);
            th = 1 << ((info->tex0 >> 30) & 15);
            x = info->px / tw;
            y = info->py / th;
            s32 i = mgr->Index(id);
            w = Pw(i) / tw;
            h = Ph(i) / th;
        }
    };

    bool Visible(s32 *v) {
        if (v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00) {
            return true;
        }
        return false;
    }

    friend class CObjCoreA;
};

class CObjCoreA {
protected:
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_count;
    s16 m_alpha;
    static CDomeModel *modelData;

public:
    static void Initialize();
    void Init();
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
    void OnDrEff(OBJWORK *objw);

    static bool Create(OBJWORK *&objw, CObjCoreA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjCoreA *)getmem(sizeof(CObjCoreA));
        objw->stat0 = 6;
        objw->stat1 = 10;
        objw->work = work;
        objw->bun0 = 0;
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CDomeModel *CObjCoreA::modelData;

void CObjCoreA::Initialize() {
    modelData = (CDomeModel *)getBuff(1, sizeof(CDomeModel), NULL, NULL);
    modelData->Init(12);
}

void CObjCoreA::Init() {
    m_dzoom = 20.0f;
    m_count = 10.0f;
    m_alpha = 128;
    m_zoom = 0.0f;
}

void CObjCoreA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjCoreA::OnMain(OBJWORK *objw) {
    m_zoom += m_dzoom;
    if (m_dzoom > 2.0f) {
        m_dzoom -= 1.0f;
    }
    m_count -= 0.1f;
    if (--m_alpha == 0 && objw != NULL) {
        objw->bun0 = 2;
    }
}

template <> void Heap::Delete<CObjCoreA>(CObjCoreA *ptr);

void CObjCoreA::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

extern "C" void abLensFlaer(sceVu0FVECTOR pos, f32 scale);
extern "C" sceVu0FMATRIX camrev;

struct CoreMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

void CObjCoreA::OnDrEff(OBJWORK *objw) {
    f32 *pos = objw->posi;
    CGifPacket pack;
    pack.Init((void *)0x700011A0);
    CGifPacket *pp = &pack;
    CDomeModel *src = modelData;
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0x70000180 | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = sizeof(CDomeModel) / 16;
    dma[0] = 0x100;
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 2>(src->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(src->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    f32 scale = m_zoom;
    CoreMatrix m;
    ee_unit_matrix(m.Get());
    m.rows[0].v[0] = m.rows[1].v[1] = m.rows[2].v[2] = scale;
    ee_mul_matrix(m.Get(), m.Get(), camrev);
    ee_translate_matrix(m.Get(), m.Get(), pos);
    ee_mul_matrix(m.Get(), GameGbl.wsm, m.Get());
    sceDmaSync(DmaChtoSPR, 0, 0);
    s32 alpha = (m_alpha - 32) * 2;
    if (alpha < 0) {
        alpha = 0;
    }
    if (((CDomeModel *)0x70000180)->MakePacket(pp, m.Get(), alpha, m_count)) {
        sceDmaSync(DmaChGIF, 0, 0);
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        abLensFlaer(pos, m_alpha / 144.0f);
    }
}

extern "C" void func_0024E3A8(OBJWORK *objw);

extern "C" void abSetCoreA(sceVu0FVECTOR pos) {
    OBJWORK *objw;
    CObjCoreA *work;
    if (!CObjCoreA::Create(objw, work, pos))
        return;
    objw->drmiref = objw->dreff = func_0024E3A8;
    work->Init();
}

void CDomeModel::Init(s32 id) {
    f32 scale = 1.0f;
    f32 delta = 0.01f;

    m_texid = id;
    m_tex0 = texinfo[CTexManager::m_instance.Index(id)].tex0;

    f32 angle = 0.0f;
    f32 radius;
    s32 i, j;

    for (i = 0; i < 8; i++) {
        delta *= 1.4f;
        scale += delta;
        radius = _sin(angle) * scale;
        f32 z = -_cos(angle);
        f32 rot = -M_PIf;
        for (j = 0; j < 16; j++) {
            m_point[i][j].Set(_cos(rot) * radius, _sin(rot) * radius, z, 1.0f);
            rot += M_TWOPIf / 16;
        }
        angle += M_PI_2f / 7;
    }
    m_size = 1.0f / radius;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 16; j++) {
            s32 c = i < 2 ? 0 : 128;
            m_color[i][j].Set(c, c, c, 128 - (i + 1) * 16);
        }
    }
}

// Demo places the abEraseObjwork instantiation between Init and MakePacket.
extern "C" void func_0024DF70(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

bool CDomeModel::MakePacket(CGifPacket *pp, sceVu0FMATRIX m, s32 alpha, f32 offset) {
    struct REGS {
        CFVector stq;
        CColor rgba;
        sceVu0IVECTOR xyz;
    };
    CColor *ci0;
    f32 s, t, q;
    f32 ss, tt, ttt;
    s32 i, j, k;
    bool result = false;
    Env env;

    env.Load(m_texid);
    f32 pw = env.w / 4;
    f32 ph = env.h / 4;
    REGS *regs = (REGS *)pp->m_end;
    tt = env.y + ph;
    offset *= env.h;
    // Each strip joins two adjacent rings, wrapping column 16 back to the seam.
    for (i = 0; i < 7; i++, tt += ph) {
        ss = env.x;
        for (j = 0; j <= 16; j++, ss += pw) {
            ttt = 0.0f;
            for (k = 0; k < 2; k++, ttt = ph) {
                s32 *p = regs->xyz;
                abVu0RotTransPers(p, m, m_point[i + k][j % 16], 0);
                if (((p[0] | p[1] | (p[2] >> 4)) >> 16) != 0) {
                    return false;
                }
                if (Visible(p)) {
                    result = true;
                }
                q = 16.0f / p[3];
                p[3] = 0;
                s = ss * q;
                t = (tt + ttt + offset) * q;
                regs->stq.s = s;
                regs->stq.t = t;
                regs->stq.q = q;
                ci0 = &m_color[i + k][j % 16];
                ee_copy_qword(&regs->rgba, ci0);
                regs->rgba.a = (ci0->a * alpha) >> 7;
                regs++;
            }
        }
    }
    if (result) {
        pp->m_end = (CGifPacket::CData *)regs;
        pp->Terminate(0x412, 3, 0x25C);
    }
    return result;
}

extern "C" void func_0024E3A8(OBJWORK *objw) {
    ((CObjCoreA *)objw->work)->OnDrEff(objw);
}

template <> void Heap::Delete<CObjCoreA>(CObjCoreA *ptr) {
    freemem(ptr);
}

extern "C" void CoreA_SendFromSPAD(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void CoreA_InitPacket(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0024E480(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
