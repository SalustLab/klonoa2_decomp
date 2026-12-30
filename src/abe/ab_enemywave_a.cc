#include "ab_object.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_drawenv.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "abe/ab_access.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"
#include "nakano/main.h"
}

extern sceVu0FMATRIX camrev;

static CIVector effect_color[2] = {
    CIVector(128, 128, 128, 96),
    CIVector(64, 64, 64, 96)
};

int main2() {
    CFVector yeet(1.0f, 1.0f, 1.0f, 1.0f);
    CObjEbWaveA a;
    return 0;
}

CSonicModel *CObjEbWaveA::modelData = NULL;

void CObjEbWaveA::Initialize() {
    modelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel) * 3, NULL, NULL);
    modelData[0].Init(11);
    modelData[1].Init(22);
    modelData[2].Init(11);
}

void CObjEbWaveA::Init(sceVu0FVECTOR *posi, sceVu0FMATRIX direction, f32 zoom, sceVu0IVECTOR color, f32 width, s32 tex) {
    m_texture = tex;
    m_posi = posi;
    m_zoom = zoom;
    m_width = width;
    ee_copy_qword(m_color, color);
    if (!direction) {
        m_camrev = &camrev;
    } else {
        m_camrev = &m_direction;
        ee_copy_matrix(m_direction, direction);
    }
}

void CObjEbWaveA::OnMain(OBJWORK *objw) {
    m_zoom += m_width * 0.06f;
    m_width *= 0.76f;
    m_color[3] -= 5;
    if (m_color[3] < 5 && objw != NULL) {
        objw->bun0 = 2;
    }
}

extern "C" bool MakePacket__11CSonicModelP10CGifPacketPt7CMatrix1ZfPt7CVector1ZiT3ii(
    CSonicModel *model, CGifPacket *pp, sceVu0FMATRIX *lsm,
    CIVector *color0, CIVector *color1, s32 n, s32 tex);

struct SonicMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

static inline bool SonicMakePacket(CGifPacket *pp, SonicMatrix *lsm, CIVector *color) {
    return MakePacket__11CSonicModelP10CGifPacketPt7CMatrix1ZfPt7CVector1ZiT3ii(
        (CSonicModel *)0x70000180, pp, (sceVu0FMATRIX *)lsm, color, color, 24, 1);
}

static inline void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    sceVu0FVECTOR *matrix = rot;
    f32 sn = _sin(angle);
    f32 neg = -sn;
    f32 cs = _cos(angle);
    ee_rotation_x(matrix, cs, neg, sn);
    ee_mul_matrix(dst, rot, src);
}

void CObjEbWaveA::OnDrEff(OBJWORK *objw) {
    CGifPacket pack;
    pack.Init((void *)0x700004A0);
    CGifPacket *pp = &pack;
    u32 offset = m_texture * sizeof(CSonicModel);
    u32 src = offset + (u32)modelData;
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0x70000180 | 0x80000000;
    dma[0x10 / 4] = src;
    dma[0x20 / 4] = sizeof(CSonicModel) / 16;
    dma[0] = 0x100;
    sceDmaSync(DmaChtoSPR, 0, 0);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(*(unsigned long *)0x70000490));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(*(s16 *)0x70000498));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    SonicMatrix lsm[2];
    ee_unit_matrix((sceVu0FVECTOR *)0x70000080);
    RotateX((sceVu0FVECTOR *)0x70000080, (sceVu0FVECTOR *)0x70000080, M_PI_2f);
    ee_mul_matrix((sceVu0FVECTOR *)0x70000080, *m_camrev, (sceVu0FVECTOR *)0x70000080);
    ee_translate_matrix((sceVu0FVECTOR *)0x70000080, (sceVu0FVECTOR *)0x70000080, *m_posi);
    ee_mul_matrix((sceVu0FVECTOR *)0x70000080, GameGbl.wsm, (sceVu0FVECTOR *)0x70000080);
    for (s32 i = 0; i < 2; i++) {
        sceVu0FMATRIX &m = lsm[i].Get();
        ee_unit_matrix(m);
        f32 zoom = m_zoom - (1 - i) * m_width;
        if (zoom < 0.0f) zoom = 0.0f;
        m[0][0] = m[1][1] = m[2][2] = zoom;
        ee_mul_matrix(m, (sceVu0FVECTOR *)0x70000080, m);
    }
    CIVector *color = (CIVector *)m_color;
    if (SonicMakePacket(pp, lsm, color)) {
        SetDrawEnv(pp);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

class CObjEcWaveA : public CObjEbWaveA {
    OBJWORK *m_mochifuku;

public:
    void Init(sceVu0FVECTOR *posi, f32 zoom);
    void OnMain(OBJWORK *objw);
};

void CObjEcWaveA::Init(sceVu0FVECTOR *posi, f32 zoom) {
    m_mochifuku = abGetMochifuku(0);
    m_posi = posi;
    m_zoom = zoom;
    m_camrev = &camrev;
    m_width = 1.0f;
    m_texture = 0;
    m_color[0] = 128;
    m_color[1] = 128;
    m_color[2] = 128;
    m_color[3] = 0;
}

void CObjEcWaveA::OnMain(OBJWORK *objw) {
    OBJWORK *mochifuku = abGetMochifuku(0);
    if (m_mochifuku && !mochifuku) {
        ee_copy_qword(objw->posi, *m_posi);
        m_posi = &objw->posi;
    }
    m_mochifuku = mochifuku;
    m_zoom -= m_width * 0.05f;
    if (m_zoom < m_width * 0.05f && objw) {
        objw->bun0 = 2;
    }
    m_width *= 1.4f;
    m_color[3] += 5;
}

extern "C" void abSetEbWaveA2(sceVu0FVECTOR posi, sceVu0FMATRIX direction, CIVector *color, f32 zoom, s32 tex);

extern "C" void abSetEbWaveA(sceVu0FVECTOR posi, f32 zoom) {
    abSetEbWaveA2(posi, camrev, effect_color, zoom, 0);
}

template <class T, int id>
struct WaveCreator {
    static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = id;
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

extern "C" void func_0025DCC8(OBJWORK *);
extern "C" void func_0025DCD8(OBJWORK *);

extern "C" void abSetEbWaveA2(sceVu0FVECTOR posi, sceVu0FMATRIX direction, CIVector *color, f32 zoom, s32 tex) {
    OBJWORK *objw;
    CObjEbWaveA *work;
    if (WaveCreator<CObjEbWaveA, CObjEbWaveA::STAT1>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCD8;
        objw->drmiref = func_0025DCD8;
        work->Init(&objw->posi, direction, 0.0f, &color->r, zoom * 400.0f, tex);
    }
}

extern "C" void abSetEcWaveA(sceVu0FVECTOR posi, f32 zoom) {
    OBJWORK *objw;
    CObjEcWaveA *work;
    if (WaveCreator<CObjEcWaveA, 27>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCC8;
        objw->drmiref = func_0025DCC8;
        work->Init((sceVu0FVECTOR *)posi, zoom * 100.0f);
    }
}

extern "C" void abSetShabonWave(f32 *posi, f32 scale) {
    OBJWORK *objw;
    CObjEbWaveA *work;
    if (WaveCreator<CObjEbWaveA, CObjEbWaveA::STAT1>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCD8;
        objw->drmiref = func_0025DCD8;
        work->Init(&objw->posi, camrev, scale, &effect_color[1].r, scale * 2, 1);
    }
}

extern "C" void func_0025DCC8(OBJWORK *objw) {
    ((CObjEcWaveA *)objw->work)->OnDrEff(objw);
}

extern "C" void func_0025DCD8(OBJWORK *objw) {
    ((CObjEbWaveA *)objw->work)->OnDrEff(objw);
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m0, sceVu0FVECTOR v1, s32 mode);

struct SonicRegs {
    CIVector uv, rgba;
    sceVu0IVECTOR xyz;
    bool Visible() {
        return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
    }
};

extern "C" bool MakePacket__11CSonicModelP10CGifPacketPt7CMatrix1ZfPt7CVector1ZiT3ii(
    CSonicModel *model, CGifPacket *pp, sceVu0FMATRIX *lsm,
    CIVector *color0, CIVector *color1, s32 n, s32 tex) {
    s32 step = 24 / n;
    s32 flg_z = 0, flg_xy = 0;
    IENV env;
    Get(&env, model->m_texid);
    SonicRegs *regs = (SonicRegs *)pp->m_end;
    for (s32 i = 0; i <= 24; i += step) {
        for (s32 j = 0; j < 2; regs++, j++) {
            flg_z >>= 1;
            flg_xy >>= 1;
            s32 *v = regs->xyz;
            regs->uv.x = (env.x << 4) + (env.w << 4) * j;
            regs->uv.y = (env.y << 4) + (env.h << 2) * i;
            ee_copy_qword(&regs->rgba, j == 0 ? color0 : color1);
            // Retail adds the point stride before skipping the one-qword model header.
            u32 offset = (i % 24) * sizeof(sceVu0FVECTOR);
            f32 *src = ((sceVu0FVECTOR *)(offset + (u32)model))[1];
            abVu0RotTransPers(v, lsm[j], src, 0);
            s32 x = v[0], y = v[1], z = v[2];
            if (((x | y | (z >> 4)) >> 16) == 0) flg_z |= 4;
            if (regs->Visible()) flg_xy |= 4;
            v[3] = (!(flg_z == 7 && flg_xy != 0)) << 15;
        }
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x413, 3, SCE_GS_SET_PRIM(4, 1, tex, 0, 1, 0, 1, 1, 0));
    return true;
}

extern "C" void func_0025E018(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_0025E0B8(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0025E0D8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
