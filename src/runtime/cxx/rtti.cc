/* The tables starting at 0x3F5428 contain two offset/function pairs each.
 * Their first callbacks initialise the descriptors at 0x6659D8..0x665A43. */
#include "cast_info.h"

struct QualifiedInfo : TypeInfo {
    TypeInfo *type;
    int attributes;
};

extern "C" {
    TypeInfo *func_0031E190();
    extern TypeInfo D_3FC8F0;
}

struct TypeVtable {
    int typeOffset;
    TypeInfo *(*type)();
    int destroyOffset;
    void (*destroy)(TypeInfo *, int);
};

extern "C" {
    DerivedTypeInfo D_6659D8 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_6659E8 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_6659F8 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_665A08 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_665A18 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_665A28 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_665A38 __attribute__((section(".bss"), aligned(8)));
}

extern "C" const TypeVtable D_3F5428;
extern "C" const TypeVtable D_3F5438;
extern "C" const TypeVtable D_3F5448;
extern "C" const TypeVtable D_3F5458;
extern "C" const TypeVtable D_3F5468;
extern "C" const TypeVtable D_3F5478;
extern "C" const TypeVtable D_3F5488;

extern "C" bool func_0031DB30(const TypeInfo *, const TypeInfo *);
extern "C" void func_0031DB00(TypeInfo *self, int flags);

typedef TypeInfo *(*GetInfo)();
typedef CastInfo *(*GetClassInfo)();

extern "C" void *__dynamic_cast(GetClassInfo getType, GetInfo getTarget, int access, void *ptr,
                                GetInfo getSub, void *object);

struct PrimaryEntry {
    short offset;
    short index;
    GetClassInfo read;
};

extern "C" {
    TypeInfo *func_0031DFB0();
    TypeInfo *func_0031E888();
    TypeInfo *func_0031ED90();
    TypeInfo *func_0031EE70();
    TypeInfo *func_0031EEE0();
}

/* Cast from the complete object using the adjustment in slot zero.
 * 0x31E6D4 reads the vptr and the branch at 0x31E6F8 supplies the
 * pointer descriptor and base type callbacks at 0x31EEE0 and 0x31E190. */
#define CAST_INFO(info, target) \
    __dynamic_cast(((const PrimaryEntry *)((const TypeInfo *)(info))->vtable)->read, target, 1, \
                   (char *)(info) + ((const PrimaryEntry *)((const TypeInfo *)(info))->vtable)->offset, \
                   func_0031E190, (void *)(info))

/* The casts from 0x31E24C select the user, pointer, attribute and
 * function descriptors. 0x31E394 and 0x31E638 compare qualification
 * bits individually, including at successive levels of indirection. */
extern "C" void *__throw_type_match_rtti(const void *catchType, const void *throwType, void *object) {
    if (func_0031DB30((const TypeInfo *)catchType, (const TypeInfo *)throwType)) return object;
    void *result = 0;
    const CastInfo *user;
    if (!throwType) user = 0;
    else user = (const CastInfo *)CAST_INFO(throwType, func_0031DFB0);
    if (user) {
        result = user->dcast(*(const TypeInfo *)catchType, 1, object, 0, 0);
    } else {
        const DerivedTypeInfo *src;
        if (!throwType) src = 0;
        else src = (const DerivedTypeInfo *)CAST_INFO(throwType, func_0031EEE0);
        if (!src) goto done;
        const DerivedTypeInfo *dst = 0;
        if (catchType) dst = (const DerivedTypeInfo *)CAST_INFO(catchType, func_0031EEE0);
        if (!dst) goto done;

        const TypeInfo *from = src->base;
        const TypeInfo *target = dst->base;

        const QualifiedInfo *qual;
        if (!from) qual = 0;
        else qual = (const QualifiedInfo *)CAST_INFO(from, func_0031EE70);
        int srcAttr = 0;
        if (qual) {
            srcAttr = qual->attributes;
            from = qual->type;
        }
        qual = 0;
        if (target) qual = (const QualifiedInfo *)CAST_INFO(target, func_0031EE70);
        int dstAttr = 0;
        if (qual) {
            dstAttr = qual->attributes;
            target = qual->type;
        }

        if ((srcAttr & 1) > (dstAttr & 1)) goto done;
        if ((srcAttr & 2) > (dstAttr & 2)) goto done;

        if (func_0031DB30(target, from)) {
            result = object;
        } else if (func_0031DB30(target, func_0031E888()) &&
                   (!from || !CAST_INFO(from, func_0031ED90))) {
            result = object;
        } else {
            if (!from) user = 0;
            else user = (const CastInfo *)CAST_INFO(from, func_0031DFB0);
            if (user) {
                result = user->dcast(*target, 1, object, 0, 0);
            } else {
                const DerivedTypeInfo *nestedDst;
                if (!from) src = 0;
                else src = (const DerivedTypeInfo *)CAST_INFO(from, func_0031EEE0);
                if (!src) goto done;

                if (!target) nestedDst = 0;
                else nestedDst = (const DerivedTypeInfo *)CAST_INFO(target, func_0031EEE0);
                if (!nestedDst) goto done;
                target = nestedDst->base;
                from = src->base;

                int constOK = dstAttr & 1;
                for (;;) {
                    qual = 0;
                    if (from) qual = (const QualifiedInfo *)CAST_INFO(from, func_0031EE70);
                    srcAttr = 0;
                    if (qual) {
                        srcAttr = qual->attributes;
                        from = qual->type;
                    }
                    qual = 0;
                    if (target) qual = (const QualifiedInfo *)CAST_INFO(target, func_0031EE70);
                    dstAttr = 0;
                    if (qual) {
                        dstAttr = qual->attributes;
                        target = qual->type;
                    }

                    if ((srcAttr & 1) > (dstAttr & 1)) goto done;
                    if ((srcAttr & 2) > (dstAttr & 2)) goto done;
                    if (!constOK) {
                        if ((dstAttr & 1) > (srcAttr & 1)) goto done;
                        if ((dstAttr & 2) > (srcAttr & 2)) goto done;
                    }

                    if (func_0031DB30(target, from)) {
                        result = object;
                        break;
                    }

                    if (!target) nestedDst = 0;
                    else nestedDst = (const DerivedTypeInfo *)CAST_INFO(target, func_0031EEE0);
                    if (!from) src = 0;
                    else src = (const DerivedTypeInfo *)CAST_INFO(from, func_0031EEE0);
                    if (!nestedDst || !src) goto done;
                    target = nestedDst->base;
                    from = src->base;
                    if (!(dstAttr & 1)) constOK = 0;
                }
            }
        }
    }

done:
    return result;
}

extern "C" bool func_0031E6C0(const TypeInfo *info) {
    void *ptr = 0;
    if (info) ptr = CAST_INFO(info, func_0031EEE0);
    return ptr != 0;
}

#undef CAST_INFO

extern "C" void func_0031E710(DerivedTypeInfo *info, const char *name, TypeInfo *base) {
    if (info) {
        info->base = base;
        info->name = name;
        info->vtable = (void *)&D_3F5488;
    }
}

extern "C" void func_0031E730(QualifiedInfo *info, const char *name, int attributes, TypeInfo *type) {
    if (info) {
        info->attributes = attributes;
        info->name = name;
        info->type = type;
        info->vtable = (void *)&D_3F5478;
    }
}

extern "C" void func_0031E758(TypeInfo *info, const char *name) {
    if (info) {
        info->name = name;
        info->vtable = (void *)&D_3F5458;
    }
}

extern "C" void func_0031E778(TypeInfo *info, const char *name) {
    if (info) {
        info->name = name;
        info->vtable = (void *)&D_3F5448;
    }
}

extern "C" void func_0031E798(TypeInfo *info, const char *name) {
    if (info) {
        info->name = name;
        info->vtable = (void *)&D_3F5438;
    }
}

extern "C" void func_0031E7B8(TypeInfo *info, const char *name) {
    if (info) {
        info->name = name;
        info->vtable = (void *)&D_3F5428;
    }
}

extern "C" void *__dynamic_cast(GetClassInfo getType, GetInfo getTarget, int access, void *ptr,
                                GetInfo getSub, void *object) {
    return getType()->dcast(*getTarget(), access, ptr, getSub(), object);
}

/* The 17 scalar type initialisers from 0x0031E888 advance both the
 * zero-initialised TypeInfo records and the names at 0x003F53A0 by eight. */
#define SCALAR_TYPE(symbol, storage, label) \
    static TypeInfo storage = {}; \
    extern "C" TypeInfo *symbol() { \
        TypeInfo *info = &storage; \
        if (!storage.name && info) { \
            const char *name = label; \
            info->vtable = (void *)&D_3F5468; \
            info->name = name; \
        } \
        return &storage; \
    }

SCALAR_TYPE(func_0031E888, D_3DAF70, "v")
SCALAR_TYPE(func_0031E8C0, D_3DAF78, "x")
SCALAR_TYPE(func_0031E8F8, D_3DAF80, "l")
SCALAR_TYPE(func_0031E930, D_3DAF88, "i")
SCALAR_TYPE(func_0031E968, D_3DAF90, "s")
SCALAR_TYPE(func_0031E9A0, D_3DAF98, "b")
SCALAR_TYPE(func_0031E9D8, D_3DAFA0, "c")
SCALAR_TYPE(func_0031EA10, D_3DAFA8, "w")
SCALAR_TYPE(func_0031EA48, D_3DAFB0, "r")
SCALAR_TYPE(func_0031EA80, D_3DAFB8, "d")
SCALAR_TYPE(func_0031EAB8, D_3DAFC0, "f")
SCALAR_TYPE(func_0031EAF0, D_3DAFC8, "Ui")
SCALAR_TYPE(func_0031EB28, D_3DAFD0, "Ul")
SCALAR_TYPE(func_0031EB60, D_3DAFD8, "Ux")
SCALAR_TYPE(func_0031EB98, D_3DAFE0, "Us")
SCALAR_TYPE(func_0031EBD0, D_3DAFE8, "Uc")
SCALAR_TYPE(func_0031EC08, D_3DAFF0, "Sc")

#undef SCALAR_TYPE

extern "C" TypeInfo *func_0031EC40();
extern "C" void func_0031EC90(TypeInfo *, int);
extern "C" const TypeVtable D_3F5428 __attribute__((section(".rodata"))) = { 0, func_0031EC40, 0, func_0031EC90 };

extern "C" TypeInfo *func_0031ECB0();
extern "C" void func_0031ED00(TypeInfo *, int);
extern "C" const TypeVtable D_3F5438 __attribute__((section(".rodata"))) = { 0, func_0031ECB0, 0, func_0031ED00 };

extern "C" TypeInfo *func_0031ED20();
extern "C" void func_0031ED70(TypeInfo *, int);
extern "C" const TypeVtable D_3F5448 __attribute__((section(".rodata"))) = { 0, func_0031ED20, 0, func_0031ED70 };

extern "C" TypeInfo *func_0031ED90();
extern "C" void func_0031EDE0(TypeInfo *, int);
extern "C" const TypeVtable D_3F5458 __attribute__((section(".rodata"))) = { 0, func_0031ED90, 0, func_0031EDE0 };

extern "C" TypeInfo *func_0031EE00();
extern "C" void func_0031EE50(TypeInfo *, int);
extern "C" const TypeVtable D_3F5468 __attribute__((section(".rodata"))) = { 0, func_0031EE00, 0, func_0031EE50 };

extern "C" TypeInfo *func_0031EE70();
extern "C" void func_0031EEC0(TypeInfo *, int);
extern "C" const TypeVtable D_3F5478 __attribute__((section(".rodata"))) = { 0, func_0031EE70, 0, func_0031EEC0 };

extern "C" TypeInfo *func_0031EEE0();
extern "C" void func_0031EF30(TypeInfo *, int);
extern "C" const TypeVtable D_3F5488 __attribute__((section(".rodata"))) = { 0, func_0031EEE0, 0, func_0031EF30 };

extern "C" TypeInfo *func_0031EC40() {
    if (!D_665A08.name) {
        func_0031E190();
        __rtti_si(&D_665A08, "17__array_type_info", &D_3FC8F0);
    }
    return &D_665A08;
}

extern "C" void func_0031EC90(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031ECB0() {
    if (!D_665A28.name) {
        func_0031E190();
        __rtti_si(&D_665A28, "16__ptmd_type_info", &D_3FC8F0);
    }
    return &D_665A28;
}

extern "C" void func_0031ED00(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031ED20() {
    if (!D_6659F8.name) {
        func_0031E190();
        __rtti_si(&D_6659F8, "16__ptmf_type_info", &D_3FC8F0);
    }
    return &D_6659F8;
}

extern "C" void func_0031ED70(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031ED90() {
    if (!D_6659D8.name) {
        func_0031E190();
        __rtti_si(&D_6659D8, "16__func_type_info", &D_3FC8F0);
    }
    return &D_6659D8;
}

extern "C" void func_0031EDE0(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031EE00() {
    if (!D_665A38.name) {
        func_0031E190();
        __rtti_si(&D_665A38, "19__builtin_type_info", &D_3FC8F0);
    }
    return &D_665A38;
}

extern "C" void func_0031EE50(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031EE70() {
    if (!D_6659E8.name) {
        func_0031E190();
        __rtti_si(&D_6659E8, "16__attr_type_info", &D_3FC8F0);
    }
    return &D_6659E8;
}

extern "C" void func_0031EEC0(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031EEE0() {
    if (!D_665A18.name) {
        func_0031E190();
        __rtti_si(&D_665A18, "19__pointer_type_info", &D_3FC8F0);
    }
    return &D_665A18;
}

extern "C" void func_0031EF30(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}
