#ifndef AB_RIPPLE_DRAW_H
#define AB_RIPPLE_DRAW_H

#include "abe/ab_particle_draw.h"
#include "abe/ab_particle_env.h"

// HamonB and PoolA both call the first renderer at 0x00253C38.
// Each particle occupies a 0x30-byte slot in the shared pool.
class CObjHamonB;

struct RippleParticle : CObject {
    s16 alpha;
    f32 size;
    f32 speed;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR normal;
};

struct RippleModel {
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

typedef ParticleSlot<0x30> RippleSlot;
typedef ParticlePool<RippleSlot> RipplePool;

extern "C" {
void func_00243508(f32 *, f32 *, f32 *);
void func_00253AE8(RipplePool *, void *, RipplePool *);
RippleSlot *func_00253BE8(RipplePool *, RippleSlot *);
extern void *D_3FBF1C;
}

struct RippleEffect {
    typedef RippleSlot Particle;
    typedef RipplePool Pool;
};

struct RippleDraw : ParticleDraw<RippleEffect, 4, 11, 0x70000270, 0x70000290, 0x1470, 0x4B0> {
    void BuildMatrix(RippleParticle *p) {
        sceVu0FMATRIX rotation;
        sceVu0FVECTOR *rot = rotation;
        s32 *rgba = (s32 *)0x70000040;
        rgba[0] = rgba[1] = rgba[2] = rgba[3] = p->alpha;
        sceVu0FMATRIX &scale = *(sceVu0FMATRIX *)0x70000080;
        ee_unit_matrix(scale);
        scale[0][0] = scale[1][1] = scale[2][2] = p->size;

        f32 *normal = p->normal;
        sceVu0FVECTOR *rows = rotation;
        sceVu0FVECTOR basis[3];
        ee_normalize_vf2(basis[2], normal);
        basis[1][0] = 0.0f;
        sceVu0FVECTOR *axes = basis;
        axes[1][1] = 0.9999f;
        axes[1][2] = 0.001f;
        func_00243508(basis[0], basis[1], basis[2]);
        ee_normalize_vf2(basis[0], basis[0]);
        func_00243508(basis[1], basis[2], basis[0]);

        f32 *x = basis[0];
        f32 *y = basis[1];
        f32 *z = basis[2];
        ee_unit_matrix(rot);
        ee_copy_basis_rows(rows, x, y, z);
        rotation[2][3] = 0.0f;
        rotation[1][3] = 0.0f;
        rotation[0][3] = 0.0f;

        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, rot, *(sceVu0FMATRIX *)0x70000080);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->pos);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.d_wsm, *(sceVu0FMATRIX *)0x70000080);
    }

    bool Project(CGifPacket *pp) {
        RippleModel *model = (RippleModel *)0x700001C0;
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

    void DrawEnv(CGifPacket *pp) {
        RippleModel *model = (RippleModel *)0x700001C0;
        pp->Add(SCE_GS_ALPHA_2, 0x58);
        pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
        pp->Add(SCE_GS_TEST_2, 0x53001);
        pp->Add(SCE_GS_TEXFLUSH, 0);
        pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
        pp->Add(SCE_GS_TEX1_2, 0x60);
        pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
        pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    }

    static s32 Render(CObjHamonB *owner, OBJWORK *objw) {
        State *work = (State *)owner;
        WorkList::iterator it = work->list.begin();
        ParticleBounds *bounds = &work->bounds;
        RippleDraw r;
        Packet pack;
        CGifPacket *pp = &pack;
        s32 flip = 0;
        s32 block = 0;
        f32 *min = work->bounds.min;
        if (bounds->enabled) {
            work->visible = r.Check(min, work, bounds, objw) != 0;
            if (!work->visible) return 0;
        }

        u128 *data = work->command;
        sceDmaSync(DmaChtoSPR, 0, 0);
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0000180;
        dma[0x10 / 4] = (u32)data;
        dma[0x20 / 4] = 4;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        if (D_3FBF1C) {
            sceDmaSync(DmaChtoSPR, 0, 0);
            dma[0x80 / 4] = 0xF00001C0;
            dma[0x10 / 4] = (u32)D_3FBF1C;
            dma[0x20 / 4] = 11;
            dma[0] = 0x100;
        }

        WorkList::Node *head = it;
        func_00253AE8((RipplePool *)head,
                      (void *)(0x70002B70 + block * 0x4B0), (RipplePool *)0x70000270 + block);
        r.ResetPacket(pp, flip);
        r.DrawEnv(pp);
        flip = 1;
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();

        for (; it != work->list.end(); it++) {
            if (r.NextNode(it, 1) != work->list.end()) {
                WorkList::Node *source = r.NextNode(it, 1);
                s32 next = block ^ 1;
                func_00253AE8((RipplePool *)source,
                              (void *)(0x70002B70 + next * 0x4B0), (RipplePool *)0x70000270 + next);
            } else {
                sceDmaSync(DmaChtoSPR, 0, 0);
            }
            r.ResetPacket(pp, flip);
            s32 count = 0;
            RipplePool *curr = (RipplePool *)0x70000270 + block;
            for (RippleSlot *p = func_00253BE8(
                     curr, Iterator((RippleSlot *)((Block *)curr)->begin) + (-1));
                 p; p = func_00253BE8((RipplePool *)0x70000270 + block, p)) {
                r.BuildMatrix((RippleParticle *)p);
                if (!r.Project(pp)) {
                    pp->m_end = pp->m_giftag0 + 1;
                } else {
                    count++;
                }
            }
            if (count > 0) {
                flip ^= 1;
                sceDmaSync(DmaChGIF, 0, 0);
                pp->SendFromSPAD();
            }
            block ^= 1;
        }

        sceDmaSync(DmaChGIF, 0, 0);
        r.ResetPacket(pp, flip);
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        return 1;
    }
};

#endif
