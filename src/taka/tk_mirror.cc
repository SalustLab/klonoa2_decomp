#include "tk_rtti.h"
#include "tk_effects.h"
#include "taka_spr.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0_geometry.h"
#include "abe/ab_tex.h"

extern s32 D_3FC110;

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

void func_002EDDD8(sceVu0FMATRIX dest, sceVu0FMATRIX src);
void thunk_FUN_002eddd8(sceVu0FMATRIX dest, sceVu0FMATRIX src);
GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002EEFF0(GifPacket *packet, u16 prim, s32 vertices);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);

struct MirrorMatrix {
    sceVu0FMATRIX matrix;
    MirrorMatrix(sceVu0FMATRIX m) { func_002EDDD8(matrix, m); }
};

struct MirrorPoint {
    sceVu0IVECTOR v;
    MirrorPoint() {}
    s32 &operator[](s32 n) { return v[n]; }

    void Project(sceVu0FMATRIX matrix, BezierPoint &point) {
        ee_project_corner(v, matrix, &point.x);
    }

    SpriteXYZ GetXYZ() const {
        SpriteXYZ pos;
        pos.Set(v[0], v[1], v[2]);
        return pos;
    }
} __attribute__((aligned(16)));

struct MirrorVertex {
    SpriteColor color;
    TakaSprUV uv;
    u32 pad;
    SpriteXYZ xyz;
};

struct MirrorClip {
    s32 nearZ;
};

static inline s32 TestMirror(MirrorPoint *p, MirrorClip clip) {
    s32 mask = 0;
    for (s32 i = 0; i < 4; i++) {
        if (p[i][3] >= clip.nearZ) mask |= 1;
        if (p[i][0] >= 0x6C00) mask |= 2;
        if (p[i][0] <= 0x9400) mask |= 4;
        if (p[i][1] >= 0x7900) mask |= 8;
        if (p[i][1] <= 0x8700) mask |= 16;
    }
    return mask == 31;
}

struct MirrorPacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(MirrorPacket *packet) {
    packet->size = 0;
    packet->base = (GifAD *)0x70000000;
    packet->tagAddr = 0;
    packet->loops = 0;
    packet->pos = 1;
    packet->dma = (u64 *)packet->base;
}

static inline void EndPacket(MirrorPacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

struct MirrorProjection {
    sceVu0FMATRIX matrix;
    MirrorPoint p[4];
};

void func_002EE190(CMirror *effect) {
    MirrorProjection local;
    if (!effect->active) {
        return;
    }
    {
        MirrorMatrix world(GameGbl.wsm);
        thunk_FUN_002eddd8(local.matrix, world.matrix);
    }
    // Capture the near plane for all four projected corners.
    s32 nearZ = D_3FC110;
    s32 i;
    for (i = 0; i < 4; i++) {
        local.p[i].Project(local.matrix, effect->pos[i]);
    }
    MirrorClip clip = { nearZ };
    if (!TestMirror(local.p, clip)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (local.p[i][0] < 0 || local.p[i][1] < 0 || local.p[i][0] > 65535 || local.p[i][1] > 65535) {
            return;
        }
    }
    sceGsSyncPath(0, 0);
    BeginPacket((MirrorPacket *)&effect->packet);
    func_002E3888(&effect->packet);
    func_002E6550(&effect->packet)->data = effect->tex;
    func_002E65E8(&effect->packet)->data = 0x61;
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 2, 0, 1, 0);
    func_002E6CF0(&effect->packet)->data = SCE_GS_SET_CLAMP_1(2, 2, 0, 639, 0, 223);
    func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, 2);
    local.p[0][2] += 16;
    local.p[1][2] += 16;
    local.p[2][2] += 16;
    local.p[3][2] += 16;
    MirrorVertex *v = (MirrorVertex *)func_002E4030(&effect->packet, 0x40, 4);
    v->xyz = local.p[0].GetXYZ();
    v->uv.Set((effect->u + effect->frame) << 4, (effect->v) << 4);
    v->color.Set(effect->timing->unk00[0], effect->timing->unk00[1], effect->timing->unk00[2], effect->timing->life);
    v++;
    v->xyz = local.p[1].GetXYZ();
    v->uv.Set((effect->u + effect->frame + 41) << 4, (effect->v) << 4);
    v->color.Set(effect->timing->unk00[0], effect->timing->unk00[1], effect->timing->unk00[2], effect->timing->life);
    v++;
    v->xyz = local.p[2].GetXYZ();
    v->uv.Set((effect->u + effect->frame) << 4, (effect->v + effect->height - 1) << 4);
    v->color.Set(effect->timing->unk00[0], effect->timing->unk00[1], effect->timing->unk00[2], effect->timing->life);
    v++;
    v->xyz = local.p[3].GetXYZ();
    v->uv.Set((effect->u + effect->frame + 41) << 4, (effect->v + effect->height - 1) << 4);
    v->color.Set(effect->timing->unk00[0], effect->timing->unk00[1], effect->timing->unk00[2], effect->timing->life);
    v++;

    // The untextured pass peaks at frame 54 and fades by four steps per frame.
    s32 alpha = (128 - ((effect->frame - 54) < 0 ? 54 - effect->frame : effect->frame - 54) * 4) > 0
                  ? 128 - ((effect->frame - 54) < 0 ? 54 - effect->frame : effect->frame - 54) * 4 : 0;
    if (alpha) {
        SpriteVertex *lit = (SpriteVertex *)func_002EEFF0(&effect->packet, 0x40, 4);
        lit->xyz = local.p[0].GetXYZ();
        lit->color.Set(160, 160, 160, alpha);
        lit++;
        lit->xyz = local.p[1].GetXYZ();
        lit->color.Set(160, 160, 160, alpha);
        lit++;
        lit->xyz = local.p[2].GetXYZ();
        lit->color.Set(160, 160, 160, alpha);
        lit++;
        lit->xyz = local.p[3].GetXYZ();
        lit->color.Set(160, 160, 160, alpha);
        lit++;
    }
    EndPacket((MirrorPacket *)&effect->packet, 0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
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

extern DerivedTypeInfo D_665818;

TypeInfo *func_002EF0A8() {
    if (!D_665818.name) {
        func_002E74F8();
        __rtti_si(&D_665818, "7CMirror", &D_3FC8D0);
    }
    return &D_665818;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002EF0F8(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

void func_002EF100(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    ee_copy_matrix_gpr(dst, src);
}

void func_002EF128(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    func_002EDDD8(dst, src);
}

void func_002EF130(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
