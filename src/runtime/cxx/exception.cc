#include "taka/tk_rtti.h"
#include "ehclass.h"

extern "C" {
    void *malloc(unsigned int);
    void free(void *);
}

/* 0x31B730 and 0x31B778 both end at an indirect call. The second
 * slot at 0x3DA80C initially points to the call to terminate at 0x31B740. */
typedef void (*Handler)() __attribute__((noreturn));

extern "C" {
    extern Handler __terminate_func;
    void func_0031B738() __attribute__((noreturn));
    Handler D_3DA80C = func_0031B738;
}

void terminate() __attribute__((noreturn));
void terminate() {
    __terminate_func();
}

extern "C" void func_0031B738() {
    terminate();
}

extern "C" Handler func_0031B748(Handler handler) {
    Handler old = __terminate_func;
    __terminate_func = handler;
    return old;
}

extern "C" Handler func_0031B758(Handler handler) {
    Handler old = D_3DA80C;
    D_3DA80C = handler;
    return old;
}

extern "C" void func_0031B768() __attribute__((noreturn));
extern "C" void func_0031B768() {
    D_3DA80C();
}

struct EhInfo;
typedef TypeInfo *(*TypeFn)();
typedef void (*Destroy)(void *, int);
typedef void *(*Matcher)(EhInfo *, TypeFn, const EhInfo *);

/* __cp_push_exception (0x31B8B8) stores the language and version
 * halfwords at +4 and +6. __start_cp_handler increments the 64-bit
 * handler count at +0x20. The matcher can adjust value independently
 * of the allocation address kept at +0x28 for __cp_pop_exception. */
struct EhInfo {
    Matcher match;
    short language;
    short version;
    void *value;
    TypeInfo *type;
    Destroy destroy;
    int caught;
    EhInfo *next;
    long handlers;
    void *original;
};

extern "C" EhInfo **__get_eh_info();
extern "C" void *__throw_type_match_rtti(const void *, const void *, void *);
extern "C" bool func_0031E6C0(const TypeInfo *);

extern "C" void **func_0031B780() {
    return &(*__get_eh_info())->value;
}

extern "C" EhInfo *__cp_eh_info() {
    return *__get_eh_info();
}

extern "C" EhInfo *__start_cp_handler() {
    EhInfo *info = *__get_eh_info();
    info->caught = 1;
    ++info->handlers;
    return info;
}

extern "C" void *__eh_alloc(unsigned int size) {
    void *p = malloc(size);
    if (!p) terminate();
    return p;
}

extern "C" void __eh_free(void *p) {
    free(p);
}

extern "C" void *__cplus_type_matcher(EhInfo *info, TypeFn target, const EhInfo *handler) {
    if (handler && handler->language != 4) return 0;
    if (target == (TypeFn)-1) return info->value;
    void *result = __throw_type_match_rtti(target(), info->type, info->original);
    if (result) info->value = result;
    return result;
}

extern "C" void __cp_push_exception(void *value, void *type, Destroy destroy) {
    EhInfo *info = (EhInfo *)__eh_alloc(sizeof(EhInfo));
    info->type = (TypeInfo *)type;
    info->destroy = destroy;
    info->value = value;
    info->original = value;
    info->handlers = 0;
    info->caught = 0;
    info->match = __cplus_type_matcher;
    info->language = 4;
    info->version = 1;
    EhInfo **head = __get_eh_info();
    info->next = *head;
    *head = info;
}

extern "C" void __cp_pop_exception(EhInfo *info) {
    EhInfo **head = __get_eh_info();
    if (--info->handlers) return;
    if (info == *head && !info->caught) return;
    for (; *head && *head != info; head = &(*head)->next) {}
    if (!*head) terminate();
    *head = info->next;
    if (info->destroy) info->destroy(info->value, 2);
    if (!func_0031E6C0(info->type)) __eh_free(info->original);
    __eh_free(info);
}

extern "C" void __uncatch_exception() {
    EhInfo *info = *__get_eh_info();
    if (!info) terminate();
    info->caught = 0;
}

extern "C" TypeInfo *func_0031BDA0();

extern "C" void __check_eh_spec(int count, const void **types) {
    EhInfo *info = *__get_eh_info();
    for (int i = 0; i < count; ++i) {
        if (__throw_type_match_rtti(types[i], info->type, info->value)) {
            throw;
        }
    }
    try {
        func_0031B768();
    } catch (...) {
        /* GCC supplies this local when it enters a catch handler. */
        EhInfo *caught = __exception_info;
        if (info != caught) {
            info = caught;
            for (int i = 0; i < count; ++i) {
                if (__throw_type_match_rtti(types[i], info->type, info->value)) throw;
            }
        }
        TypeInfo *bad = func_0031BDA0();
        for (int i = 0; i < count; ++i) {
            if (__throw_type_match_rtti(types[i], bad, info->value)) throw bad_exception();
        }
        terminate();
    }
}

extern "C" void func_0031BBF8() {
    throw bad_cast();
}

extern "C" void func_0031BC78() {
    throw bad_typeid();
}

extern "C" bool func_0031BCF8() {
    EhInfo *info = *__get_eh_info();
    return info && !info->caught;
}

extern "C" {
    void func_0031DA88(void *);
    TypeInfo *func_0031BE38();
    extern TypeInfo D_3FC8E8;
    DerivedTypeInfo D_665978 __attribute__((section(".bss"), aligned(8)));
}

extern "C" const char *func_0031BD30(Exception *self) {
    return ((const TypeFn *)self->vtable)[1]()->name;
}

extern "C" void _$_13bad_exception(Exception *self, int flags) {
    self->vtable = _vt$9exception;
    if (flags & 1) func_0031DA88(self);
}

extern "C" Exception *func_0031BD88(Exception *self) {
    self->vtable = _vt$13bad_exception;
    return self;
}

extern "C" TypeInfo *func_0031BDA0() {
    if (!D_665978.name) {
        func_0031BE38();
        __rtti_si(&D_665978, "13bad_exception", &D_3FC8E8);
    }
    return &D_665978;
}

extern "C" void func_0031BDF0(Exception *self, int flags) {
    self->vtable = _vt$9exception;
    if (flags & 1) func_0031DA88(self);
}

extern "C" Exception *func_0031BE20(Exception *self) {
    self->vtable = _vt$9exception;
    return self;
}

extern "C" TypeInfo *func_0031BE38() {
    if (!D_3FC8E8.name) {
        __rtti_user(&D_3FC8E8, "9exception");
    }
    return &D_3FC8E8;
}
