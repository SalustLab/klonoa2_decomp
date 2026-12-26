#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_heap.h"

extern "C" void (*ObjJTbl[])(OBJWORK *);

extern "C" void abObjFunc(OBJWORK *objw) {
    if (objw->stat1) {
        ObjJTbl[objw->stat1](objw);
    }
}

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
extern "C" void func_002982A0(OBJWORK *objw) {
    UpdateObject<D_3BC9E0>(objw);
}

extern Action D_3BC9F8[3];
class CObjSmokeB;
template <> void CObjectManager<CObjSmokeB>::Update(OBJWORK *objw) {
    UpdateObject<D_3BC9F8>(objw);
}

extern Action D_3BCA10[3];
class CObjSmokeC;
template <> void CObjectManager<CObjSmokeC>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA10>(objw);
}

extern Action D_3BCA28[3];
class CObjSmokeD;
template <> void CObjectManager<CObjSmokeD>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA28>(objw);
}

extern Action D_3BCA40[3];
class CObjSmokeE;
template <> void CObjectManager<CObjSmokeE>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA40>(objw);
}

extern Action D_3BCA58[3];
class CObjCoreA;
template <> void CObjectManager<CObjCoreA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA58>(objw);
}

extern Action D_3BCA70[3];
class CObjSonicA;
template <> void CObjectManager<CObjSonicA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCA70>(objw);
}

extern Action D_3BCA88[3];
extern "C" void abObjExp00(OBJWORK *objw) {
    UpdateObject<D_3BCA88>(objw);
}

extern Action D_3BCAA0[3];
class CObjExp01;
template <> void CObjectManager<CObjExp01>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCAA0>(objw);
}

extern Action D_3BCAB8[3];
class CObjExp02;
template <> void CObjectManager<CObjExp02>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCAB8>(objw);
}

extern Action D_3BCAD0[3];
extern "C" void func_00298C70(OBJWORK *objw) {
    UpdateObject<D_3BCAD0>(objw);
}

extern Action D_3BCAE8[3];
extern "C" void func_00298CB8(OBJWORK *objw) {
    UpdateObject<D_3BCAE8>(objw);
}

extern Action D_3BCB00[3];
extern "C" void func_00298D00(OBJWORK *objw) {
    UpdateObject<D_3BCB00>(objw);
}

extern Action D_3BCB18[3];
class CObjEbWaveA;
template <> void CObjectManager<CObjEbWaveA>::Update(OBJWORK *objw) {
    UpdateObject<D_3BCB18>(objw);
}

extern Action D_3BCB30[3];
extern "C" void func_00299070(OBJWORK *objw) {
    UpdateObject<D_3BCB30>(objw);
}

extern Action D_3BCB48[3];
extern "C" void func_002990B8(OBJWORK *objw) {
    UpdateObject<D_3BCB48>(objw);
}

extern Action D_3BCB60[3];
extern "C" void func_00299100(OBJWORK *objw) {
    UpdateObject<D_3BCB60>(objw);
}

extern Action D_3BCB78[3];
extern "C" void func_00299560(OBJWORK *objw) {
    UpdateObject<D_3BCB78>(objw);
}

extern Action D_3BCB90[3];
extern "C" void func_002999C0(OBJWORK *objw) {
    UpdateObject<D_3BCB90>(objw);
}

extern Action D_3BCBA8[3];
extern "C" void func_00299B78(OBJWORK *objw) {
    UpdateObject<D_3BCBA8>(objw);
}

extern Action D_3BCBC0[3];
extern "C" void func_00299EA0(OBJWORK *objw) {
    UpdateObject<D_3BCBC0>(objw);
}

extern Action D_3BCBD8[3];
extern "C" void func_0029A300(OBJWORK *objw) {
    UpdateObject<D_3BCBD8>(objw);
}

extern Action D_3BCBF0[3];
extern "C" void func_0029A348(OBJWORK *objw) {
    UpdateObject<D_3BCBF0>(objw);
}

extern Action D_3BCC08[3];
extern "C" void func_0029A390(OBJWORK *objw) {
    UpdateObject<D_3BCC08>(objw);
}

extern Action D_3BCC20[3];
extern "C" void func_0029A7F0(OBJWORK *objw) {
    UpdateObject<D_3BCC20>(objw);
}

extern Action D_3BCC38[3];
extern "C" void func_0029AC50(OBJWORK *objw) {
    UpdateObject<D_3BCC38>(objw);
}

extern Action D_3BCC50[3];
extern "C" void func_0029B0B0(OBJWORK *objw) {
    UpdateObject<D_3BCC50>(objw);
}

extern Action D_3BCC68[3];
extern "C" void func_0029B630(OBJWORK *objw) {
    UpdateObject<D_3BCC68>(objw);
}

extern Action D_3BCC80[3];
extern "C" void func_0029B678(OBJWORK *objw) {
    UpdateObject<D_3BCC80>(objw);
}

extern Action D_3BCC98[3];
extern "C" void func_0029B6C0(OBJWORK *objw) {
    UpdateObject<D_3BCC98>(objw);
}

extern Action D_3BCCB0[3];
extern "C" void func_0029BC40(OBJWORK *objw) {
    UpdateObject<D_3BCCB0>(objw);
}

extern Action D_3BCCC8[3];
extern "C" void func_0029C098(OBJWORK *objw) {
    UpdateObject<D_3BCCC8>(objw);
}

extern Action D_3BCCE0[3];
extern "C" void func_0029C268(OBJWORK *objw) {
    UpdateObject<D_3BCCE0>(objw);
}

extern Action D_3BCCF8[3];
extern "C" void func_0029C420(OBJWORK *objw) {
    UpdateObject<D_3BCCF8>(objw);
}

extern Action D_3BCD10[3];
extern "C" void func_0029C5F0(OBJWORK *objw) {
    UpdateObject<D_3BCD10>(objw);
}

extern Action D_3BCD28[3];
extern "C" void func_0029C638(OBJWORK *objw) {
    UpdateObject<D_3BCD28>(objw);
}

extern Action D_3BCD40[3];
extern "C" void func_0029C680(OBJWORK *objw) {
    UpdateObject<D_3BCD40>(objw);
}

extern Action D_3BCD58[3];
extern "C" void func_0029C6C8(OBJWORK *objw) {
    UpdateObject<D_3BCD58>(objw);
}

extern Action D_3BCD70[3];
extern "C" void func_0029C710(OBJWORK *objw) {
    UpdateObject<D_3BCD70>(objw);
}

extern Action D_3BCD88[3];
extern "C" void func_0029CB70(OBJWORK *objw) {
    UpdateObject<D_3BCD88>(objw);
}

extern Action D_3BCDA0[3];
extern "C" void func_0029CD40(OBJWORK *objw) {
    UpdateObject<D_3BCDA0>(objw);
}

extern Action D_3BCDB8[3];
extern "C" void func_0029CD88(OBJWORK *objw) {
    UpdateObject<D_3BCDB8>(objw);
}

extern Action D_3BCDD0[3];
extern "C" void func_0029CF58(OBJWORK *objw) {
    UpdateObject<D_3BCDD0>(objw);
}

extern Action D_3BCDE8[3];
extern "C" void func_0029D3B8(OBJWORK *objw) {
    UpdateObject<D_3BCDE8>(objw);
}

extern Action D_3BCE00[3];
extern "C" void func_0029D818(OBJWORK *objw) {
    UpdateObject<D_3BCE00>(objw);
}

extern Action D_3BCE18[3];
extern "C" void func_0029DB90(OBJWORK *objw) {
    UpdateObject<D_3BCE18>(objw);
}

extern Action D_3BCE30[3];
extern "C" void func_0029DFF0(OBJWORK *objw) {
    UpdateObject<D_3BCE30>(objw);
}

extern Action D_3BCE48[3];
extern "C" void func_0029E538(OBJWORK *objw) {
    UpdateObject<D_3BCE48>(objw);
}

extern Action D_3BCE60[3];
extern "C" void func_0029E580(OBJWORK *objw) {
    UpdateObject<D_3BCE60>(objw);
}

extern Action D_3BCE78[3];
extern "C" void func_0029E5C8(OBJWORK *objw) {
    UpdateObject<D_3BCE78>(objw);
}

extern Action D_3BCE90[3];
extern "C" void func_0029E610(OBJWORK *objw) {
    UpdateObject<D_3BCE90>(objw);
}

extern Action D_3BCEA8[3];
extern "C" void func_0029E658(OBJWORK *objw) {
    UpdateObject<D_3BCEA8>(objw);
}

extern Action D_3BCEC0[3];
extern "C" void func_0029E6A0(OBJWORK *objw) {
    UpdateObject<D_3BCEC0>(objw);
}

extern Action D_3BCED8[3];
extern "C" void func_0029E6E8(OBJWORK *objw) {
    UpdateObject<D_3BCED8>(objw);
}

extern Action D_3BCEF0[3];
extern "C" void func_0029E730(OBJWORK *objw) {
    UpdateObject<D_3BCEF0>(objw);
}

extern Action D_3BCF08[3];
extern "C" void func_0029E778(OBJWORK *objw) {
    UpdateObject<D_3BCF08>(objw);
}

extern Action D_3BCF20[3];
extern "C" void func_0029EBD8(OBJWORK *objw) {
    UpdateObject<D_3BCF20>(objw);
}

extern Action D_3BCF38[3];
extern "C" void func_0029EDA8(OBJWORK *objw) {
    UpdateObject<D_3BCF38>(objw);
}

extern Action D_3BCF50[3];
extern "C" void func_0029EDF0(OBJWORK *objw) {
    UpdateObject<D_3BCF50>(objw);
}

extern Action D_3BCF68[3];
extern "C" void func_0029F370(OBJWORK *objw) {
    UpdateObject<D_3BCF68>(objw);
}

extern "C" {

void func_00298630(void *);
void func_00298708(void *);

void func_00298718(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00298630(manager);
        func_00298708(manager);
        abEraseObjwork(objw);
    }
}

void func_002989F0(void *);
void func_00298AC8(void *);

void func_00298AD0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002989F0(manager);
        func_00298AC8(manager);
        abEraseObjwork(objw);
    }
}

void func_00252268(void *);
void func_00298EC8(void *);

void func_00298ED0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00252268(manager);
        func_00298EC8(manager);
        abEraseObjwork(objw);
    }
}

void func_002992E0(void *);
void func_002993B8(void *);

void func_002993C0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002992E0(manager);
        func_002993B8(manager);
        abEraseObjwork(objw);
    }
}

void func_00299740(void *);
void func_00299818(void *);

void func_00299820(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299740(manager);
        func_00299818(manager);
        abEraseObjwork(objw);
    }
}

void func_00299C20(void *);
void func_00299CF8(void *);

void func_00299D00(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299C20(manager);
        func_00299CF8(manager);
        abEraseObjwork(objw);
    }
}

void func_0029A080(void *);
void func_0029A158(void *);

void func_0029A160(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029A080(manager);
        func_0029A158(manager);
        abEraseObjwork(objw);
    }
}

void func_002589D8(void *);
void func_0029A648(void *);

void func_0029A650(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002589D8(manager);
        func_0029A648(manager);
        abEraseObjwork(objw);
    }
}

void func_00258BD8(void *);
void func_0029AAA8(void *);

void func_0029AAB0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00258BD8(manager);
        func_0029AAA8(manager);
        abEraseObjwork(objw);
    }
}

void func_0029AE30(void *);
void func_0029AF08(void *);

void func_0029AF10(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029AE30(manager);
        func_0029AF08(manager);
        abEraseObjwork(objw);
    }
}

void func_0029B3B0(void *);
void func_0029B488(void *);

void func_0029B490(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029B3B0(manager);
        func_0029B488(manager);
        abEraseObjwork(objw);
    }
}

void func_0029B9C0(void *);
void func_0029BA98(void *);

void func_0029BAA0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029B9C0(manager);
        func_0029BA98(manager);
        abEraseObjwork(objw);
    }
}

void func_0029BDE8(void *);
void func_0029BEC0(void *);

void func_0029BEC8(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029BDE8(manager);
        func_0029BEC0(manager);
        abEraseObjwork(objw);
    }
}

void func_0029C8F0(void *);
void func_0029C9C8(void *);

void func_0029C9D0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029C8F0(manager);
        func_0029C9C8(manager);
        abEraseObjwork(objw);
    }
}

void func_002498C0(void *);
void func_0029D210(void *);

void func_0029D218(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002498C0(manager);
        func_0029D210(manager);
        abEraseObjwork(objw);
    }
}

void func_0029D598(void *);
void func_0029D670(void *);

void func_0029D678(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029D598(manager);
        func_0029D670(manager);
        abEraseObjwork(objw);
    }
}

void func_002551D8(void *);
void func_0029D9E8(void *);

void func_0029D9F0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_002551D8(manager);
        func_0029D9E8(manager);
        abEraseObjwork(objw);
    }
}

void func_0029DD70(void *);
void func_0029DE48(void *);

void func_0029DE50(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029DD70(manager);
        func_0029DE48(manager);
        abEraseObjwork(objw);
    }
}

void func_0029E2A8(void *);
void func_0029E380(void *);

void func_0029E388(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029E2A8(manager);
        func_0029E380(manager);
        abEraseObjwork(objw);
    }
}

void func_0029E958(void *);
void func_0029EA30(void *);

void func_0029EA38(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029E958(manager);
        func_0029EA30(manager);
        abEraseObjwork(objw);
    }
}

void func_0029F0F0(void *);
void func_0029F1C8(void *);

void func_0029F1D0(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_0029F0F0(manager);
        func_0029F1C8(manager);
        abEraseObjwork(objw);
    }
}

}

// The anonymous Next copies expose the reservation flag and slot stride.
template <int size>
struct ParticleSlot : CObject {
    u8 payload[size - sizeof(CObject)];
};

template <class T>
struct ParticlePool {
    struct iterator {
        T *ptr;
        iterator(T *p) : ptr(p) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator++(int) {
            iterator old = *this;
            ptr++;
            return old;
        }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        T *operator->() { return ptr; }
        operator T *() { return ptr; }
    };

    T *begin;
    iterator end;
    s32 capacity;
    iterator free;

    T *Next(T *top) {
        for (iterator p = top + 1; p != free; p++) {
            if (p->IsReserved()) {
                return p;
            }
        }
        return NULL;
    }
};

typedef ParticleSlot<0x10> Particle10;
typedef ParticleSlot<0x14> Particle14;
typedef ParticleSlot<0x20> Particle20;
typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x40> Particle40;
typedef ParticleSlot<0x70> Particle70;
typedef ParticleSlot<0x170> Particle170;
typedef ParticleSlot<0x1A0> Particle1A0;

extern "C" {

Particle40 *func_00298498(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle30 *func_00299148(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

Particle40 *func_002995A8(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle40 *func_00299A08(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle10 *func_00299BC0(ParticlePool<Particle10> *work, Particle10 *top) {
    return work->Next(top);
}

Particle40 *func_00299EE8(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle170 *func_0029A3D8(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

Particle170 *func_0029A838(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

Particle170 *func_0029AC98(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

Particle1A0 *func_0029B0F8(ParticlePool<Particle1A0> *work, Particle1A0 *top) {
    return work->Next(top);
}

Particle30 *func_0029B708(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

Particle40 *func_0029C0E0(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle20 *func_0029C2B0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

Particle170 *func_0029C468(ParticlePool<Particle170> *work, Particle170 *top) {
    return work->Next(top);
}

Particle40 *func_0029C758(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

Particle70 *func_0029CBB8(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

Particle20 *func_0029CDD0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

Particle20 *func_0029CFA0(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

Particle20 *func_0029D400(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

Particle70 *func_0029D860(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

Particle20 *func_0029DBD8(ParticlePool<Particle20> *work, Particle20 *top) {
    return work->Next(top);
}

Particle14 *func_0029E7C0(ParticlePool<Particle14> *work, Particle14 *top) {
    return work->Next(top);
}

Particle30 *func_0029EC20(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

Particle40 *func_0029EE38(ParticlePool<Particle40> *work, Particle40 *top) {
    return work->Next(top);
}

}
