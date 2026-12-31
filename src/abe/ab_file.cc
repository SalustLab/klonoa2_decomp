#include "abe/ab_packet.h"
#include "abe.h"
#include "abe/ab_effecttable.h"
#include "abe/ab_random.h"
#include <string.h>

class CFhmObj {
    u32 m_file_num;
    u32 m_offset[1];

public:
    void *at(s32 n) {
        return m_offset[n] ? (char *)this + m_offset[n] : NULL;
    }
};

class CXsiManager {
public:
    CFhmObj *m_data;

    static CXsiManager *Instance();
    OBJWORK *Load(s32 id);
};

class CObjShizukuA {
public:
    static CObjShizukuA *Instance();
    static void Enable();
};

struct CPermanentBuff {
    s32 m_size;
    void *m_top;
    CPermanentBuff() : m_top(NULL) {}
};

struct CObjPoolA {
    u8 unk[0x80];
    sceVu0IVECTOR m_color;
    static CObjPoolA *Instance();
};

extern "C" void abLoadTakiA(void *, s32 *);
extern "C" void func_002D00C8(s32, s32);
extern "C" void func_002D0978();
extern "C" OBJWORK *func_002CC420(f32 *, f32 *, f32, s32, f32, f32, s32 *);
extern "C" void func_002841B8(s32 *, sceVu0IVECTOR *, s32 *);
extern "C" void abSetPoolA(f32 *, f32 *, f32, s32, s32);

#define abSetVector(v, x, y, z, w) { \
    (v)[0] = (x); \
    (v)[1] = (y); \
    (v)[2] = (z); \
    (v)[3] = (w); \
}

extern "C" void abEffectLoad(void *data) {
    // The demo names these locals. Retail still clears buffer.m_top at sp+0x84.
    char name[128];
    CPermanentBuff buffer;
    if (data) {
        CFhmObj *fhm = (CFhmObj *)data;
        s32 area = (GameGbl.vision & 0xFF) * 6;
        void *data_top = fhm->at(area);
        if (data_top) {
            CXsiManager::Instance()->m_data = (CFhmObj *)data_top;
            CXsiManager::Instance()->Load(0);
        }
        data_top = fhm->at(area + 1);
        if (data_top) {
            D_003BC690.SetData((s32 *)data_top);
            D_003BC690.Create(0);
        }
        data_top = fhm->at(area + 5);
        if (data_top) {
            sceVu0IVECTOR color;
            if ((GameGbl.vision >> 8) == 6) {
                abSetVector(color, 64, 64, 64, 128);
            } else if ((GameGbl.vision >> 8) == 7) {
                abSetVector(color, 80, 80, 80, 128);
            } else {
                abSetVector(color, 128, 128, 128, 128);
            }
            abLoadTakiA(data_top, color);
        }
    }

    switch (GameGbl.vision >> 8) {
    case 6:
    case 7:
        func_002D00C8(3, 2);
        break;
    case 8:
        func_002D00C8(75, 2);
        break;
    case 12:
        func_002D00C8(76, 2);
        break;
    case 14:
        func_002D00C8(73, 74);
        break;
    default:
        func_002D00C8(1, 2);
        break;
    }
    func_002D0978();

    switch (GameGbl.vision) {
    case 0x401:
        break;
    case 0x402: {
        sceVu0FVECTOR p, v;
        sceVu0IVECTOR c;
        s32 *color = c;
        f32 *vel = v;
        abSetVector(c, 255, 220, 64, 128);
        abSetVector(p, -100.0f, -700.0f, -300.0f, 1.0f);
        v[0] = 200.0f;
        v[1] = -200.0f;
        v[2] = 100.0f;
        func_002CC420(p, vel, 0.4f, 240, 100.0f, 1200.0f, color);
        abSetVector(p, 600.0f, -500.0f, -300.0f, 1.0f);
        v[0] = 300.0f;
        v[1] = -200.0f;
        v[2] = 100.0f;
        func_002CC420(p, vel, 0.5f, 240, 100.0f, 1200.0f, color);
        break;
    }
    }

    switch (GameGbl.vision) {
    case 0x201:
    case 0x203:
    case 0x205:
    {
        s32 tex[] = { 16, 16, 16 };
        s32 flags[3];
        sceVu0IVECTOR color[3];
        sceVu0IVECTOR *colors = color;
        abSetVector(color[0], 0, 255, 128, 64);
        abSetVector(color[1], 0, 255, 128, 64);
        abSetVector(color[2], 0, 255, 128, 64);
        memset(flags, 0, sizeof(flags));
        func_002841B8(tex, colors, flags);
        break;
    }
    case 0x600:
    case 0x601:
    case 0x602:
    case 0x603:
    case 0x604:
    case 0x605:
    case 0x606:
    case 0x607:
    case 0x608:
    case 0x609:
    {
        s32 table[] = { 62, 63, 70, 71, 72 };
        s32 tex[] = { table[abRand() % 5U], table[abRand() % 5U], table[abRand() % 5U] };
        sceVu0IVECTOR color[3];
        sceVu0IVECTOR *colors = color;
        abSetVector(color[0], 128, 128, 128, 128);
        abSetVector(color[1], 128, 128, 128, 128);
        abSetVector(color[2], 128, 128, 128, 128);
        s32 flags[3];
        memset(flags, 0, sizeof(flags));
        func_002841B8(tex, colors, flags);
        break;
    }
    case 0xC01:
    case 0xC03:
    case 0xC05:
    {
        s32 tex[] = { 16, 16, 16 };
        sceVu0IVECTOR color[3];
        sceVu0IVECTOR *colors = color;
        abSetVector(color[0], 114, 32, 128, 64);
        abSetVector(color[1], 114, 32, 128, 64);
        abSetVector(color[2], 114, 32, 128, 64);
        s32 flags[3];
        memset(flags, 0, sizeof(flags));
        func_002841B8(tex, colors, flags);
        break;
    }
    default:
    {
        s32 tex[] = { 65, 64, 66 };
        sceVu0IVECTOR color[3];
        sceVu0IVECTOR *colors = color;
        abSetVector(color[0], 128, 128, 128, 128);
        abSetVector(color[1], 128, 128, 128, 128);
        abSetVector(color[2], 128, 128, 128, 128);
        s32 flags[] = { 2, 2, 2 };
        func_002841B8(tex, colors, flags);
        break;
    }
    }

    switch (GameGbl.vision) {
    case 0x100:
    case 0x102:
        break;
    case 0x101: {
        sceVu0FVECTOR p, n;
        CObjPoolA *pool = CObjPoolA::Instance();
        abSetVector(pool->m_color, 80, 80, 80, 40);
        abSetVector(p, 707.0f, -99.0f, -181.0f, 1.0f);
        abSetVector(n, 0.63f, -10.0f, -0.78f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 1);
        abSetVector(p, 1142.0f, -155.0f, -932.0f, 1.0f);
        abSetVector(n, 0.98f, -8.0f, 0.16f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 0);
        abSetVector(p, 1033.0f, -270.0f, -207.0f, 1.0f);
        abSetVector(n, 0.0f, -30.0f, 1.0f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 2);
        abSetVector(p, 2792.0f, -6.0f, -905.0f, 1.0f);
        abSetVector(n, 0.0f, -1.0f, 0.0f, 0.0f);
        abSetPoolA(p, n, 40.0f, 0, 0);
        abSetVector(p, 2307.0f, -190.0f, -1590.0f, 1.0f);
        abSetVector(n, 0.0f, -1.0f, 0.0f, 0.0f);
        abSetPoolA(p, n, 60.0f, 0, 0);
        break;
    }
    case 0x103: {
        sceVu0FVECTOR p, n;
        CObjPoolA *pool = CObjPoolA::Instance();
        abSetVector(pool->m_color, 80, 80, 80, 40);
        abSetVector(p, 6778.0f, -113.0f, 3699.0f, 1.0f);
        abSetVector(n, 0.96f, -3.0f, 0.17f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 0);
        abSetVector(p, 6986.0f, -69.0f, 3804.0f, 1.0f);
        abSetVector(n, 0.5f, -6.0f, 0.85f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 0);
        abSetVector(p, 7260.0f, -19.0f, 4279.0f, 1.0f);
        abSetVector(n, 0.0f, -1.0f, 0.0f, 0.0f);
        abSetPoolA(p, n, 70.0f, 0, 0);
        abSetVector(p, 7260.0f, 60.0f, 4552.0f, 1.0f);
        abSetVector(n, -1.5f, -30.0f, 3.0f, 0.0f);
        abSetPoolA(p, n, 100.0f, 0, 2);
        abSetVector(p, 7191.0f, 86.0f, 4740.0f, 1.0f);
        abSetVector(n, -1.5f, -30.0f, 3.0f, 0.0f);
        abSetPoolA(p, n, 100.0f, 0, 0);
        abSetVector(p, 7073.0f, -254.0f, 5098.0f, 1.0f);
        abSetVector(n, 0.0f, -0.989f, -0.15f, 0.0f);
        abSetPoolA(p, n, 80.0f, 0, 0);
        abSetVector(p, 7209.0f, -103.0f, 4690.0f, 1.0f);
        abSetVector(n, -1.5f, -30.0f, 3.0f, 0.0f);
        abSetPoolA(p, n, 60.0f, 0, 1);
        break;
    }
    case 0x104: {
        sceVu0FVECTOR p, n;
        CObjPoolA *pool = CObjPoolA::Instance();
        abSetVector(pool->m_color, 80, 80, 80, 64);
        abSetVector(p, 6976.0f, -277.0f, 6161.0f, 1.0f);
        abSetVector(n, 0.0f, -1.0f, 0.0f, 0.0f);
        abSetPoolA(p, n, 60.0f, 0, 0);
        abSetVector(p, 7166.0f, -319.0f, 5710.0f, 1.0f);
        abSetVector(n, 0.0f, -1.0f, 0.1f, 0.0f);
        abSetPoolA(p, n, 60.0f, 0, 0);
        break;
    }
    }

    {
        s32 vision[] = { 0x101, 0x103, -1 };
        for (s32 i = 0; vision[i] > 0; i++) {
            if (GameGbl.vision == vision[i]) {
                CObjShizukuA::Enable();
            }
        }
    }
}

#undef abSetVector

#include "abe/ab_ripple_draw.h"

typedef ParticleSlot<0x30> FileParticle;

extern "C" void func_00266620(ParticleStorage<FileParticle> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" FileParticle *func_002666C8(ParticleStorage<FileParticle> *pool, FileParticle *top) {
    ParticleStorage<FileParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    FileParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in the first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" FileParticle *func_00266758(ParticlePool<FileParticle> *pool, FileParticle *top) {
    return pool->Next(top);
}

extern "C" void func_002667A8(ParticleStorage<FileParticle> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" FileParticle *func_00266850(ParticleStorage<FileParticle> *pool, FileParticle *top) {
    ParticleStorage<FileParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    FileParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in the first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_002668E0(ParticlePool<FileParticle> *pool, void *addr, ParticlePool<FileParticle> *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" FileParticle *func_002669E0(ParticlePool<FileParticle> *pool, FileParticle *top) {
    return pool->Next(top);
}

extern "C" s32 func_00266A30(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_00267FC0(void *data) {
    freemem(data);
}

extern "C" void func_00267FC8(void *node) {
    freemem(node);
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern "C" void func_00267FD0(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

void CObjShizukuA::Enable() {
    Instance();
}

static CXsiManager instance;

CXsiManager *CXsiManager::Instance() {
    return &instance;
}

extern "C" void func_002680C0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00268160(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00268180(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00268188(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
