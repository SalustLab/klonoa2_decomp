#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"

struct CBillBoard {
    u8 unk[0x90];
    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;
} __attribute__((aligned(16)));

struct CParticleAuraC : CObject {
    f32 m_zoom;
    f32 m_zoom_spd;
    f32 m_rot;
    f32 m_rot_spd;

    struct CCommand {
        u8 unk00[0x10];
        sceVu0IVECTOR m_color;
        sceVu0FVECTOR m_offset;
        sceVu0FVECTOR m_posi;
        OBJWORK *m_objw;
        f32 m_scale;
        f32 m_zoom_scale;
        f32 m_scale_max;
        f32 m_priolity;
        f32 m_zoom_speed_min;
        f32 m_zoom_speed_max;
        f32 m_rot_speed;
    };
};

extern "C" void func_0023E1E8(CGifPacket *pp, CBillBoard *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x52);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0023E4A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_zoom = cmd->m_scale;
    f32 range = cmd->m_zoom_speed_max - cmd->m_zoom_speed_min;
    p->m_zoom_spd = -(cmd->m_zoom_speed_min + range * abFRand());
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_spd = cmd->m_rot_speed * (abFRand() - 0.5f);
}

extern "C" bool func_0023E5A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_rot += p->m_rot_spd;
    if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    }
    p->m_zoom += p->m_zoom_spd;
    if (p->m_zoom < 0.0f) {
        p->m_zoom = 0.0f;
        p->Delete();
    }
    return true;
}

extern "C" bool func_0023E718(CParticleAuraC::CCommand *, CBillBoard *, CGifPacket *, CIVector *, f32, f32);

extern "C" bool func_0023E628(CParticleAuraC *p, CParticleAuraC::CCommand *cmd, CBillBoard *model, CGifPacket *pp) {
    f32 factor[2];
    CIVector *color = (CIVector *)0x70000000;
    factor[1] = (cmd->m_scale - p->m_zoom) / cmd->m_scale;
    factor[0] = factor[1] * factor[1];
    f32 alpha = cmd->m_color[3] / 128.0f;
    factor[1] *= alpha;
    factor[0] *= alpha;
    color[4].r = factor[cmd->m_color[0]] * 255.0f;
    color[4].g = factor[cmd->m_color[1]] * 255.0f;
    color[4].b = factor[cmd->m_color[2]] * 255.0f;
    color[4].a = 128;
    return func_0023E718(cmd, model, pp, &color[4], p->m_zoom * cmd->m_zoom_scale, p->m_rot);
}

extern "C" void func_00240890(void *);

struct AuraCWork {
    struct Cursor {
        CParticleAuraC *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleAuraC *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    AuraCWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00240890(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0023F810(AuraCWork *, s32);

struct AuraCList {
    struct Node {
        AuraCWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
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

    void insert(iterator position, const AuraCWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const AuraCWork &x) {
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
                AuraCWork x;
                push_back(x);
                x.Free();
            }
            func_0023F810(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjAuraC {
    AuraCList m_list;
    AuraCList::iterator m_cursor;
    u8 unk28[8];
    CParticleAuraC::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x5E];
        void Disable() { enabled = 0; }
    } m_clip;
    sceVu0IVECTOR m_color;
    OBJWORK *m_eff;
    s16 m_state;
    s16 m_count;
    s16 m_time;

    void SetScale(f32 scale);
};

extern "C" OBJWORK *func_00248530(OBJWORK *, f32, f32, f32, s32);
extern "C" void func_00248698(void *, f32, f32);

extern "C" void func_0023ED00(CObjAuraC *work, OBJWORK *objw, f32 *pos, s32 *color, f32 scale,
                              f32 priority, f32 min, f32 max, f32 speed, s32 time) {
    work->m_cmd.m_objw = NULL;
    ee_copy_qword(work->m_cmd.m_posi, pos);
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_scale = scale;
    work->m_cmd.m_zoom_scale = 0.001f;
    work->m_cmd.m_scale_max = 1.0f;
    work->m_cmd.m_priolity = priority;
    work->m_cmd.m_zoom_speed_min = min;
    work->m_cmd.m_zoom_speed_max = max;
    work->m_cmd.m_rot_speed = speed;
    work->m_color[0] = 144;
    work->m_color[1] = 64;
    work->m_color[2] = 192;
    work->m_color[3] = 128;
    work->m_state = time > 0;
    work->m_time = time;
    work->m_count = 0;
    work->m_list.Reset(56, 28);
    work->m_clip.Disable();
    work->m_eff = func_00248530(objw, 120.0f, -12.0f, 1.0f, 1);
}

void CObjAuraC::SetScale(f32 scale) {
    m_cmd.m_scale_max = scale;
    func_00248698(m_eff, 500.0f, -50.0f);
}

extern "C" void func_0023F278(CObjAuraC *, OBJWORK *);

namespace AbFunc {
void abDeleteAuraC(OBJWORK *objw) {
    ((CObjAuraC *)objw->work)->m_state = 2;
}

void abSetAuraCScale(OBJWORK *objw, f32 scale) {
    ((CObjAuraC *)objw->work)->SetScale(scale);
}
}

extern "C" CParticleAuraC *func_0023F948(ParticlePool<CParticleAuraC> *pool, CParticleAuraC *top) {
    return pool->Next(top);
}

extern "C" void func_0023F9A0(ParticlePool<CParticleAuraC> *pool, void *addr, ParticlePool<CParticleAuraC> *dst) {
    pool->CopyToSPAD(addr, dst);
}

template<class T> void abEraseObjwork(T *objw) {
    objw->stat0 = 0;
}

template void abEraseObjwork(OBJWORK *objw);

#include "abe/ab_particle_draw.h"

extern "C" {
extern CBillBoard *D_3FBE68;
}

struct AuraCDraw {
    typedef CParticleAuraC Particle;
    typedef CBillBoard ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_0023F9A0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBE68; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_0023F948(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0023E1E8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0023E628(p, (CParticleAuraC::CCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_0023FAA0(CObjAuraC *work, OBJWORK *objw) {
    ParticleDraw<AuraCDraw, 6, 11, 0x70000290, 0x700002B0, 0x16E0, 0x230> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00240880(OBJWORK *objw) {
    func_0023F278((CObjAuraC *)objw->work, objw);
}

extern "C" void func_00240890(void *p) {
    freemem(p);
}

extern "C" void func_00240898(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00240938(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
