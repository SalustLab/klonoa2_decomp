/* __rtti_si (0x31DB98) adds a base at +8 to the name and vtable.
 * At 0x31DE98, the class descriptor is built on the user type at 0x6659A8. */
#include "cast_info.h"
#include "ehclass.h"
#include <string.h>

/* The scan at 0x31DD08 reads an eight-byte record. The high two
 * bits encode access. Bit 29 selects an extra indirection. */
struct BaseInfo {
    CastInfo *type;
    unsigned int flags;

    unsigned int Offset() const { return flags & 0x1FFFFFFF; }
    unsigned int Access() const { return flags >> 30; }
    unsigned int Virtual() const { return (flags >> 29) & 1; }
};

struct ClassInfo : TypeInfo {
    const BaseInfo *bases;
    unsigned int count;
};

extern "C" {
    void func_0031DA88(void *ptr);
    TypeInfo *func_0031BE38();
    TypeInfo *func_0031E190();
    TypeInfo *func_0031DFB0();
    extern TypeInfo D_3FC8E8;
    extern TypeInfo D_3FC8F0;
    extern unsigned long D_3F5290[];
    extern unsigned long D_3F52A8[];
    extern unsigned long D_3F52C0[];
    extern unsigned long D_3F5308[];

    DerivedTypeInfo D_665988 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_665998 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_6659A8 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_6659B8 __attribute__((section(".bss"), aligned(8)));
    DerivedTypeInfo D_6659C8 __attribute__((section(".bss"), aligned(8)));
}

extern "C" void func_0031DB00(TypeInfo *self, int flags) {
    self->vtable = D_3F5308;
    if (flags & 1) {
        func_0031DA88(self);
    }
}

extern "C" bool func_0031DB30(const TypeInfo *a, const TypeInfo *b) {
    return b == a || strcmp(a->name, b->name) == 0;
}

extern "C" void func_0031DB70(ClassInfo *info, const char *name, const BaseInfo *bases, unsigned int count) {
    if (info) {
        info->count = count;
        info->name = name;
        info->bases = bases;
        info->vtable = D_3F5290;
    }
}

extern "C" void __rtti_si(DerivedTypeInfo *info, const char *name, TypeInfo *base) {
    if (info) {
        info->base = base;
        info->name = name;
        info->vtable = D_3F52A8;
    }
}

extern "C" void __rtti_user(TypeInfo *info, const char *name) {
    if (info) {
        info->name = name;
        info->vtable = D_3F52C0;
    }
}

class __user_type_info : public TypeInfo {
public:
    void *dcast(const TypeInfo &type, int access, void *ptr, const TypeInfo *sub, void *object);
};

void *__user_type_info::dcast(const TypeInfo &type, int access, void *ptr, const TypeInfo *sub, void *object) {
    return func_0031DB30(this, &type) ? ptr : 0;
}

class __si_type_info : public DerivedTypeInfo {
public:
    void *dcast(const TypeInfo &target, int access, void *ptr, const TypeInfo *sub, void *object);
};

void *__si_type_info::dcast(const TypeInfo &target, int access, void *ptr, const TypeInfo *sub, void *object) {
    if (func_0031DB30(this, &target)) return ptr;
    return ((CastInfo *)base)->dcast(target, access, ptr, sub, object);
}

extern "C" void *func_0031DCA0(const ClassInfo *info, const TypeInfo &target, int access, void *ptr,
                                const TypeInfo *sub, void *object) {
    if (func_0031DB30(info, &target)) return ptr;
    void *result = 0;
    for (unsigned int i = 0; i < info->count; ++i) {
        if (access && info->bases[i].Access() != 1) continue;
        void *match = (char *)ptr + info->bases[i].Offset();
        if (info->bases[i].Virtual()) match = *(void **)match;
        match = info->bases[i].type->dcast(target, access, match, sub, object);
        if (!match) continue;
        if (!result) {
            result = match;
            continue;
        }
        if (result == match) continue;
        if (sub) {
            void *first = ((CastInfo *)&target)->dcast(*sub, 1, result, 0, 0);
            void *second = ((CastInfo *)&target)->dcast(*sub, 1, match, 0, 0);
            if (first == second) return 0;
            if (first == object) continue;
            if (second == object) {
                result = match;
                continue;
            }
        }
        return 0;
    }
    return result;
}

extern "C" ClassInfo *func_0031DE78(ClassInfo *info, const char *name, const BaseInfo *bases, unsigned int count) {
    info->name = name;
    info->vtable = D_3F5290;
    info->bases = bases;
    info->count = count;
    return info;
}

extern "C" TypeInfo *func_0031DE98() {
    if (!D_6659C8.name) {
        func_0031DFB0();
        __rtti_si(&D_6659C8, "17__class_type_info", &D_6659A8);
    }
    return &D_6659C8;
}

extern "C" void func_0031DEE8(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" DerivedTypeInfo *func_0031DF08(DerivedTypeInfo *info, const char *name, TypeInfo *base) {
    info->name = name;
    info->vtable = D_3F52A8;
    info->base = base;
    return info;
}

extern "C" TypeInfo *func_0031DF28() {
    if (!D_6659B8.name) {
        func_0031DFB0();
        __rtti_si(&D_6659B8, "14__si_type_info", &D_6659A8);
    }
    return &D_6659B8;
}

extern "C" void func_0031DF78(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" TypeInfo *func_0031DF98(TypeInfo *info, const char *name) {
    info->name = name;
    info->vtable = D_3F52C0;
    return info;
}

extern "C" TypeInfo *func_0031DFB0() {
    if (!D_6659A8.name) {
        func_0031E190();
        __rtti_si(&D_6659A8, "16__user_type_info", &D_3FC8F0);
    }
    return &D_6659A8;
}

extern "C" void func_0031E000(TypeInfo *self, int flags) {
    func_0031DB00(self, flags);
}

extern "C" void _$_10bad_typeid(Exception *self, int flags) {
    self->vtable = _vt$9exception;
    if (flags & 1) {
        func_0031DA88(self);
    }
}

extern "C" Exception *func_0031E050(Exception *obj) {
    obj->vtable = _vt$10bad_typeid;
    return obj;
}

extern "C" TypeInfo *func_0031E068() {
    if (!D_665988.name) {
        func_0031BE38();
        __rtti_si(&D_665988, "10bad_typeid", &D_3FC8E8);
    }
    return &D_665988;
}

extern "C" void _$_8bad_cast(Exception *self, int flags) {
    self->vtable = _vt$9exception;
    if (flags & 1) {
        func_0031DA88(self);
    }
}

extern "C" Exception *func_0031E0E8(Exception *obj) {
    obj->vtable = _vt$8bad_cast;
    return obj;
}

extern "C" TypeInfo *func_0031E100() {
    if (!D_665998.name) {
        func_0031BE38();
        __rtti_si(&D_665998, "8bad_cast", &D_3FC8E8);
    }
    return &D_665998;
}

extern "C" bool func_0031E150(const TypeInfo *a, const TypeInfo *b) {
    return !func_0031DB30(a, b);
}

extern "C" const char *func_0031E170(const TypeInfo *info) {
    return info->name;
}

extern "C" TypeInfo *func_0031E178(TypeInfo *info, const char *name) {
    info->name = name;
    info->vtable = D_3F5308;
    return info;
}

extern "C" TypeInfo *func_0031E190() {
    if (!D_3FC8F0.name) {
        __rtti_user(&D_3FC8F0, "9type_info");
    }
    return &D_3FC8F0;
}

class type_info : public TypeInfo {
public:
    bool before(const type_info &other);
};

bool type_info::before(const type_info &other) {
    return strcmp(name, other.name) < 0;
}
