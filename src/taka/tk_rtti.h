#ifndef TK_RTTI_H
#define TK_RTTI_H

// __rtti_user (0x31DBB8) stores the name and vtable. __rtti_si
// (0x31DB98) stores the base type at +8 as well. See tk_accel.cc.
struct TypeInfo {
    const char *name;
    void *vtable;
};

struct DerivedTypeInfo : TypeInfo {
    TypeInfo *base;
};

extern "C" {
    void __rtti_user(TypeInfo *info, const char *name);
    void __rtti_si(DerivedTypeInfo *info, const char *name, TypeInfo *base);

    // Base descriptors and their initialisers, paired by the jal and
    // third argument of the derived type initialisers.
    extern TypeInfo D_3FC8C0;
    TypeInfo *func_002DE2E8();
    extern TypeInfo D_3FC8C8;
    TypeInfo *func_002E4430();
    extern TypeInfo D_3FC8D0;
    TypeInfo *func_002E74F8();
    extern TypeInfo D_3FC8D8;
    TypeInfo *func_002EDD98();
    extern TypeInfo D_3FC8E0;
    TypeInfo *func_002F2F60();
    extern DerivedTypeInfo D_665838;
    TypeInfo *func_002F2E00();
}

#endif
