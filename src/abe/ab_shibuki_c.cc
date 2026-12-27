#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;

struct ShibukiCCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
};

struct CShibukiCModel {
    CGifPacket::CData *m_regs;
    u8 unk04[0xC];
    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_uv[2];
    unsigned long m_tex0;
    s16 m_texid;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleShibukiC : public CObject {
public:
    s16 m_alpha;
    f32 m_zoom;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
} __attribute__((aligned(16)));

extern "C" void func_002B9788(CGifPacket *pp, CShibukiCModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002B9AA8(CParticleShibukiC *p, ShibukiCCommand *cmd) {
    ee_copy_qword(p->m_pos, cmd->m_pos);
    ee_copy_qword(p->m_speed, cmd->m_speed);
    p->m_alpha = 128;
    p->m_zoom = (abFRand() * 0.75f + 0.25f) * 5.0f;
}

extern "C" bool func_002B9B48(CParticleShibukiC *p, ShibukiCCommand *cmd) {
    ee_add_xyzw(p->m_pos, p->m_pos, p->m_speed);
    p->m_speed[1] += 0.06f;
    ee_scale_xyzw(p->m_speed, p->m_speed, 0.99f);
    p->m_alpha -= 2;
    if (p->m_alpha < 2) {
        p->Delete();
    }
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002B9BB0(CParticleShibukiC *p, ShibukiCCommand *cmd, CShibukiCModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_alpha;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_zoom;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    s32 valid = 0, visible = 0;
    for (s32 i = 0; i < 2; i++) {
        CGifPacket::CData *r = model->m_regs;
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        abVu0RotTransPers((s32 *)r[2].word, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
        model->m_regs[2].word[3] = 0;
        s32 *v = (s32 *)model->m_regs[2].word;
        valid |= model->Valid(v) << 1;
        visible |= model->Visible(v) << 1;
        model->m_regs[2].word[3] = (valid != 3 || !visible) << 15;
        valid >>= 1;
        visible >>= 1;
        model->m_regs += 3;
    }
    return true;
}

template void CObjwork<CParticleShibukiC>::CopyToSPAD(void *, CObjwork<CParticleShibukiC> *);

extern "C" CParticleShibukiC *func_002BA648(ParticlePool<CParticleShibukiC> *pool, CParticleShibukiC *top) {
    return pool->Next(top);
}

class CObjShibukiC {
    u8 m_data[0xB0] __attribute__((aligned(16)));

public:
    static CObjShibukiC *m_instance;
    static void Initialize();
};

CObjShibukiC *CObjShibukiC::m_instance = NULL;

void CObjShibukiC::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002BA698(CObjShibukiC *work, OBJWORK *objw);

extern "C" void func_002BB648(OBJWORK *objw) {
    func_002BA698((CObjShibukiC *)objw->work, objw);
}

extern "C" void func_002BB658(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002BB6F8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
