#include "tk_rtti.h"
#pragma implementation "tk_startplate.h"
#include "tk_startplate.h"
#include "tk_wave_packet.h"
#include "taka_spr.h"
#include "gbl.h"
#include <libdma.h>

struct QuadColor {
    u8 r, g, b, a;
    f32 q;

    void Set(s32 red, s32 green, s32 blue, s32 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
        q = 0.0f;
    }
};

struct SpritePos {
    u16 x, y;
    u32 z;

    void Set(u16 px, u16 py) {
        x = px;
        y = py;
        z = 0;
    }
};

struct PlateUV {
    u16 u, v;
    u32 pad;

    void Set(u16 x, u16 y) {
        u = x;
        v = y;
    }
};

struct PlateSprite {
    QuadColor color;
    PlateUV uv0;
    SpritePos pos0;
    PlateUV uv1;
    SpritePos pos1;
};

extern "C" {

void func_002F7270(CStartPlate *plate, s32 index) {
    if (index == 2) {
        plate->plateTex = 0;
        plate->plateU = 0;
        plate->plateV = 0;
        plate->plateWidth = 0;
        plate->plateHeight = 0;
    } else if (!index) {
        plate->plateTex = SCE_GS_SET_TEX0(0x2640, 6, 0x14, 9, 9, 1, 0, 0x27C4, 0, 0, 0, 1);
        plate->plateU = 0;
        plate->plateV = 344;
        plate->plateWidth = 384;
        plate->plateHeight = 56;
    } else if (index == 1) {
        plate->plateTex = SCE_GS_SET_TEX0(0x2640, 6, 0x14, 9, 9, 1, 0, 0x27C5, 0, 0, 0, 1);
        plate->plateU = 0;
        plate->plateV = 400;
        plate->plateWidth = 384;
        plate->plateHeight = 56;
    } else if (index == 3) {
        plate->plateTex = SCE_GS_SET_TEX0(0x2640, 6, 0x14, 9, 7, 1, 0, 0x26A1, 0, 0, 0, 1);
        plate->plateU = 0;
        plate->plateV = 70;
        plate->plateWidth = 384;
        plate->plateHeight = 56;
    } else if (index == 4) {
        plate->plateTex = SCE_GS_SET_TEX0(0x2640, 6, 0x14, 9, 9, 1, 0, 0x27C8, 0, 0, 0, 1);
        plate->plateU = 0;
        plate->plateV = 456;
        plate->plateWidth = 384;
        plate->plateHeight = 56;
    } else if (index == 5) {
        plate->plateTex = SCE_GS_SET_TEX0(0x3E00, 6, 0x14, 9, 6, 1, 0, 0x3E60, 0, 0, 0, 1);
        plate->plateU = 0;
        plate->plateV = 0;
        plate->plateWidth = 384;
        plate->plateHeight = 56;
    }
}

GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices);
u32 func_002E68F8(CTkEffect *effect);

void func_002F7390(CStartPlate *plate, GifPacket *packet, s32 opacity) {
    u8 alpha = opacity;
    for (s32 i = 0; i < 2; i++) {
        if (!i) {
            if (plate->type == 28) {
                func_002F7270(plate, 5);
            } else {
                func_002F7270(plate, 2);
            }
        } else if (i == 1) {
            if (plate->type == 26) {
                func_002F7270(plate, 0);
            } else if (plate->type == 27) {
                func_002F7270(plate, 1);
            } else if (plate->type == 36) {
                func_002F7270(plate, 3);
            } else if (plate->type == 37) {
                func_002F7270(plate, 4);
            } else {
                return;
            }
        }
        func_002E3888(packet);
        func_002E6550(packet)->data = plate->plateTex;
        PlateSprite *sprite = (PlateSprite *)func_002E3CB0(packet, 0x40, 1);
        s32 *timing = (s32 *)plate->timing;
        sprite->pos0.Set((timing[i * 2 + 5] << 4) + 0x6C00, (timing[i * 2 + 6] << 3) + 0x7900);
        sprite->pos1.Set(((timing[i * 2 + 5] + plate->plateWidth) << 4) + 0x6C00,
                         ((timing[i * 2 + 6] + plate->plateHeight) << 3) + 0x7900);
        sprite->uv0.Set((plate->plateU << 4) + 8, (plate->plateV << 4) + 8);
        sprite->uv1.Set(((plate->plateU + plate->plateWidth) << 4) + 8,
                        ((plate->plateV + plate->plateHeight) << 4) + 8);
        sprite->color.Set(128, 128, 128, alpha);
    }
}

void func_002F7590(CStartPlate *plate, GifPacket *packet) {
    ((EffectFrame *)func_002E6B28(packet))->Set(180);
    QuadColor *color = (QuadColor *)func_002EBC20(packet, 0, 1);
    SpritePos *pos = (SpritePos *)(color + 1);
    pos[0].Set(0x6C00, 0x7900);
    pos[1].Set(0x9400, 0x8700);
    color->Set(0, 0, 0, 0);
    func_002F7390(plate, packet, 128);
    EffectFrame *frame = (EffectFrame *)func_002E6B28(packet);
    frame->Set(func_002E68F8(plate));
}

s32 func_002F7670(CStartPlate *plate, s32 tick) {
    plate->CWave::Execute(tick);
    plate->duration += tick;
    if (plate->state == 0) {
        if (plate->timing->life < plate->age) {
            plate->duration = 0;
            plate->state = 1;
            plate->opacity = 0;
        } else {
            s32 remaining = plate->timing->life - plate->age;
            plate->opacity = remaining < 20 ? remaining * 128 / 20 : 128;
        }
    } else if (plate->state == 1) {
        if (plate->duration >= plate->timing->unk18[3] && plate->timing->unk18[3]) {
            plate->duration = 0;
            plate->opacity = 0;
            plate->state = 2;
            plate->AddWave(plate->origin[0], plate->origin[1], plate->params->radius);
        }
    } else if (plate->duration > plate->timing->unk18[4]) {
        s32 alpha = 128 - (plate->duration - plate->timing->unk18[4]) * 4;
        plate->opacity = alpha < 0 ? 0 : alpha;
        if (!plate->opacity)
            return 0;
    } else {
        s32 alpha = plate->duration * 4;
        plate->opacity = alpha > 128 ? 128 : alpha;
    }
    return 1;
}

GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
GifAD *func_002F8020(GifPacket *packet);
GifAD *func_002ED800(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
GifAD *func_002ED768(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
void func_002E6938(CTkEffect *effect);

struct PlateScissor {
    u16 x0, x1, y0, y1;

    void Set(u16 left, u16 right, u16 top, u16 bottom) {
        x0 = left;
        x1 = right;
        y0 = top;
        y1 = bottom;
    }
};

void func_002F77B8(CStartPlate *plate) {
    if (GameGbl.pause_flag == 1) {
        return;
    }
    sceGsSyncPath(0, 0);
    sceDmaSync(sceDmaGetChan(SCE_DMA_fromSPR), 0, 0);
    ((WavePacket *)&plate->packet)->Begin();
    func_002E6420(&plate->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    func_002E65E8(&plate->packet)->data = 0;
    func_002F8020(&plate->packet)->data = 1;
    func_002ED800(&plate->packet)->data = SCE_GS_SET_TEXA(0, 0, 255);
    func_002E6CF0(&plate->packet)->data = 0;
    ((PlateScissor *)func_002E6BC0(&plate->packet))->Set(0, 639, 0, 223);
    func_002ED768(&plate->packet)->data = 0;
    ((SpriteAlpha *)func_002E64B8(&plate->packet))->Set(0, 1, 0, 1, 128);

    if (plate->state != 1) {
        func_002F7590(plate, &plate->packet);
    }
    if (plate->opacity != 128 && (plate->state != 2 || plate->duration < 32)) {
        s32 alpha = (128 - plate->opacity) * 2;
        func_002F7390(plate, &plate->packet, alpha > 128 ? 128 : alpha);
    }
    ((WavePacket *)&plate->packet)->End(0x8000);
    func_002E4488(&plate->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);

    if (plate->state != 1) {
        plate->CWave::Draw();
    } else {
        ((WavePacket *)&plate->packet)->Begin();
        func_002E6938(plate);
        ((WavePacket *)&plate->packet)->End(0x8000);
        func_002E4488(&plate->packet, sceDmaGetChan(SCE_DMA_GIF));
        sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    }
}

void func_002F7A78(CStartPlate *plate, s32 i, s32 j, f32 phase) {
    if (phase <= 0.0f) {
        phase = 0.0f;
    }
    if (plate->state != 2) {
        s32 alpha = phase * 128.0f / (plate->params->radius * 0.25f);
        plate->alpha[i][j] = alpha < plate->opacity ? alpha : plate->opacity;
    } else {
        plate->alpha[i][j] = plate->opacity;
    }
}

GifAD *func_002F7B10(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002F7BA8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002F7C40(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F7CD8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002F7D98(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F7E30(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

GifAD *func_002F7EF0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F7F88(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F8020(GifPacket *packet) {
    return packet->Add(0x46);
}

GifAD *func_002F80B8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F8150(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F81E8(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002F8280(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F8318(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

extern DerivedTypeInfo D_665928;
TypeInfo *func_002FC338();
extern DerivedTypeInfo D_6658E8;

TypeInfo *func_002F83F8() {
    if (!D_6658E8.name) {
        func_002FC338();
        __rtti_si(&D_6658E8, "11CStartPlate", &D_665928);
    }
    return &D_6658E8;
}

void func_002F8448(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
