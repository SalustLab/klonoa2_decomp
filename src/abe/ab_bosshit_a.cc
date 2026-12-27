extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
}

#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"

struct CBosshitAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleBosshitA : public CObject {
public:
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    s16 m_alpha;
    s16 m_alpha_spd;
} __attribute__((aligned(16)));

extern "C" void func_00240BB8(CGifPacket *pp, CBosshitAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_00243438(void *);

struct BosshitWork {
    struct Cursor {
        CParticleBosshitA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleBosshitA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    BosshitWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00243438(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00242150(BosshitWork *, s32);

struct BosshitList {
    struct Node {
        BosshitWork work;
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

    void insert(iterator position, const BosshitWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const BosshitWork &x) {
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
                BosshitWork x;
                push_back(x);
                x.Free();
            }
            func_00242150(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct BosshitCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    u8 unk30[0x10];
    f32 m_width;
    f32 m_length;
    s16 m_alpha_spd;
};

struct CObjBosshitA {
    BosshitList m_list;
    u8 unk24[0xC];
    BosshitCommand m_cmd;
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    f32 m_speed;
    f32 m_life;
    s16 m_step;
    s16 m_flare;
};

extern "C" s32 func_00240FF8(CParticleBosshitA *p, void *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_speed[1] += 0.0f;
    p->m_alpha -= p->m_alpha_spd;
    if (p->m_alpha < p->m_alpha_spd) {
        p->Delete();
    }
    return 1;
}

extern "C" void func_002415A8(CObjBosshitA *work, f32 *pos, f32 speed, f32 width, s32 step,
                              s32 flare, s32 *color, s32 alpha_spd) {
    ee_copy_qword(work->m_cmd.m_posi, pos);
    work->m_cmd.m_posi[3] = 1.0f;
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_alpha_spd = alpha_spd;
    work->m_speed = speed;
    work->m_life = 180.0f;
    work->m_cmd.m_length = width * 0.5f;
    work->m_flare = flare;
    work->m_cmd.m_width = width;
    work->m_step = step;
    work->m_list.Reset(125 / work->m_step, 28);
    work->m_clip.Disable();
}

extern "C" void func_00242418(CObjBosshitA *, OBJWORK *);

extern "C" void func_00241DD8(CObjBosshitA *work, OBJWORK *objw) {
    func_00242418(work, objw);
    work->m_life -= 1.0f;
}

// The draw pass returns zero at 0x00242ED4 or one at 0x002433E8.
extern "C" bool func_00242648(CObjBosshitA *, OBJWORK *);
extern "C" void abLensFlaer(sceVu0FVECTOR pos, f32 scale);

extern "C" void func_00241E10(CObjBosshitA *work, OBJWORK *objw) {
    func_00242648(work, objw);
    if (work->m_flare && work->m_life > 150.0f) {
        abLensFlaer(objw->posi, (work->m_life - 150.0f) * 0.02111111f);
    }
}

template CParticleBosshitA *CObjwork<CParticleBosshitA>::Next(CParticleBosshitA *);

extern "C" void func_002422D0(void *node) {
    freemem(node);
}

extern "C" void func_002422D8(WorkList *list) {
    ClearWork<func_00243438, func_002422D0>(list);
}

extern "C" void func_002423B0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002423B8(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002423C0(OBJWORK *objw) {
    if (objw) {
        CObjBosshitA *work = (CObjBosshitA *)objw->work;
        func_002422D8((WorkList *)&work->m_list);
        func_002423B0(work);
        abEraseObjwork(objw);
    }
}

template void CObjwork<CParticleBosshitA>::CopyToSPAD(void *, CObjwork<CParticleBosshitA> *);

extern "C" void func_00243428(OBJWORK *objw) {
    func_00241E10((CObjBosshitA *)objw->work, objw);
}

extern "C" void func_00243438(void *data) {
    freemem(data);
}
