#include "tk_partman.h"
#include "tk_gif.h"

extern "C" void func_002E6860(CTkEffect *effect, s32 id);

extern "C" void func_002F1BD0(CPartMan *man, s32 id) {
    func_002E6860(man, id);
    man->unk800 = 8;
    for (s32 i = 0; i < man->GetCount(); i++) {
        man->GetPart(i)->active = 0;
    }
}

extern "C" {

s32 func_002F1C48(CPartMan *man, s32 tick) {
    s32 active = 0;
    if (!tick) {
        return 1;
    }
    s32 age = man->age + tick;
    man->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active && man->GetPart(i)->Execute(tick)) {
            active = 1;
        }
    }
    return active;
}


GifAD *func_002F2258(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002F22F0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002F2388(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002F2420(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F24B8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002F2578(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F2610(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F26A8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

GifAD *func_002F2768(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F2800(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002F2898(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F2930(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F29C8(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F2A60(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

s32 func_002F2E50(CPart *part, s32 tick) {
    part->age += tick;
    if (part->life && part->age >= part->life) {
        part->active = 0;
        return 0;
    }
    return 1;
}

}
