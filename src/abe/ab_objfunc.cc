#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_ripple_draw.h"
#include "abe/ab_particle_reserve.h"
#include "abe/ab_particle_update.h"

extern "C" void (*ObjJTbl[])(OBJWORK *);

// Rows of three non-virtual member pointers for initialisation, main and deletion.
struct ManagedObject {};
typedef void (ManagedObject::*Action)(OBJWORK *);

template <Action (&actions)[3]>
inline void UpdateObject(OBJWORK *objw) {
    ManagedObject *obj = (ManagedObject *)objw->work;
    (obj->*actions[objw->bun0])(objw);
}

template <class T>
struct CObjectManager {
    static void Update(OBJWORK *objw);
};

extern Action D_3BC9E0[3];
extern Action D_3BC9F8[3];
class CObjSmokeB;
extern Action D_3BCA10[3];
class CObjSmokeC;
extern Action D_3BCA28[3];
class CObjSmokeD;
extern Action D_3BCA40[3];
class CObjSmokeE;
extern Action D_3BCA58[3];
class CObjCoreA;
extern Action D_3BCA70[3];
class CObjSonicA;
extern Action D_3BCA88[3];
extern Action D_3BCAA0[3];
class CObjExp01;
extern Action D_3BCAB8[3];
class CObjExp02;
extern Action D_3BCAD0[3];
extern Action D_3BCAE8[3];
extern Action D_3BCB00[3];
extern Action D_3BCB18[3];
class CObjEbWaveA;
extern Action D_3BCB30[3];
extern Action D_3BCB48[3];
extern Action D_3BCB60[3];
extern Action D_3BCB78[3];
extern Action D_3BCB90[3];
extern Action D_3BCBA8[3];
extern Action D_3BCBC0[3];
extern Action D_3BCBD8[3];
extern Action D_3BCBF0[3];
extern Action D_3BCC08[3];
extern Action D_3BCC20[3];
extern Action D_3BCC38[3];
extern Action D_3BCC50[3];
extern Action D_3BCC68[3];
extern Action D_3BCC80[3];
extern Action D_3BCC98[3];
extern Action D_3BCCB0[3];
extern Action D_3BCCC8[3];
extern Action D_3BCCE0[3];
extern Action D_3BCCF8[3];
extern Action D_3BCD10[3];
extern Action D_3BCD28[3];
extern Action D_3BCD40[3];
extern Action D_3BCD58[3];
extern Action D_3BCD70[3];
extern Action D_3BCD88[3];
extern Action D_3BCDA0[3];
extern Action D_3BCDB8[3];
extern Action D_3BCDD0[3];
extern Action D_3BCDE8[3];
extern Action D_3BCE00[3];
extern Action D_3BCE18[3];
extern Action D_3BCE30[3];
extern Action D_3BCE48[3];
extern Action D_3BCE60[3];
extern Action D_3BCE78[3];
extern Action D_3BCE90[3];
extern Action D_3BCEA8[3];
extern Action D_3BCEC0[3];
extern Action D_3BCED8[3];
extern Action D_3BCEF0[3];
extern Action D_3BCF08[3];
extern Action D_3BCF20[3];
extern Action D_3BCF38[3];
extern Action D_3BCF50[3];
extern Action D_3BCF68[3];
extern Action D_3BCF80[3];

extern "C" {
void func_00298630(void *);
void func_00298708(void *);
void func_002989F0(void *);
void func_00298AC8(void *);
void func_00252268(void *);
void func_00298EC8(void *);
void func_002992E0(void *);
void func_002993B8(void *);
void func_00299740(void *);
void func_00299818(void *);
void func_00299C20(void *);
void func_00299CF8(void *);
void func_0029A080(void *);
void func_0029A158(void *);
void func_002589D8(void *);
void func_0029A648(void *);
void func_00258BD8(void *);
void func_0029AAA8(void *);
void func_0029AE30(void *);
void func_0029AF08(void *);
void func_0029B3B0(void *);
void func_0029B488(void *);
void func_0029B9C0(void *);
void func_0029BA98(void *);
void func_0029BDE8(void *);
void func_0029BEC0(void *);
void func_0029C8F0(void *);
void func_0029C9C8(void *);
void func_002498C0(void *);
void func_0029D210(void *);
void func_0029D598(void *);
void func_0029D670(void *);
void func_002551D8(void *);
void func_0029D9E8(void *);
void func_0029DD70(void *);
void func_0029DE48(void *);
void func_0029E2A8(void *);
void func_0029E380(void *);
void func_0029E958(void *);
void func_0029EA30(void *);
void func_0029F0F0(void *);
void func_0029F1C8(void *);

}

typedef ParticleSlot<0x10> Particle10;
typedef ParticleSlot<0x14> Particle14;
typedef ParticleSlot<0x20> Particle20;
typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x40> Particle40;
typedef ParticleSlot<0x70> Particle70;
typedef ParticleSlot<0x80> Particle80;
typedef ParticleSlot<0x170> Particle170;
typedef ParticleSlot<0x1A0> Particle1A0;

extern "C" {
void func_00240890(void *);
void func_002498B8(void *);
void func_00249A10(void *);
void func_0024C288(void *);
void func_00252260(void *);
void func_002523B8(void *);
void func_002551C8(void *);
void func_002551D0(void *);
void func_002589D0(void *);
void func_00258BC8(void *);
void func_00258BD0(void *);
void func_00258D40(void *);
void func_0025CBC0(void *);
void func_00260DC8(void *);
void func_00272418(void *);
void func_00274DB0(void *);
void func_0027D900(void *);
void func_00280AE8(void *);
void func_002869B8(void *);
void func_0028B0B8(void *);
void func_0028DC88(void *);
void func_00298628(void *);
void func_002989E8(void *);
void func_002992D0(void *);
void func_002992D8(void *);
void func_00299738(void *);
void func_00299C10(void *);
void func_00299C18(void *);
void func_0029A078(void *);
void func_0029AE28(void *);
void func_0029B3A0(void *);
void func_0029B3A8(void *);
void func_0029B9B0(void *);
void func_0029B9B8(void *);
void func_0029BDE0(void *);
void func_0029C8E8(void *);
void func_0029D590(void *);
void func_0029DD60(void *);
void func_0029DD68(void *);
void func_0029E2A0(void *);
void func_0029E950(void *);
void func_0029F0E8(void *);


}

// Each node begins with a typed pool. Subtraction returns a fresh
// cursor, leaving the original pointer intact when a block is empty.
template <class Pool>
struct UpdateList {
    typedef typename Pool::Cursor It;
    friend It operator-(const It &it, s32 n) { return it.ptr - n; }

    struct Node {
        Pool work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ptr->next;
            return old;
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
};

template <class T, T *(*next)(ParticlePool<T> *, T *)>
struct UpdateWork {
    typedef ParticleStorage<T> Slots;
    typedef typename Slots::Cursor It;
    UpdateList<Slots> list;
    typename UpdateList<Slots>::iterator current;
    s32 count;
    // Commands begin at +0x30. Their payload depends on the effect.
    u32 cmd[0] __attribute__((aligned(16)));

    T *Begin() {
        count = 0;
        current = list.begin();
        return Next(It(current->work.data) - 1);
    }

    T *Next(T *top) {
        T *p = NULL;
        while (current != list.end()) {
            p = next((ParticlePool<T> *)&current->work, top);
            if (p) {
                break;
            }
            current++;
            top = It(current->work.data) - 1;
        }
        return p;
    }
};

extern "C" Particle40 *Next__t8CObjwork1Z9CParticleP9CParticle(ParticlePool<Particle40> *, Particle40 *);
extern "C" s32 func_0025EA20(Particle40 *, void *);

extern "C" Particle30 *Next__t8CObjwork1Z16CParticleHanabiBP16CParticleHanabiB(ParticlePool<Particle30> *, Particle30 *);
extern "C" bool func_00272B68(Particle30 *, void *);

extern "C" Particle80 *Next__t8CObjwork1Z16CParticleEbMonoAP16CParticleEbMonoA(ParticlePool<Particle80> *, Particle80 *);
extern "C" bool func_0024F3A0(Particle80 *, void *);

extern "C" bool func_002D65A8(Particle30 *, void *);

extern "C" Particle40 *Next__t8CObjwork1Z15CParticleKiryuAP15CParticleKiryuA(ParticlePool<Particle40> *, Particle40 *);
extern "C" bool func_0028BAB0(Particle40 *, void *);

extern "C" Particle40 *Next__t8CObjwork1Z17CParticleBosshitAP17CParticleBosshitA(ParticlePool<Particle40> *, Particle40 *);
extern "C" s32 func_00240FF8(Particle40 *, void *);

extern "C" bool Func__16CParticleSwitchAPQ216CParticleSwitchA8CCommand(Particle10 *, void *);

extern "C" Particle40 *Next__t8CObjwork1Z18CParticleItemptclAP18CParticleItemptclA(ParticlePool<Particle40> *, Particle40 *);
extern "C" s32 Func__18CParticleItemptclAP11ItemCommand(Particle40 *, void *);

extern "C" Particle170 *Next__t8CObjwork1Z15CParticleElvilAP15CParticleElvilA(ParticlePool<Particle170> *, Particle170 *);
extern "C" s32 func_00256588(Particle170 *, void *);

extern "C" Particle170 *Next__t8CObjwork1Z15CParticleElvilCP15CParticleElvilC(ParticlePool<Particle170> *, Particle170 *);
extern "C" s32 func_00259390(Particle170 *, void *);

extern "C" Particle170 *Next__t8CObjwork1Z15CParticleElvilDP15CParticleElvilD(ParticlePool<Particle170> *, Particle170 *);
extern "C" s32 func_0025B178(Particle170 *, void *);

// The Taki callee ignores the command. All three callers still pass
// it in a1, including the call at 0x0029B598.
extern "C" s32 Func__14CParticleTakiA(Particle1A0 *, void *);

extern "C" bool func_002B9B48(Particle30 *, void *);

extern "C" Particle30 *func_00253960(ParticlePool<Particle30> *, Particle30 *);

extern "C" Particle40 *Next__t8CObjwork1Z16CParticleHoushiAP16CParticleHoushiA(ParticlePool<Particle40> *, Particle40 *);
extern "C" bool func_00276A40(Particle40 *, void *);

extern "C" s32 func_002ACF20(Particle20 *, void *);

extern "C" Particle170 *Next__t8CObjwork1Z19CParticleLightningAP19CParticleLightningA(ParticlePool<Particle170> *, Particle170 *);
extern "C" s32 func_00292B38(Particle170 *, void *);

extern "C" Particle40 *Next__t8CObjwork1Z14CParticleKazeAP14CParticleKazeA(ParticlePool<Particle40> *, Particle40 *);
extern "C" bool func_00284AB8(Particle40 *, void *);

extern "C" bool func_002B01A8(Particle70 *, void *);

extern "C" s32 func_0029FDD0(Particle20 *, void *);

extern "C" Particle20 *Next__t8CObjwork1Z15CParticleBuppyBP15CParticleBuppyB(ParticlePool<Particle20> *, Particle20 *);
extern "C" s32 func_002479D8(Particle20 *, void *);

extern "C" Particle20 *Next__t8CObjwork1Z20CParticleBuppyStoneAP20CParticleBuppyStoneA(ParticlePool<Particle20> *, Particle20 *);
extern "C" bool func_0024A708(Particle20 *, void *);

// The demo names the nested command. Retail calls the same member at
// 0x0029D958 and 0x0029DAF8, passing the command in a1.
// CParticlePoolA::Func(CCommand *), supplied by retained code.
extern "C" bool func_002A2A78(Particle70 *, void *);

extern "C" s32 func_002BBCE8(Particle20 *, void *);

extern "C" Particle14 *func_0023F948(ParticlePool<Particle14> *, Particle14 *);
extern "C" bool func_0023E5A8(Particle14 *, void *);

extern "C" Particle30 *func_002443E0(ParticlePool<Particle30> *, Particle30 *);
extern "C" s32 func_00243548(Particle30 *, void *);

extern "C" Particle40 *func_0028A0C8(ParticlePool<Particle40> *, Particle40 *);
extern "C" s32 func_002897D8(Particle40 *, void *);

extern "C" void abObjFunc(OBJWORK *objw) {
    if (objw->stat1) {
        ObjJTbl[objw->stat1](objw);
    }
}

extern "C" void func_00296818(ParticleStorage<Particle30> *work, s32 count) {
    work->Reset(count);
}

extern "C" Particle30 *func_002968C0(ParticleStorage<Particle30> *work, Particle30 *top) {
    ParticleStorage<Particle30>::Cursor p;
    p = top;
    for (; p != work->free && p->IsReserved(); p++) {
    }
    Particle30 *addr = p;
    if (!(p != work->free)) {
        if (!(work->free != work->End())) {
            return NULL;
        }
        work->Extend();
    }
    // CObject stores the reservation flag in the first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" Particle30 *func_00296950(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" void func_002969A0(ParticleStorage<Particle30> *work, s32 count) {
    work->Reset(count);
}

extern "C" Particle30 *func_00296A48(ParticleStorage<Particle30> *work, Particle30 *top) {
    ParticleStorage<Particle30>::Cursor p;
    p = top;
    for (; p != work->free && p->IsReserved(); p++) {
    }
    Particle30 *addr = p;
    if (!(p != work->free)) {
        if (!(work->free != work->End())) {
            return NULL;
        }
        work->Extend();
    }
    // CObject stores the reservation flag in the first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_00296AD8(ParticlePool<Particle30> *work, void *addr, ParticlePool<Particle30> *dst) {
    work->CopyToSPAD(addr, dst);
}

extern "C" Particle30 *func_00296BD8(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" s32 func_00296C28(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_002981B8(void *p) {
    freemem(p);
}

extern "C" void func_002981C0(void *p) {
    freemem(p);
}

extern "C" void func_002981C8(void *manager) {
    ClearWork<func_002551C8, func_002551D0>((WorkList *)manager);
}

extern "C" void func_002982A0(OBJWORK *objw) {
    UpdateObject<D_3BC9E0>(objw);
}

template <> void CObjectManager<CObjSmokeB>::Update(OBJWORK *objw) {
    UpdateObject<D_3BC9F8>(objw);
}

template <> void CObjectManager<CObjSmokeC>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA10>(objw);
}

template <> void CObjectManager<CObjSmokeD>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA28>(objw);
}

template <> void CObjectManager<CObjSmokeE>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA40>(objw);
}

template <> void CObjectManager<CObjCoreA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA58>(objw);
}

template <> void CObjectManager<CObjSonicA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA70>(objw);
}

extern "C" Particle40 *func_00298498(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_002984E8(UpdateWork<Particle40, Next__t8CObjwork1Z9CParticleP9CParticle> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_0025EA20(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_00298620(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298628(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298630(void *manager) {
    ClearWork<func_00260DC8, func_00298628>((WorkList *)manager);
}

extern "C" void func_00298708(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298710(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_00298718(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00298630(manager);
        func_00298708(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00298770(UpdateWork<Particle40, Next__t8CObjwork1Z9CParticleP9CParticle> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0025EA20(p, work->cmd);
    }
    if (!count) func_00298718(objw);
}

extern "C" void abObjExp00(OBJWORK *objw) {
    UpdateObject<D_3BCA88>(objw);
}

template <> void CObjectManager<CObjExp01>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCAA0>(objw);
}

template <> void CObjectManager<CObjExp02>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCAB8>(objw);
}

extern "C" Particle30 *func_00298990(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" void func_002989E0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002989E8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002989F0(void *manager) {
    ClearWork<func_00274DB0, func_002989E8>((WorkList *)manager);
}

extern "C" void func_00298AC8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298AD0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002989F0(manager);
        func_00298AC8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00298B28(UpdateWork<Particle30, Next__t8CObjwork1Z16CParticleHanabiBP16CParticleHanabiB> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_00272B68(p, work->cmd);
    }
    if (!count) func_00298AD0(objw);
}

extern "C" void func_00298C70(OBJWORK *objw) {
    UpdateObject<D_3BCAD0>(objw);
}

extern "C" void func_00298CB8(OBJWORK *objw) {
    UpdateObject<D_3BCAE8>(objw);
}

extern "C" void func_00298D00(OBJWORK *objw) {
    UpdateObject<D_3BCB00>(objw);
}

template <> void CObjectManager<CObjEbWaveA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCB18>(objw);
}

extern "C" Particle80 *func_00298D90(ParticlePool<Particle80> *work, Particle80 *top) {
    return work->Next(top);
}

extern "C" void func_00298DE0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298DE8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298DF0(void *manager) {
    ClearWork<func_002523B8, func_00252260>((WorkList *)manager);
}

extern "C" void func_00298EC8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00298ED0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00252268(manager);
        func_00298EC8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00298F28(UpdateWork<Particle80, Next__t8CObjwork1Z16CParticleEbMonoAP16CParticleEbMonoA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle80 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0024F3A0(p, work->cmd);
    }
    if (!count) func_00298ED0(objw);
}

extern "C" void func_00299070(OBJWORK *objw) {
    UpdateObject<D_3BCB30>(objw);
}

extern "C" void func_002990B8(OBJWORK *objw) {
    UpdateObject<D_3BCB48>(objw);
}

extern "C" void func_00299100(OBJWORK *objw) {
    UpdateObject<D_3BCB60>(objw);
}

extern "C" Particle30 *func_00299148(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" void func_00299198(UpdateWork<Particle30, func_00299148> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        func_002D65A8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_002992D0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002992D8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002992E0(void *manager) {
    ClearWork<func_002992D0, func_002992D8>((WorkList *)manager);
}

extern "C" void func_002993B8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002993C0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002992E0(manager);
        func_002993B8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00299418(UpdateWork<Particle30, func_00299148> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002D65A8(p, work->cmd);
    }
    if (!count) func_002993C0(objw);
}

extern "C" void func_00299560(OBJWORK *objw) {
    UpdateObject<D_3BCB78>(objw);
}

extern "C" Particle40 *func_002995A8(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_002995F8(UpdateWork<Particle40, Next__t8CObjwork1Z15CParticleKiryuAP15CParticleKiryuA> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_0028BAB0(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_00299730(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299738(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299740(void *manager) {
    ClearWork<func_0028DC88, func_00299738>((WorkList *)manager);
}

extern "C" void func_00299818(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299820(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299740(manager);
        func_00299818(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00299878(UpdateWork<Particle40, Next__t8CObjwork1Z15CParticleKiryuAP15CParticleKiryuA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0028BAB0(p, work->cmd);
    }
    if (!count) func_00299820(objw);
}

extern "C" void func_002999C0(OBJWORK *objw) {
    UpdateObject<D_3BCB90>(objw);
}

extern "C" Particle40 *func_00299A08(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_00299A58(UpdateWork<Particle40, Next__t8CObjwork1Z17CParticleBosshitAP17CParticleBosshitA> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_00240FF8(p, work->cmd);
    }
}

extern "C" void func_00299B78(OBJWORK *objw) {
    UpdateObject<D_3BCBA8>(objw);
}

extern "C" Particle10 *func_00299BC0(ParticlePool<Particle10> *work, Particle10 *top) {
    return work->Next(top);
}

extern "C" void func_00299C10(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299C18(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299C20(void *manager) {
    ClearWork<func_00299C10, func_00299C18>((WorkList *)manager);
}

extern "C" void func_00299CF8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00299D00(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299C20(manager);
        func_00299CF8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00299D58(UpdateWork<Particle10, func_00299BC0> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle10 *p = work->Begin(); p; p = work->Next(p)) {
        count += Func__16CParticleSwitchAPQ216CParticleSwitchA8CCommand(p, work->cmd);
    }
    if (!count) func_00299D00(objw);
}

extern "C" void func_00299EA0(OBJWORK *objw) {
    UpdateObject<D_3BCBC0>(objw);
}

extern "C" Particle40 *func_00299EE8(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_00299F38(UpdateWork<Particle40, Next__t8CObjwork1Z18CParticleItemptclAP18CParticleItemptclA> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        Func__18CParticleItemptclAP11ItemCommand(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029A070(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A078(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A080(void *manager) {
    ClearWork<func_0027D900, func_0029A078>((WorkList *)manager);
}

extern "C" void func_0029A158(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A160(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029A080(manager);
        func_0029A158(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029A1B8(UpdateWork<Particle40, Next__t8CObjwork1Z18CParticleItemptclAP18CParticleItemptclA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        count += Func__18CParticleItemptclAP11ItemCommand(p, work->cmd);
    }
    if (!count) func_0029A160(objw);
}

extern "C" void func_0029A300(OBJWORK *objw) {
    UpdateObject<D_3BCBD8>(objw);
}

extern "C" void func_0029A348(OBJWORK *objw) {
    UpdateObject<D_3BCBF0>(objw);
}

extern "C" void func_0029A390(OBJWORK *objw) {
    UpdateObject<D_3BCC08>(objw);
}

extern "C" Particle170 *func_0029A3D8(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

extern "C" void func_0029A428(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilAP15CParticleElvilA> *work, OBJWORK *objw) {
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        func_00256588(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029A560(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A568(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A570(void *manager) {
    ClearWork<func_00258D40, func_002589D0>((WorkList *)manager);
}

extern "C" void func_0029A648(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A650(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002589D8(manager);
        func_0029A648(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029A6A8(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilAP15CParticleElvilA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_00256588(p, work->cmd);
    }
    if (!count) func_0029A650(objw);
}

extern "C" void func_0029A7F0(OBJWORK *objw) {
    UpdateObject<D_3BCC20>(objw);
}

extern "C" Particle170 *func_0029A838(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

extern "C" void func_0029A888(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilCP15CParticleElvilC> *work, OBJWORK *objw) {
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        func_00259390(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029A9C0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A9C8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029A9D0(void *manager) {
    ClearWork<func_00258BC8, func_00258BD0>((WorkList *)manager);
}

extern "C" void func_0029AAA8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029AAB0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00258BD8(manager);
        func_0029AAA8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029AB08(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilCP15CParticleElvilC> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_00259390(p, work->cmd);
    }
    if (!count) func_0029AAB0(objw);
}

extern "C" void func_0029AC50(OBJWORK *objw) {
    UpdateObject<D_3BCC38>(objw);
}

extern "C" Particle170 *func_0029AC98(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

extern "C" void func_0029ACE8(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilDP15CParticleElvilD> *work, OBJWORK *objw) {
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        func_0025B178(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029AE20(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029AE28(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029AE30(void *manager) {
    ClearWork<func_0025CBC0, func_0029AE28>((WorkList *)manager);
}

extern "C" void func_0029AF08(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029AF10(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029AE30(manager);
        func_0029AF08(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029AF68(UpdateWork<Particle170, Next__t8CObjwork1Z15CParticleElvilDP15CParticleElvilD> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0025B178(p, work->cmd);
    }
    if (!count) func_0029AF10(objw);
}

extern "C" void func_0029B0B0(OBJWORK *objw) {
    UpdateObject<D_3BCC50>(objw);
}

extern "C" Particle1A0 *func_0029B0F8(ParticlePool<Particle1A0> *work, Particle1A0 *top) {
    return work->Next(top);
}

extern "C" void func_0029B148(UpdateWork<Particle1A0, func_0029B0F8> *work, OBJWORK *objw) {
    for (Particle1A0 *p = work->Begin(); p; p = work->Next(p)) {
        Func__14CParticleTakiA(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029B280(UpdateWork<Particle1A0, func_0029B0F8> *work, OBJWORK *objw) {
    for (Particle1A0 *p = work->Begin(); p; p = work->Next(p)) {
        Func__14CParticleTakiA(p, work->cmd);
    }
}

extern "C" void func_0029B3A0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029B3A8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029B3B0(void *manager) {
    ClearWork<func_0029B3A0, func_0029B3A8>((WorkList *)manager);
}

extern "C" void func_0029B488(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029B490(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029B3B0(manager);
        func_0029B488(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029B4E8(UpdateWork<Particle1A0, func_0029B0F8> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle1A0 *p = work->Begin(); p; p = work->Next(p)) {
        count += Func__14CParticleTakiA(p, work->cmd);
    }
    if (!count) func_0029B490(objw);
}

extern "C" void func_0029B630(OBJWORK *objw) {
    UpdateObject<D_3BCC68>(objw);
}

extern "C" void func_0029B678(OBJWORK *objw) {
    UpdateObject<D_3BCC80>(objw);
}

extern "C" void func_0029B6C0(OBJWORK *objw) {
    UpdateObject<D_3BCC98>(objw);
}

extern "C" Particle30 *func_0029B708(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" void func_0029B758(UpdateWork<Particle30, func_0029B708> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        func_002B9B48(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029B890(UpdateWork<Particle30, func_0029B708> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        func_002B9B48(p, work->cmd);
    }
}

extern "C" void func_0029B9B0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029B9B8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029B9C0(void *manager) {
    ClearWork<func_0029B9B0, func_0029B9B8>((WorkList *)manager);
}

extern "C" void func_0029BA98(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029BAA0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029B9C0(manager);
        func_0029BA98(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029BAF8(UpdateWork<Particle30, func_0029B708> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002B9B48(p, work->cmd);
    }
    if (!count) func_0029BAA0(objw);
}

extern "C" void func_0029BC40(OBJWORK *objw) {
    UpdateObject<D_3BCCB0>(objw);
}

// Jetimo advances its two rings inline. Its particles share the
// ripple slot layout. The parent pointer and zoom match ab_jetimo_a.
struct JetimoCommand {
    sceVu0FVECTOR offset;
    sceVu0IVECTOR color;
    OBJWORK *parent;
    f32 zoom;
    s16 alpha;
};

static inline void UpdateJetimo(RippleParticle *p, JetimoCommand *cmd) {
    ee_add_xyzw(p->pos, p->pos, p->normal);
    p->size += cmd->zoom;
    if (--p->alpha <= 0) {
        p->Delete();
    }
}

extern "C" void func_0029BC88(UpdateWork<Particle30, func_00253960> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        UpdateJetimo((RippleParticle *)p, (JetimoCommand *)work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029BDE0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029BDE8(void *manager) {
    ClearWork<func_00280AE8, func_0029BDE0>((WorkList *)manager);
}

extern "C" void func_0029BEC0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029BEC8(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029BDE8(manager);
        func_0029BEC0(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029BF20(UpdateWork<Particle30, func_00253960> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        UpdateJetimo((RippleParticle *)p, (JetimoCommand *)work->cmd);
        count++;
    }
    if (!count) func_0029BEC8(objw);
}

extern "C" void func_0029C098(OBJWORK *objw) {
    UpdateObject<D_3BCCC8>(objw);
}

extern "C" Particle40 *func_0029C0E0(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_0029C130(UpdateWork<Particle40, Next__t8CObjwork1Z16CParticleHoushiAP16CParticleHoushiA> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_00276A40(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029C268(OBJWORK *objw) {
    UpdateObject<D_3BCCE0>(objw);
}

extern "C" Particle20 *func_0029C2B0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

extern "C" void func_0029C300(UpdateWork<Particle20, func_0029C2B0> *work, OBJWORK *objw) {
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        func_002ACF20(p, work->cmd);
    }
}

extern "C" void func_0029C420(OBJWORK *objw) {
    UpdateObject<D_3BCCF8>(objw);
}

extern "C" Particle170 *func_0029C468(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

extern "C" void func_0029C4B8(UpdateWork<Particle170, Next__t8CObjwork1Z19CParticleLightningAP19CParticleLightningA> *work, OBJWORK *objw) {
    for (Particle170 *p = work->Begin(); p; p = work->Next(p)) {
        func_00292B38(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029C5F0(OBJWORK *objw) {
    UpdateObject<D_3BCD10>(objw);
}

extern "C" void func_0029C638(OBJWORK *objw) {
    UpdateObject<D_3BCD28>(objw);
}

extern "C" void func_0029C680(OBJWORK *objw) {
    UpdateObject<D_3BCD40>(objw);
}

extern "C" void func_0029C6C8(OBJWORK *objw) {
    UpdateObject<D_3BCD58>(objw);
}

extern "C" void func_0029C710(OBJWORK *objw) {
    UpdateObject<D_3BCD70>(objw);
}

extern "C" Particle40 *func_0029C758(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_0029C7A8(UpdateWork<Particle40, Next__t8CObjwork1Z14CParticleKazeAP14CParticleKazeA> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_00284AB8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029C8E0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029C8E8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029C8F0(void *manager) {
    ClearWork<func_002869B8, func_0029C8E8>((WorkList *)manager);
}

extern "C" void func_0029C9C8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029C9D0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029C8F0(manager);
        func_0029C9C8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029CA28(UpdateWork<Particle40, Next__t8CObjwork1Z14CParticleKazeAP14CParticleKazeA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_00284AB8(p, work->cmd);
    }
    if (!count) func_0029C9D0(objw);
}

extern "C" void func_0029CB70(OBJWORK *objw) {
    UpdateObject<D_3BCD88>(objw);
}

extern "C" Particle70 *func_0029CBB8(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

extern "C" void func_0029CC08(UpdateWork<Particle70, func_0029CBB8> *work, OBJWORK *objw) {
    for (Particle70 *p = work->Begin(); p; p = work->Next(p)) {
        func_002B01A8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029CD40(OBJWORK *objw) {
    UpdateObject<D_3BCDA0>(objw);
}

extern "C" void func_0029CD88(OBJWORK *objw) {
    UpdateObject<D_3BCDB8>(objw);
}

extern "C" Particle20 *func_0029CDD0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

extern "C" void func_0029CE20(UpdateWork<Particle20, func_0029CDD0> *work, OBJWORK *objw) {
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        func_0029FDD0(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029CF58(OBJWORK *objw) {
    UpdateObject<D_3BCDD0>(objw);
}

extern "C" Particle20 *func_0029CFA0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

extern "C" void func_0029CFF0(UpdateWork<Particle20, Next__t8CObjwork1Z15CParticleBuppyBP15CParticleBuppyB> *work, OBJWORK *objw) {
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        func_002479D8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029D128(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D130(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D138(void *manager) {
    ClearWork<func_00249A10, func_002498B8>((WorkList *)manager);
}

extern "C" void func_0029D210(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D218(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002498C0(manager);
        func_0029D210(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029D270(UpdateWork<Particle20, Next__t8CObjwork1Z15CParticleBuppyBP15CParticleBuppyB> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002479D8(p, work->cmd);
    }
    if (!count) func_0029D218(objw);
}

extern "C" void func_0029D3B8(OBJWORK *objw) {
    UpdateObject<D_3BCDE8>(objw);
}

extern "C" Particle20 *func_0029D400(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

extern "C" void func_0029D450(UpdateWork<Particle20, Next__t8CObjwork1Z20CParticleBuppyStoneAP20CParticleBuppyStoneA> *work, OBJWORK *objw) {
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        func_0024A708(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029D588(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D590(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D598(void *manager) {
    ClearWork<func_0024C288, func_0029D590>((WorkList *)manager);
}

extern "C" void func_0029D670(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D678(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029D598(manager);
        func_0029D670(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029D6D0(UpdateWork<Particle20, Next__t8CObjwork1Z20CParticleBuppyStoneAP20CParticleBuppyStoneA> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0024A708(p, work->cmd);
    }
    if (!count) func_0029D678(objw);
}

extern "C" void func_0029D818(OBJWORK *objw) {
    UpdateObject<D_3BCE00>(objw);
}

extern "C" Particle70 *func_0029D860(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

extern "C" void func_0029D8B0(UpdateWork<Particle70, func_0029D860> *work, OBJWORK *objw) {
    for (Particle70 *p = work->Begin(); p; p = work->Next(p)) {
        func_002A2A78(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029D9E8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029D9F0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002551D8(manager);
        func_0029D9E8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029DA48(UpdateWork<Particle70, func_0029D860> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle70 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002A2A78(p, work->cmd);
    }
    if (!count) func_0029D9F0(objw);
}

extern "C" void func_0029DB90(OBJWORK *objw) {
    UpdateObject<D_3BCE18>(objw);
}

extern "C" Particle20 *func_0029DBD8(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

extern "C" void func_0029DC28(UpdateWork<Particle20, func_0029DBD8> *work, OBJWORK *objw) {
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        func_002BBCE8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029DD60(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029DD68(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029DD70(void *manager) {
    ClearWork<func_0029DD60, func_0029DD68>((WorkList *)manager);
}

extern "C" void func_0029DE48(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029DE50(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029DD70(manager);
        func_0029DE48(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029DEA8(UpdateWork<Particle20, func_0029DBD8> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle20 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002BBCE8(p, work->cmd);
    }
    if (!count) func_0029DE50(objw);
}

extern "C" void func_0029DFF0(OBJWORK *objw) {
    UpdateObject<D_3BCE30>(objw);
}

extern "C" void func_0029E038(UpdateWork<Particle30, func_00253BE8> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        RippleParticle *r = (RippleParticle *)p;
        r->size += r->speed;
        if (--r->alpha <= 0) r->Delete();
    }
    objw->bun0 = 1;
}

extern "C" void func_0029E178(UpdateWork<Particle30, func_00253BE8> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        RippleParticle *r = (RippleParticle *)p;
        r->size += r->speed;
        if (--r->alpha <= 0) r->Delete();
    }
}

extern "C" void func_0029E2A0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029E2A8(void *manager) {
    ClearWork<func_00272418, func_0029E2A0>((WorkList *)manager);
}

extern "C" void func_0029E380(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029E388(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029E2A8(manager);
        func_0029E380(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029E3E0(UpdateWork<Particle30, func_00253BE8> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        RippleParticle *r = (RippleParticle *)p;
        r->size += r->speed;
        if (--r->alpha <= 0) r->Delete();
        count++;
    }
    if (!count) func_0029E388(objw);
}

extern "C" void func_0029E538(OBJWORK *objw) {
    UpdateObject<D_3BCE48>(objw);
}

extern "C" void func_0029E580(OBJWORK *objw) {
    UpdateObject<D_3BCE60>(objw);
}

extern "C" void func_0029E5C8(OBJWORK *objw) {
    UpdateObject<D_3BCE78>(objw);
}

extern "C" void func_0029E610(OBJWORK *objw) {
    UpdateObject<D_3BCE90>(objw);
}

extern "C" void func_0029E658(OBJWORK *objw) {
    UpdateObject<D_3BCEA8>(objw);
}

extern "C" void func_0029E6A0(OBJWORK *objw) {
    UpdateObject<D_3BCEC0>(objw);
}

extern "C" void func_0029E6E8(OBJWORK *objw) {
    UpdateObject<D_3BCED8>(objw);
}

extern "C" void func_0029E730(OBJWORK *objw) {
    UpdateObject<D_3BCEF0>(objw);
}

extern "C" void func_0029E778(OBJWORK *objw) {
    UpdateObject<D_3BCF08>(objw);
}

extern "C" Particle14 *func_0029E7C0(ParticlePool<Particle14> *work, Particle14 *top) {
    return work->Next(top);
}

extern "C" void func_0029E810(UpdateWork<Particle14, func_0023F948> *work, OBJWORK *objw) {
    for (Particle14 *p = work->Begin(); p; p = work->Next(p)) {
        func_0023E5A8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029E948(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029E950(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029E958(void *manager) {
    ClearWork<func_00240890, func_0029E950>((WorkList *)manager);
}

extern "C" void func_0029EA30(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029EA38(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029E958(manager);
        func_0029EA30(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029EA90(UpdateWork<Particle14, func_0023F948> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle14 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_0023E5A8(p, work->cmd);
    }
    if (!count) func_0029EA38(objw);
}

extern "C" void func_0029EBD8(OBJWORK *objw) {
    UpdateObject<D_3BCF20>(objw);
}

extern "C" Particle30 *func_0029EC20(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" void func_0029EC70(UpdateWork<Particle30, func_002443E0> *work, OBJWORK *objw) {
    for (Particle30 *p = work->Begin(); p; p = work->Next(p)) {
        func_00243548(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029EDA8(OBJWORK *objw) {
    UpdateObject<D_3BCF38>(objw);
}

extern "C" void func_0029EDF0(OBJWORK *objw) {
    UpdateObject<D_3BCF50>(objw);
}

extern "C" Particle40 *func_0029EE38(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

extern "C" void func_0029EE88(UpdateWork<Particle40, func_0028A0C8> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_002897D8(p, work->cmd);
    }
    objw->bun0 = 1;
}

extern "C" void func_0029EFC0(UpdateWork<Particle40, func_0028A0C8> *work, OBJWORK *objw) {
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        func_002897D8(p, work->cmd);
    }
}

extern "C" void func_0029F0E0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029F0E8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029F0F0(void *manager) {
    ClearWork<func_0028B0B8, func_0029F0E8>((WorkList *)manager);
}

extern "C" void func_0029F1C8(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029F1D0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029F0F0(manager);
        func_0029F1C8(manager);
        abEraseObjwork(objw);
    }
}

extern "C" void func_0029F228(UpdateWork<Particle40, func_0028A0C8> *work, OBJWORK *objw) {
    s32 count = 0;
    for (Particle40 *p = work->Begin(); p; p = work->Next(p)) {
        count += func_002897D8(p, work->cmd);
    }
    if (!count) func_0029F1D0(objw);
}

extern "C" void func_0029F370(OBJWORK *objw) {
    UpdateObject<D_3BCF68>(objw);
}

extern "C" void func_0029F3B8(OBJWORK *objw) {
    UpdateObject<D_3BCF80>(objw);
}

extern "C" void func_0029F400(void *ptr) {
    freemem(ptr);
}

extern "C" Particle30 *func_002538D0(ParticleStorage<Particle30> *, Particle30 *);
typedef ParticleReserve<Particle30, ParticleStorage<Particle30>, func_002538D0> JetimoEmission;

// D_3BCCC8 places 0x0029F408 between the two other Jetimo callbacks.
struct JetimoSlots {
    typedef RippleParticle Particle;
    typedef ParticlePool<Particle30> Pool;
    static Particle *Next(Pool *pool, Particle *p) {
        return (Particle *)func_00253960(pool, (Particle30 *)p);
    }
};

struct JetimoUpdate : ParticleUpdate<JetimoSlots, JetimoCommand> {
    JetimoUpdate();
    u8 clip[0x40];
    s16 timer;
    s16 reset;
};

extern "C" void func_0029F408(JetimoUpdate *work, OBJWORK *objw) {
    if (work->timer-- < 0) {
        if (work->cmd.alpha < 64) {
            work->cmd.alpha -= 6;
        }
        if (work->cmd.alpha < 6 && objw) {
            objw->bun0 = 2;
        }
        work->timer = work->reset;
        RippleParticle *p = (RippleParticle *)((JetimoEmission *)work)->Reserve();
        if (p) {
            SETVEC(p->pos, 0, 0, 0, 1);
            SETVEC(p->normal, 0, 1.5f, 0, 0);
            p->alpha = work->cmd.alpha;
            p->size = 0.0f;
        }
    }
    for (RippleParticle *p = work->Begin(); p; p = work->Next(p)) {
        UpdateJetimo(p, &work->cmd);
    }
}

extern "C" void func_0029F658(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0029F660(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0029F700(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0029F720(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0029F728(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
