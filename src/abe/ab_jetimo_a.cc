#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_model.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okzbios.h"
}

class CParticleJetimoA : public CObject {
    u8 unk[0x2E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleJetimoA>::CopyToSPAD(void *, CObjwork<CParticleJetimoA> *);

extern "C" CParticleJetimoA *func_0027F698(ParticlePool<CParticleJetimoA> *pool, CParticleJetimoA *top) {
    return pool->Next(top);
}

struct CObjJetimoA {
    WorkList m_list;
    u8 unk24[0x1C];
    sceVu0IVECTOR m_color;
    OBJWORK *m_parent;
    f32 m_zoom;
    s16 m_alpha;
    u8 unk5A[0x46];
    s16 m_count;
    s16 m_reset;
};

extern "C" bool func_00280A28(OBJWORK **objw, CObjJetimoA **work, OBJWORK **owner, s32 *next) {
    while ((*objw = OkGetOBJWORKD(6, 43, *next, next))) {
        *work = (CObjJetimoA *)(*objw)->work;
        if ((*work)->m_parent == *owner) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

extern "C" bool func_00280AB8(OBJWORK **objw, CObjJetimoA **work, OBJWORK **owner) {
    s32 next = 0;
    return func_00280A28(objw, work, owner, &next);
}

extern "C" void func_00280AE8(void *node) {
    freemem(node);
}

extern "C" void func_0027F7E8(CObjJetimoA *, OBJWORK *);

extern "C" void func_00280AD8(OBJWORK *objw) {
    func_0027F7E8((CObjJetimoA *)objw->work, objw);
}

extern "C" void abDeleteJetimoA(OBJWORK *jetimo) {
    OBJWORK *objw;
    CObjJetimoA *work;
    if (func_00280AB8(&objw, &work, &jetimo)) {
        work->m_alpha = 63;
        work->m_zoom = 8.0f;
        work->m_reset = 3;
        work->m_count = 0;
    }
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m0, sceVu0FVECTOR v1, s32 mode);

struct SonicRegs {
    CIVector uv, rgba;
    sceVu0IVECTOR xyz;
    bool Visible() {
        return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
    }
};

extern "C" bool func_00280AF0(CSonicModel *model, CGifPacket *pp, sceVu0FMATRIX *lsm,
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

extern "C" void func_00280E20(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00280EC0(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
