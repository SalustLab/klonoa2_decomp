#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

class CParticleRainA : public CObject {
public:
    f32 z;
    sceVu0FVECTOR pos;

    static void Initialize();
} __attribute__((aligned(16)));

template void CObjwork<CParticleRainA>::CopyToSPAD(void *, CObjwork<CParticleRainA> *);

void CParticleRainA::Initialize() {
}

typedef ParticlePool<CParticleRainA> RainPool;

struct RainCommand {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0IVECTOR color;
    f32 width;
    f32 nearZ;
    f32 depth;
    f32 farZ;
};

extern "C" {
extern OBJWORK *D_3FBFD0[2];

void func_002ACBF0(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void func_002ACDE8(CParticleRainA *, f32 *);

void func_002ACCD8(CParticleRainA *p, RainCommand *cmd) {
    sceVu0FVECTOR v;
    v[0] = (abFRand() - 0.5f) * cmd->width;
    v[1] = (abFRand() - 0.5f) * cmd->width;
    f32 nearZ = cmd->nearZ;
    f32 farZ = cmd->farZ;
    v[2] = nearZ + (farZ - nearZ) * abFRand();
    v[3] = 1.0f;
    func_002ACDE8(p, v);
}

void func_002AD2F0() {
    for (s32 i = 0; i < 2; i++) {
        if (D_3FBFD0[i]) {
            D_3FBFD0[i]->bun0 = 2;
            D_3FBFD0[i] = NULL;
        }
    }
}

void thunk_FUN_002ad2f0() {
    func_002AD2F0();
}

void func_002ADCF8(void *ptr) {
    freemem(ptr);
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBFC8;
ParticleSlot<0x20> *func_0029C2B0(ParticlePool<ParticleSlot<0x20> > *, ParticleSlot<0x20> *);
bool func_002AD0A8(CParticleRainA *, RainCommand *, void *, CGifPacket *);
}

struct RainADraw {
    typedef CParticleRainA Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFC8; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029C2B0((ParticlePool<ParticleSlot<0x20> > *)p, (ParticleSlot<0x20> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002ACBF0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002AD0A8(p, (RainCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002ADF28(void *work, OBJWORK *objw) {
    ParticleDraw<RainADraw, 4, 1, 0x700001C4, 0x700001F0, 0x12A0, 0x8C0, 0x41, 2, 0x249> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_002AEDA8(void *ptr) {
    freemem(ptr);
}

void func_002ADD00(WorkList *list) {
    ClearWork<func_002AEDA8, func_002ADCF8>(list);
}

void func_002ADDD8(void *ptr) {
    freemem(ptr);
}

void func_002ADDE0(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002ADDE8(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002ADD00(list);
        func_002ADDD8(list);
        abEraseObjwork(objw);
    }
}

CParticleRainA *func_002ADB88(RainPool *pool, CParticleRainA *top) {
    return pool->Next(top);
}

s32 func_002ADF28(void *, OBJWORK *);

void func_002AED98(OBJWORK *objw) {
    func_002ADF28(objw->work, objw);
}
}

struct CObjRainA {
    WorkList list;
    WorkList::iterator current;
    s32 count;
    RainCommand cmd;
    u8 unk70[0x40];
    s16 alpha;

    static void Initialize();
};

void CObjRainA::Initialize() {
    for (s32 i = 1; i >= 0; i--) {
        D_3FBFD0[i] = NULL;
    }
}

extern "C" {
void func_0029C300(CObjRainA *, OBJWORK *);
void func_002AD7C0(CObjRainA *obj, OBJWORK *objw) {
    func_0029C300(obj, objw);
    if (obj->cmd.color[3] < obj->alpha) {
        obj->cmd.color[3]++;
    } else {
        objw->bun0 = 1;
    }
}

void func_002AD818(CObjRainA *obj, OBJWORK *objw) {
    func_0029C300(obj, objw);
    if (obj->cmd.color[3] > 0) {
        obj->cmd.color[3]--;
    } else {
        func_002ADDE8(objw);
    }
}

extern sceVu0FMATRIX camrev;

// The temporary matrix at SPAD + 0x80 takes the camera rotation and position.
void func_002ACDE8(CParticleRainA *p, f32 *v) {
    p->z = v[2];
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);
    ee_apply_matrix(p->pos, *(sceVu0FMATRIX *)0x70000080, v);
}

s32 func_002ACF20(CParticleRainA *p, RainCommand *cmd) {
    ee_add_xyzw(p->pos, p->pos, cmd->speed);
    f32 *v = (f32 *)0x70000000;
    ee_apply_matrix((f32 *)0x70000000, GameGbl.wvm, p->pos);
    bool wrap = false;
    if (v[0] < -cmd->width * 0.5f) {
        v[0] += cmd->width;
        wrap = true;
    } else if (v[0] > cmd->width * 0.5f) {
        v[0] -= cmd->width;
        wrap = true;
    }
    if (v[1] < -cmd->width * 0.5f) {
        v[1] += cmd->width;
        wrap = true;
    } else if (v[1] > cmd->width * 0.5f) {
        v[1] -= cmd->width;
        wrap = true;
    }
    if (v[2] < cmd->nearZ) {
        v[2] += cmd->farZ - cmd->nearZ;
        wrap = true;
    } else if (v[2] > cmd->farZ) {
        v[2] -= cmd->farZ - cmd->nearZ;
        wrap = true;
    }
    if (wrap) {
        func_002ACDE8(p, v);
    } else {
        p->z = v[2];
    }
    return 1;
}
}

extern "C" void func_002AEDB0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002AEE50(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
