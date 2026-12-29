#include "ab_util.h"
#include "abe/ab_random.h"
#include "abe/ab_packet.h"
extern "C" {
#include "nakano/main.h"
}

s32 MfifoOn = 0;

struct RandomTable;
extern RandomTable D_3BF2A0;
extern "C" void func_002DB928(RandomTable *, u32);

extern "C" void func_002D8558(s32 seed) {
    rndnum = seed;
    func_002DB928(&D_3BF2A0, SysGbl.irqc);
}

// Demo 0x002B1530 constructs abe_sys::camrev (four rows), then seeds the RNG.
// The retail constructor leaves the row components untouched.
extern sceVu0FMATRIX camrev;

struct CameraMatrix {
    struct Row {
        sceVu0FVECTOR value;
        Row() {}
    };
    Row rows[4];

    static void *operator new(unsigned int, void *address) { return address; }
};

struct RandomTable {
    s32 index;
    u32 seed;
    u32 mtr[248] __attribute__((aligned(16)));
    u32 mt[248];
    f32 values[248];
};

struct CameraRandom : RandomTable {
    CameraRandom() { func_002DB928(this, 0x1105); }
    static void *operator new(unsigned int, void *address) { return address; }
};

extern "C" void abe_sys__camrev__ctor() {
    new (camrev) CameraMatrix;
    new (&D_3BF2A0) CameraRandom;
}

extern "C" void func_002D98D0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002D9970(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D9990(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
