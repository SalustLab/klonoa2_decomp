#ifndef AB_PARTICLE_DRAW_H
#define AB_PARTICLE_DRAW_H

#include "abe/ab_drawenv.h"
#include "abe/ab_worklist.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

// Common clipping and double-buffered scratchpad path in the particle managers.
// The command starts at +0x30. The two bounds and the draw flag follow it.
struct ParticleBounds {
    sceVu0FVECTOR min;
    sceVu0FVECTOR max;
    s16 enabled;
    s16 count;
    sceVu0FMATRIX *matrix;
};

struct ParticleMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

template <class Effect, int commandQwc, int modelQwc, int poolAddr, int packetAddr,
          int packetSize, int blockSize, int regs = 0, int nreg = 0, int prim = 0>
struct ParticleDraw : Effect {
    typedef typename Effect::Particle Particle;
    typedef typename Effect::Pool Pool;
    typedef typename ParticlePool<Particle>::iterator Iterator;

    struct State {
        WorkList list;
        u8 pad[0x30 - sizeof(WorkList)];
        u128 command[commandQwc];
        ParticleBounds bounds;
        s32 visible;
    };

    struct Packet : CGifPacket {
        Packet() { Init((void *)packetAddr); }
    };

    // DMA descriptors begin with a qword pointer. Sprite models advance
    // their own output cursor while other particles append to the packet.
    struct Block {
        CGifPacket::CData *volatile begin;
    };

    struct Sprite {
        u128 *volatile cursor;
    };

    bool Visible(sceVu0FMATRIX mtx) {
        s32 *v = (s32 *)0x70000040;
        abVu0RotTransPers(v, mtx, (f32 *)0x70000000, 0);
        bool inside = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
        return inside;
    }

    s32 CheckBox(ParticleMatrix &mat) {
        f32 *pos = (f32 *)0x70000000;
        f32 *low = (f32 *)0x70000010;
        f32 *high = (f32 *)0x70000020;
        s32 *v = (s32 *)0x70000040;
        ee_copy_next_qword(pos);
        if (Visible(mat.Get()) && v[3] > 0) return 8;
        pos[0] = high[0];
        if (Visible(mat.Get()) && v[3] > 0) return 7;
        pos[1] = high[1];
        if (Visible(mat.Get()) && v[3] > 0) return 6;
        pos[0] = low[0];
        if (Visible(mat.Get()) && v[3] > 0) return 5;
        pos[2] = high[2];
        if (Visible(mat.Get()) && v[3] > 0) return 4;
        pos[1] = low[1];
        if (Visible(mat.Get()) && v[3] > 0) return 3;
        pos[0] = high[0];
        if (Visible(mat.Get()) && v[3] > 0) return 2;
        // Retail copies max.y to x on the last test (0x0027D1AC).
        pos[0] = high[1];
        if (Visible(mat.Get())) {
            bool positive = v[3] > 0;
            if (positive) return 1;
        }
        return 0;
    }

    s32 Check(f32 *min, State *work, ParticleBounds *bounds, OBJWORK *objw) {
        sceVu0FMATRIX *matrix = bounds->matrix;
        if (matrix) {
            ee_copy_matrix((void *)0x700000C0, *matrix);
            ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *matrix);
        } else {
            ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
            ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->posi);
            ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x700000C0);
        }
        ee_copy_qword((void *)0x70000010, min);
        ee_copy_qword((void *)0x70000020, work->bounds.max);
        sceVu0FVECTOR a, b;
        ee_apply_matrix(a, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000010);
        ee_apply_matrix(b, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000020);
        f32 *cam = (f32 *)0x70000000;
        ee_copy_qword(cam, GameGbl.cam.posi);
        if (a[0] < cam[0] && cam[0] < b[0] &&
            a[1] < cam[1] && cam[1] < b[1] &&
            a[2] < cam[2] && cam[2] < b[2]) return 1;

        f32 step = 2.0f / (2 * bounds->count - 1);
        ParticleMatrix scale, test;
        u16 subdivisions = bounds->count;
        ee_copy_matrix(test.Get(), (void *)0x70000080);
        ee_unit_matrix(scale.Get());
        f32 t = 1.0f - step;
        s32 i = 0;
        s32 limit = (s16)subdivisions;
        while (i < limit) {
            if (CheckBox(test)) return 1;
            scale.rows[0].v[0] = scale.rows[1].v[1] = scale.rows[2].v[2] = t;
            ee_mul_matrix(test.Get(), *(sceVu0FMATRIX *)0x70000080, scale.Get());
            t -= step;
            ++i;
            limit = bounds->count;
        }
        return 0;
    }

    void ResetPacket(CGifPacket *pp, s32 flip) {
        pp->m_buf = (CGifPacket::CData *)(packetAddr + flip * packetSize);
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    }

    WorkList::iterator NextNode(const WorkList::iterator &start, s32 n) {
        WorkList::iterator it = start;
        while (--n >= 0) it++;
        return it;
    }

    s32 Draw(void *owner, OBJWORK *objw) {
        State *work = (State *)owner;
        WorkList::iterator it = work->list.begin();
        ParticleBounds *bounds = &work->bounds;
        Packet pack;
        CGifPacket *pp = &pack;
        s32 flip = 0;
        s32 block = 0;
        f32 *min = work->bounds.min;
        if (bounds->enabled) {
            work->visible = Check(min, work, bounds, objw) != 0;
            if (!work->visible) return 0;
        }

        u128 *command = work->command;
        sceDmaSync(DmaChtoSPR, 0, 0);
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0000180;
        dma[0x10 / 4] = (u32)command;
        dma[0x20 / 4] = commandQwc;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        if (Model()) {
            sceDmaSync(DmaChtoSPR, 0, 0);
            dma[0x80 / 4] = 0xF0000180 + commandQwc * 16;
            dma[0x10 / 4] = (u32)Model();
            dma[0x20 / 4] = modelQwc;
            dma[0] = 0x100;
        }
        void *modelAddr = (void *)(0x70000180 + commandQwc * 16);
        WorkList::Node *firstNode = it;
        ((Pool *)firstNode)->CopyToSPAD((void *)(packetAddr + 2 * packetSize + block * blockSize), (Pool *)poolAddr + block);
        ResetPacket(pp, flip);
        flip = 1;
        typename Effect::ModelType *model = Effect::DrawEnv(pp, modelAddr);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        for (; it != work->list.end(); it++) {
            if (NextNode(it, 1) != work->list.end()) {
                WorkList::Node *source = NextNode(it, 1);
                s32 next = block ^ 1;
                ((Pool *)source)->CopyToSPAD((void *)(packetAddr + 2 * packetSize + next * blockSize), (Pool *)poolAddr + next);
            } else {
                sceDmaSync(DmaChtoSPR, 0, 0);
            }
            if (nreg) {
                CGifPacket::CData *buf = (CGifPacket::CData *)(packetAddr + flip * packetSize);
                pp->m_buf = buf;
                pp->m_end = buf + 2;
                ((Sprite *)model)->cursor = (u128 *)(buf + 2);
                pp->m_giftag1 = pp->m_giftag0 = buf + 1;
            } else {
                ResetPacket(pp, flip);
            }
            s32 count = 0;
            Pool *curr = (Pool *)poolAddr + block;
            Iterator first = Iterator((Particle *)((Block *)curr)->begin) + (-1);
            for (Particle *p = Next(curr, first); p; p = Next((Pool *)poolAddr + block, p)) {
                if (!MakePacket(p, (void *)0x70000180, model, pp)) {
                    pp->m_end = pp->m_giftag0 + 1;
                } else {
                    count++;
                }
            }
            if (count > 0) {
                if (nreg) {
                    pp->m_end = (CGifPacket::CData *)((Sprite *)model)->cursor;
                    pp->Terminate(regs, nreg, prim);
                }
                flip ^= 1;
                sceDmaSync(DmaChGIF, 0, 0);
                pp->SendFromSPAD();
            }
            block ^= 1;
        }
        sceDmaSync(DmaChGIF, 0, 0);
        ResetPacket(pp, flip);
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        return 1;
    }
};

#endif
