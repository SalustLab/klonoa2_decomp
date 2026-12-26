#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"

extern "C" {
#include "nakano/objfunc.h"
}

void CGifPacket::SendFromSPAD() {
    m_buf->quad = 0;
    m_buf->word[0] = (m_end - m_buf - 2) | 0x70000000;
    if (m_end - m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)m_buf | 0x80000000));
    }
}

void CGifPacket::Init(void *buf) {
    m_buf = (CData *)buf;
    m_end = m_buf + 2;
    m_giftag1 = m_giftag0 = m_buf + 1;
}

struct CBillBoard {
    u8 unk[0x90];
    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;
} __attribute__((aligned(16)));

struct CParticleAuraA : CObject {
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
        f32 m_priolity;
        f32 m_zoom_speed_min;
        f32 m_zoom_speed_max;
        f32 m_rot_speed;
    };
};

extern "C" void func_0023A860(CGifPacket *pp, CBillBoard *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0023AB18(CParticleAuraA *p, CParticleAuraA::CCommand *cmd) {
    p->m_zoom = 0.0f;
    f32 range = cmd->m_zoom_speed_max - cmd->m_zoom_speed_min;
    p->m_zoom_spd = cmd->m_zoom_speed_min + range * abFRand();
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_spd = cmd->m_rot_speed * (abFRand() - 0.5f);
}

extern "C" bool func_0023AC10(CParticleAuraA *p, CParticleAuraA::CCommand *cmd) {
    p->m_rot += p->m_rot_spd;
    if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    }
    p->m_zoom += p->m_zoom_spd;
    if (p->m_zoom > cmd->m_scale) {
        p->Delete();
    }
    return true;
}

extern "C" bool func_0023AD58(CParticleAuraA::CCommand *, CBillBoard *, CGifPacket *, CIVector *, f32, f32);

extern "C" bool func_0023AC90(CParticleAuraA *p, CParticleAuraA::CCommand *cmd, CBillBoard *model, CGifPacket *pp) {
    f32 factor[2];
    CIVector *color = (CIVector *)0x70000000;
    factor[1] = (cmd->m_scale - p->m_zoom) / cmd->m_scale;
    factor[0] = factor[1] * factor[1];
    color[4].r = factor[cmd->m_color[0]] * 255.0f;
    color[4].g = factor[cmd->m_color[1]] * 255.0f;
    color[4].b = factor[cmd->m_color[2]] * 255.0f;
    color[4].a = cmd->m_color[3];
    return func_0023AD58(cmd, model, pp, &color[4], p->m_zoom, p->m_rot);
}

struct CObjAuraA {
    u8 unk00[0xD0];
    u16 m_stat0;
    u8 unkD2[0x5E];

    bool IsReserved() { return m_stat0 != 0; }
};

extern "C" void func_0023DC88(void *);

struct AuraWork {
    struct Cursor {
        CObjAuraA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CObjAuraA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    AuraWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0023DC88(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};


extern "C" void func_0023DAF0(AuraWork *, s32);

struct AuraList {
    struct Node {
        AuraWork work;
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
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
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

    void insert(iterator position, const AuraWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const AuraWork &x) {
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
                AuraWork x;
                push_back(x);
                x.Free();
            }
            func_0023DAF0(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjAuraAManager {
    AuraList m_work;
    u8 unk24[8];

    static CObjAuraAManager *m_instance;
    static bool Create(OBJWORK *&objw, CObjAuraAManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjAuraAManager *)getmem(sizeof(CObjAuraAManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 53;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjAuraAManager *CObjAuraAManager::m_instance;

extern "C" {

void func_0023BC68(CObjAuraAManager *);
void func_0023BE58(CObjAuraAManager *, OBJWORK *);
void func_0023DC90(OBJWORK *);
void func_0023DCA0(void *);
void func_0023C0A8(CObjAuraAManager *, OBJWORK *);
void *func_0023C1D8(OBJWORK *, f32 *, s32);
void func_0023B5E8(CObjAuraA *);

CObjAuraAManager *func_0023BBC0() {
    OBJWORK *objw;
    if (CObjAuraAManager::m_instance) {
        return CObjAuraAManager::m_instance;
    }
    if (!CObjAuraAManager::Create(objw, CObjAuraAManager::m_instance)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_0023DC90;
    func_0023BC68(CObjAuraAManager::m_instance);
    return CObjAuraAManager::m_instance;
}

void func_0023BC60() {
    CObjAuraAManager::m_instance = NULL;
}

void func_0023BC68(CObjAuraAManager *manager) {
    manager->m_work.Reset(50, 25);
}

void func_0023BF78(CObjAuraAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

void *abSetAuraA(OBJWORK *objw, s32 type) {
    return func_0023C1D8(objw, NULL, type);
}

void *func_0023C560(f32 *pos, s32 type) {
    return func_0023C1D8(NULL, pos, type);
}

void func_0023C588(OBJWORK *objw) {
    CObjAuraAManager *manager = func_0023BBC0();
    if (manager) {
        func_0023BE58(manager, objw);
    }
}

void abDeleteEnergyForgeFire(void *obj) {
    func_0023B5E8((CObjAuraA *)obj);
}

CParticleAuraA *func_0023C9B0(ParticlePool<CParticleAuraA> *pool, CParticleAuraA *top) {
    return pool->Next(top);
}

void func_0023CA00(void *ptr) {
    freemem(ptr);
}

void func_0023CA08(WorkList *list) {
    ClearWork<func_0023DCA0, func_0023CA00>(list);
}

void func_0023CAE0(ParticlePool<CParticleAuraA> *pool, void *addr, ParticlePool<CParticleAuraA> *dst) {
    pool->CopyToSPAD(addr, dst);
}

CObjAuraA *func_0023DBA8(ParticlePool<CObjAuraA> *pool, CObjAuraA *top) {
    return pool->Next(top);
}

void func_0023DC88(void *ptr) {
    freemem(ptr);
}

void func_0023DC90(OBJWORK *objw) {
    func_0023C0A8((CObjAuraAManager *)objw->work, objw);
}

void func_0023DCA0(void *ptr) {
    freemem(ptr);
}

}
