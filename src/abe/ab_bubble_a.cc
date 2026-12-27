#include "abe/ab_worklist.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
}

extern "C" sceVu0FMATRIX camrev;

struct CBubbleAModel {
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

class CParticleBubbleA : public CObject {
public:
    f32 m_zoom;
    f32 m_rot;
    f32 m_speed;
    sceVu0FVECTOR m_posi;
} __attribute__((aligned(16)));

struct CBubbleACommand {
    u8 unk[0x10];
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_center;
    f32 m_speed;
    f32 m_radius;
    f32 m_zoom;
    f32 m_height;
};

struct CObjBubbleA;
extern "C" void func_00247238(void *);

struct BubbleWork {
    struct Cursor {
        CObjBubbleA *ptr;
        Cursor() {}
        Cursor(CObjBubbleA *p) : ptr(p) {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CObjBubbleA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    BubbleWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00247238(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00246150(BubbleWork *, s32);

struct Bubbles {
    struct Node {
        BubbleWork work;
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

    void insert(iterator position, const BubbleWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const BubbleWork &x) {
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
                BubbleWork x;
                push_back(x);
                x.Free();
            }
            func_00246150(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CBubbleAParticleWork {
    u8 m_data[0xB0];
};

struct CObjBubbleA : CBubbleAParticleWork, CObject {
    u8 unkB2[0xE];
    s16 m_mode;
    u8 unkC2[0x4E];
} __attribute__((aligned(16)));

class CObjBubbleAManager {
    Bubbles m_list;
    Bubbles::iterator m_it;
    s32 m_count;
    static CObjBubbleAManager *m_instance;

public:
    static void Initialize();
    void Init();
};

CObjBubbleAManager *CObjBubbleAManager::m_instance;

extern "C" void func_00244828(CGifPacket *pp, CBubbleAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" bool func_00244D28(CParticleBubbleA *particle, CBubbleACommand *command) {
    particle->m_posi[1] += particle->m_speed;
    if (particle->m_posi[1] < command->m_height) {
        particle->Delete();
    }
    return true;
}

// 0x0023DD68 forwards to abRotTransPers. The call at 0x00244F90 passes zero in a3.
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00244D58(CParticleBubbleA *p, CBubbleACommand *cmd, CBubbleAModel *model, CGifPacket *pp) {
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ((s32 *)0x70000040)[2] = ((s32 *)0x70000040)[1] = ((s32 *)0x70000040)[0] = 128;
    ((s32 *)0x70000040)[3] = 64;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_zoom;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_posi);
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

void CObjBubbleAManager::Init() {
    m_list.Reset(50, 25);
}

void CObjBubbleAManager::Initialize() {
    m_instance = NULL;
}

extern "C" void func_00245B90(CObjBubbleAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_00245BA0(CObjBubbleAManager *manager, OBJWORK *objw) {
}

template CParticleBubbleA *CObjwork<CParticleBubbleA>::Next(CParticleBubbleA *);
template void CObjwork<CParticleBubbleA>::CopyToSPAD(void *, CObjwork<CParticleBubbleA> *);

extern "C" void func_00246018(void *node) {
    freemem(node);
}

template CObjBubbleA *CObjwork<CObjBubbleA>::Next(CObjBubbleA *);

#include "abe/ab_particle_draw.h"

extern "C" {
extern CBubbleAModel *D_3FBE7C;
}

struct BubbleADraw {
    typedef CParticleBubbleA Particle;
    typedef CBubbleAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE7C; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00244828(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00244D58(p, (CBubbleACommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002463D0(CObjBubbleA *work, OBJWORK *objw) {
    ParticleDraw<BubbleADraw, 4, 6, 0x70000220, 0x70000240, 0xD20, 0x400, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00247238(void *node) {
    freemem(node);
}

extern "C" void func_00247258(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002472F8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" {
void func_00247250(void *node) {
    freemem(node);
}

void func_00244B28(CParticleBubbleA *p, CBubbleACommand *cmd) {
    f32 angle = abFRand() * M_TWOPIf + -M_PIf;
    f32 distance = abFRand() * 0.05f * cmd->m_radius;
    f32 x = _sin(angle) * distance;
    f32 z = _cos(angle) * distance;
    ((f32 *)SPR_MEM)[0] = x;
    ((f32 *)SPR_MEM)[1] = 0;
    ((f32 *)SPR_MEM)[2] = z;
    ((f32 *)SPR_MEM)[3] = 0;
    ee_add_xyzw(p->m_posi, (f32 *)SPR_MEM, cmd->m_pos);
    p->m_zoom = (abFRand() * 0.5f + 0.5f) * cmd->m_zoom;
    p->m_rot = abFRand() * M_TWOPIf + -M_PIf;
    p->m_speed = cmd->m_speed * p->m_zoom;
}
}

extern "C" {
void func_0031DA88(void *);

void func_00246020(WorkList *list, s32 flags) {
    FreeNodes<func_00246018>(list);
    ClearPool<func_00247250>(&list->root);
    if (flags & 1) {
        func_0031DA88(list);
    }
}

void func_002460E8(WorkList *list, s32 flags) {
    func_00246020(list, flags);
}

void func_002460F0(WorkList *list, s32 flags) {
    func_002460E8(list, flags);
}
}
