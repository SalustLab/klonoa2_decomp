#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;

struct HanabiCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
};

struct CHanabiAModel {
    CGifPacket::CData *m_regs;
    u8 unk04[0xC];
    sceVu0FVECTOR m_point[2];
    sceVu0IVECTOR m_uv[2];
    unsigned long m_tex0;
    s16 m_texid;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleHanabiB : public CObject {
public:
    u16 m_alpha;
    u16 m_fade;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
} __attribute__((aligned(16)));

extern "C" void func_00272720(CGifPacket *pp, CHanabiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" bool func_00272B68(CParticleHanabiB *p, HanabiCommand *cmd) {
    ee_add_xyzw(p->m_pos, p->m_pos, p->m_speed);
    p->m_speed[1] += 0.08f;
    ee_scale_xyzw(p->m_speed, p->m_speed, 0.96f);
    p->m_alpha -= p->m_fade;
    if (p->m_alpha < p->m_fade) {
        p->Delete();
    }
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00272BD8(CParticleHanabiB *p, HanabiCommand *cmd, CHanabiAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_alpha >> 8;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = 50.0f;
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

class CObjHanabiA {
    u8 unk[0xC0] __attribute__((aligned(16)));

public:
    void Se(f32 *pos);
    static bool Create(OBJWORK *&objw, CObjHanabiA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHanabiA *)getmem(sizeof(CObjHanabiA));
        objw->stat0 = 6;
        objw->stat1 = 22;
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

void CObjHanabiA::Se(f32 *pos) {
    switch (GameGbl.vision) {
    case 0x400:
        CSound::On(0x001900C806A09B00L, pos, 0);
        break;
    case 0x40C:
    case 0x1205:
    case 0x1308:
        CSound::On(0x0019006406A09B01L, pos, 0);
        break;
    }
}

extern "C" void func_00273030(CObjHanabiA *, f32 *, s32 *, f32);
extern "C" void func_00274DA0(OBJWORK *);

extern "C" void func_00273A70(f32 *pos) {
    OBJWORK *objw;
    CObjHanabiA *work;
    for (s32 i = 0; i < 2; i++) {
        if (!CObjHanabiA::Create(objw, work, pos)) {
            return;
        }
        objw->drmiref = objw->dreff = func_00274DA0;
        sceVu0IVECTOR color;
        s32 total = abRand() % 256;
        s32 k = (u16)(abRand() % 3U);
        total -= color[k] = abRand() % 256;
        k = (k + 1) % 3;
        total -= color[k] = abRand() % 256;
        k = (k + 1) % 3;
        color[k] = total > 255 ? 255 : total < 0 ? 0 : total;
        color[3] = (abRand() % 31U) | 128;
        func_00273030(work, pos, color, (i + 3) * 3.0f + 10.0f);
    }
    work->Se(pos);
}

template CParticleHanabiB *CObjwork<CParticleHanabiB>::Next(CParticleHanabiB *);
template void CObjwork<CParticleHanabiB>::CopyToSPAD(void *, CObjwork<CParticleHanabiB> *);

extern "C" void func_00273F30(CObjHanabiA *, OBJWORK *);

extern "C" void func_00274DA0(OBJWORK *objw) {
    func_00273F30((CObjHanabiA *)objw->work, objw);
}
