extern "C" {
#include <libvu0.h>
}

#include "tk_partman.h"
#include "tk_gif.h"
#include <libdma.h>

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

void func_002F2AF8(CPartMan *man) {
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active) {
            man->GetPart(i)->active = 0;
        }
    }
}

s32 func_002F2B88(CPartMan *man) {
    s32 count = 0;
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active) {
            count++;
        }
    }
    return count;
}

s32 func_002F2C10(CPartMan *man) {
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (!man->GetPart(i)->active) {
            return i;
        }
    }
    return -1;
}

s32 func_002F2E50(CPart *part, s32 tick) {
    part->age += tick;
    if (part->life && part->age >= part->life) {
        part->active = 0;
        return 0;
    }
    return 1;
}

void func_002F2E88(CPart *part) {
    part->active = 0;
}

void func_002F2F20(CPart *part, u16 age) {
    part->age = age;
}

u16 func_002F2F28(CPart *part) {
    return part->age;
}

s32 func_002F2F30(CPart *part) {
    return part->active != 0;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002F2FA0(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

void func_002F2FA8(sceVu0FMATRIX matrix) {
    sceVu0UnitMatrix(matrix);
}

void func_002F2FE0(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    vec[0] = x;
    vec[1] = y;
    vec[2] = z;
    vec[3] = w;
}

void func_002F2FF8(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
