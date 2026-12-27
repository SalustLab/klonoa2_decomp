#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct ExpLayer { f32 u, v, du, dv; };

class CParticle : public CObject {
public:
    s16 alpha;
    f32 scale, dscale;
    sceVu0FVECTOR pos;
    ExpLayer layers[2];
} __attribute__((aligned(16)));

template CParticle *CObjwork<CParticle>::Next(CParticle *);
template void CObjwork<CParticle>::CopyToSPAD(void *, CObjwork<CParticle> *);

struct ExpCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    u8 unk30[0x10];
    f32 radius, speed;
    s16 enabled;
};
extern "C" {
void func_0025E7A0(CGifPacket *, void *) {
}

s32 func_0025EA20(CParticle *p, ExpCommand *cmd) {
    p->scale += p->dscale;
    p->dscale *= 0.95;
    p->alpha -= 3;
    if (p->alpha < 4) {
        p->Delete();
        return 0;
    }
    // Retail reads each UV pair at +0x20, advancing the base by 16.
    struct LayerView {
        u8 prefix[0x20];
        ExpLayer uv;
    };
    for (int i = 0; i < 2; i++) {
        LayerView *row = (LayerView *)((u8 *)p + i * sizeof(ExpLayer));
        row->uv.u += row->uv.du;
        if (row->uv.u < 1.0f) row->uv.u += 1.0f;
        else if (row->uv.u > 2.0f) row->uv.u -= 1.0f;
        row->uv.v += row->uv.dv;
        if (row->uv.v < 1.0f) row->uv.v += 1.0f;
        else if (row->uv.v > 2.0f) row->uv.v -= 1.0f;
    }
    return 1;
}

}

struct CObjExp00 {
    u8 unk00[0xD0];

    static bool Create(OBJWORK *&objw, CObjExp00 *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjExp00 *)getmem(sizeof(CObjExp00));
        objw->stat0 = 6;
        objw->stat1 = 13;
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

extern "C" {
s32 func_0025FFE0(CObjExp00 *, OBJWORK *);

void func_0025F728(CObjExp00 *, f32 *, f32, f32, s32, s32, bool);
void func_00260DB8(OBJWORK *objw);
void func_0025FB00(f32 *, f32, f32, s32, s32, s32);

void func_0025FAE0(f32 *pos, f32 radius, s32 count) {
    func_0025FB00(pos, radius, 10.0f, count, 0, 1);
}

void func_0025FAF8(f32 *pos, f32 radius, f32 speed, s32 count, s32 wait) {
    func_0025FB00(pos, radius, speed, count, wait, 1);
}

void func_0025FB00(f32 *pos, f32 radius, f32 speed, s32 count, s32 wait, s32 enabled) {
    OBJWORK *objw;
    CObjExp00 *work;
    if (CObjExp00::Create(objw, work, pos)) {
        objw->drmiref = objw->dreff = func_00260DB8;
        func_0025F728(work, pos, radius, speed, count, wait, enabled != 0);
    }
}

void abSetBuppyA(f32 *pos) {
    func_0025FAF8(pos, 60.0f, 8.0f, 6, 0);
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBEB8;
bool func_0025EB48(void *, void *, void *, CGifPacket *);
}

struct Exp00Draw {
    typedef CParticle Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBEB8; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0025E7A0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0025EB48(p, cmd, model, pp);
    }
};

extern "C" s32 func_0025FFE0(CObjExp00 *work, OBJWORK *objw) {
    ParticleDraw<Exp00Draw, 5, 9, 0x70000260, 0x70000280, 0x1CA0, 0x200> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00260DB8(OBJWORK *objw) {
    func_0025FFE0((CObjExp00 *)objw->work, objw);
}

void func_00260DC8(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_00260DD0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00260E70(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
