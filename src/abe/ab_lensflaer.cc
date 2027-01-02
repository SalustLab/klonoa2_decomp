#include "abe/ab_packet.h"
#include "abe.h"
#include "abe/ab_heap.h"
#include "abe/ab_drawenv.h"
#include <ee_vu0.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/main.h"
extern sceVu0FMATRIX camrev;
void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
}

template <class T>
struct FlareVector {
    T x, y, z, w;
    FlareVector() {}
};

struct FlareMatrix {
    FlareVector<f32> rows[4];
    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

struct FlareModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[18];

    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }

    bool MakePacket(CGifPacket *pp, FlareMatrix &mtx, FlareVector<s32> *color) {
        struct Regs {
            sceVu0IVECTOR rgba, xyz;
        };
        bool visible = false;
        Regs *regs = (Regs *)pp->m_end;
        ee_copy_qword(regs->rgba, color);
        for (s32 i = 0; i < 18; i++) {
            s32 *v = regs->xyz;
            abVu0RotTransPers(v, mtx.Get(), m_point[i], 0);
            if (((v[0] | v[1] | (v[2] >> 4)) >> 16) != 0) return false;
            if (Visible(v)) visible = true;
            v[3] = 0;
            regs++;
            ee_copy_qword(regs->rgba, color);
            regs->rgba[3] = 0;
        }
        if (visible) {
            pp->m_end = (CGifPacket::CData *)regs;
            pp->Terminate(0x41, 2, 0x24D);
        }
        return visible;
    }

    void Init() {
        m_point[0][0] = 0.0f;
        m_point[0][1] = 0.0f;
        m_point[0][2] = 0.0f;
        m_point[0][3] = 1.0f;
        f32 a = -M_PIf;
        sceVu0FVECTOR *start = m_point + 1;
        sceVu0FVECTOR *p = start;
        s32 i;
        for (i = 0; i < 16; i++, p++) {
            f32 x = _cos(a);
            f32 y = _sin(a);
            (*p)[0] = x;
            (*p)[1] = y;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 16;
        }
        ee_copy_qword(m_point[i + 1], *start);
    }
};

static FlareModel *flareModelData;
static FlareModel *flareModel;

struct FlarePacket : CGifPacket {
    FlarePacket() { Init((void *)0x70000000); }
};

extern "C" void abLensFlaer(sceVu0FVECTOR pos, f32 light) {
    // Retail still initializes both scratchpad addresses but always draws into the first.
    void *buffer[2] = {(void *)0x70000000, (void *)0x70001000};
    FlarePacket pack;
    CGifPacket *pp = &pack;
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    FlareMatrix lsm;
    FlareVector<f32> zoom[3];
    FlareVector<s32> color[3];
    flareModel = (FlareModel *)0x70003000;
    *flareModel = *flareModelData;
    light *= light;
    zoom[0].x = light * 2000.0f * light;
    zoom[0].y = light * 50.0f;
    zoom[0].z = light * 50.0f;
    zoom[0].w = 0.0f;
    color[0].x = 128;
    color[0].y = 128;
    color[0].z = 0;
    color[0].w = light * 64.0f;
    zoom[1].x = light * 600.0f;
    zoom[1].y = light * 400.0f;
    zoom[1].z = light * 400.0f;
    zoom[1].w = 0.0f;
    color[1].x = 255;
    color[1].y = 255;
    color[1].z = 255;
    color[1].w = light * 128.0f;
    zoom[2].x = 1800.0f;
    zoom[2].y = 1800.0f;
    zoom[2].z = 1800.0f;
    zoom[2].w = 0.0f;
    color[2].x = 128;
    color[2].y = 128;
    color[2].z = 128;
    color[2].w = light * 128.0f;
    for (s32 i = 0; i < 3; i++) {
        ee_unit_matrix(lsm.Get());
        FlareVector<f32> *scale = &zoom[i];
        lsm.rows[0].x = scale->x;
        lsm.rows[1].y = scale->y;
        lsm.rows[2].z = scale->z;
        ee_mul_matrix(lsm.Get(), camrev, lsm.Get());
        ee_translate_matrix(lsm.Get(), lsm.Get(), pos);
        ee_mul_matrix(lsm.Get(), GameGbl.wsm, lsm.Get());
        flareModel->MakePacket(pp, lsm, &color[i]);
    }
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void abInitLensFlaer(s8 *buffer) {
    flareModel = flareModelData = (FlareModel *)getBuff(1, sizeof(FlareModel), NULL, NULL);
    flareModel->Init();
}

extern "C" void func_00291D40(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00291DE0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00291E00(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
