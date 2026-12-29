#include "tk_rtti.h"
#include "tk_line.h"
#include "tk_gif.h"
#include "sdk/ee_qword.h"
#include <libdma.h>

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id);

void func_002ECE88(CLineMan *man, s32 id) {
    func_002E6860(man, id);
    man->batchSize = 16;
    for (s32 i = 0; i < man->GetCount(); i++) {
        man->GetLine(i)->active = 0;
    }
}

s32 func_002ECF00(CLineMan *man, s32 tick) {
    s32 active = 0;
    if (!tick) {
        return 1;
    }
    s32 age = man->age + tick;
    man->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetLine(i)->active && man->GetLine(i)->Execute(tick)) {
            active = 1;
        }
    }
    return active;
}

GifAD *func_002ED450(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002ED4E8(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002ED580(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x9;
    return packet->Begin<32, 0x4400000000008000UL, 0x5151>(vertices);
}

GifAD *func_002ED638(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002ED6D0(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002ED768(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002ED800(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002ED898(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002ED930(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

void func_002ED9C8(CLineMan *man) {
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetLine(i)->active) {
            man->GetLine(i)->active = 0;
        }
    }
}

s32 func_002EDA58(CLineMan *man) {
    s32 count = 0;
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetLine(i)->active) {
            count++;
        }
    }
    return count;
}

s32 func_002EDAE0(CLineMan *man) {
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (!man->GetLine(i)->active) {
            return i;
        }
    }
    return -1;
}

CLine *func_002EDB60(CLineMan *man, sceVu0FVECTOR start, sceVu0FVECTOR end, s32 mode) {
    s32 index = func_002EDAE0(man);
    if (index != -1) {
        CLine *line = man->GetLine(index);
        ee_copy_qword_t6(line->start, start);
        ee_copy_qword_t6(line->end, end);
        line->age = 0;
        line->active = 1;
        line->unk03 = mode;
        line->end[3] = 1.0f;
        line->start[3] = 1.0f;
        return man->GetLine(index);
    }
    return NULL;
}

}

extern "C" {

extern DerivedTypeInfo D_6657F8;

TypeInfo *func_002EDC80() {
    if (!D_6657F8.name) {
        func_002E74F8();
        __rtti_si(&D_6657F8, "8CLineMan", &D_3FC8D0);
    }
    return &D_6657F8;
}

s32 func_002EDCD0(CLine *line, s32 tick) {
    line->age += tick;
    if (line->life && line->age >= line->life) {
        line->active = 0;
        return 0;
    }
    return 1;
}

void func_002EDD08(CLine *line) {
    line->active = 0;
}

void func_002EDD10(CLine *line, sceVu0FVECTOR start, sceVu0FVECTOR end, s32 mode) {
    ee_copy_qword_t6(line->start, start);
    ee_copy_qword_t6(line->end, end);
    line->end[3] = 1.0f;
    line->unk03 = mode;
    line->active = 1;
    line->start[3] = 1.0f;
    line->age = 0;
}

void func_002EDD50(CLine *line, u16 age) {
    line->age = age;
}

u16 func_002EDD58(CLine *line) {
    return line->age;
}

s32 func_002EDD60(CLine *line) {
    return line->active != 0;
}

// CLine::Draw calls these adjacent copies at 0x002ECAF4 and 0x002ECB00.
TypeInfo *func_002EDD98() {
    if (!D_3FC8D8.name) {
        __rtti_user(&D_3FC8D8, "5CLine");
    }
    return &D_3FC8D8;
}

void func_002EDDD8(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    ee_copy_matrix_gpr(dst, src);
}

void thunk_FUN_002eddd8(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    func_002EDDD8(dst, src);
}

// The same packet submission follows the matrix helpers in tk_partman.
void func_002EDE08(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
