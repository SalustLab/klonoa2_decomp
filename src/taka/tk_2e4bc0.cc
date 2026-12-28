#include "tk_gif.h"

extern "C" {
GifAD *func_002E4BC0(GifPacket *packet);
GifAD *func_002E4C58(GifPacket *packet);
GifAD *func_002E4CF0(GifPacket *packet);
GifAD *func_002E4D88(GifPacket *packet);
}

struct SpriteTexture;

// Retail 0x002E44E0 reads a 16-byte image header at +0x10, with
// pixel data at +0x20 and an optional CLUT header after its last qword.
struct TextureImage {
    u16 bp;
    u8 bw, psm;
    u32 pad;
    u16 x, y, w, h;
};

struct SpriteImage {
    u8 pad[16];
    TextureImage image;

    u32 Qwc() {
        u32 bits;
        switch (image.psm) {
            case 0: bits = 32; break;
            case 1: bits = 24; break;
            case 2: bits = 16; break;
            case 19: bits = 8; break;
            case 20: bits = 4; break;
            default: bits = 0; break;
        }
        return ((bits * image.w * image.h) / 8 + 15) / 16;
    }
};

struct SpriteTex0 {
    u64 tbp : 14;
    u64 tbw : 6;
    u64 psm : 6;
    u64 tw : 4;
    u64 th : 4;
    u64 tcc : 1;
    u64 tfx : 2;
    u64 cbp : 14;
    u64 cpsm : 4;
    u64 csm : 1;
    u64 csa : 5;
    u64 cld : 3;
};

struct SpriteBlit {
    u16 sbp;
    u8 sbw, spsm;
    u16 dbp;
    u8 dbw, dpsm;

    void Set(u16 bp, u8 bw, u8 psm) {
        dbp = bp;
        dpsm = psm;
        dbw = bw;
        sbw = 0;
        spsm = 0;
        sbp = 0;
    }
};

struct SpriteTransfer : GifPacket {
    GifAD *At(s32 offset) { return (GifAD *)((offset << 4) + (u32)base); }

    // Split large transfers at the GIFtag NLOOP limit.
    void Image(u32 qwc, u8 *pixels) {
        if (tag) {
            tag->data = value | loops;
        }
        loops = 0;
        while (qwc > 0x7FFF) {
            base[pos].data = 0x0800000000007FFFUL;
            *(u64 *)unkC = (u32)(0x10000000 | (size + 1));
            GifAD *ref = At(pos + 1);
            ref->data = 0x40007FFFUL | ((u64)(u32)pixels << 32);
            unkC = (s32)(ref + 1);
            pos += 3;
            qwc -= 0x7FFF;
            pixels += 0x7FFF * 16;
            size = 0;
        }
        value = 0x0800000000000000UL | qwc;
        tag = &base[pos];
        *(u64 *)unkC = (u32)(0x10000000 | (size + 1));
        GifAD *ref = At(pos + 1);
        ref->data = (u32)(0x40000000 | qwc) | ((u64)(u32)pixels << 32);
        unkC = (s32)(ref + 1);
        pos += 3;
        size = 0;
    }
};

extern "C" s32 func_002E44C0(u32 value, const u32 &other) {
    return value == other;
}

extern "C" s32 func_002E44D0(u32 value, const u32 &other) {
    return value != other;
}

extern "C" s32 func_002E44E0(SpriteTexture *texture, GifPacket *packet, s32 tbp, s32 cbp, u64 *tex0) {
    SpriteTex0 *tex = (SpriteTex0 *)tex0;
    SpriteImage *sprite = (SpriteImage *)texture;
    SpriteTransfer *transfer = (SpriteTransfer *)packet;

    tex->tbp = tbp;
    tex->cbp = cbp;
    tex->psm = sprite->image.psm;
    tex->tw = 10;
    tex->th = 10;
    tex->tcc = 1;
    tex->tfx = 0;
    if (sprite->image.psm & 0x10) {
        tex->tbw = (sprite->image.w + 127) / 128 * 2;
    } else {
        tex->tbw = (sprite->image.w + 63) / 64;
    }

    {
        SpriteBlit *blit = (SpriteBlit *)func_002E4BC0(packet);
        blit->Set(tbp, tex->tbw, tex->psm);
        u16 *xy = (u16 *)func_002E4C58(packet);
        xy[0] = 0;
        xy[1] = 0;
        xy[2] = 0;
        xy[3] = 0;
        u32 *size = (u32 *)func_002E4CF0(packet);
        size[0] = sprite->image.w;
        size[1] = sprite->image.h;
        func_002E4D88(packet)->data = 0;
    }
    u8 *pixels = (u8 *)(sprite + 1);
    transfer->Image(sprite->Qwc(), pixels);
    if (sprite->image.psm & 0x10) {
        TextureImage *clut = (TextureImage *)(sprite + 1) + sprite->Qwc();
        {
            SpriteBlit *blit = (SpriteBlit *)func_002E4BC0(packet);
            blit->Set(cbp, (clut->w + 63) / 64, clut->psm);
            u16 *xy = (u16 *)func_002E4C58(packet);
            xy[0] = 0;
            xy[1] = 0;
            xy[2] = 0;
            xy[3] = 0;
            u32 *size = (u32 *)func_002E4CF0(packet);
            size[0] = clut->w;
            size[1] = clut->h;
            func_002E4D88(packet)->data = 0;
        }
        u32 qwc;
        if (clut->psm == 0) {
            qwc = (clut->w * clut->h + 3) / 4;
        } else {
            qwc = (clut->w * clut->h + 7) / 8;
        }
        transfer->Image(qwc, (u8 *)(clut + 1));
        tex->cpsm = clut->psm;
        tex->csm = 0;
        tex->csa = 0;
        tex->cld = 1;
    }
    return 0;
}

extern "C" {

GifAD *func_002E4BC0(GifPacket *packet) {
    return packet->Add(SCE_GS_BITBLTBUF);
}

GifAD *func_002E4C58(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXPOS);
}

GifAD *func_002E4CF0(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXREG);
}

GifAD *func_002E4D88(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXDIR);
}

}
