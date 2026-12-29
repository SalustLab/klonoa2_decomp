#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "abe/ab_tex.h"

extern "C" {
#include "okanoyo/okmain.h"

void func_002E6860(CTkEffect *effect, s32 id);

// CMirror vtable at 0x003F24A0, Init slot at +0xC.
void func_002EDFF0(CMirror *effect, s32 id) {
    func_002E6860(effect, id);
    effect->frame = 0;
    ee_copy_qword_t6(&effect->pos[0], SmokeVector(EffectParamObj.mirrorPos[0]).vec);
    ee_copy_qword_t6(&effect->pos[1], SmokeVector(EffectParamObj.mirrorPos[3]).vec);
    ee_copy_qword_t6(&effect->pos[2], SmokeVector(EffectParamObj.mirrorPos[1]).vec);
    ee_copy_qword_t6(&effect->pos[3], SmokeVector(EffectParamObj.mirrorPos[2]).vec);
    effect->pos[3].w = effect->pos[2].w = effect->pos[1].w = effect->pos[0].w = 1.0f;

    TEXINFO *info = &texinfo[CTexManager::m_instance.Index(512)];
    effect->width = texdeb[CTexManager::m_instance.Index(512)].pw;
    effect->height = texdeb[CTexManager::m_instance.Index(512)].ph;
    effect->u = info->px;
    effect->v = info->py;
    struct TEX0 {
        unsigned long : 34;
        unsigned long tcc : 1;
        unsigned long tfx : 2;
    };
    TEX0 *tex = (TEX0 *)&effect->tex;
    *tex = *(TEX0 *)&info->tex0;
    tex->tcc = 1;
    tex->tfx = 0;
    effect->active = 1;
}

s32 func_002EE138(CMirror *effect, s32 tick) {
    if (!tick) {
        return 1;
    }
    if (!effect->active) {
        return 0;
    }
    effect->frame += tick * 3;
    if (effect->frame > effect->width - 42) {
        effect->active = 0;
        effect->frame = 0;
    }
    return 1;
}


GifAD *func_002EEB08(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EEBA0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EEC38(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EECD0(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002EED68(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002EEE00(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002EEE98(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EEF30(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

GifAD *func_002EEFF0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x4;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

void func_002EF130(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
