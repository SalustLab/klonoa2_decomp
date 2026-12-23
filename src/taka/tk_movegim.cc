#include "tk_effect.h"
#include "tk_gif.h"

// The vtable at 0x003F24E8 refers to the CMoveGim and CTkEffect RTTI.
class CTkEffect {
public:
    virtual void Init(s32 id);
    virtual void func_002E70B8();
    virtual void Draw();
    virtual void func_002E70A8();
    virtual void Setup();

    u8 unk[0x7FC];
};

struct CMoveGim : CTkEffect {
    sceVu0FVECTOR pos[32][2];
    s32 u[32][2];
    s32 v[32][2];
    s32 alpha[32][2];
    u8 unkF00[8];
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    s32 unkF18;
    s32 unkF1C;
};

extern "C" {

void func_002E6860(CTkEffect *obj, s32 id);
void func_002EF168(CMoveGim *obj);

void func_002EF330(CMoveGim *obj, s32 id) {
    func_002E6860(obj, id);
    obj->Setup();
    obj->unkF1C = 0;
    obj->unkF18 = 0;
    func_002EF168(obj);
}

GifAD *func_002EF698(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002EF730(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EF7C8(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002EF860(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002EF8F8(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002EF990(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002EFA28(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002EFAC0(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002EFB58(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002EFBF0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EFC88(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EFD20(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EFDB8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

}
