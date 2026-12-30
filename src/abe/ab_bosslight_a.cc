#include "abe/ab_packet.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_particle_reserve.h"
#include "abe/ab_random.h"
#include "sdk/ee_vu0.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
}

struct BossLightColor {
    sceVu0IVECTOR v;
    BossLightColor() {}
};

struct BossLightParticle : CObject {
    sceVu0FVECTOR pos;
    f32 scale;
    s16 alpha;
};

struct BossLightCommand {
    u8 unk00[0x10];
    sceVu0FVECTOR pos;
    sceVu0IVECTOR color;
    sceVu0FVECTOR origin;
    f32 rot[4];
    f32 scale;
    f32 width;
    f32 power;
};

extern "C" void func_00244618(void *);

struct BossLightStorage : ParticleStorage<BossLightParticle> {
    BossLightStorage() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00244618(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002442A8(ParticleStorage<BossLightParticle> *, s32);

struct BossLightList {
    struct Node {
        BossLightStorage work;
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

    void insert(iterator position, const BossLightStorage &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const BossLightStorage &x) {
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
                BossLightStorage x;
                push_back(x);
                x.Free();
            }
            func_002442A8(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct BossLightWork {
    BossLightList list;
    BossLightList::iterator current;
    s32 count;
    BossLightCommand cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;
    CSound sound;
    s16 life;

    static bool Create(OBJWORK *&objw, BossLightWork *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (BossLightWork *)getmem(sizeof(BossLightWork));
        objw->stat0 = 6;
        objw->stat1 = 69;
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

extern "C" {

// The empty draw environment precedes particle initialisation.
void func_00243518(CGifPacket *, void *) {
}

void func_00243520(BossLightParticle *p, BossLightCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    p->scale = 0.15f;
    p->alpha = cmd->color[3];
}

s32 func_00243548(BossLightParticle *p, BossLightCommand *) {
    p->scale *= 1.075f;
    p->alpha -= 5;
    if (p->alpha < 6) p->Delete();
    return 1;
}

void func_00290100(f32 *, f32 *, s32 *, f32, f32, s32);

void func_00243580(BossLightParticle *p, BossLightCommand *cmd, void *model, CGifPacket *pp) {
    sceVu0FVECTOR dir;
    dir[0] = 0.0f;
    dir[1] = 1.0f;
    dir[2] = 0.0f;
    dir[3] = 1.0f;
    f32 x = p->pos[0];
    f32 y = p->pos[1] + cmd->rot[1];
    if (y > M_PIf) y -= M_TWOPIf;
    else if (y < -M_PIf) y += M_TWOPIf;
    ee_unit_matrix((sceVu0FVECTOR *)0x70000080);
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *matrix = rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 sn = _sin(x);
        f32 neg = -sn;
        f32 cs = _cos(x);
        ee_rotation_x(matrix, cs, neg, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *matrix = rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 sn = _sin(y);
        f32 cs = _cos(y);
        ee_rotation_y(matrix, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    ee_apply_matrix(dir, (sceVu0FVECTOR *)0x70000080, dir);
    sceVu0IVECTOR color;
    f32 angle = x + y;
    for (s32 i = 0; i < 3; i++) {
        if (angle > M_PIf) angle -= M_TWOPIf;
        color[i] = (s32)((_sin(angle) + 1.0f) * 120.0f);
        angle += M_PIf * 0.5f;
    }
    color[3] = p->alpha;
    func_00290100(cmd->origin, dir, color, cmd->width, p->scale * cmd->scale, 0);
}

void func_00244608(OBJWORK *objw);
void func_00243948(BossLightWork *work, f32 *pos, f32 width, f32 scale, s32 life, s32 *color) {
    ee_copy_qword(work->cmd.origin, pos);
    f32 x = abFRand() * M_TWOPIf + (-M_PIf);
    f32 y = abFRand() * M_TWOPIf + (-M_PIf);
    work->cmd.width = width;
    work->cmd.scale = scale;
    work->cmd.power = 1.0f;
    work->cmd.rot[0] = x;
    work->cmd.rot[1] = y;
    ee_copy_qword(work->cmd.color, color);
    work->life = life;
    work->list.Reset(60, 60);
    work->clip.Disable();
    work->sound.m_obj = hSeKeyOn(0xC80C805A0D800L, pos, 0);
}

BossLightParticle *func_00244350(ParticleStorage<BossLightParticle> *, BossLightParticle *);
void func_00243DB8(BossLightWork *, OBJWORK *);

typedef ParticleReserve<BossLightParticle, ParticleStorage<BossLightParticle>, func_00244350> BossLightEmission;

void func_00243C48(BossLightWork *work, OBJWORK *objw) {
    if (--work->life <= 0 && objw) {
        objw->bun0 = 2;
    }
    BossLightParticle *p = ((BossLightEmission *)work)->Reserve();
    if (p) {
        f32 x = abFRand() * M_PIf + 0.0f;
        f32 y = abFRand() * M_TWOPIf + (-M_PIf);
        work->cmd.pos[0] = x;
        work->cmd.pos[1] = y;
        func_00243520(p, &work->cmd);
    }
    func_00243DB8(work, objw);
}

typedef ParticlePool<BossLightParticle> BossLightPool;

BossLightParticle *func_002443E0(BossLightPool *, BossLightParticle *);
void func_00244520(OBJWORK *);
void func_00244620(CSound *);

struct BossLightDraw {
    typedef BossLightParticle Particle;
    typedef BossLightPool Pool;

    static Particle *Next(Pool *pool, Particle *top) {
        return func_002443E0(pool, top);
    }
};

typedef ParticleUpdate<BossLightDraw, BossLightCommand> BossLightUpdate;

void func_00243DB8(BossLightWork *work, OBJWORK *objw) {
    work->cmd.rot[1] += 0.02f;
    work->cmd.power *= 0.95f;
    if (work->cmd.rot[1] > M_PIf) work->cmd.rot[1] -= M_TWOPIf;

    BossLightUpdate *update = (BossLightUpdate *)work;
    s32 count = 0;
    for (BossLightParticle *p = update->Begin(); p; p = update->Next(p)) {
        count += func_00243548(p, &update->cmd);
    }
    if (!count) {
        func_00244520(objw);
        func_00244620(&work->sound);
    }
}

void func_0026CA70(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32, unsigned long, unsigned long);
void func_00244578(BossLightPool *, s32, s32);

void func_00243F40(BossLightWork *work, OBJWORK *objw) {
    BossLightUpdate *update = (BossLightUpdate *)work;
    for (BossLightParticle *p = update->Begin(); p; p = update->Next(p)) {
        func_00243580(p, &update->cmd, NULL, NULL);
    }

    f32 scale = (work->cmd.power * 4.0f + 1.0f) * work->cmd.scale;
    BossLightColor color[2];
    ee_copy_qword(color[1].v, work->cmd.color);
    color[1].v[3] = 0;
    SETVEC(color[0].v, 255, 255, 255, 128);
    func_0026CA70(work->cmd.origin, scale * 0.5f, color[0].v, color[1].v, 0.0f, 0x48, 0x30000);
    SETVEC(color[0].v, 255, 255, 255, 128);
    func_0026CA70(work->cmd.origin, scale * 0.125f, color[0].v, color[1].v, 0.0f, 0x48, 0x30000);
    func_00244578((BossLightPool *)(WorkList::Node *)update->list.begin(), 2, 16);
}

OBJWORK *abSetBossLightA(f32 *pos, f32 scale, s32 life) {
    CIVector color(128, 128, 128, 192);
    OBJWORK *objw;
    BossLightWork *work;
    if (BossLightWork::Create(objw, work, pos)) {
        objw->drmiref = objw->dreff = func_00244608;
        func_00243948(work, pos, 5.0f, scale, life - 36, &color.x);
    }
    return objw;
}

void func_00244290(OBJWORK *objw) {
    if (objw) objw->bun0 = 2;
}

void func_002442A8(ParticleStorage<BossLightParticle> *pool, s32 n) {
    pool->Reset(n);
}

BossLightParticle *func_00244350(ParticleStorage<BossLightParticle> *pool, BossLightParticle *top) {
    ParticleStorage<BossLightParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    BossLightParticle *addr = p;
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

BossLightParticle *func_002443E0(ParticlePool<BossLightParticle> *pool, BossLightParticle *top) {
    return pool->Next(top);
}

void func_00244430(void *ptr) {
    freemem(ptr);
}

void func_00244438(WorkList *list) {
    ClearWork<func_00244618, func_00244430>(list);
}

void func_00244510(void *ptr) {
    freemem(ptr);
}

void func_00244518(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00244520(OBJWORK *objw) {
    if (objw) {
        WorkList *work = (WorkList *)objw->work;
        func_00244438(work);
        func_00244510(work);
        abEraseObjwork(objw);
    }
}

void func_00244578(BossLightPool *pool, s32, s32) {
    BossLightPool::iterator it = pool->begin;
    for (int i = 0; i < 5 && it != BossLightPool::iterator(pool->end); i++) {
        // Retail walks up to five batches of 50 without accessing the particles.
        for (int j = 0; j < 50 && it != BossLightPool::iterator(pool->end); j++, it++) {
        }
    }
}

void func_00244608(OBJWORK *objw) {
    func_00243F40((BossLightWork *)objw->work, objw);
}

void func_00244618(void *data) {
    freemem(data);
}

void func_00244620(CSound *sound) {
    hSeKeyOff(sound->m_obj);
}
}
