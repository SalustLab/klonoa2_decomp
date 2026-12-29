#include "abe/ab_particle_update.h"
#include "abe/ab_worklist.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
}

extern "C" sceVu0FMATRIX camrev;

struct HanabiCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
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

extern "C" void func_00274DB0(void *);

struct HanabiWork {
    struct Cursor {
        CParticleHanabiB *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleHanabiB *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    HanabiWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00274DB0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00273CA8(HanabiWork *, s32);

struct HanabiList {
    struct Node {
        HanabiWork work;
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

    void insert(iterator position, const HanabiWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const HanabiWork &x) {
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
                HanabiWork x;
                push_back(x);
                x.Free();
            }
            func_00273CA8(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

class CObjHanabiA {
public:
    HanabiList m_list;
    HanabiList::iterator m_current;
    u8 unk28[8];
    HanabiCommand m_cmd;
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled;
        s16 mode;
        s32 state;
        u8 unk28[0x18];

        void Enable() {
            state = 0;
            mode = 1;
            enabled = 1;
        }
    } m_clip;
    f32 m_speed;
    static sceVu0FVECTOR *modelData;
    static void Initialize();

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

sceVu0FVECTOR *CObjHanabiA::modelData = NULL;

void CObjHanabiA::Initialize() {
    modelData = (sceVu0FVECTOR *)getBuff(1, sizeof(sceVu0FVECTOR) * 106, NULL, NULL);
    sceVu0FVECTOR *p = modelData;
    // Retail only writes xyz before copying each full quadword.
    sceVu0FVECTOR point;
    for (f32 angle = 0.0f; angle < M_PIf; angle += M_PIf / 13) {
        point[1] = _cos(angle);
        f32 radius = _sin(angle);
        f32 step = M_TWOPIf / 13 / _sin(angle);
        step = M_TWOPIf / step;
        step = M_TWOPIf / (s32)step;
        for (f32 rot = -M_PIf; rot < M_PIf; rot += step) {
            point[0] = _cos(rot) * radius;
            point[2] = _sin(rot) * radius;
            ee_copy_qword(*p++, point);
        }
    }
}

extern "C" void func_00273030(CObjHanabiA *work, f32 *pos, s32 *color, f32 speed) {
    ee_copy_qword(work->m_cmd.m_pos, pos);
    work->m_speed = speed;
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_list.Reset(106, 48);
    work->m_clip.min[0] = -600.0f;
    work->m_clip.min[1] = -500.0f;
    work->m_clip.min[2] = -600.0f;
    work->m_clip.min[3] = 1.0f;
    work->m_clip.max[0] = 600.0f;
    work->m_clip.max[1] = 1000.0f;
    work->m_clip.max[2] = 600.0f;
    work->m_clip.max[3] = 1.0f;
    work->m_clip.Enable();
}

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

extern "C" void func_00273CA8(HanabiWork *pool, s32 n) {
    ((ParticleStorage<CParticleHanabiB> *)pool)->Reset(n);
}

extern "C" CParticleHanabiB *func_00273D50(ParticleStorage<CParticleHanabiB> *pool, CParticleHanabiB *top) {
    ParticleStorage<CParticleHanabiB>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleHanabiB *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

template CParticleHanabiB *CObjwork<CParticleHanabiB>::Next(CParticleHanabiB *);
template void CObjwork<CParticleHanabiB>::CopyToSPAD(void *, CObjwork<CParticleHanabiB> *);

extern "C" s32 func_00273F30(CObjHanabiA *, OBJWORK *);

#include "abe/ab_particle_draw.h"

extern "C" {
extern CHanabiAModel *D_3FBF24;
}

struct HanabiADraw {
    typedef CParticleHanabiB Particle;
    typedef CHanabiAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBF24; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00272720(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00272BD8(p, (HanabiCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00273F30(CObjHanabiA *work, OBJWORK *objw) {
    ParticleDraw<HanabiADraw, 4, 6, 0x70000220, 0x70000240, 0x1320, 0x900, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00274DA0(OBJWORK *objw) {
    func_00273F30((CObjHanabiA *)objw->work, objw);
}

extern "C" void func_00274DB0(void *p) {
    freemem(p);
}

extern "C" void func_00274DB8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00274E58(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_00274E78(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00274E80(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

typedef ParticleUpdate<HanabiADraw, HanabiCommand> HanabiAUpdate;

extern "C" void func_00273920(CObjHanabiA *work, OBJWORK *objw) {
    HanabiAUpdate *update = (HanabiAUpdate *)work;
    s32 active = 0;
    for (CParticleHanabiB *p = update->Begin(); p; p = update->Next(p)) {
        active += func_00272B68(p, &update->cmd);
    }
    if (!active && objw) {
        objw->bun0 = 2;
    }
}
