#include "tk_rtti.h"
#include "tk_effect_pool.h"
#include "tk_gif.h"
#include "tk_tkeffect.h"
#include "gbl.h"

extern s32 D_3FC110;
extern u32 *D_3FC120;

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id) {
    u32 *data = D_3FC120 + id * 40;
    effect->type = id;
    effect->age = 0;
    effect->timing = (EffectTiming *)data;
    effect->params = (EffectParams *)(data + 24);
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 32.0f);
    effect->rng.srand(777);
}

static inline u32 EffectDrawPage() {
    return ((GameGbl.fr - 1) & 1) ? GameGbl.db.draw12.frame2.FBP : GameGbl.db.draw02.frame2.FBP;
}

u32 func_002E68B8(CTkEffect *effect) {
    unsigned long block = EffectDrawPage() << 5;
    return block;
}

u32 func_002E68F8(CTkEffect *effect) {
    unsigned long page = EffectDrawPage();
    return page;
}

GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);

struct EffectScissor {
    u16 x0, x1, y0, y1;

    void Set() {
        x0 = 0;
        x1 = 639;
        y0 = 0;
        y1 = 223;
    }
};

void func_002E6938(CTkEffect *effect) {
    GifPacket *packet = &effect->packet;
    EffectFrame *frame = (EffectFrame *)func_002E6B28(packet);
    frame->Set(func_002E68F8(effect));
    ((EffectScissor *)func_002E6BC0(packet))->Set();
    func_002E6420(packet)->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, 2);
    func_002E6CF0(packet)->data = 0;
}

struct EffectXYZ {
    u16 x, y;
    u32 z;

    void Set(u16 x, u16 y, u32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
    }
};

struct EffectUV {
    u16 u, v;
    u32 pad;
};

struct EffectSprite {
    u8 r, g, b, a;
    f32 q;
    EffectUV uv0;
    EffectXYZ xyz0;
    EffectUV uv1;
    EffectXYZ xyz1;
};

static inline u64 EffectTex0(u32 base, u32 width, u32 psm, u32 tw, u32 th, u32 tcc, u32 tfx,
                             u32 cbp, u32 cpsm, u32 csm, u32 csa, u32 cld) {
    return SCE_GS_SET_TEX0(base, width, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld);
}

void func_002E69D0(CTkEffect *effect) {
    GifPacket *packet = &effect->packet;
    ((EffectFrame *)func_002E6B28(packet))->Set(0xB4);
    ((EffectScissor *)func_002E6BC0(packet))->Set();
    func_002E3888(packet);
    GifAD *tex = func_002E6550(packet);
    tex->data = EffectTex0(func_002E68B8(effect), 10, 0, 10, 10, 1, 0, 0, 0, 0, 0, 0);
    func_002E65E8(packet)->data = 0;
    func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);

    EffectSprite *v = (EffectSprite *)func_002E3CB0(packet, 0, 1);
    v->xyz0.Set(0x6C00, 0x7900, 0);
    v->xyz1.Set(0x9400, 0x8700, 0);
    v->uv0.u = 8;
    v->uv0.v = 8;
    v->uv1.u = 0x2808;
    v->uv1.v = 0xE08;
    v->r = 128;
    v->g = 128;
    v->b = 128;
    v->a = 128;
    v->q = 0.0f;
    func_002E6938(effect);
}

GifAD *func_002E6B28(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002E6BC0(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002E6C58(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002E6CF0(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002E6D88(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002E6E20(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002E6EB8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002E6F50(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002E6FE8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

void func_002E70A8(CEffect *effect, s32 mode) {
}

void func_002E70B0(CEffect *effect) {
}

s32 func_002E70B8(CEffect *effect, s32 tick) {
    s32 age = effect->age + tick;
    effect->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    return 1;
}

s32 func_002E70E0(CEffect *effect) {
    return effect->age;
}

s32 func_002E70E8(CEffect *effect) {
    return effect->type;
}

u32 func_002E70F0(CEffect *effect) {
    return ((u32)effect->subId << 16) | effect->id;
}

u16 func_002E7108(CEffect *effect) {
    return effect->subId;
}

void func_002E7110(CEffect *effect, u16 subId) {
    effect->subId = subId;
}

u16 func_002E7118(CEffect *effect) {
    return effect->id;
}

void func_002E7120(CEffect *effect, u16 id) {
    effect->id = id;
}

void func_002E7128(void *ptr) {
    D_3C0620.Free(ptr);
}

void *func_002E73C0(u32 bytes) {
    if (D_3C0620.reserved) {
        void *ptr = D_3C0620.reserved;
        D_3C0620.reserved = NULL;
        return ptr;
    }
    bytes = (bytes + 2047) / 2048;
    return D_3C0620.Alloc(bytes);
}

TypeInfo *func_002E74F8() {
    if (!D_3FC8D0.name) {
        __rtti_user(&D_3FC8D0, "9CTkEffect");
    }
    return &D_3FC8D0;
}

}
