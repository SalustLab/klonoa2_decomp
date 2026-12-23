#include "tk_gif.h"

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

struct QuadVertex {
    QuadColor color;
    SpritePos pos;
};

struct SpriteTexture {
    u8 unk[0x1C];
    u16 width, height;

    s32 Width() { return width; }
    s32 Height() { return height; }
};

struct SpriteUV {
    u16 u, v;
    u32 pad;
};

struct TexturedSprite {
    QuadColor color;
    SpriteUV uv0;
    SpritePos pos0;
    SpriteUV uv1;
    SpritePos pos1;
};

struct QuadAlpha {
    u32 a : 2;
    u32 b : 2;
    u32 c : 2;
    u32 d : 2;
    u32 fix;
};

extern "C" {

s32 func_002E44E0(SpriteTexture *texture, GifPacket *packet, s32 tbp, s32 cbp, u64 *tex0);
GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);

GifAD *func_002EBB68(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices);

void func_002EB3D8(GifPacket *packet, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2,
                   s32 r, s32 g, s32 b, s32 a) {
    QuadColor *color = (QuadColor *)func_002EBB68(packet, 0x40, 1);
    SpritePos *pos = (SpritePos *)(color + 1);
    color->Set(r, g, b, a);
    pos[0].Set((x0 + 0x6C00) << 4, (y0 + 0x7900) << 4);
    pos[1].Set((x1 + 0x6C00) << 4, (y1 + 0x7900) << 4);
    pos[2].Set((x2 + 0x6C00) << 4, (y2 + 0x7900) << 4);
}

void func_002EB4E0(GifPacket *packet, s32 x, s32 y, s32 w, s32 h, s32 r, s32 g, s32 b, s32 a) {
    QuadColor *color = (QuadColor *)func_002EBC20(packet, 0x40, 1);
    SpritePos *pos = (SpritePos *)(color + 1);
    color->Set(r, g, b, a);
    pos[0].Set((x + 0x6C00) << 4, (y + 0x7900) << 4);
    pos[1].Set((0x6C00 + x + w) << 4, (0x7900 + y + h) << 4);
}

void func_002EB5C0(GifPacket *packet, s32 x, s32 y, s32 w, s32 h, QuadColor *colors) {
    QuadVertex *v = (QuadVertex *)func_002E3F78(packet, 0x40, 4);
    v[0].color = colors[0];
    v[1].color = colors[1];
    v[2].color = colors[2];
    v[3].color = colors[3];
    v[0].pos.Set((x + 0x6C00) << 4, (y + 0x7900) << 4);
    v[1].pos.Set((0x6C00 + x + w) << 4, (y + 0x7900) << 4);
    v[2].pos.Set((x + 0x6C00) << 4, (0x7900 + y + h) << 4);
    v[3].pos.Set((0x6C00 + x + w) << 4, (0x7900 + y + h) << 4);
}

void func_002EB6D8(GifPacket *packet, SpriteTexture *texture, s32 x, s32 y, s32 alpha,
                   s32 w, s32 h, s32 u, s32 v, s32 tw, s32 th, s32 r, s32 g, s32 b, s32 page) {
    u64 tex0;
    if (w < 2) {
        w = texture->Width();
    }
    if (h < 2) {
        h = texture->Height();
    }
    if (tw < 2 || tw > texture->Width()) {
        tw = texture->Width();
    }
    if (th < 2 || th > texture->Height()) {
        th = texture->Height();
    }
    if (page == -1) {
        page = 180;
    }

    func_002E44E0(texture, packet, page * 32 + 64, page * 32, &tex0);
    func_002E3888(packet);
    func_002E6550(packet)->data = tex0;
    func_002E65E8(packet)->data = 0x61;

    TexturedSprite *sprite = (TexturedSprite *)func_002E3CB0(packet, 0x40, 1);
    sprite->color.Set(r, g, b, alpha);
    sprite->pos0.Set((x + 0x6C00) << 4, (y + 0x7900) << 4);
    sprite->pos1.Set((w + x + 0x6C00 - 1) << 4, (h + y + 0x7900 - 1) << 4);
    sprite->uv0.u = (u << 4) + 8;
    sprite->uv0.v = (v << 4) + 8;
    sprite->uv1.u = ((u + tw) << 4) + 8;
    sprite->uv1.v = ((v + th) << 4) + 8;
}

void func_002EB8C8(GifPacket *packet, SpriteTexture *texture, s32 x, s32 y, s32 alpha,
                   s32 w, s32 h, s32 u, s32 v, s32 tw, s32 th) {
    u64 tex0;
    if (w < 2) {
        w = texture->Width();
    }
    if (h < 2) {
        h = texture->Height();
    }
    if (tw < 2 || tw > texture->Width()) {
        tw = texture->Width();
    }
    if (th < 2 || th > texture->Height()) {
        th = texture->Height();
    }

    func_002E44E0(texture, packet, 0x16C0, 0x1680, &tex0);
    func_002E3888(packet);
    func_002E6550(packet)->data = tex0;
    func_002E65E8(packet)->data = 0x61;
    QuadAlpha *blend = (QuadAlpha *)func_002E64B8(packet);
    blend->a = 0;
    blend->b = 2;
    blend->c = 0;
    blend->d = 1;
    blend->fix = 0;

    TexturedSprite *sprite = (TexturedSprite *)func_002E3CB0(packet, 0x40, 1);
    sprite->color.Set(0, 0, 0, alpha);
    sprite->pos0.Set((x + 0x6C00) << 4, (y + 0x7900) << 4);
    sprite->pos1.Set((w + x + 0x6C00 - 1) << 4, (h + y + 0x7900 - 1) << 4);
    sprite->uv0.u = (u << 4) + 8;
    sprite->uv0.v = (v << 4) + 8;
    sprite->uv1.u = ((u + tw) << 4) + 8;
    sprite->uv1.v = ((v + th) << 4) + 8;
}

GifAD *func_002EBAD0(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EBB68(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x3;
    return packet->Begin<32, 0x4400000000008000UL, 0x5551>(vertices);
}

GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

GifAD *func_002EBCE0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0xC;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

GifAD *func_002EBD98(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EBE30(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EBEC8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EBF60(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002EC020(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

}
