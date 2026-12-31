#include "abe/ab_particle_draw.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_model.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okzbios.h"
}

class CParticleJetimoA : public CObject {
public:
    s16 alpha;
    f32 zoom;
    sceVu0FVECTOR pos;
    u8 unk20[0x10];
} __attribute__((aligned(16)));

extern "C" void func_00280AE8(void *);

struct JetimoWork : ParticleStorage<CParticleJetimoA> {
    JetimoWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00280AE8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00253828(JetimoWork *, s32);

struct JetimoList {
    struct Node {
        JetimoWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ptr->next;
            return old;
        }
        iterator operator--(int) {
            iterator old = *this;
            ptr = ptr->prev;
            return old;
        }
        iterator operator-(s32 n) {
            iterator it = *this;
            for (s32 i = 0; i < n; i++) {
                it--;
            }
            return it;
        }
        bool operator!=(const iterator &it) { return ptr != it.ptr; }
        operator Node *() { return ptr; }
        Node *operator->() { return ptr; }
    };

    Node root;
    iterator first;
    iterator last;
    s32 capacity;
    iterator begin() { return first; }
    iterator end() { return &root; }

    void init() {
        first = NULL;
        last = &root;
        capacity = 0;
    }

    void insert(iterator position, const JetimoWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const JetimoWork &x) {
        if (begin()) {
            insert(end() - 1, x);
        } else {
            iterator it = (Node *)getmem(sizeof(Node));
            it->work = x;
            it->prev = NULL;
            it->next = end();
            it->next->prev = it;
            first = it;
            capacity++;
        }
    }

    void Reset(s32 size, s32 block) {
        init();
        for (; size > 0; size -= block) {
            {
                JetimoWork x;
                push_back(x);
                x.Free();
            }
            func_00253828(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjJetimoA {
    JetimoList m_list;
    u8 unk24[0x1C];
    sceVu0IVECTOR m_color;
    OBJWORK *m_parent;
    f32 m_zoom;
    s16 m_alpha;
    u8 unk5A[6];
    struct Clip {
        u8 unk00[0x20];
        s16 enable;
        u8 unk22[0x1E];
        void Disable() { enable = 0; }
    } m_clip;
    s16 m_count;
    s16 m_reset;

    static bool Create(OBJWORK *&objw, CObjJetimoA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (CObjJetimoA *)getmem(sizeof(CObjJetimoA));
        objw->stat0 = 6;
        objw->stat1 = 43;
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

extern "C" bool func_00280AB8(OBJWORK **objw, CObjJetimoA **work, OBJWORK **owner);

extern "C" void func_00280AD8(OBJWORK *);

extern "C" void abSetJetimoA(OBJWORK *jetimo) {
    OBJWORK *objw;
    CObjJetimoA *work;
    if (CObjJetimoA::Create(objw, work, jetimo->posi)) {
        objw->dreff = func_00280AD8;
        objw->drmiref = func_00280AD8;
        sceVu0IVECTOR color;
        color[0] = 16;
        color[1] = 96;
        color[2] = 128;
        color[3] = 128;
        work->m_parent = jetimo;
        work->m_zoom = 2.0f;
        work->m_alpha = 64;
        ee_copy_qword(work->m_color, color);
        work->m_reset = 16;
        work->m_count = 0;
        CObjJetimoA::Clip *clip = &work->m_clip;
        work->m_list.Reset(16, 3);
        clip->Disable();
    }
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

extern "C" void func_0027F560(ParticleStorage<CParticleJetimoA> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleJetimoA *func_0027F608(ParticleStorage<CParticleJetimoA> *pool, CParticleJetimoA *top) {
    ParticleStorage<CParticleJetimoA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleJetimoA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" CParticleJetimoA *func_0027F698(ParticlePool<CParticleJetimoA> *pool, CParticleJetimoA *top) {
    return pool->Next(top);
}

template <>
void CObjwork<CParticleJetimoA>::CopyToSPAD(void *addr, CObjwork<CParticleJetimoA> *dst) {
    typedef ParticlePool<CParticleJetimoA> Pool;
    ((Pool *)this)->CopyToSPAD(addr, (Pool *)dst);
}

extern CSonicModel *D_3FBF48;
typedef CObjwork<CParticleJetimoA> JetPool;
extern "C" CParticleJetimoA *func_00253960(JetPool *, CParticleJetimoA *);
extern "C" bool MakePacket__11CSonicModelP10CGifPacketPt7CMatrix1ZfPt7CVector1ZiT3ii(
    CSonicModel *, CGifPacket *, sceVu0FMATRIX *, CIVector *, CIVector *, s32, s32);

struct JetimoCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR color;
    OBJWORK *parent;
};

struct JetimoDraw {
    typedef CParticleJetimoA Particle;
    typedef CSonicModel ModelType;
    typedef JetPool Pool;

    static void *Model() { return D_3FBF48; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_00253960(p, top);
    }

    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        pp->Add(SCE_GS_ALPHA_2, 0x48);
        pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
        pp->Add(SCE_GS_TEST_2, 0x73001);
        pp->Add(SCE_GS_TEXFLUSH, 0);
        pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
        pp->Add(SCE_GS_TEX1_2, 0x60);
        IENV env;
        s32 id = CTexManager::m_instance.Index(model->m_texid);
        TEXINFO *info = &texinfo[id];
        struct TEX0 {
            unsigned long : 26;
            unsigned long TW : 4;
            unsigned long TH : 4;
            unsigned long : 30;
        };
        TEX0 *tex = (TEX0 *)&info->tex0;
        env.tw = 1 << tex->TW;
        env.th = 1 << tex->TH;
        env.x = info->px;
        env.y = info->py;
        env.w = Pw(id);
        env.h = Ph(id);
        pp->Add(SCE_GS_CLAMP_2, SCE_GS_SET_CLAMP(3, 3, env.w - 1, env.x, env.h - 1, env.y));
        pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
        return model;
    }

    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        JetimoCommand *command = (JetimoCommand *)cmd;
        s32 *color = (s32 *)0x70000040;
        // The second command quadword holds the colour for both rings.
        ee_copy_following_qword((u128 *)color, (const u128 *)command);
        color[3] = p->alpha;
        ee_copy_qword((void *)0x70000050, color);
        OBJWORK *parent = command->parent;
        sceVu0FMATRIX *mat = (sceVu0FMATRIX *)0x70000080;

        for (s32 i = 0; i < 2; i++) {
            ee_unit_matrix(mat[i]);
            f32 scale = p->zoom - (1 - i) * 20.0f;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            mat[i][0][0] = mat[i][1][1] = mat[i][2][2] = scale;
            ee_translate_matrix(mat[i], mat[i], parent->posi);
            ee_translate_matrix(mat[i], mat[i], p->pos);
            ee_mul_matrix(mat[i], GameGbl.wsm, mat[i]);
        }
        MakePacket__11CSonicModelP10CGifPacketPt7CMatrix1ZfPt7CVector1ZiT3ii(
            model, pp, mat, (CIVector *)color, (CIVector *)color, 24, 1);
        return true;
    }
};

struct JetimoManager : ParticleDraw<JetimoDraw, 3, 0x32, 0x700004D0, 0x700004F0, 0x1C70, 0x90> {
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
        dma[0x20 / 4] = 3;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        if (Model()) {
            sceDmaSync(DmaChtoSPR, 0, 0);
            dma[0x80 / 4] = 0xF0000180 + 3 * 16;
            dma[0x10 / 4] = (u32)Model();
            dma[0x20 / 4] = 0x32;
            dma[0] = 0x100;
        }
        void *modelAddr = (void *)(0x70000180 + 3 * 16);
        WorkList::Node *firstNode = it;
        ((Pool *)firstNode)->CopyToSPAD((void *)(0x700004F0 + 2 * 0x1C70 + block * 0x90), (Pool *)0x700004D0 + block);
        ResetPacket(pp, flip);
        // The draw environment uses the first packet before we flip buffers.
        ModelType *model = DrawEnv(pp, modelAddr);
        flip = 1;
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        for (; it != work->list.end(); it++) {
            if (NextNode(it, 1) != work->list.end()) {
                WorkList::Node *source = NextNode(it, 1);
                s32 next = block ^ 1;
                ((Pool *)source)->CopyToSPAD((void *)(0x700004F0 + 2 * 0x1C70 + next * 0x90), (Pool *)0x700004D0 + next);
            } else {
                sceDmaSync(DmaChtoSPR, 0, 0);
            }
            ResetPacket(pp, flip);
            s32 count = 0;
            Pool *curr = (Pool *)0x700004D0 + block;
            Iterator first = Iterator((Particle *)((Block *)curr)->begin) + (-1);
            for (Particle *p = Next(curr, first); p; p = Next((Pool *)0x700004D0 + block, p)) {
                if (!MakePacket(p, (void *)0x70000180, model, pp)) {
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
        ResetPacket(pp, flip);
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        return 1;
    }
};

extern "C" s32 func_0027F7E8(CObjJetimoA *work, OBJWORK *objw) {
    JetimoManager draw;
    return draw.Draw(work, objw);
}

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

extern "C" void func_00280AD8(OBJWORK *objw) {
    func_0027F7E8((CObjJetimoA *)objw->work, objw);
}

extern "C" void func_00280AE8(void *node) {
    freemem(node);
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

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00280EE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
