#include "vtusr.h"
#include "gbl.h"
#include "sdk/eekernel.h"
#include "taro/taro_movie.h"
#include "kit/kitwave.h"
#include "kit/kitfire.h"

extern u8 D_3BB130[4][64];
extern u128 D_3BB270[];
extern u128 *p1_packet;

extern s32 func_0023A378(vtIDEC_MOVIE *, s32);
extern u128 *func_00233660(u128 *, u128 *, u32);

extern u128 *func_0022FE08(u128 *packet);
extern void func_0022D618(void);
extern void func_0022BF18(void);

extern u16 ipuClut[16];

/* The 16 RGBA entries at 0x3BB0E0 are converted to IPU colours by func_0022C028. */
static u8 fireClut[16][4] = {
    {0x40, 0x00, 0x00, 0x00}, {0x50, 0x00, 0x00, 0x02},
    {0x60, 0x08, 0x01, 0x04}, {0x70, 0x10, 0x02, 0x08},
    {0x80, 0x30, 0x04, 0x0C}, {0xA0, 0x40, 0x08, 0x10},
    {0xF0, 0x50, 0x10, 0x20}, {0xF0, 0x58, 0x10, 0x30},
    {0xFF, 0x60, 0x18, 0x40}, {0xFF, 0x70, 0x18, 0x50},
    {0xFF, 0x88, 0x18, 0x60}, {0xFF, 0xA0, 0x18, 0x70},
    {0xFF, 0xB8, 0x20, 0x80}, {0xFF, 0xD0, 0x20, 0x88},
    {0xFF, 0xE8, 0x20, 0x90}, {0xFF, 0xFF, 0x20, 0x98},
};

#define FIRE_SET_TEX0(renderer, index) do { \
    u64 tex0 = func_0022C098(index); \
    (renderer)->tex0[index] = tex0; \
} while (0)

void vtInitFire(vtUnkStruct *param) {
    s32 i;

    vtFireGlobal.vision = GameGbl.vision;
    vtFireGlobal.count = 0;
    vtFireGlobal.pause = 1;
    vtFireGlobal.sent = 0;
    vtFireGlobal.fire_flag = (u8)param->field_0x00 != 0;
    if (vtFireGlobal.fire_flag == 1) {
        vtFireGlobal.movie[0] = (vtIDEC_MOVIE *)vtWaveGlobal.tarostruct[7];
        FlushCache(0);
        vtFireGlobal.renderers[0] = func_0022F328(param->field_0x0c, param->field_0x10, param->field_0x14,
                                                 param->field_0x18, param->field_0x1c, param->field_0x20,
                                                 param->field_0x24, param->field_0x28, param->field_0x2c);
        func_0022F670();
        vtFireGlobal.renderers[1] = func_0022CC78(param->field_0x04, param->field_0x08,
                                                 param->field_0x18, param->field_0x1c, param->field_0x20,
                                                 param->field_0x24, param->field_0x28, param->field_0x2c);
        func_0022CED0();

        func_0022C028(ipuClut, fireClut);
        vtIPU_initVQ(vtFireGlobal.movie[0], ipuClut, D_3BB130[0], 0, 0, 0, 0, 1);
        vtFireGlobal.movie[0]->incnum = 2;
        vtFireGlobal.movie[1]->texbp = vtFireGlobal.movie[0]->texbp + 32;
        vtIPU_initVQ(vtFireGlobal.movie[1], ipuClut, D_3BB130[0], 0, 0, 0, 0, 1);
        vtFireGlobal.movie[1]->incnum = 2;
        vtFireGlobal.movie[1]->frame_cnt = 51;
        vtFireGlobal.movie[1]->field_0x1a = vtFireGlobal.movie[0]->field_0x1a + 1;

        for (i = 0; i < 8; i++) {
            FIRE_SET_TEX0(vtFireGlobal.renderers[0], i);
        }
        for (i = 0; i < 8; i++) {
            FIRE_SET_TEX0(vtFireGlobal.renderers[1], i);
        }
        FlushCache(0);
    }
}

#undef FIRE_SET_TEX0

void vtExecFire(void) {
    u128 *packet = p1_packet;

    if (!vtFireGlobal.fire_flag) {
        return;
    }
    vtFireGlobal.movie[0] = (vtIDEC_MOVIE *)vtWaveGlobal.tarostruct[7];
    if (!vtFireGlobal.movie[0]) {
        printf("Warning : This vision has No Fire Movie File\n");
    }

    vtFireGlobal.fr = GameGbl.fr;
    vtFireGlobal.pause = GameGbl.pause_flag;
    vtFireGlobal.count += vtFireGlobal.pause ^ 1;
    vtFireGlobal.odev = GameGbl.inter;
    vtWaveGlobal.count = vtFireGlobal.count;

    if (!vtFireGlobal.pause) {
        if (func_0023A378(vtFireGlobal.movie[0], vtFireGlobal.count) == 1) {
            packet = vtIPU_mkPacketForVQ2(packet, vtFireGlobal.movie[0], 0);
        }
        if (func_0023A378(vtFireGlobal.movie[1], vtFireGlobal.count) == 1) {
            packet = vtIPU_mkPacketForVQ2(packet, vtFireGlobal.movie[1], 0);
        }
    }

    if (!vtFireGlobal.sent) {
        packet = vtIPU_sendClut(packet, D_3BB130[0], vtFireGlobal.movie[0]->texbp + 72, 0, 0, 0, 1, 0);
        packet = vtIPU_sendClut(packet, D_3BB130[1], vtFireGlobal.movie[0]->texbp + 73, 0, 0, 1, 1, 0);
        packet = vtIPU_sendClut(packet, D_3BB130[2], vtFireGlobal.movie[0]->texbp + 74, 0, 0, 2, 1, 0);
        packet = vtIPU_sendClut(packet, D_3BB130[3], vtFireGlobal.movie[0]->texbp + 75, 0, 0, 3, 1, 0);
        packet = func_00233660(packet, D_3BB270, vtFireGlobal.movie[0]->texbp + 64);
        vtFireGlobal.sent = 1;
    }
    p1_packet = packet;
}

void func_0021D9C8(void) {
    u128 *packet = p1_packet;

    if (vtFireGlobal.fire_flag) {
        p1_packet = func_0022FE08(packet);
    }
}

void func_0021D9F8(void) {
    if (vtFireGlobal.fire_flag) {
        func_0022D618();
        func_0022BF18();
    }
}
