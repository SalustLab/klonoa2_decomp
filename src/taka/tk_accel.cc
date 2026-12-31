#include "tk_partman.h"
#include "gbl.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

struct AccelVector {
    f32 x, y, z, w;

    void Set(f32 x, f32 y, f32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
        w = 1.0f;
    }
} __attribute__((aligned(16)));

struct AccelColor {
    u8 r, g, b, a;
    f32 q;

    u8 Blend(s32 from, s32 to, s32 age, s32 life) {
        s32 n = (to - from) * age / life + from;
        n = n > 255 ? 255 : n;
        return n < 0 ? 0 : n;
    }

    AccelColor Interpolate(AccelColor from, AccelColor to, s32 age, s32 life) {
        // Retail leaves q untouched and copies the whole unwritten result for zero life (0x2E4F24).
        AccelColor result;
        if (life <= 0) {
            return result;
        }
        result.r = Blend(from.r, to.r, age, life);
        result.g = Blend(from.g, to.g, age, life);
        result.b = Blend(from.b, to.b, age, life);
        result.a = Blend(from.a, to.a, age, life);
        return result;
    }

    void Set(u8 r, u8 g, u8 b, u8 a) {
        this->r = r;
        this->g = g;
        this->b = b;
        this->a = a;
        q = 0.0f;
    }
};

struct CAccelPart : CPart {
    AccelVector velocity __attribute__((aligned(16)));
    AccelVector accel;
    AccelVector scale;
    AccelColor colors[4];

    s32 Advance(s32 tick) {
        age += tick;
        if (life && age >= life) {
            active = 0;
            return 0;
        }
        return 1;
    }

    virtual s32 Execute(s32 tick);
};

struct CAccelMan : CPartMan {
    CAccelPart parts[64] __attribute__((aligned(16)));
    s32 life;
    f32 size;
    AccelColor colors[4];
    AccelVector velocity __attribute__((aligned(16)));
    AccelVector accel;
    AccelVector scale;
    s32 emitting;

    CAccelMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

// CAccelPart::Execute is the first virtual method at 0x003F211C.
extern "C" s32 func_002E4E20(CAccelPart *part, s32 tick) {
    if (!tick) {
        return 1;
    }
    s32 active = part->Advance(tick);
    if (active) {
        for (s32 i = 0; i < tick; ++i) {
            ee_add_xyz_qword((f32 *)(part->unk08 + 8), (f32 *)(part->unk08 + 8), &part->velocity.x);
            ee_add_xyz_qword(&part->velocity.x, &part->velocity.x, &part->accel.x);
            part->velocity.x *= part->scale.x;
            part->velocity.y *= part->scale.y;
            part->velocity.z *= part->scale.z;
        }
        *(AccelColor *)(part->unk1C + 4) =
            part->colors[0].Interpolate(part->colors[0], part->colors[2], part->age, part->life);
        *(AccelColor *)(part->unk24 + 4) =
            part->colors[1].Interpolate(part->colors[1], part->colors[3], part->age, part->life);
    }
    return active;
}

CAccelMan::CAccelMan() {
    emitting = 1;
    unk800 = 8;
}

extern "C" {

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);
void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F2C10(CPartMan *man);
s32 func_002F1C48(CPartMan *man, s32 tick);
s32 rand();

void func_002E5300(CAccelMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->size = man->params->unk00[0];
    man->velocity.Set(0.0f, 0.0f, 0.0f);
    man->accel.Set(0.0f, 0.0f, 0.0f);
    man->scale.Set(1.0f, 1.0f, 1.0f);
    man->life = 12;
    man->colors[0].Set(man->timing->unk00[0], man->timing->unk00[1],
                       man->timing->unk00[2], man->timing->life);
    man->colors[1].Set(man->timing->unk10, man->timing->delay,
                       man->timing->unk18[0], man->timing->unk18[1]);
    man->colors[2].Set(man->timing->unk18[2], man->timing->unk18[3],
                       man->timing->unk18[4], man->timing->unk18[5]);
    man->colors[3].Set(man->timing->unk18[6], man->timing->unk18[7],
                       man->timing->unk18[8], man->timing->unk18[9]);
    man->emitting = 1;
}

struct AccelEmitter {
    void Start(CPart *part, AccelVector pos, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, &pos);
        part->unk30 = size;
        part->unk03[1] = mode;
        part->age = 0;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = flags;
        *(f32 *)part->unk1C = 1.0f;
    }

    CPart *Emit(CPartMan *man, AccelVector point, u16 mode, f32 size) {
        s32 i = func_002F2C10(man);
        if (i != -1) {
            CPart *part = man->GetPart(i);
            Start(part, point, man->unk804, mode, size);
            return man->GetPart(i);
        }
        return NULL;
    }
};

void func_002E5438(CAccelMan *man, const AccelVector &pos) {
    CAccelPart *part = (CAccelPart *)AccelEmitter().Emit(man, pos, 0, man->size);
    if (part) {
        ee_copy_qword_t6((u8 *)part + 0x10, &pos);
        ee_copy_qword_t6(&part->velocity, &man->velocity);
        ee_copy_qword_t6(&part->accel, &man->accel);
        ee_copy_qword_t6(&part->scale, &man->scale);
        part->colors[0] = man->colors[0];
        part->colors[1] = man->colors[1];
        part->colors[2] = man->colors[2];
        part->colors[3] = man->colors[3];
        part->colors[2].a = 0;
        part->colors[3].a = 0;
        part->life = man->life;
    }
}

s32 func_002E55E0(CAccelMan *man, s32 tick) {
    AccelVector origin;
    AccelVector pos;
    ee_copy_qword_t6(&pos, SmokeVector(GameGbl.klonoa->posi).vec);
    pos.y -= 32.0f;
    pos.w = 1.0f;
    origin = pos;
    func_002E5438(man, origin);
    s32 active = func_002F1C48(man, tick);
    if (!active && !man->emitting)
        return 0;
    return 1;
}

s32 func_002E5690(CAccelMan *man) {
    return 64;
}

CPart *func_002E5698(CAccelMan *man, s32 index) {
    return &man->parts[index];
}

void func_002E56B0(CAccelMan *man) {
    man->emitting = 0;
}

struct TypeInfo {
    const char *name;
    void *vtable;
};

struct DerivedTypeInfo : TypeInfo {
    TypeInfo *base;
};

extern DerivedTypeInfo D_665748;
extern DerivedTypeInfo D_665758;
extern DerivedTypeInfo D_665838;
extern TypeInfo D_3FC8E0;
TypeInfo *func_002F2E00();
TypeInfo *func_002F2F60();
void __rtti_si(DerivedTypeInfo *info, const char *name, TypeInfo *base);

TypeInfo *func_002E56B8() {
    if (!D_665748.name) {
        func_002F2E00();
        __rtti_si(&D_665748, "9CAccelMan", &D_665838);
    }
    return &D_665748;
}

TypeInfo *func_002E5708() {
    if (!D_665758.name) {
        func_002F2F60();
        __rtti_si(&D_665758, "10CAccelPart", &D_3FC8E0);
    }
    return &D_665758;
}

void func_002E5758(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}
