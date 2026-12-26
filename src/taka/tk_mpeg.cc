#include "tk_gif.h"
#include <libdma.h>
#include <stdio.h>
#include <string.h>

struct aMemoryBuffer {
    u8 *base;
    u32 size, used, alignment;
};

struct MovieBlock {
    u32 nextSize;
    u32 pictureSize;
    u32 audioOffset;
    u32 audioSize;

    u8 *Audio(s32 offset) {
        return (u8 *)(this + 1) + ((audioOffset + offset) / 16) * 16;
    }
};

struct aSevenMovie {
    void *buffers[2];
    MovieBlock *blocks[2];
    u8 decoder[0x48];
    void *work;
    void *picture;
    void *packet;
    s32 unk64;
    s32 videoIndex, sector, channel, audioIndex, audioBlock;
    s32 id;
    f32 volume;
    s32 state, frame, stop, timer, duration;
    u8 unk98[0x28];
    u8 silence[0x4000];
};

struct MovieSound;
extern MovieSound D_3D94D8;
extern aSevenMovie *D_3FC180;
extern s32 D_3FC184;

extern "C" {

void *func_002FDF50(aMemoryBuffer *mem, u32 size);

aSevenMovie *func_002FDED8(u32 size, aMemoryBuffer *mem) {
    return (aSevenMovie *)func_002FDF50(mem, size);
}

void *func_002FDF00(u32 size, aMemoryBuffer *mem) {
    return func_002FDF50(mem, size);
}

aMemoryBuffer *func_002FDF28(aMemoryBuffer *mem, u32 alignment) {
    mem->alignment = alignment;
    mem->base = NULL;
    mem->used = 0;
    return mem;
}

void func_002FDF40(aMemoryBuffer *mem, u8 *base, u32 size) {
    mem->base = base;
    mem->size = size;
    mem->used = 0;
}

void *func_002FDF50(aMemoryBuffer *mem, u32 size) {
    u8 *ptr = mem->base + mem->used;
    u32 end = (mem->used + size + mem->alignment - 1) / mem->alignment * mem->alignment;
    if (end > mem->size) {
        return NULL;
    }
    mem->used = end;
    return ptr;
}

u32 func_002FDFA8(aMemoryBuffer *mem) {
    return mem->used;
}

s32 func_002FDFB0(aSevenMovie *m, aMemoryBuffer *mem, s32 id, f32 volume) {
    m->buffers[0] = func_002FDF50(mem, 0x180000);
    m->buffers[1] = func_002FDF50(mem, 0x180000);
    m->blocks[0] = (MovieBlock *)m->buffers[0];
    m->blocks[1] = (MovieBlock *)m->buffers[1];
    m->work = func_002FDF00(0x13B800, mem);
    m->picture = func_002FDF50(mem, 0x118000);
    m->packet = func_002FDF50(mem, 0x20000);
    m->id = id;
    m->volume = volume;
    m->state = 0;
    m->frame = 0;
    m->videoIndex = 0;
    m->sector = 0;
    m->channel = 0;
    m->audioIndex = 0;
    m->audioBlock = 0;
    m->stop = 0;
    m->timer = 0;
    m->duration = 30;
    printf("Movie Volume=%f - %s\n", volume, "int aSevenMovie::Init(aMemoryBuffer &, int, float)");
    memset(m->silence, 0, 0x4000);
    return 0;
}

s32 func_002FDA88(MovieSound *);
s32 func_002FDAC0(MovieSound *);
s32 func_002FDAD0(MovieSound *, s32);
s32 func_002FDB38(MovieSound *, void *, s32);
s32 func_002FDBA8(MovieSound *);
s32 func_002FDBF0(MovieSound *);
s32 func_002FDC98(MovieSound *);
s32 func_002FDCF0(MovieSound *);
s32 func_002FDD38(MovieSound *, f32, s32);
s32 func_002DA068(s32);
void func_002DA080(s32, u32, void *);
s32 hMovSync();
void sceMpegInit();
void sceMpegCreate(void *, void *, s32);
s32 func_00312288(void *, void *, u32);
s32 func_003123D8(void *);
s32 func_003123F8(void *);

s32 func_002FE0C8(aSevenMovie *m, s32 stop) {
    if (stop) {
        m->stop = 1;
        m->state = 7;
        return -1;
    }
    func_002FDA88(&D_3D94D8);
    m->sector = func_002DA068(0);
    func_002DA080(m->sector, 2048, m->buffers[0]);
    m->sector++;
    sceMpegInit();
    m->state = 1;
    return 0;
}

s32 func_002FE148(aSevenMovie *m, s32 stop) {
    func_002FDA88(&D_3D94D8);
    if (stop) m->stop = 1;
    if (!hMovSync()) return 0;
    if (m->stop) {
        m->state = 7;
        return -1;
    }
    func_002DA080(m->sector, m->blocks[0]->nextSize, m->buffers[1]);
    m->sector += m->blocks[0]->nextSize / 2048;
    m->state = 2;
    return 0;
}

s32 func_002FE1F0(aSevenMovie *m, s32 stop) {
    func_002FDA88(&D_3D94D8);
    if (stop) m->stop = 1;
    if (!hMovSync() || !func_002FDAC0(&D_3D94D8)) return 0;
    if (m->stop) {
        m->state = 7;
        return -1;
    }
    sceMpegCreate(m->decoder, m->work, 0x13B800);
    func_00312288(m->decoder, m->blocks[1] + 1, m->blocks[1]->pictureSize);
    func_002DA080(m->sector, m->blocks[1]->nextSize, m->buffers[0]);
    m->sector += m->blocks[1]->nextSize / 2048;
    m->videoIndex = 1;
    func_002FDAD0(&D_3D94D8, 0x4000);
    func_002FDB38(&D_3D94D8, m->blocks[1]->Audio(-16), 0);
    m->channel = 0;
    for (s32 i = 0; i < 10000 && func_002FDBA8(&D_3D94D8); i++) {
    }
    func_002FDD38(&D_3D94D8, m->volume, 4);
    func_002FDBF0(&D_3D94D8);
    func_002FDB38(&D_3D94D8, m->blocks[1]->Audio(0x4000 - 16), 1);
    m->audioIndex = 1;
    m->audioBlock = 1;
    m->state = 3;
    return 0;
}

s32 func_002FE3A0(aSevenMovie *m, s32 stop) {
    if (stop && !m->stop) {
        m->timer = 0;
        m->duration = 30;
        m->stop = 1;
        func_002FDD38(&D_3D94D8, 0.0f, 30);
    }
    if (m->stop && ++m->timer >= m->duration) {
        m->timer = 0;
        m->state = 5;
        return 0;
    }
    if (func_002FDCF0(&D_3D94D8) >= 0 && func_002FDCF0(&D_3D94D8) != m->channel) {
        u8 *audio;
        if (++m->audioIndex >= (s32)(m->blocks[m->audioBlock]->audioSize / 0x4000)) {
            if (!hMovSync()) {
                m->timer = 0;
                m->state = 5;
                func_002FDD38(&D_3D94D8, 0.0f, 3);
                audio = m->silence;
                printf("Sound Timeout! - %s\n", "int aSevenMovie::Playing(int)");
            } else {
                m->audioIndex = 0;
                m->audioBlock = (m->audioBlock + 1) % 2;
                audio = m->blocks[m->audioBlock]->Audio(-16);
            }
        } else {
            audio = m->blocks[m->audioBlock]->Audio(m->audioIndex * 0x4000 - 16);
        }
        func_002FDB38(&D_3D94D8, audio, m->channel);
        m->channel = (m->channel + 1) % 2;
    }
    if (func_003123D8(m->decoder)) {
        if (!hMovSync()) {
            m->timer = 0;
            m->state = 5;
            func_002FDD38(&D_3D94D8, 0.0f, 3);
            printf("Movie Timeout! - %s\n", "int aSevenMovie::Playing(int)");
            return 0;
        }
        m->videoIndex = (m->videoIndex + 1) % 2;
        func_003123F8(m->decoder);
        func_00312288(m->decoder, m->blocks[m->videoIndex] + 1, m->blocks[m->videoIndex]->pictureSize);
        if (m->blocks[m->videoIndex]->nextSize) {
            func_002DA080(m->sector, m->blocks[m->videoIndex]->nextSize, m->buffers[(m->videoIndex + 1) % 2]);
            m->sector += m->blocks[m->videoIndex]->nextSize / 2048;
        } else {
            m->state = 4;
        }
    }
    return 0;
}

s32 func_002FE698(aSevenMovie *m, s32 stop) {
    if (stop && !m->stop) {
        m->timer = 0;
        m->duration = 30;
        m->stop = 1;
        func_002FDD38(&D_3D94D8, 0.0f, 30);
    }
    if (m->stop && ++m->timer >= m->duration) {
        m->timer = 0;
        m->state = 5;
    }
    if (func_002FDCF0(&D_3D94D8) >= 0 && func_002FDCF0(&D_3D94D8) != m->channel) {
        if (++m->audioIndex >= (s32)(m->blocks[m->audioBlock]->audioSize / 0x4000)) {
            func_002FDB38(&D_3D94D8, m->silence, m->channel);
        } else {
            func_002FDB38(&D_3D94D8, m->blocks[m->audioBlock]->Audio(m->audioIndex * 0x4000 - 16), m->channel);
        }
        m->channel = (m->channel + 1) % 2;
    }
    if (func_003123D8(m->decoder)) {
        m->timer = 0;
        m->state = 5;
    }
    return 0;
}

s32 func_002FE808(aSevenMovie *m, s32 stop) {
    if (func_002FDCF0(&D_3D94D8) >= 0 && func_002FDCF0(&D_3D94D8) != m->channel) {
        func_002FDB38(&D_3D94D8, m->silence, m->channel);
        m->channel = (m->channel + 1) % 2;
    }
    if (++m->timer >= 4) {
        func_002FDC98(&D_3D94D8);
        m->timer = 0;
        m->state = 6;
        return 0;
    }
    return 0;
}

s32 func_002FE8B8(aSevenMovie *m, s32 stop) {
    m->timer++;
    if (func_002FDCF0(&D_3D94D8) < 0 || m->timer >= 2) {
        func_002FDAD0(&D_3D94D8, 0);
        m->state = 7;
        if (m->stop) return -1;
        return 1;
    }
    return 0;
}

s32 func_002FE938(aSevenMovie *m, s32 stop) {
    switch (m->state) {
        case 0: return func_002FE0C8(m, stop);
        case 1: return func_002FE148(m, stop);
        case 2: return func_002FE1F0(m, stop);
        case 3: return func_002FE3A0(m, stop);
        case 4: return func_002FE698(m, stop);
        case 5: return func_002FE808(m, stop);
        case 6: return func_002FE8B8(m, stop);
        case 7: return 1;
    }
    return 0;
}

s32 func_002FE9F8(aSevenMovie *m, s32 arg);

GifAD *func_002FEF30(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002FEFC8(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002FF060(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002FF0F8(GifPacket *packet) {
    return packet->Add(SCE_GS_BITBLTBUF);
}

GifAD *func_002FF190(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXPOS);
}

GifAD *func_002FF228(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXREG);
}

GifAD *func_002FF2C0(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXDIR);
}

GifAD *func_002FF358(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002FF3F0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002FF488(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002FF520(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

void func_002FF5E0(GifPacket *packet, sceDmaChan *channel) {
    sceDmaSend(channel, (void *)((u32)packet->base & ~0x20000000));
}

s32 func_002FF5F8(u8 *base, u32 size, s32 id, s32 arg, f32 volume) {
    aMemoryBuffer mem;
    func_002FDF28(&mem, 64);
    func_002FDF40(&mem, base, size);
    D_3FC180 = func_002FDED8(0x40C0, &mem);
    if (!D_3FC180) return -1;
    if (func_002FDFB0(D_3FC180, &mem, id, volume)) {
        D_3FC180 = NULL;
        return -1;
    }
    D_3FC184 = arg;
    return 0;
}

s32 func_002FF6B0(s32 stop) {
    if (!D_3FC180) return -1;
    s32 status = func_002FE938(D_3FC180, stop);
    func_002FE9F8(D_3FC180, D_3FC184);
    if (status < 0) {
        D_3FC180 = NULL;
        return -1;
    }
    if (status > 0) {
        D_3FC180 = NULL;
        return 1;
    }
    return 0;
}

s32 func_002FF720() {
    if (!D_3FC180) return -1;
    return D_3FC180->frame;
}

s32 func_002FF740() {
    if (!D_3FC180) return -1;
    return D_3FC180->state;
}

}
