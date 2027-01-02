/* Clean-room reconstruction from SLUS_201.51. sceDevGifSync reads GIF_STAT
 * at 0x00302F00 and gives pause priority over activity on the GIF paths. */
#include <types.h>
#include <ee_mmio.h>
#include <libdev.h>

void sceDevGifReset(void) {
    *ee_gif_ctrl() = 1;
}

int sceDevGifPause(void) {
    *ee_gif_ctrl() = 8;
    return 1;
}

int sceDevGifSync(void) {
    u32 status = *(vu32 *)0x10003020;
    u32 flags = status & 8;

    if (flags) {
        return 1;
    }
    flags = status & 0xFC0;
    return flags ? 2 : 0;
}

int sceDevGifContinue(void) {
    int status = sceDevGifSync();

    if (status != 1) {
        return 0;
    }
    *(vu32 *)0x10003000 = 0;
    return 1;
}

u32 sceDevGifGetImtMode(void) {
    return (*(vu32 *)0x10003020 & 4) >> 2;
}

void sceDevGifPutImtMode(int mode) {
    if (mode == 0) {
        *(vu32 *)0x10003010 = sceDevGifGetImtMode() & 0xFFFFFFFBUL;
    } else if (mode == 1) {
        *(vu32 *)0x10003010 = sceDevGifGetImtMode() | 4;
    }
}

int sceDevGifPutP3msk(int mode) {
    if (mode == 0) {
        *(vu32 *)0x10003010 = sceDevGifGetImtMode() & 0xFFFFFFFEUL;
    } else if (mode == 1) {
        *(vu32 *)0x10003010 = sceDevGifGetImtMode() | 1;
    }
    return 1;
}

int sceDevGifGetP3msk(void) {
    return sceDevGifGetImtMode() & 1;
}

typedef struct {
    u32 tag[4];
    u32 status;
    u32 cnt;
    u32 p3cnt;
    u32 p3tag;
} GifState;

int sceDevGifGetCnd(GifState *out) {
    if (sceDevGifSync() == 2) {
        return 0;
    }
    out->tag[0] = *(vu32 *)0x10003040;
    out->tag[1] = *(vu32 *)0x10003050;
    out->tag[2] = *(vu32 *)0x10003060;
    out->tag[3] = *(vu32 *)0x10003070;
    out->status = *(vu32 *)0x10003020;
    out->cnt = *(vu32 *)0x10003080;
    out->p3cnt = *(vu32 *)0x10003090;
    out->p3tag = *(vu32 *)0x100030A0;
    return 1;
}

int sceDevGifPutFifo(const u128 *data, int count) {
    int done = 0;

    while (count--) {
        if (*(vu32 *)0x10003020 & 0x10000000) {
            return done;
        }
        *(vu128 *)0x10006000 = *data++;
        done++;
    }
    return done;
}
