#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "abe/ab_access.h"
#include "nakano/k_math.h"
}

extern "C" sceVu0FMATRIX camrev;

struct ShizukuCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
};

struct CShizukuAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0IVECTOR m_uv[4];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleShizukuA : public CObject {
public:
    s16 m_life;
    s32 m_time;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern "C" void func_002BB978(CGifPacket *pp, CShizukuAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct ShizukuSpawn {
    u8 unk[0x1C];
    s32 m_life;
    sceVu0FVECTOR m_pos;
};

extern "C" void func_002BBC90(CParticleShizukuA *drop, ShizukuSpawn *spawn) {
    ee_copy_qword(drop->m_pos, spawn->m_pos);
    drop->m_time = 0;
    s32 life = spawn->m_life / 2;
    drop->m_life = life + abRand() % life;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002BC268(CParticleShizukuA *p, ShizukuCommand *cmd, CShizukuAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_life;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = 20.0f;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
        v[3] = 0;
        if (!model->Valid(v)) {
            return false;
        }
        if (model->Visible(v)) {
            visible = true;
        }
        r += 3;
    }
    if (visible) {
        pp->m_end = r;
        pp->Terminate(0x412, 3, 0x254);
    }
    return visible;
}

class CObjShizukuA {
    static CObjShizukuA *m_instance;

public:
    u8 unk00[0xB0];
    s16 m_timer;
    u8 unkB2[0xE];

    static void Initialize();
};

CObjShizukuA *CObjShizukuA::m_instance;

void CObjShizukuA::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002BC898(CObjShizukuA *, sceVu0FVECTOR);
extern "C" void func_002BF5C0(CObjShizukuA *, OBJWORK *);

extern "C" void func_002BC940(CObjShizukuA *work, OBJWORK *objw) {
    if (--work->m_timer < 0) {
        work->m_timer = abRand() % 90 + 30;
        s32 type = abRand() % 256;
        sceVu0FVECTOR pos;
        if (type < 12) {
            ee_copy_qword(pos, abGetKlonoa(0)->posi);
            pos[1] = GameGbl.cam.posi[1] + (-300.0f);
            pos[3] = 1.0f;
        } else {
            sceVu0FVECTOR delta, square;
            f32 *dir = delta;
            ee_sub_xyzw(dir, abGetKlonoa(0)->posi, GameGbl.cam.posi);
            delta[1] = 0.0f;
            ee_mul_xyzw(square, dir, dir);
            f32 distance = _sqrt(square[0] + square[1] + square[2]);
            if (type < 100) {
                distance *= abFRand() * (1.1f - 0.9f) + 0.9f;
            } else {
                distance *= abFRand() * 1.5f + 0.5f;
            }
            f32 angle = -GameGbl.cam.ang[1] + (abFRand() * 0.94247764f + (-0.47123882f));
            f32 x = distance * _sin(angle);
            f32 z = distance * _cos(angle);
            pos[0] = x;
            pos[1] = -300.0f;
            pos[2] = z;
            pos[3] = 0.0f;
            ee_add_xyzw(pos, pos, GameGbl.cam.posi);
        }
        func_002BC898(work, pos);
    }
    func_002BF5C0(work, objw);
}

template <class T>
struct CObjectManager {
    static void DrEff(OBJWORK *objw);
};

template void CObjwork<CParticleShizukuA>::CopyToSPAD(void *, CObjwork<CParticleShizukuA> *);
template CParticleShizukuA *CObjwork<CParticleShizukuA>::Next(CParticleShizukuA *);

extern "C" s32 func_002BE6B0(CObjShizukuA *work, OBJWORK *objw);

template <> void CObjectManager<CObjShizukuA>::DrEff(OBJWORK *objw) {
    func_002BE6B0((CObjShizukuA *)objw->work, objw);
}

typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x70> Particle70;

extern "C" void func_002BCD60(ParticlePool<Particle30> *work, void *addr, ParticlePool<Particle30> *dst) {
    work->CopyToSPAD(addr, dst);
}

extern "C" Particle30 *func_002BCE60(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002BCEB0(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" Particle70 *func_002BE528(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern "C" void func_002BE450(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern CShizukuAModel *D_3FBFFC;
ParticleSlot<0x20> *func_0029DBD8(ParticlePool<ParticleSlot<0x20> > *, ParticleSlot<0x20> *);
}

struct ShizukuADraw {
    typedef CParticleShizukuA Particle;
    typedef CShizukuAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFFC; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029DBD8((ParticlePool<ParticleSlot<0x20> > *)p, (ParticleSlot<0x20> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002BB978(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002BC268(p, (ShizukuCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002BE6B0(CObjShizukuA *work, OBJWORK *objw) {
    ParticleDraw<ShizukuADraw, 4, 11, 0x70000270, 0x70000290, 0x1470, 0x320> draw;
    return draw.Draw(work, objw);
}
