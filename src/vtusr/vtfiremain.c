#include "common.h"
#include "gbl.h"
#include "sdk/eekernel.h"
#include "taro/taro_movie.h"
#include "kit/kitwave.h"

/* Retail stores the palette flag at +0x14 and the movie pointers at +0x20. */
typedef struct {
    u32 vision;
    u8 fire_flag;
    u8 pause;
    u32 fr;
    u32 odev;
    u32 count;
    u8 sent;
    void *renderers[2];
    vtIDEC_MOVIE *movie[2];
} FireState;

extern FireState vtFireGlobal;
extern u8 D_3BB130[4][64];
extern u128 D_3BB270[];
extern u128 *p1_packet;

extern s32 func_0023A378(vtIDEC_MOVIE *, s32);
extern u128 *func_00233660(u128 *, u128 *, u32);

extern u128 *func_0022FE08(u128 *packet);
extern void func_0022D618(void);
extern void func_0022BF18(void);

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
