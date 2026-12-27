#include "abe/ab_drawenv.h"
#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"
#include "sfx.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/k_math.h"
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

extern "C" void func_0026CA70(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1,
                              f32 priority, unsigned long alpha, unsigned long test);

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
