#include "tk_rtti.h"
#define TK_LINE_IMPLEMENTATION
#include "tk_line.h"
#include "tk_gif.h"
#include "sdk/ee_qword.h"
#include <libdma.h>
#include "gbl.h"
#include "sdk/ee_vu0_geometry.h"
#include "taka_spr.h"

extern s32 D_3FC110;

extern "C" {

void func_002EDDD8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
void thunk_FUN_002eddd8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002ED580(GifPacket *packet, u16 prim, s32 vertices);

struct LineMatrix {
    sceVu0FMATRIX matrix;
    LineMatrix(sceVu0FMATRIX m) { func_002EDDD8(matrix, m); }
};

struct LinePoint {
    sceVu0IVECTOR v;
    LinePoint() {}
    s32 &operator[](s32 n) { return v[n]; }

    SpriteXYZ XYZ() const {
        SpriteXYZ xyz;
        xyz.Set(v[0], v[1], v[2]);
        return xyz;
    }
} __attribute__((aligned(16)));

static inline s32 ClipLine(LinePoint *p) {
    s32 mask = 0;
    for (s32 i = 0; i < 2; i++) {
        if (p[i][3] >= D_3FC110) mask |= 1;
        if (p[i][0] >= 0x6C00) mask |= 2;
        if (p[i][0] <= 0x9400) mask |= 4;
        if (p[i][1] >= 0x7900) mask |= 8;
        if (p[i][1] <= 0x8700) mask |= 16;
    }
    return mask != 31;
}

// CLine's draw slot is at 0x003F241C.
void func_002ECA88(CLine *line, GifPacket *packet) {
    LinePoint p[2];
    sceVu0FMATRIX matrix;
    {
        LineMatrix world(GameGbl.wsm);
        thunk_FUN_002eddd8(matrix, world.matrix);
    }
    ee_project_corner(p[0].v, matrix, line->start);
    ee_project_corner(p[1].v, matrix, line->end);
    if (ClipLine(p) == 1) {
        return;
    }
    if (line->unk03 == 0) {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 0, 1, 0);
    } else if (line->unk03 == 1) {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(1, 2, 0, 1, 0);
    }
    SpriteVertex *vertices = (SpriteVertex *)func_002ED580(packet, 0xC0, 1);
    vertices[0].xyz = p[0].XYZ();
    vertices[0].color = *(SpriteColor *)&line->colors[0];
    vertices[1].xyz = p[1].XYZ();
    vertices[1].color = *(SpriteColor *)&line->colors[1];
    if (p[0][3] < D_3FC110 + 32.0f) {
        vertices[0].color.a = (s32)(line->colors[0].a * ((p[0][3] - (f32)D_3FC110) / 32.0f));
    }
    if (p[1][3] < D_3FC110 + 32.0f) {
        vertices[1].color.a = (s32)(line->colors[1].a * ((p[1][3] - (f32)D_3FC110) / 32.0f));
    }
}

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

struct LineBuffers;
void func_002F6688(LineBuffers *buffers);
void func_002F66D8(LineBuffers *buffers);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002ED6D0(GifPacket *packet);
GifAD *func_002ED768(GifPacket *packet);
GifAD *func_002ED800(GifPacket *packet);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
u32 func_002E68F8(CTkEffect *effect);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
void func_002E6938(CTkEffect *effect);

struct LineBuffers {
    GifAD *buffers[16];
    s32 count, current, first, last;
    void *cursor;

    LineBuffers() { func_002F6688(this); }

    GifAD *Next() {
        if (++current > last) current = first;
        return buffers[current];
    }
};

struct LinePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u64 *tagAddr;
    u64 value;
    s32 loops;

    void Begin(GifAD *buffer) {
        size = 0;
        pos = 1;
        base = buffer;
        tagAddr = 0;
        loops = 0;
        dma = (u64 *)base;
    }

    void End(s32 flags) {
        if (tagAddr) {
            u64 n = loops;
            *tagAddr = value | (n | flags);
            tagAddr = 0;
        }
        *dma = (u32)(size | 0x70000000);
    }
};

struct LineScissor {
    u16 x0, x1, y0, y1;

    void Set() {
        x0 = 0;
        x1 = 639;
        y0 = 0;
        y1 = 223;
    }
};

void func_002ECFF8(CLineMan *man) {
    LineBuffers buffers;
    sceGsSyncPath(0, 0);
    sceDmaSync(sceDmaGetChan(SCE_DMA_fromSPR), 0, 0);
    func_002F66D8(&buffers);

    ((LinePacket *)&man->packet)->Begin(buffers.Next());
    GifPacket *packet = &man->packet;
    func_002E6420(&man->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, 2);
    func_002ED6D0(packet)->data = 0;
    func_002ED768(packet)->data = 0;
    func_002ED800(packet)->data = SCE_GS_SET_TEXA(0, 0, 255);
    EffectFrame *frame = (EffectFrame *)func_002E6B28(packet);
    frame->Set(func_002E68F8(man));
    ((LineScissor *)func_002E6BC0(packet))->Set();
    ((LinePacket *)&man->packet)->End(0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));

    s32 i = 0;
    while (i < man->GetCount()) {
        ((LinePacket *)&man->packet)->Begin(buffers.Next());
        u32 count = 0;
        for (s32 j = i; j < man->GetCount() && count < man->batchSize; j++) {
            i++;
            if (man->GetLine(j)->active) {
                man->GetLine(j)->Draw(packet);
                count++;
            }
        }
        if (count) {
            ((LinePacket *)&man->packet)->End(0x8000);
            sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
            func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));
        } else {
            sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
            break;
        }
    }
    ((LinePacket *)&man->packet)->Begin(buffers.Next());
    func_002E6938(man);
    ((LinePacket *)&man->packet)->End(0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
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

CLineMan::CLineMan() {
    batchSize = 16;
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

}

CLine::CLine() {
    active = 0;
    age = 0;
    life = 0;
    unk03 = 0;
}

extern "C" {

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
