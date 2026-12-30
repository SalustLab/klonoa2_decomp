#include "abe/ab_particle_reserve.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_houshi_a.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" sceVu0FMATRIX camrev;
// 0x00276A84..0x00276A94 passes three vectors and a scalar in f12.
// 0x00304CF0..0x00304D14 interpolates all four components.
extern "C" void sceVu0InterVector(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR, f32);

struct HoushiCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
    f32 m_min_xz;
    f32 m_max_xz;
    f32 m_min_y;
    f32 m_max_y;
    f32 m_size;
    f32 m_width;
    f32 m_near;
    f32 m_far;
};

struct CHoushiAModel {
    u8 unk[0x50];
    unsigned long m_tex0;
    s16 m_texid;
};

class CParticleHoushiA : public CObject {
public:
    f32 m_depth;
    f32 m_time;
    f32 m_dt;
    sceVu0FVECTOR m_speed;
    sceVu0FVECTOR m_prev;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern "C" void func_00276328(CGifPacket *pp, CHoushiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    unsigned long tex0 = model->m_tex0;
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002768D8(CParticleHoushiA *p, HoushiCommand *cmd);

extern "C" void func_00276760(CParticleHoushiA *p, HoushiCommand *cmd, f32 *pos) {
    p->m_depth = pos[2];
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);
    ee_apply_matrix(p->m_pos, *(sceVu0FMATRIX *)0x70000080, pos);
    p->m_time = 1.0f;
    func_002768D8(p, cmd);
    func_002768D8(p, cmd);
}

extern "C" void func_00276640(CParticleHoushiA *p, HoushiCommand *cmd) {
    sceVu0FVECTOR pos;
    f32 min = -cmd->m_width * 0.5f;
    f32 max = cmd->m_width * 0.5f;
    pos[0] = min + (max - min) * abFRand();
    pos[1] = min + (max - min) * abFRand();
    f32 nearZ = cmd->m_near;
    f32 farZ = cmd->m_far;
    pos[2] = nearZ + (farZ - nearZ) * abFRand();
    pos[3] = 1.0f;
    func_00276760(p, cmd, pos);
}

extern "C" bool func_00276A40(CParticleHoushiA *p, HoushiCommand *cmd) {
    p->m_time += p->m_dt;
    if (p->m_time >= 1.0f) {
        func_002768D8(p, cmd);
    }
    sceVu0InterVector((f32 *)0x70000000, p->m_speed, p->m_prev, p->m_time);
    f32 *pos = (f32 *)0x70000000;
    ee_add_xyzw(p->m_pos, p->m_pos, (f32 *)0x70000000);
    ee_apply_matrix((f32 *)0x70000000, GameGbl.wvm, p->m_pos);
    bool wrap = false;
    if (pos[0] < -cmd->m_width * 0.5f) {
        pos[0] += cmd->m_width;
        wrap = true;
    } else if (pos[0] > cmd->m_width * 0.5f) {
        pos[0] -= cmd->m_width;
        wrap = true;
    }
    if (pos[1] < -cmd->m_width * 0.5f) {
        pos[1] += cmd->m_width;
        wrap = true;
    } else if (pos[1] > cmd->m_width * 0.5f) {
        pos[1] -= cmd->m_width;
        wrap = true;
    }
    if (pos[2] < cmd->m_near) {
        pos[2] += cmd->m_far - cmd->m_near;
        wrap = true;
    } else if (pos[2] > cmd->m_far) {
        pos[2] -= cmd->m_far - cmd->m_near;
        wrap = true;
    }
    if (wrap) {
        func_00276760(p, cmd, pos);
    } else {
        p->m_depth = pos[2];
    }
    return true;
}

// Like 0x25FC30, this reset constructs two vector elements
// in a 0x40-byte particle before allocating the pool.
struct HoushiSlot : CObject {
    f32 depth, time, dt;
    sceVu0FVECTOR speed;
    struct Point {
        sceVu0FVECTOR v;
        Point() {}
    } positions[2];
};

extern "C" void func_002775A8(ParticleStorage<CParticleHoushiA> *pool, s32 n) {
    ((ParticleStorage<HoushiSlot> *)pool)->Reset(n);
}

extern "C" CParticleHoushiA *func_00277670(ParticleStorage<CParticleHoushiA> *pool, CParticleHoushiA *top) {
    ParticleStorage<CParticleHoushiA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleHoushiA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

template CParticleHoushiA *CObjwork<CParticleHoushiA>::Next(CParticleHoushiA *);
template void CObjwork<CParticleHoushiA>::CopyToSPAD(void *, CObjwork<CParticleHoushiA> *);

OBJWORK *CObjHoushiA::m_objw;

void CObjHoushiA::Initialize() {
    m_objw = NULL;
}

extern "C" {

void func_00276110(s32 tex);
void func_00277750(CObjHoushiA *, OBJWORK *);
void func_00277960(OBJWORK *);
void func_00277A18(CObjHoushiA *, OBJWORK *);
s32 func_00277C48(CObjHoushiA *, OBJWORK *);
void func_00278AB8(OBJWORK *);
void func_00278AC8(void *);

void func_00276F78() {
    if (CObjHoushiA::m_objw) {
        CObjHoushiA::m_objw->bun0 = 2;
        CObjHoushiA::m_objw = NULL;
    }
}

}

struct HoushiWork : ParticleStorage<CParticleHoushiA> {
    HoushiWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00278AC8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

struct HoushiList {
    struct Node {
        HoushiWork work;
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
        bool operator==(const iterator &i) { return ptr == i.ptr; }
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

    void insert(iterator position, const HoushiWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const HoushiWork &x) {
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
                HoushiWork x;
                push_back(x);
                x.Free();
            }
            func_002775A8(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct HoushiState {
    HoushiList list;
    HoushiList::iterator cursor;
    s32 count;
    HoushiCommand cmd;
    s16 alpha;
    u8 unk72[0xE];
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;

    CParticleHoushiA *Alloc(CParticleHoushiA *from) {
        CParticleHoushiA *p = NULL;
        bool available = cursor != list.end();
        if (available) {
            do {
                p = func_00277670(&cursor->work, from);
                if (p) {
                    break;
                }
                cursor++;
                if (cursor == list.end()) {
                    break;
                }
                from = cursor->work.data.ptr;
            } while (cursor != list.end());
        }
        return p;
    }
};

extern "C" void func_00276F98(CObjHoushiA *work, OBJWORK *objw, f32 x, f32 y, f32 z, f32 w, f32 x1,
                              s32 count, sceVu0IVECTOR color, f32 y1, f32 z1, f32 w1) {
    HoushiState *state = (HoushiState *)work;
    CObjHoushiA::m_objw = objw;
    state->cmd.m_min_xz = x;
    state->cmd.m_max_xz = y;
    state->cmd.m_min_y = z;
    state->cmd.m_max_y = w;
    state->cmd.m_width = y1;
    state->cmd.m_near = z1;
    state->cmd.m_far = w1;
    state->cmd.m_size = x1;
    state->alpha = color[3];
    ee_copy_qword(state->cmd.m_color, color);
    state->cmd.m_color[3] = 0;
    state->list.Reset(count, 44);
    s32 i = 0;
    typedef ParticleReserve<CParticleHoushiA, ParticleStorage<CParticleHoushiA>, func_00277670> HoushiReserve;
    CParticleHoushiA *p = ((HoushiReserve *)state)->Reserve();
    for (; p; p = state->Alloc(p), i++) {
        func_00276640(p, &state->cmd);
        if (i >= 176) {
            break;
        }
    }
    state->clip.Disable();
}

extern "C" {

void func_00277400(CObjHoushiA *work, OBJWORK *objw) {
    if (++work->m_color[3] > work->m_alpha) {
        work->m_color[3] = work->m_alpha;
    }
    func_00277750(work, objw);
}

void func_00277428(CObjHoushiA *work, OBJWORK *objw) {
    if (--work->m_color[3] <= 0) {
        work->m_color[3] = 0;
        func_00277960(objw);
    } else {
        func_00277A18(work, objw);
    }
}

void func_00277450(f32 x, f32 y, f32 z, f32 w, f32 x1, s32 count, sceVu0IVECTOR color,
                   f32 y1, f32 z1, f32 w1, s32 tex) {
    OBJWORK *objw;
    CObjHoushiA *work;

    if (!CObjHoushiA::m_objw) {
        func_00276110(tex);
        if (CObjHoushiA::Create(objw, work)) {
            objw->drmiref = objw->dreff = func_00278AB8;
            func_00276F98(work, objw, x, y, z, w, x1, count, color, y1, z1, w1);
        }
    }
}

void func_002775A0() {
    func_00276F78();
}

void func_00277870(void *ptr) {
    freemem(ptr);
}

void func_00277878(WorkList *list) {
    ClearWork<func_00278AC8, func_00277870>(list);
}

void func_00277950(void *ptr) {
    freemem(ptr);
}

void func_00277958(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00277960(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00277878(list);
        func_00277950(list);
        abEraseObjwork(objw);
    }
}

void func_002779B8(void *ptr) {
    freemem(ptr);
}

void func_002779C0(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00277878(list);
        func_002779B8(list);
        abEraseObjwork(objw);
    }
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern CHoushiAModel *D_3FBF30;
bool func_00276C18(CParticleHoushiA *, HoushiCommand *, CHoushiAModel *, CGifPacket *);
}

struct HoushiADraw {
    typedef CParticleHoushiA Particle;
    typedef CHoushiAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBF30; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00276328(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00276C18(p, (HoushiCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00277C48(CObjHoushiA *work, OBJWORK *objw) {
    ParticleDraw<HoushiADraw, 5, 6, 0x70000230, 0x70000250, 0x11A0, 0xB00, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00278AB8(OBJWORK *objw) {
    func_00277C48((CObjHoushiA *)objw->work, objw);
}

void func_00278AC8(void *ptr) {
    freemem(ptr);
}

void func_00278AD0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_00278B70(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

}

typedef ParticleUpdate<HoushiADraw, HoushiCommand> HoushiAUpdate;

extern "C" void func_002772E0(void *work) {
    HoushiAUpdate *update = (HoushiAUpdate *)work;
    for (CParticleHoushiA *p = update->Begin(); p; p = update->Next(p)) {
        func_00276640(p, &update->cmd);
    }
}

extern "C" void func_00277750(CObjHoushiA *work, OBJWORK *objw) {
    HoushiAUpdate *update = (HoushiAUpdate *)work;
    for (CParticleHoushiA *p = update->Begin(); p; p = update->Next(p)) {
        func_00276A40(p, &update->cmd);
    }
}

extern "C" void func_00277A18(CObjHoushiA *work, OBJWORK *objw) {
    HoushiAUpdate *update = (HoushiAUpdate *)work;
    s32 count = 0;
    for (CParticleHoushiA *p = update->Begin(); p; p = update->Next(p)) {
        count += func_00276A40(p, &update->cmd);
    }
    if (!count) {
        func_002779C0(objw);
    }
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00278B90(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
