#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
extern "C" {
#include "nakano/objfunc.h"
}
#include <ee_vu0.h>

class CParticleRainA : public CObject {
public:
    f32 z;
    sceVu0FVECTOR pos;

    static void Initialize();
} __attribute__((aligned(16)));

void CParticleRainA::Initialize() {
}

typedef ParticlePool<CParticleRainA> RainPool;

struct RainCommand {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0IVECTOR color;
    f32 width;
    f32 nearZ;
    f32 depth;
    f32 farZ;
};

extern "C" {
extern OBJWORK *D_3FBFD0[2];

void func_002ACBF0(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void func_002ACDE8(CParticleRainA *, f32 *);

void func_002ACCD8(CParticleRainA *p, RainCommand *cmd) {
    sceVu0FVECTOR v;
    v[0] = (abFRand() - 0.5f) * cmd->width;
    v[1] = (abFRand() - 0.5f) * cmd->width;
    f32 nearZ = cmd->nearZ;
    f32 farZ = cmd->farZ;
    v[2] = nearZ + (farZ - nearZ) * abFRand();
    v[3] = 1.0f;
    func_002ACDE8(p, v);
}

extern sceVu0FMATRIX camrev;

// The temporary matrix at SPAD + 0x80 takes the camera rotation and position.
void func_002ACDE8(CParticleRainA *p, f32 *v) {
    p->z = v[2];
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);
    ee_apply_matrix(p->pos, *(sceVu0FMATRIX *)0x70000080, v);
}

s32 func_002ACF20(CParticleRainA *p, RainCommand *cmd) {
    ee_add_xyzw(p->pos, p->pos, cmd->speed);
    f32 *v = (f32 *)0x70000000;
    ee_apply_matrix((f32 *)0x70000000, GameGbl.wvm, p->pos);
    bool wrap = false;
    if (v[0] < -cmd->width * 0.5f) {
        v[0] += cmd->width;
        wrap = true;
    } else if (v[0] > cmd->width * 0.5f) {
        v[0] -= cmd->width;
        wrap = true;
    }
    if (v[1] < -cmd->width * 0.5f) {
        v[1] += cmd->width;
        wrap = true;
    } else if (v[1] > cmd->width * 0.5f) {
        v[1] -= cmd->width;
        wrap = true;
    }
    if (v[2] < cmd->nearZ) {
        v[2] += cmd->farZ - cmd->nearZ;
        wrap = true;
    } else if (v[2] > cmd->farZ) {
        v[2] -= cmd->farZ - cmd->nearZ;
        wrap = true;
    }
    if (wrap) {
        func_002ACDE8(p, v);
    } else {
        p->z = v[2];
    }
    return 1;
}

void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);


bool func_002AD0A8(CParticleRainA *p, RainCommand *cmd, void *model, CGifPacket *) {
    sceVu0IVECTOR **packet = (sceVu0IVECTOR **)model;
    ee_copy_matrix((void *)0x70000080, GameGbl.wsm);
    f32 *point = p->pos;
    ee_copy_qword((void *)0x70000000, point);
    ee_add_xyzw((f32 *)0x70000010, point, cmd->speed);
    sceVu0IVECTOR *color = (sceVu0IVECTOR *)0x70000040;
    ee_copy_qword(color[1], cmd->color);
    if (p->z > cmd->depth) {
        color[1][3] = (s32)(color[1][3] * (cmd->farZ - p->z) * (1.0f / (cmd->farZ - cmd->depth)));
    }
    ee_copy_qword((void *)0x70000040, cmd->color);
    color[0][3] = 0;
    sceVu0FVECTOR *pos = (sceVu0FVECTOR *)0x70000000;
    sceVu0IVECTOR *current;
    s32 mask = 0;
    s32 i;
    for (i = 0; i < 2; i++) {
        sceVu0IVECTOR *out = *packet;
        ee_copy_qword(out, color[i]);
        abVu0RotTransPers(out[1], *(sceVu0FMATRIX *)0x70000080, pos[i], 0);
        // Retail reloads the scratchpad cursor after clearing the projected W.
        (*(volatile sceVu0IVECTOR *volatile *)model)[1][3] = 0;
        current = *(sceVu0IVECTOR *volatile *)model;
        s32 *v = current[1];
        if ((v[0] | v[1] | (v[2] >> 4)) >> 16) {
            goto rewind;
        }
        bool visible = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8b00;
        mask = (mask >> 1) | (visible << 1);
        *packet = current + 2;
    }
    if (!mask) {
        *packet -= 4;
    }
    goto done;
rewind:
    *packet = current - 2 * i;
done:
    return true;
}

void func_002AEDA8(void *);
void func_002AED98(OBJWORK *);
void func_002ADDE8(OBJWORK *);
ParticleSlot<0x20> *func_0029C2B0(ParticlePool<ParticleSlot<0x20> > *, ParticleSlot<0x20> *);
}

struct RainWork {
    template <class T>
    struct iterator {
        T *ptr;
        iterator() {}
        iterator(T *p) : ptr(p) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(T *p) { ptr = p; return *this; }
    };

    typedef iterator<void> Cursor;
    Cursor data;
    iterator<CParticleRainA> end;
    s32 capacity;
    u8 unk0C[4];

    RainWork() {
        end.ptr = NULL;
        data = Cursor(NULL);
        capacity = 0;
    }

    void Free() {
        if (data.ptr) {
            func_002AEDA8(data.ptr);
        }
        end = NULL;
        data = NULL;
        capacity = 0;
    }
};

extern "C" void func_002ADA58(RainWork *, s32);

struct RainList {
    struct Node {
        RainWork work;
        void *prev;
        void *next;
    };
    struct iterator {
        void *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ((Node *)ptr)->next;
            return old;
        }
        iterator operator--(int) {
            iterator old = *this;
            ptr = ((Node *)ptr)->prev;
            return old;
        }
        iterator operator-(s32 n) {
            iterator it = *this;
            for (s32 i = 0; i < n; i++) {
                it--;
            }
            return it;
        }
        operator Node *() { return (Node *)ptr; }
        Node *operator->() { return (Node *)ptr; }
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

    void insert(iterator position, const RainWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        ((Node *)it->prev)->next = it;
        ((Node *)it->next)->prev = it;
        capacity++;
    }

    void push_back(const RainWork &x) {
        if (begin()) {
            insert(end() - 1, x);
        } else {
            iterator it = (Node *)getmem(sizeof(Node));
            it->work = x;
            it->prev = NULL;
            it->next = end();
            ((Node *)it->next)->prev = it;
            first = it;
            capacity++;
        }
    }

    void Reset(s32 size, s32 block) {
        init();
        for (; size > 0; size -= block) {
            {
                RainWork x;
                push_back(x);
                x.Free();
            }
            func_002ADA58(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

typedef ParticleStorage<CParticleRainA> RainSlots;

static inline RainSlots::Cursor operator-(const RainSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

extern "C" CParticleRainA *func_002ADAF8(RainSlots *, CParticleRainA *);

struct CObjRainA {
    RainList list;
    RainList::iterator current;
    s32 count;
    RainCommand cmd;
    struct State {
        u8 unk00[0x20];
        s16 frame;
        u8 unk22[0x1E];
        void Init() { frame = 0; }
    } state;
    s16 alpha;

    CParticleRainA *Next(CParticleRainA *top) {
        CParticleRainA *p = NULL;
        while (current != list.end()) {
            p = (CParticleRainA *)func_0029C2B0((ParticlePool<ParticleSlot<0x20> > *)current.ptr,
                                               (ParticleSlot<0x20> *)top);
            if (p) {
                break;
            }
            current++;
            top = RainSlots::Cursor(((RainSlots *)current.ptr)->data) - 1;
        }
        return p;
    }

    CParticleRainA *Begin() {
        count = 0;
        current = list.begin();
        return Next(RainSlots::Cursor(((RainSlots *)&current->work)->data) - 1);
    }

    CParticleRainA *Reserve(CParticleRainA *top) {
        CParticleRainA *p = NULL;
        bool active = current != list.end();
        if (active) {
            do {
                p = func_002ADAF8((RainSlots *)&current->work, top);
                if (p) {
                    break;
                }
                current++;
                if (current.ptr == list.end().ptr) {
                    break;
                }
                top = (CParticleRainA *)current->work.data.ptr;
            } while (current != list.end());
        }
        return p;
    }

    CParticleRainA *Reserve() {
        current = list.begin();
        RainList::Node *node = current;
        RainWork::Cursor top(node->work.data);
        return Reserve((CParticleRainA *)top.ptr);
    }

    static bool Create(OBJWORK *&objw, CObjRainA *&obj) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        obj = (CObjRainA *)getmem(sizeof(CObjRainA));
        objw->stat0 = 6;
        objw->stat1 = 45;
        objw->work = obj;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }


    static void Initialize();
};

void CObjRainA::Initialize() {
    for (s32 i = 1; i >= 0; i--) {
        D_3FBFD0[i] = NULL;
    }
}

extern "C" {
void func_0029C300(CObjRainA *, OBJWORK *);

void func_002AD2F0() {
    for (s32 i = 0; i < 2; i++) {
        if (D_3FBFD0[i]) {
            D_3FBFD0[i]->bun0 = 2;
            D_3FBFD0[i] = NULL;
        }
    }
}

void func_002AD328(CObjRainA *obj, OBJWORK *objw, f32 *speed, s32 *color, f32 width, f32 nearZ, f32 depth, f32 farZ) {
    for (s32 i = 0; i < 2; i++) {
        if (!D_3FBFD0[i]) {
            D_3FBFD0[i] = objw;
            break;
        }
    }
    ee_copy_qword(obj->cmd.speed, speed);
    ee_copy_qword(obj->cmd.color, color);
    obj->cmd.width = width;
    obj->cmd.nearZ = nearZ;
    obj->cmd.depth = depth;
    obj->cmd.farZ = farZ;
    obj->alpha = obj->cmd.color[3];
    obj->cmd.color[3] = 0;
    obj->list.Reset(420, 70);
    s32 i = 0;
    CParticleRainA *p = obj->Reserve();
    for (; p; p = obj->Reserve(p), i++) {
        func_002ACCD8(p, &obj->cmd);
        if (i >= 420) {
            break;
        }
    }
    obj->state.Init();
}

void func_002AD6A0(CObjRainA *obj) {
    for (CParticleRainA *p = obj->Begin(); p; p = obj->Next(p)) {
        func_002ACCD8(p, &obj->cmd);
    }
}

void func_002AD7C0(CObjRainA *obj, OBJWORK *objw) {
    func_0029C300(obj, objw);
    if (obj->cmd.color[3] < obj->alpha) {
        obj->cmd.color[3]++;
    } else {
        objw->bun0 = 1;
    }
}

void func_002AD818(CObjRainA *obj, OBJWORK *objw) {
    func_0029C300(obj, objw);
    if (obj->cmd.color[3] > 0) {
        obj->cmd.color[3]--;
    } else {
        func_002ADDE8(objw);
    }
}

void func_002AD870() {
    if (D_3FBFD0[0]) {
        return;
    }
    s32 i = 0;
    s32 white = 255;
    s32 nearAlpha = 20;
    s32 farAlpha = 15;
    for (; i < 2; i++) {
        OBJWORK *objw;
        CObjRainA *obj;
        if (!CObjRainA::Create(objw, obj)) {
            return;
        }
        objw->drmiref = objw->dreff = func_002AED98;
        sceVu0FVECTOR speed;
        sceVu0IVECTOR color;
        switch (i) {
        case 0: {
            speed[0] = -12.0f;
            speed[1] = 10.0f;
            speed[2] = 3.0f;
            speed[3] = 0.0f;
            color[0] = white;
            color[1] = white;
            color[2] = white;
            color[3] = nearAlpha;
            func_002AD328(obj, objw, speed, color, 300.0f, 0.0f, 400.0f, 500.0f);
            break;
        }
        case 1: {
            speed[0] = -12.0f;
            speed[1] = 10.0f;
            speed[2] = 3.0f;
            speed[3] = 0.0f;
            color[0] = white;
            color[1] = white;
            color[2] = white;
            color[3] = farAlpha;
            func_002AD328(obj, objw, speed, color, 160.0f, 0.0f, 100.0f, 150.0f);
            break;
        }
        }
    }
}

void thunk_FUN_002ad2f0() {
    func_002AD2F0();
}

void func_002ADA58(RainWork *pool, s32 n) {
    ((RainSlots *)pool)->Reset(n);
}

CParticleRainA *func_002ADAF8(RainSlots *pool, CParticleRainA *top) {
    RainSlots::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleRainA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The first halfword is CObject's reservation flag.
    *(u16 *)addr = 1;
    return addr;
}

CParticleRainA *func_002ADB88(RainPool *pool, CParticleRainA *top) {
    return pool->Next(top);
}

void func_002ADBD8(CObjRainA *obj) {
    for (CParticleRainA *p = obj->Begin(); p; p = obj->Next(p)) {
        func_002ACF20(p, &obj->cmd);
    }
}

void func_002ADCF8(void *ptr) {
    freemem(ptr);
}

void func_002ADD00(WorkList *list) {
    ClearWork<func_002AEDA8, func_002ADCF8>(list);
}

void func_002ADDD8(void *ptr) {
    freemem(ptr);
}

void func_002ADDE0(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002ADDE8(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002ADD00(list);
        func_002ADDD8(list);
        abEraseObjwork(objw);
    }
}
}

template <>
void CObjwork<CParticleRainA>::CopyToSPAD(void *addr, CObjwork<CParticleRainA> *dst) {
    ((RainPool *)this)->CopyToSPAD(addr, (RainPool *)dst);
}

#include "abe/ab_particle_draw.h"

extern "C" void *D_3FBFC8;

struct RainADraw {
    typedef CParticleRainA Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFC8; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029C2B0((ParticlePool<ParticleSlot<0x20> > *)p, (ParticleSlot<0x20> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002ACBF0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002AD0A8(p, (RainCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002ADF28(void *work, OBJWORK *objw) {
    ParticleDraw<RainADraw, 4, 1, 0x700001C4, 0x700001F0, 0x12A0, 0x8C0, 0x41, 2, 0x249> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002AED98(OBJWORK *objw) {
    func_002ADF28(objw->work, objw);
}

extern "C" void func_002AEDA8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002AEDB0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002AEE50(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002AEE70(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
