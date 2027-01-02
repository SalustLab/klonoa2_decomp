extern "C" {
#include <libvu0.h>
}
#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_draw.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "abe/ab_access.h"
void abSetShibukiB2(f32 *, f32, f32, f32, s32, s32);
}

struct TakiVertex {
    sceVu0FVECTOR v;

    TakiVertex() {}
    f32 *Data() { return v; }
};

class CParticleTakiA : public CObject {
public:
    TakiVertex line[20];
    f32 startWidth;
    f32 m_width;
    f32 st[3][2];
    f32 scale[3][2];
    u8 strips;
    u8 unk189[7];
    s32 timer;
    s32 count;
    s32 Func();
} __attribute__((aligned(16)));

extern "C" void func_0029B3A0(void *);

struct TakiWork : ParticleStorage<CParticleTakiA> {
    TakiWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0029B3A0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002D1E50(TakiWork *, s32);

struct TakiList {
    struct Node {
        TakiWork work;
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

    void insert(iterator position, const TakiWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const TakiWork &x) {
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
                TakiWork x;
                push_back(x);
                x.Free();
            }
            func_002D1E50(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

class CObjTakiA {
public:
    TakiList m_list;
    TakiList::iterator m_cursor;
    s32 m_count;
    struct Command {
        u8 unk00[0xE0];
        sceVu0FVECTOR *line;
        s16 end;
    } __attribute__((aligned(16))) m_cmd;
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    static CObjTakiA *m_instance;
    static bool Create(OBJWORK *&objw, CObjTakiA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjTakiA *)getmem(sizeof(CObjTakiA));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 39;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

struct CTakiModel {
    struct CParam {
        TakiVertex point[20];
        f32 width[2];
        f32 st[3][2];
        f32 delta[3][2];
        s8 end;
    };

    struct Regs {
        f32 s, t, q, pad;
        CIVector color;
        sceVu0IVECTOR xyz;

        bool Visible() {
            return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
        }
    };

    struct CWork {
        sceVu0FMATRIX wsm;
        sceVu0FVECTOR camera;
        TakiVertex row[2];
        sceVu0FVECTOR pos;
        TakiVertex side[2];
        sceVu0FVECTOR normal;
        Regs *src;
        u8 pad[12];
        sceVu0FVECTOR up;

        f32 *View() { return camera; }
    };

    u64 header;
    u64 tex0[3];
    s16 texid[3];
    u64 alpha[3];
    u64 test[3];
};

extern CTakiModel *D_3FC060;

extern "C" void func_002D00C8(s32 line, s32 base) {
    struct TEX0 {
        unsigned long : 34;
        unsigned long TCC : 1;
        unsigned long TFX : 2;
        unsigned long : 18;
        unsigned long CSM : 1;
        unsigned long CSA : 5;
        unsigned long CLD : 3;
    };
    TEX0 *tex;

    CTakiModel *model = (CTakiModel *)getBuff(1, sizeof(CTakiModel), NULL, NULL);
    D_3FC060 = model;
    model->tex0[0] = texinfo[CTexManager::m_instance.Index(base)].tex0;
    model->texid[0] = base;
    model->tex0[1] = texinfo[CTexManager::m_instance.Index(line)].tex0;
    model->texid[2] = line;
    model->texid[1] = line;
    model->tex0[2] = texinfo[CTexManager::m_instance.Index(line)].tex0;

    model->alpha[0] = 0x4A;
    model->test[0] = 0x70000;
    tex = (TEX0 *)&model->tex0[0];
    tex->TCC = 1;
    tex->TFX = 0;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;

    model->alpha[1] = 0x54;
    model->test[1] = 0x73001;
    tex = (TEX0 *)&model->tex0[1];
    tex->TCC = 0;
    tex->TFX = 1;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;

    model->alpha[2] = 0x54;
    model->test[2] = 0x70000;
    tex = (TEX0 *)&model->tex0[2];
    tex->TCC = 0;
    tex->TFX = 1;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
}

extern "C" void func_002D0280(CGifPacket *pp, CTakiModel *) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002D0348(CParticleTakiA *p, CObjTakiA::Command *cmd) {
    s32 n = cmd->end;
    p->timer = 0;
    p->count = n - 2;
    p->strips = p->count;
    sceVu0FVECTOR d, sq;
    ee_sub_xyzw(d, cmd->line[0], cmd->line[1]);
    ee_mul_xyzw(sq, d, d);
    p->startWidth = _sqrt(sq[0] + sq[1] + sq[2]) * 0.5f;
    ee_sub_xyzw(d, cmd->line[n - 3], cmd->line[n - 2]);
    ee_mul_xyzw(sq, d, d);
    p->m_width = _sqrt(sq[0] + sq[1] + sq[2]) * 0.5f;
    p->st[0][0] = 3.0f;
    p->st[1][0] = 3.0f;
    p->st[2][0] = 3.0f;
    p->st[0][1] = 3.0f;
    p->st[1][1] = 3.0f;
    p->scale[0][0] = 1.0f;
    p->scale[1][0] = 0.9f;
    p->scale[2][0] = 1.1f;
    p->scale[0][1] = 0.5f;
    p->scale[1][1] = 0.4f;
    p->st[2][1] = 3.0f;
    p->scale[2][1] = 0.6f;
    u8 count = p->strips;
    s32 i = 0;
    if ((s8)count > 0) {
        do {
            ee_copy_vector_qword(p->line[i].v, cmd->line[i + 1]);
        } while (++i < (s8)count);
    }
}

s32 CParticleTakiA::Func() {
    // Retail copies the wrap limits from 0x003FC050 and scroll rates from 0x003F18E0.
    f32 limits[2] = {3.0f, 3.0f};
    f32 delta[3][2] = {{0.0f, 0.025f}, {0.001f, 0.03f}, {-0.002f, 0.02f}};
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < 3; j++) {
            st[j][i] -= delta[j][i];
            if (st[j][i] < 0.0f) {
                st[j][i] += limits[i];
            } else if (st[j][i] > limits[i]) {
                st[j][i] -= limits[i];
            }
        }
    }
    if (timer > 0) {
        timer--;
        return 1;
    }

    // Intersect each waterfall segment with a horizontal plane through the player.
    f32 *pos = abGetKlonoa(0)->posi;
    f32 *center = (f32 *)0x70000000;
    ee_copy_qword((void *)0x70000000, pos);
    center[1] -= 65.0f;
    f32 *n = (f32 *)0x70000020;
    ((f32 *)0x70000010)[0] = 0.0f;
    ((f32 *)0x70000010)[1] = -1.0f;
    ((f32 *)0x70000010)[2] = 0.0f;
    ((f32 *)0x70000010)[3] = 1.0f;
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000010);
    n[3] = -sceVu0InnerProduct(center, (f32 *)0x70000020);
    for (TakiVertex *p = line + 1; p < line + count; p++) {
        f32 *prev = p[-1].v;
        f32 *point = (f32 *)0x70000010;
        sceVu0FVECTOR d;
        f32 offset = ((f32 *)0x70000020)[3];
        ee_sub_xyzw(d, p->v, prev);
        f32 t = -(sceVu0InnerProduct(prev, (f32 *)0x70000020) + offset) / sceVu0InnerProduct(d, (f32 *)0x70000020);
        ee_scale_xyzw(d, d, t);
        ee_add_xyzw(point, d, prev);
        if (t >= 0.0f && t <= 1.0f) {
            f32 *target = (f32 *)0x70000000;
            sceVu0FVECTOR diff, square;
            ee_sub_xyzw(diff, target, (f32 *)0x70000010);
            ee_mul_xyzw(square, diff, diff);
            if (_sqrt(square[0] + square[1] + square[2]) < 30.0f) {
                timer = 2;
                abSetShibukiB2((f32 *)0x70000000, 3.0f, 5.0f, 0.002f, 2, 5);
                if (abRand() & 1) {
                    CSound::On(0x0019019006A08300L, pos, 0);
                } else {
                    CSound::On(0x0019019006A08301L, pos, 0);
                }
                break;
            }
        }
    }
    return 1;
}

s32 D_3FC058 = 1;
CObjTakiA *CObjTakiA::m_instance = NULL;
CTakiModel *D_3FC060 = NULL;

extern "C" void func_002D1FB0(OBJWORK *);
extern "C" void func_002D0980(CObjTakiA *);

extern "C" CObjTakiA *func_002D08D8() {
    OBJWORK *objw;
    if (CObjTakiA::m_instance) {
        return CObjTakiA::m_instance;
    }
    if (!CObjTakiA::Create(objw, CObjTakiA::m_instance)) {
        return NULL;
    }
    objw->dreff = func_002D1FB0;
    objw->drmiref = func_002D1FB0;
    func_002D0980(CObjTakiA::m_instance);
    return CObjTakiA::m_instance;
}

extern "C" void func_002D0978() {
    CObjTakiA::m_instance = NULL;
}

extern "C" void func_002D0980(CObjTakiA *work) {
    work->m_list.Reset(30, 1);
    work->m_clip.Disable();
}

extern "C" CParticleTakiA *func_002D1F18(TakiWork *, CParticleTakiA *);

static inline CParticleTakiA *ReserveParticle(CObjTakiA *work, CParticleTakiA *top) {
    CParticleTakiA *p = NULL;
    bool active = work->m_cursor != work->m_list.end();
    if (active) {
        do {
            p = func_002D1F18(&work->m_cursor->work, top);
            if (p) break;
            work->m_cursor++;
            if (work->m_cursor.ptr == work->m_list.end().ptr) break;
            top = work->m_cursor->work.data;
        } while (work->m_cursor != work->m_list.end());
    }
    return p;
}

extern "C" CParticleTakiA *func_002D0B78(CObjTakiA *work, sceVu0FVECTOR *line, s32 end) {
    work->m_cmd.line = line;
    work->m_cmd.end = end;
    work->m_cursor = work->m_list.begin();
    CParticleTakiA *p = ReserveParticle(work, TakiWork::Cursor(work->m_cursor->work.data));
    if (p) {
        func_002D0348(p, &work->m_cmd);
    }
    return p;
}

extern "C" void abRegistShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);

extern "C" void abSetTakiA(sceVu0FVECTOR *line, s32 end, sceVu0IVECTOR color) {
    CObjTakiA *work = func_002D08D8();
    if (work) {
        CParticleTakiA *p = func_002D0B78(work, line, end);
        sceVu0FVECTOR pos;
        ee_add_xyzw(pos, line[end - 3], line[end - 2]);
        ee_scale_xyzw(pos, pos, 0.5f);
        abRegistShibukiA(pos, p->m_width * 0.75f, _sqrt(p->m_width), p->m_width * 0.003f, color);
    }
}

extern "C" void abDeleteTakiA() {
}

extern "C" void abLoadTakiA(void *buf, s32 *color) {
    TakiVertex line[20];
    s16 *data = (s16 *)buf;
    s32 count = *data++;
    for (s32 i = 0; i < count; i++) {
        s32 n = *data++;
        for (s32 j = 0; j < n; j++) {
            for (s32 k = 0; k < 3; k++) {
                line[j].v[k] = *data * (1.0f / 32.0f) * 16.0f;
                if (D_3FC058) {
                    D_3FC058 = 0;
                }
                data++;
            }
            line[j].v[3] = 1.0f;
        }
        abSetTakiA((sceVu0FVECTOR *)line, n, color);
    }
}

template void CObjwork<CParticleTakiA>::CopyToSPAD(void *, CObjwork<CParticleTakiA> *);

extern "C" CParticleTakiA *func_002D0F30(ParticlePool<CParticleTakiA> *pool, CParticleTakiA *top) {
    return pool->Next(top);
}

extern "C" CParticleTakiA *func_0029B0F8(CObjwork<CParticleTakiA> *, CParticleTakiA *);
extern "C" bool func_002D24C8(CTakiModel *, CGifPacket *, CTakiModel::CParam *, s32, CIVector *, CTakiModel::CWork *);
extern "C" bool func_002D1FC0(CTakiModel *, CGifPacket *, CTakiModel::CParam *, s32, CIVector *, CTakiModel::CWork *);

struct TakiADraw {
    typedef CParticleTakiA Particle;
    typedef CObjwork<Particle> Pool;
    typedef CTakiModel ModelType;

    static void *Model() { return D_3FC060; }
    static Particle *Next(Pool *pool, Particle *top) { return func_0029B0F8(pool, top); }

    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002D0280(pp, model);
        return model;
    }

    static void SetUp() {
        ((f32 *)0x70000250)[0] = 0.0f;
        ((f32 *)0x70000250)[1] = 1.0f;
        ((f32 *)0x70000250)[2] = 0.0f;
        ((f32 *)0x70000250)[3] = 1.0f;
    }

    static bool MakePacket(Particle *p, void *addr, ModelType *model, CGifPacket *pp, CIVector *color) {
        CTakiModel::CWork *work = (CTakiModel::CWork *)0x70000190;
        CTakiModel::CParam *param = (CTakiModel::CParam *)&p->line[0].v;
        ee_copy_matrix(work->wsm, GameGbl.wsm);
        ee_copy_qword(work->camera, GameGbl.cam.posi);
        SetUp();
        func_002D24C8(model, pp, param, 0, color, work);
        for (s32 i = 1; i < 3; i++) {
            func_002D1FC0(model, pp, param, i, color, work);
        }
        return true;
    }
};

struct TakiManager : ParticleDraw<TakiADraw, 15, 6, 0x700002C8, 0x700002F0, 0x18B0, 0x1A0> {
    static Particle *Begin(Pool *curr) {
        Iterator first = Iterator((Particle *)((Block *)curr)->begin) + (-1);
        return Next(curr, first);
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

        s32 alpha = 48;
        u128 *command = work->command;
        sceDmaSync(DmaChtoSPR, 0, 0);
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0000180;
        dma[0x10 / 4] = (u32)command;
        dma[0x20 / 4] = 15;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        if (Model()) {
            sceDmaSync(DmaChtoSPR, 0, 0);
            dma[0x80 / 4] = 0xF0000270;
            dma[0x10 / 4] = (u32)Model();
            dma[0x20 / 4] = 6;
            dma[0] = 0x100;
        }

        WorkList::Node *firstNode = it;
        ((Pool *)firstNode)->CopyToSPAD((void *)(0x70003450 + block * 0x1A0), (Pool *)0x700002C8 + block);
        ResetPacket(pp, flip);
        flip = 1;
        CTakiModel *model = DrawEnv(pp, (void *)0x70000270);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        for (; it != work->list.end(); it++) {
            if (NextNode(it, 1) != work->list.end()) {
                WorkList::Node *source = NextNode(it, 1);
                s32 next = block ^ 1;
                ((Pool *)source)->CopyToSPAD((void *)(0x70003450 + next * 0x1A0), (Pool *)0x700002C8 + next);
            } else {
                sceDmaSync(DmaChtoSPR, 0, 0);
            }
            ResetPacket(pp, flip);
            s32 count = 0;
            Pool *curr = (Pool *)0x700002C8 + block;
            for (Particle *p = Begin(curr); p; p = Next((Pool *)0x700002C8 + block, p)) {
                sceVu0IVECTOR rgba;
                rgba[0] = 128;
                rgba[1] = 128;
                rgba[2] = 128;
                rgba[3] = alpha;
                CIVector *color = (CIVector *)rgba;
                if (!MakePacket(p, (void *)0x70000180, model, pp, color)) {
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

extern "C" s32 func_002D0F80(CObjTakiA *work, OBJWORK *objw) {
    TakiManager draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002D1E50(TakiWork *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleTakiA *func_002D1F18(TakiWork *pool, CParticleTakiA *top) {
    ParticleStorage<CParticleTakiA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleTakiA *addr = p;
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

extern "C" void func_002D1FA8(void *p) {
    freemem(p);
}

extern "C" void func_002D1FB0(OBJWORK *objw) {
    func_002D0F80((CObjTakiA *)objw->work, objw);
}

struct FENV {
    f32 x, y, w, h, tw, th;
};

static inline void Get(FENV *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    struct TEX0 {
        unsigned long : 26;
        unsigned long TW : 4;
        unsigned long TH : 4;
        unsigned long : 30;
    };
    TEX0 *tex = (TEX0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

static inline unsigned long TakiClamp(s32 id) {
    IENV bounds;
    s32 texid = CTexManager::m_instance.Index(id);
    TEXINFO *info = &texinfo[texid];
    bounds.tw = 1 << ((info->tex0 >> 26) & 15);
    bounds.th = 1 << ((info->tex0 >> 30) & 15);
    s32 x = *(u16 *)&info->px;
    bounds.x = x;
    s16 height = Ph(texid);
    bounds.y = info->py;
    bounds.w = Pw(texid);
    bounds.h = height;
    unsigned long clamp = SCE_GS_SET_CLAMP(3, 3, bounds.w - 1, bounds.x, bounds.h - 1, bounds.y);
    return clamp;
}

extern "C" bool func_002D1FC0(CTakiModel *model, CGifPacket *pp, CTakiModel::CParam *param,
                               s32 id, CIVector *color, CTakiModel::CWork *work) {
    FENV env;
    Get(&env, model->texid[id]);
    f32 adds = param->delta[id][0] * env.w;
    f32 addt = param->delta[id][1] * env.h;
    pp->Add(SCE_GS_ALPHA_2, model->alpha[id]);
    pp->Add(SCE_GS_TEST_2, model->test[id]);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->tex0[id]);
    pp->Add(SCE_GS_CLAMP_2, TakiClamp(model->texid[id]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CTakiModel::Regs *regs = (CTakiModel::Regs *)pp->m_end;
    CTakiModel::Regs *src = work->src;
    s32 end = param->end;
    f32 t = param->st[id][1] * env.h;
    for (s32 i = 0; i < end; i++) {
        f32 s = param->st[id][0] * env.w;
        for (s32 j = 0; j < 2; j++) {
            f32 q = src->q;
            regs->t = t * q;
            regs->s = s * q;
            regs->q = q;
            ee_copy_qword(&regs->color, &src->color);
            regs->color.a = 0;
            ee_copy_qword(regs->xyz, src->xyz);
            regs++;
            src++;
            s += adds;
        }
        t += addt;
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x25C);
    return true;
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

static inline f32 TakiLength(f32 *v) {
    sceVu0FVECTOR square;
    ee_mul_xyzw(square, v, v);
    return _sqrt(square[0] + square[1] + square[2]);
}

extern "C" bool func_002D24C8(CTakiModel *model, CGifPacket *pp, CTakiModel::CParam *param,
                               s32 id, CIVector *color, CTakiModel::CWork *work) {
    s32 flg_z = 0;
    s32 flip0 = 0, flip1 = 1;
    s32 flg_xy = 0;
    f32 f = 0.0f;
    s32 end, i;
    f32 width, dw, t, s;
    FENV env;
    Get(&env, model->texid[id]);
    f32 adds = param->delta[id][0] * env.w;
    f32 addt = param->delta[id][1] * env.h;
    pp->Add(SCE_GS_ALPHA_2, model->alpha[id]);
    pp->Add(SCE_GS_TEST_2, model->test[id]);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->tex0[id]);
    pp->Add(SCE_GS_CLAMP_2, TakiClamp(model->texid[id]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CTakiModel::Regs *regs = (CTakiModel::Regs *)pp->m_end;
    work->src = regs;
    end = param->end;
    width = param->width[0];
    dw = (width - param->width[1]) / (end - 1);
    ee_sub_xyzw(work->row[flip0].Data(), param->point[0].Data(), work->View());
    work->row[flip0].v[3] = 1.0f;
    ee_sub_xyzw(work->row[flip1].Data(), param->point[1].Data(), work->View());
    work->row[flip1].v[3] = 1.0f;
    ee_sub_xyzw(work->side[0].Data(), work->row[flip1].Data(), work->row[flip0].Data());
    func_00243508(work->side[0].Data(), work->side[0].Data(), work->row[flip0].Data());
    ee_normalize_vf2(work->side[0].Data(), work->side[0].Data());
    ee_scale_xyzw(work->side[0].Data(), work->side[0].Data(), width);
    ee_scale_xyzw(work->side[1].Data(), work->side[0].Data(), -1.0f);
    t = param->st[id][1] * env.h;
    s = param->st[id][0] * env.w;
    TakiVertex *side = work->side;
    for (s32 j = 0; j < 2; regs++, j++, s += adds) {
        ee_copy_qword(&regs->color, color);
        regs->color.a = 0;
        ee_add_xyzw(work->pos, param->point[0].Data(), side[j].v);
        s32 *v = regs->xyz;
        abVu0RotTransPers(v, work->wsm, work->pos, 0);
        f32 q = 16.0f / v[3];
        regs->t = t * q;
        regs->s = s * q;
        regs->q = q;
        if (((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0) flg_z |= 4;
        if (regs->Visible()) flg_xy |= 4;
        flg_z >>= 1;
        flg_xy >>= 1;
    }
    width -= dw;
    t += addt;
    for (i = 1; i < end; i++) {
        s = param->st[id][0] * env.w;
        for (s32 j = 0; j < 2; regs++, j++, s += adds) {
            ee_copy_qword(&regs->color, color);
            regs->color.a = regs->color.a * f;
            ee_add_xyzw(work->pos, param->point[i].Data(), work->side[j].Data());
            s32 *v = regs->xyz;
            abVu0RotTransPers(v, work->wsm, work->pos, 0);
            f32 q = 16.0f / v[3];
            regs->t = t * q;
            regs->s = s * q;
            regs->q = q;
            if (((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0) flg_z |= 4;
            if (regs->Visible()) flg_xy |= 4;
            v[3] = (!(flg_z == 7 && flg_xy != 0)) << 15;
            flg_z >>= 1;
            flg_xy >>= 1;
        }
        flip0 ^= 1;
        flip1 ^= 1;
        ee_sub_xyzw(work->row[flip1].Data(), param->point[i + 1].Data(), work->View());
        work->row[flip1].v[3] = 1.0f;
        width -= dw;
        ee_sub_xyzw(work->side[0].Data(), work->row[flip1].Data(), work->row[flip0].Data());
        f32 dot = sceVu0InnerProduct(work->side[0].Data(), work->row[flip1].Data());
        f = dot / (TakiLength(work->side[0].Data()) * TakiLength(work->row[flip1].Data()));
        if (f < -0.8f || f > 0.8f) {
            f = (f >= 0.0f ? 1.0f - f : f + 1.0f) * 5.0f;
        } else {
            f = 1.0f;
        }
        func_00243508(work->side[0].Data(), work->side[0].Data(), work->row[flip1].Data());
        ee_normalize_vf2(work->side[0].Data(), work->side[0].Data());
        ee_scale_xyzw(work->side[0].Data(), work->side[0].Data(), width);
        ee_scale_xyzw(work->side[1].Data(), work->side[0].Data(), -1.0f);
        t += addt;
    }
    CTakiModel::Regs *tail = regs - 1;
    tail->color.a = 0;
    --tail;
    tail->color.a = 0;
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x25C);
    return true;
}

extern "C" void func_002D2FD8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002D3078(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void hSeKeyOn3(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D30A0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002D30A8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
