#include "abe/ab_drawenv.h"
#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"
#include "sfx.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/main.h"
#include "take/object.h"

extern s32 game_count;
extern OBJWORK *klonoa[2];
}

struct CFlaerModelA {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[18];

    void Init();
};

struct CObjFlaer {
    static void Initialize();
};

extern CFlaerModelA *D_3FBEFC;

void CObjFlaer::Initialize() {
    D_3FBEFC = (CFlaerModelA *)getBuff(1, sizeof(CFlaerModelA), NULL, NULL);
    D_3FBEFC->Init();
}

extern "C" sceVu0FMATRIX camrev;
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
extern "C" bool func_0026D320(CFlaerModelA *, CGifPacket *, sceVu0FMATRIX, sceVu0IVECTOR,
                              sceVu0IVECTOR, s32, s32, s32);

struct FlaerPacket : CGifPacket {
    FlaerPacket() { Init((void *)0x700002B0); }
};

extern "C" void func_0026CA70(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1,
                              f32 priority, unsigned long alpha, unsigned long test) {
    sceDmaSync(DmaChGIF, 0, 0);
    sceDmaSync(DmaChtoSPR, 0, 0);
    CFlaerModelA *src = D_3FBEFC;
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0x70000180 | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = sizeof(CFlaerModelA) / 16;
    dma[0] = 0x100;
    sceDmaSync(DmaChtoSPR, 0, 0);

    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = scale;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 0.0f;
    ((f32 *)0x70000000)[2] = priority;
    ((f32 *)0x70000000)[3] = 1.0f;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x700000C0);

    // At 0x0026CE9C and 0x0026CEA8 retail reads the unused UV pair without initialising it.
    sceVu0IVECTOR uv;
    FlaerPacket packet;
    CGifPacket *pp = &packet;
    sceVu0IVECTOR vi0;
    abVu0RotTransPers(vi0, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000, 0);
    s32 depth = vi0[2];
    pp->Add(SCE_GS_ALPHA_2, alpha);
    pp->Add(SCE_GS_TEST_2, test);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    if (func_0026D320((CFlaerModelA *)0x70000180, pp, *(sceVu0FMATRIX *)0x70000080, c0, c1, uv[0], uv[1], depth)) {
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

extern "C" void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority) {
    func_0026CA70(pos, scale, c0, c1, priority, 0x48, 0x73001);
}

extern "C" void func_0026D0E0(sceVu0FVECTOR pos, f32 low, f32 high, s32 period, sceVu0IVECTOR c0, sceVu0IVECTOR c1) {
    f32 wave = _sin((f32)(game_count % period) / period * M_TWOPIf - M_PIf);
    f32 size = low + (high - low) * ((wave + 1.0f) * 0.5f);
    sceVu0IVECTOR inner, outer;
    ee_copy_qword(inner, c0);
    inner[3] = 128;
    ee_copy_qword(outer, c1);
    outer[3] = 0;
    abDrawFlaer(pos, size * 2.0f, inner, outer, -size);
}

extern "C" void abDrawBoardFlaer(SFXOBJ *obj, s32 num, f32 low, f32 high, s32 period,
                                sceVu0IVECTOR c0, sceVu0IVECTOR c1) {
    sceVu0FVECTOR pos;
    klMODEL *model = (klMODEL *)klonoa[0]->prim;
    GetObjMatrixTrans(model->ksm.pObj, num, pos);
    func_0026D0E0(pos, low, high, period, c0, c1);
}

void CFlaerModelA::Init() {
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

struct FlaerRegs {
    sceVu0IVECTOR uv, rgba, xyz;
    bool Valid(s32 *xyz) {
        return ((xyz[0] | xyz[1] | (xyz[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *xyz) {
        return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
    }
};

extern "C" bool func_0026D320(CFlaerModelA *model, CGifPacket *pp, sceVu0FMATRIX lsm, sceVu0IVECTOR c0,
                              sceVu0IVECTOR c1, s32 u, s32 v, s32 depth) {
    sceVu0IVECTOR color;
    FlaerRegs *regs = (FlaerRegs *)pp->m_end;
    bool visible = false;
    ee_copy_qword(color, c0);
    for (s32 i = 0; i < 18; i++) {
        regs->uv[0] = u;
        regs->uv[1] = v;
        ee_copy_qword(regs->rgba, color);
        s32 *point = regs->xyz;
        abVu0RotTransPers(point, lsm, model->m_point[i], 0);
        regs->xyz[2] = depth;
        regs->xyz[3] = 0;
        if (!regs->Valid(point))
            return false;
        visible |= regs->Visible(point);
        regs++;
        ee_copy_qword(color, c1);
    }
    if (visible) {
        pp->m_end = (CGifPacket::CData *)regs;
        pp->Terminate(0x413, 3, SCE_GS_SET_PRIM(5, 1, 0, 0, 1, 0, 1, 1, 0));
    }
    return visible;
}

extern "C" void func_0026D4E8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0026D588(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0026D5A8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
