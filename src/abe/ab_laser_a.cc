#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"

extern "C" {
void abDrawLaserA3(f32 *, f32 *, s32 *, f32, f32, s32, f32);

void func_0028EA10(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length) {
    abDrawLaserA3(pos, dir, colour, width, length, 1, -width);
}

void func_0028EA20(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length, s32 flare) {
    abDrawLaserA3(pos, dir, colour, width, length, flare, -width);
}

f32 func_00291330(f32 value) {
    if (!(value > 0.0f)) value = -value;
    return value;
}
}

extern "C" void func_002913A0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00291440(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00291460(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00291468(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
