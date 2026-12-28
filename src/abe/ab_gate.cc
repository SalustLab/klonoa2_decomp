extern "C" {
#include <libvu0.h>
#include "nakano/k_math.h"
}

#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

// The gate setters in ab_effecttable.cc initialise the plane, centre and
// switch fields consumed at 0x0026E090. The pool advances by 0x40.
struct CGate : public CObject {
    sceVu0FVECTOR normal;
    sceVu0FVECTOR position;
    f32 distance;
    u16 sw;
    u8 on;
    u8 reverse;
} __attribute__((aligned(16)));

typedef ParticlePool<CGate> Gates;
class CSwitchManager {
public:
    static CSwitchManager m_instance;
};
struct CGateManager {
    Gates pool;
    sceVu0FVECTOR previous;
    s32 first;
    void Update();
};

extern "C" {
extern OBJWORK *klonoa[2];
extern WorkList::Node D_3BC7A0;
void func_002CF4F0(CSwitchManager *, s32, s32, s32);
CGate *func_0026E3D8(Gates *, CGate *);

void func_0026E090(CGate *gate, f32 *start, f32 *pos) {
    {
        sceVu0FVECTOR d, square;
        ee_sub_xyzw(d, gate->position, pos);
        ee_mul_xyzw(square, d, d);
        if (_sqrt(square[0] + square[1] + square[2]) > gate->distance) return;
    }
    sceVu0FVECTOR d;
    f32 *plane = gate->normal;
    f32 *dst = (f32 *)0x70000000;
    f32 *prev = start;
    f32 offset = plane[3];
    ee_sub_xyzw(d, pos, prev);
    f32 t = -(sceVu0InnerProduct(prev, plane) + offset) / sceVu0InnerProduct(d, plane);
    ee_scale_xyzw(d, d, t);
    ee_add_xyzw(dst, d, prev);
    if (t >= 0.0f && t < 1.0f) {
        func_002CF4F0(&CSwitchManager::m_instance, gate->sw, gate->on, gate->reverse);
    }
}
}

void CGateManager::Update() {
    if (!klonoa[0]) return;
    struct Position { sceVu0FVECTOR v; };
    Position pos = *(Position *)klonoa[0]->posi;
    if (first) {
        first = 0;
    } else {
        CGate *top = Gates::iterator(pool.begin) + (-1);
        for (CGate *p = func_0026E3D8(&pool, top); p; p = func_0026E3D8(&pool, p)) {
            func_0026E090(p, previous, pos.v);
        }
    }
    ee_copy_qword(previous, pos.v);
}

extern "C" {
void func_0026E2A8(ParticleStorage<CGate> *pool, s32 n) {
    pool->Reset(n);
}

CGate *func_0026E348(ParticleStorage<CGate> *pool, CGate *top) {
    ParticleStorage<CGate>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CGate *addr = p;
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

CGate *func_0026E3D8(Gates *pool, CGate *top) {
    return pool->Next(top);
}

void func_0026E428(void *ptr) {
    freemem(ptr);
}

void func_0026E430() {
    ClearPool<func_0026E428>(&D_3BC7A0);
}

void func_0026E480() {
    D_3BC7A0.data = D_3BC7A0.end = NULL;
    D_3BC7A0.capacity = 0;
}
}
