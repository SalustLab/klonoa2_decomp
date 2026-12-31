#include "tk_rtti.h"
extern "C" {
#include <libvu0.h>
}

#include "tk_tkeffect.h"
#include "gbl.h"
#include "sdk/ee_vu0_geometry.h"
#include "sdk/ee_qword.h"
#include "tk_gif.h"
#include <libdma.h>

#include "taka_spr.h"
#include "abe/ab_tex.h"

// The implementation emits the two constructors in retail order. Derived
// effects use the matching inline definitions in tk_partman.h.
struct CPart {
    u16 age;
    s8 active;
    u8 unk03[3];
    u16 life;
    u8 unk08[0x10];
    f32 z;
    u8 unk1C[7];
    u8 alpha;
    u8 unk24[0xC];
    f32 unk30;

    CPart();

    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CPartMan : CTkEffect {
    s32 unk800;
    s32 unk804;

    CPartMan();

    virtual void Init(s32 id);
    virtual CPart *GetPart(s32 index) = 0;
    virtual s32 GetCount() = 0;
};

extern s32 D_3FC110;

extern "C" {
#include "okanoyo/okmain.h"

GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);
}

struct ParticlePoint {
    s32 x, y, z, w;

    ParticlePoint() {}

    SpriteXYZ XYZ() const {
        SpriteXYZ xyz;
        xyz.Set(x, y, z);
        return xyz;
    }
};

struct ParticleVector {
    f32 x, y, z, w;
} __attribute__((aligned(16)));

// The dispatcher at 0x002F1880 selects a draw routine using the particle mode at +4.
struct ParticleDraw {
    u16 age;
    s8 active;
    u8 phase;
    u8 mode;
    u8 flags;
    u8 unk06[0xA];
    ParticleVector pos;
    SpriteColor colors[2];
    f32 size;
};

extern "C" void func_002EFF00(ParticleDraw *part, GifPacket *packet, const ParticlePoint &p0, const ParticlePoint &p1) {
    s32 width, height;
    TEXINFO *info;
    if (part->colors[0].a) {
        s32 id = CTexManager::m_instance.Index(16);
        info = &texinfo[id];
        width = texdeb[id].pw;
        height = texdeb[id].ph;
        u64 tex0 = info->tex0 & ~(3UL << 35);
        func_002E3888(packet);
        func_002E6550(packet)->data = tex0;
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 0, 1, 0);
        SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 1);
        sprite->vertices[0].xyz = p0.XYZ();
        sprite->vertices[1].xyz = p1.XYZ();
        sprite->vertices[0].uv.Set((info->px << 4) + 8, (info->py << 4) + 8);
        sprite->vertices[1].uv.Set(((info->px + width - 1) << 4) + 8, ((info->py + height - 1) << 4) + 8);
        sprite->color = part->colors[0];
        if (p0.w < D_3FC110 + 32.0f) {
            sprite->color.a = (s32)(part->colors[0].a * ((p0.w - (f32)D_3FC110) / 32.0f));
        }
    }
    if (part->colors[1].a) {
        s32 id = CTexManager::m_instance.Index(20);
        info = &texinfo[id];
        width = texdeb[id].pw;
        height = texdeb[id].ph;
        u64 tex0 = (info->tex0 & ~(3UL << 35)) | (1UL << 34);
        func_002E3888(packet);
        func_002E6550(packet)->data = tex0;
        ((SpriteAlpha *)func_002E64B8(packet))->Set(1, 2, 0, 1, 0);
        SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 1);
        sprite->vertices[0].xyz = p0.XYZ();
        sprite->vertices[1].xyz = p1.XYZ();
        sprite->vertices[0].uv.Set((info->px << 4) + 8, (info->py << 4) + 8);
        sprite->vertices[1].uv.Set(((info->px + width - 1) << 4) + 8, ((info->py + height - 1) << 4) + 8);
        sprite->color = part->colors[1];
        if (p0.w < D_3FC110 + 32.0f) {
            sprite->color.a = (s32)(part->colors[1].a * ((p0.w - (f32)D_3FC110) / 32.0f));
        }
    }
}

extern "C" {
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices);
}

struct ParticleQuad {
    SpriteColor color;
    SpriteXYZ vertices[2];
};

static inline s32 ParticleAlpha(f32 alpha) {
    if (alpha < 0.0f) return 0;
    return (s32)alpha;
}

extern "C" void func_002F0478(ParticleDraw *part, GifPacket *packet, const ParticlePoint &p0, const ParticlePoint &p1, s32 mode) {
    s32 width, height;
    TEXINFO *info;
    {
        s32 id = CTexManager::m_instance.Index(21);
        info = &texinfo[id];
        width = texdeb[id].pw;
        height = texdeb[id].ph;
        u64 tex0 = (info->tex0 | (1UL << 34)) & ~(3UL << 35);
        func_002E3888(packet);
        func_002E6550(packet)->data = tex0;
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 0, 1, 128);
        func_002E6CF0(packet)->data = 0;
        SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 1);
        sprite->color.Set(0, 0, 0, part->colors[0].a);
        sprite->vertices[0].xyz = p0.XYZ();
        sprite->vertices[1].xyz = p1.XYZ();
        sprite->vertices[0].uv.Set((info->px << 4) + 8, (info->py << 4) + 8);
        sprite->vertices[1].uv.Set(((info->px + width - 1) << 4) + 8, ((info->py + height - 1) << 4) + 8);
        s32 w;
        if (p0.w < p1.w) w = p0.w;
        else w = p1.w;
        if (D_3FC110 && w < D_3FC110 + 32.0f) {
            f32 alpha = part->colors[0].a * ((w - (f32)D_3FC110) / 32.0f);
            sprite->color.a = ParticleAlpha(alpha);
        }
    }
    s32 id = CTexManager::m_instance.Index(19);
    info = &texinfo[id];
    width = texdeb[id].pw;
    height = texdeb[id].ph;
    u64 tex0 = info->tex0;
    tex0 &= ~(3UL << 35);
    tex0 |= 1UL << 34;
    if (!part->flags) {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, 1);
    } else {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, 2);
    }
    func_002E6CF0(packet)->data = (0xF | ((u16)(width - 1) << 4)) | ((u64)(u16)info->px << 14) |
        ((u64)(u16)(height - 1) << 24) | ((u64)(u16)info->py << 34);
    func_002E3888(packet);
    func_002E6550(packet)->data = tex0;
    if (mode == 1) {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 1, 1, 1, 0);
    } else {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 1, 1, 0);
    }
    SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 2);
    sprite->vertices[0].xyz = p0.XYZ();
    sprite->vertices[1].xyz = p1.XYZ();
    s32 u = ((part->age + part->phase) * 2) & ((width << 4) - 1);
    sprite->vertices[0].uv.Set(8 + u, 8);
    sprite->vertices[1].uv.Set(((width - 1) << 4) + 8 + u, ((height - 1) << 4) + 8);
    sprite->color = part->colors[0];
    sprite++;
    sprite->vertices[0].xyz = p0.XYZ();
    sprite->vertices[1].xyz = p1.XYZ();
    s32 v = ((part->age + part->phase) * 3) & ((height << 4) - 1);
    sprite->vertices[0].uv.Set(8, 8 + v);
    sprite->vertices[1].uv.Set(((width - 1) << 4) + 8, ((height - 1) << 4) + 8 + v);
    sprite->color = part->colors[0];
    if (!part->flags) {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    } else {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 2);
    }
}

extern "C" void func_002F0C18(ParticleDraw *part, GifPacket *packet, const ParticlePoint &p0, const ParticlePoint &p1) {
    s32 id = CTexManager::m_instance.Index(21);
    TEXINFO *info = &texinfo[id];
    s32 width = texdeb[id].pw;
    s32 height = texdeb[id].ph;
    u64 tex0 = (info->tex0 | (1UL << 34)) & ~(3UL << 35);
    func_002E3888(packet);
    func_002E6550(packet)->data = tex0;
    ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 0, 1, 128);
    func_002E6CF0(packet)->data = 0;
    SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 1);
    sprite->color.Set(0, 0, 0, part->colors[0].a);
    sprite->vertices[0].xyz = p0.XYZ();
    sprite->vertices[1].xyz = p1.XYZ();
    sprite->vertices[0].uv.Set((info->px << 4) + 8, (info->py << 4) + 8);
    sprite->vertices[1].uv.Set(((info->px + width - 1) << 4) + 8, ((info->py + height - 1) << 4) + 8);
    s32 w;
    if (p0.w < p1.w) w = p0.w;
    else w = p1.w;
    if (D_3FC110 && w < D_3FC110 + 32.0f) {
        f32 alpha = part->colors[0].a * ((w - (f32)D_3FC110) / 32.0f);
        sprite->color.a = ParticleAlpha(alpha);
    }
    ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 1, 1, 1, 0);
    ParticleQuad *quad = (ParticleQuad *)func_002EBC20(packet, 0x40, 1);
    quad->color = part->colors[0];
    quad->vertices[0] = p0.XYZ();
    quad->vertices[1] = p1.XYZ();
    if (!part->flags) {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    } else {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 2);
    }
}

extern "C" void func_002F10E0(ParticleDraw *part, GifPacket *packet, const ParticlePoint &p0, const ParticlePoint &p1) {
    s32 width, height;
    TEXINFO *info;
    {
        s32 id = CTexManager::m_instance.Index(21);
        info = &texinfo[id];
        width = texdeb[id].pw;
        height = texdeb[id].ph;
        u64 tex0 = (info->tex0 | (1UL << 34)) & ~(3UL << 35);
        func_002E3888(packet);
        func_002E6550(packet)->data = tex0;
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 0, 1, 128);
        func_002E6CF0(packet)->data = 0;
        SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 1);
        sprite->color.Set(0, 0, 0, part->colors[0].a);
        sprite->vertices[0].xyz = p0.XYZ();
        sprite->vertices[1].xyz = p1.XYZ();
        sprite->vertices[0].uv.Set((info->px << 4) + 8, (info->py << 4) + 8);
        sprite->vertices[1].uv.Set(((info->px + width - 1) << 4) + 8, ((info->py + height - 1) << 4) + 8);
        s32 w;
        if (p0.w < p1.w) w = p0.w;
        else w = p1.w;
        if (D_3FC110 && w < D_3FC110 + 32.0f) {
            f32 alpha = part->colors[0].a * ((w - (f32)D_3FC110) / 32.0f);
            sprite->color.a = ParticleAlpha(alpha);
        }
    }
    s32 id = CTexManager::m_instance.Index(19);
    info = &texinfo[id];
    width = texdeb[id].pw;
    height = texdeb[id].ph;
    u64 tex0 = info->tex0;
    tex0 &= ~(3UL << 35);
    tex0 |= 1UL << 34;
    if (!part->flags) {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, 1);
    } else {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, 2);
    }
    func_002E6CF0(packet)->data = (0xF | ((u16)(width - 1) << 4)) | ((u64)(u16)info->px << 14) |
        ((u64)(u16)(height - 1) << 24) | ((u64)(u16)info->py << 34);
    func_002E3888(packet);
    func_002E6550(packet)->data = tex0;
    if (part->mode == 1) {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 1, 1, 1, 0);
    } else {
        ((SpriteAlpha *)func_002E64B8(packet))->Set(0, 2, 1, 1, 0);
    }
    SpriteQuad *sprite = (SpriteQuad *)func_002E3CB0(packet, 0x40, 2);
    sprite->vertices[0].xyz = p0.XYZ();
    sprite->vertices[1].xyz = p1.XYZ();
    s32 u = ((part->age + part->phase) * 5) & ((width << 4) - 1);
    sprite->vertices[0].uv.Set(8 + u, 8);
    sprite->vertices[1].uv.Set(((width - 1) << 4) + 8 + u, ((height - 1) << 4) + 8);
    sprite->color = part->colors[0];
    sprite++;
    sprite->vertices[0].xyz = p0.XYZ();
    sprite->vertices[1].xyz = p1.XYZ();
    s32 v = ((part->age + part->phase) * 13) & ((height << 4) - 1);
    sprite->vertices[0].uv.Set(8, 8 + v);
    sprite->vertices[1].uv.Set(((width - 1) << 4) + 8, ((height - 1) << 4) + 8 + v);
    sprite->color = part->colors[0];
    if (!part->flags) {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    } else {
        func_002E6420(packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 2);
    }
}

extern "C" {
void func_002EDDD8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
void thunk_FUN_002eddd8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
void func_002F2FE0(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w);
}

struct ParticleCorner {
    sceVu0FVECTOR vec;
    ParticleCorner(f32 x, f32 y) {
        func_002F2FE0(vec, x, y, 0.0f, 1.0f);
    }
};

struct ParticleMatrix {
    sceVu0FMATRIX matrix;
    ParticleMatrix(sceVu0FMATRIX m) { func_002EDDD8(matrix, m); }
};

static inline s32 TestParticle(ParticlePoint *p) {
    s32 mask = 0;
    for (s32 i = 0; i < 2; i++) {
        if (p[i].w >= D_3FC110) mask |= 1;
        if (p[i].x >= 0x6C00) mask |= 2;
        if (p[i].x <= 0x9400) mask |= 4;
        if (p[i].y >= 0x7900) mask |= 8;
        if (p[i].y <= 0x8700) mask |= 16;
    }
    return mask == 31;
}

extern "C" void func_002F1880(ParticleDraw *part, GifPacket *packet, sceVu0FMATRIX matrix) {
    sceVu0FMATRIX projection;
    ParticlePoint corners[2];
    ParticleCorner p0(-part->size, -part->size);
    ParticleCorner p1(part->size, part->size);
    ParticleVector pos = part->pos;
    matrix[3][0] = pos.x;
    matrix[3][1] = pos.y;
    matrix[3][2] = pos.z;
    ParticleMatrix world(GameGbl.wsm);
    thunk_FUN_002eddd8(projection, world.matrix);
    ee_apply_columns(projection, matrix);
    ee_project_corner(&corners[0].x, projection, p0.vec);
    ee_project_corner(&corners[1].x, projection, p1.vec);
    if (!TestParticle(corners)) {
        return;
    }
    if (part->flags >= 2) {
        corners[0].z += (corners[0].z >> 9) * part->flags;
        corners[1].z += (corners[1].z >> 9) * part->flags;
    }
    switch (part->mode) {
        case 0:
            func_002EFF00(part, packet, corners[0], corners[1]);
            break;
        case 1:
        case 2:
            func_002F0478(part, packet, corners[0], corners[1], part->mode);
            break;
        case 3:
            func_002F0C18(part, packet, corners[0], corners[1]);
            break;
        case 4:
            func_002F10E0(part, packet, corners[0], corners[1]);
            break;
    }
}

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

struct ParticleBuffers;
void func_002F6688(ParticleBuffers *buffers);
void func_002F66D8(ParticleBuffers *buffers);
void func_002F2FA8(sceVu0FMATRIX matrix);
GifAD *func_002E65E8(GifPacket *packet);
GifAD *func_002ED6D0(GifPacket *packet);
GifAD *func_002ED768(GifPacket *packet);
GifAD *func_002ED800(GifPacket *packet);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
u32 func_002E68F8(CTkEffect *effect);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
void func_002E6938(CTkEffect *effect);

struct ParticleBuffers {
    GifAD *buffers[16];
    s32 count, current, first, last;
    void *cursor;

    ParticleBuffers() { func_002F6688(this); }

    GifAD *Next() {
        if (++current > last) current = first;
        return buffers[current];
    }
};

struct ParticlePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u64 *tagAddr;
    u64 value;
    s32 loops;

    void Begin(GifAD *buffer) {
        size = 0;
        base = buffer;
        tagAddr = 0;
        loops = 0;
        pos = 1;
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

struct ParticleScissor {
    u16 x0, x1, y0, y1;

    void Set() {
        x0 = 0;
        x1 = 639;
        y0 = 0;
        y1 = 223;
    }
};

struct ParticleBillboard {
    sceVu0FMATRIX matrix;
    void Rotate(ParticleVector ang) {
        sceVu0RotMatrixX(matrix, matrix, ang.x);
        sceVu0RotMatrixY(matrix, matrix, ang.y);
        sceVu0RotMatrixZ(matrix, matrix, ang.z);
    }
};

// The draw entry at vtable +0x14 receives the packet and billboard at 0x2F2048.
struct DrawParticle {
    u8 data[0x34];
    virtual s32 Execute(s32 tick);
    virtual void Draw(GifPacket *packet, ParticleBillboard *billboard);
};

void func_002F1D40(CPartMan *man) {
    ParticleBuffers buffers;
    ParticleVector ang;
    ParticleBillboard billboard;
    ee_copy_qword_t6(&ang, SmokeVector(GameGbl.cam.ang).vec);
    sceVu0ScaleVector(&ang.x, &ang.x, -1.0f);
    func_002F2FA8(billboard.matrix);
    billboard.Rotate(ang);
    sceGsSyncPath(0, 0);
    sceDmaSync(sceDmaGetChan(SCE_DMA_fromSPR), 0, 0);
    func_002F66D8(&buffers);

    ((ParticlePacket *)&man->packet)->Begin(buffers.Next());
    GifPacket *packet = &man->packet;
    if (!man->unk804) {
        func_002E6420(&man->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    } else {
        func_002E6420(&man->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 2);
    }
    func_002E65E8(packet)->data = SCE_GS_SET_TEX1_1(1, 0, 1, 1, 0, 0, 0);
    func_002E6CF0(packet)->data = 0;
    func_002ED6D0(packet)->data = 0;
    func_002ED768(packet)->data = 0;
    func_002ED800(packet)->data = SCE_GS_SET_TEXA(0, 0, 255);
    EffectFrame *frame = (EffectFrame *)func_002E6B28(packet);
    frame->Set(func_002E68F8(man));
    ((ParticleScissor *)func_002E6BC0(packet))->Set();
    ((ParticlePacket *)&man->packet)->End(0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));

    s32 i = 0;
    while (i < man->GetCount()) {
        ((ParticlePacket *)&man->packet)->Begin(buffers.Next());
        u32 count = 0;
        for (s32 j = i; j < man->GetCount() && count < man->unk800; j++) {
            i++;
            if (man->GetPart(j)->active) {
                ((DrawParticle *)man->GetPart(j))->Draw(packet, &billboard);
                count++;
            }
        }
        if (count) {
            ((ParticlePacket *)&man->packet)->End(0x8000);
            sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
            func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));
        } else {
            sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
            break;
        }
    }
    ((ParticlePacket *)&man->packet)->Begin(buffers.Next());
    func_002E6938(man);
    ((ParticlePacket *)&man->packet)->End(0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&man->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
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

s32 rand();

struct ParticleStart {
    void Init(CPart *part, SmokeVector pos, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, pos.vec);
        part->unk30 = size;
        part->age = 0;
        part->unk03[1] = mode;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = flags;
        *(f32 *)part->unk1C = 1.0f;
    }
};

CPart *func_002F2C90(CPartMan *man, SmokeVector pos, s32 mode, f32 size) {
    s32 i = func_002F2C10(man);
    if (i != -1) {
        CPart *part = man->GetPart(i);
        ParticleStart().Init(part, pos, man->unk804, mode, size);
        return man->GetPart(i);
    }
    return 0;
}

}

CPartMan::CPartMan() {
    unk800 = 8;
    unk804 = 0;
}

extern "C" {

extern const char D_3F25A8[]; // "8CPartMan"

TypeInfo *func_002F2E00() {
    if (!D_665838.name) {
        func_002E74F8();
        __rtti_si(&D_665838, D_3F25A8, &D_3FC8D0);
    }
    return &D_665838;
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

void func_002F2E90(CPart *part, const SmokeVector &pos, s32 flags, s32 mode, f32 size) {
    ParticleStart().Init(part, pos, flags, mode, size);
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

}

CPart::CPart() {
    active = 0;
    age = 0;
    life = 0;
}

extern "C" {

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

TypeInfo *func_002F2F60() {
    if (!D_3FC8E0.name) {
        __rtti_user(&D_3FC8E0, "5CPart");
    }
    return &D_3FC8E0;
}

void func_002F2FA0(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

void func_002F2FA8(sceVu0FMATRIX matrix) {
    sceVu0UnitMatrix(matrix);
}

void func_002F2FB0(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    ee_copy_matrix_gpr(dst, src);
}

void func_002F2FD8(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    func_002EDDD8(dst, src);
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
