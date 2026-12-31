// Unknown filename
#include "hoshino/h_movie.h"

// hMovSync reads the status word at mV + 0x20. hMovRun sets it at 0x002DA1D8.
struct MovieState {
    hMOVDATA source;
    s32 cdStat;
};

MovieState MovData = {};
static s32 movieStep = 0;
MovieState *mV = NULL;

extern "C" {

#include "hoshino/h_cdvd.h"
#include "hoshino/h_sound.h"
#include "nakano/gssub.h"
#include "okanoyo/okio.h"

struct MovieSound;
extern MovieSound D_3D94D8;
s32 func_002FD9F8(MovieSound *);
s32 func_002FDA88(MovieSound *);
s32 func_002FDD38(MovieSound *, f32, s32);
s32 func_002FDDF8(MovieSound *);
s32 func_002FF5F8(u8 *, u32, s32, s32, f32);
s32 func_002FF6B0(s32);
s32 func_002FF720();

s32 hMovSync() {
    return mV->cdStat;
}

s32 func_002DA068(s32 id) {
    hMOVDATA *file = &mV->source;
    file += id;
    return file->file.lsn;
}

void func_002DA080(s32 sector, u32 size, void *buf) {
    mV->cdStat = 0;
    hCdCuePush(sector, (s32)size / 2048, (s32)buf, CDREAD_DATA, cD->eeCnt);
}

void hMovStart() {
    s32 result;
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, 0);
    sceGsSetDefDBuffDc(&GameGbl.db, SCE_GS_PSMCT32, 640, 448, 0, SCE_GS_PSMZ24, SCE_GS_CLEAR);
    // The two 0x28-byte display environments start at GameGbl + 0x10.
    struct Display {
        u128 header;
        nkGsDispEnv first, second;
    };
    GameGbl.db.draw02.frame2.FBP = GameGbl.db.draw01.frame1.FBP =
        ((Display *)&GameGbl)->second.dispfb.FBP = 0x8C;
    hSndSetMVol(1.0f);
    u8 *buf = (u8 *)getBuff(1, 0x600040, NULL, &result);
    buf = (u8 *)(((u32)buf + 63) & ~63);
    func_002FD9F8(&D_3D94D8);
    func_002FF5F8(buf, 0x600000, 0, 0x3900, 0.708f);
}

void func_002DA1A0() {
    func_002FDA88(&D_3D94D8);
}

s32 hMovRun() {
    if (hCdReadSync())
        mV->cdStat = 1;
    s32 frame = func_002FF720();
    if (frame < 0)
        frame = 0;
    s32 done = func_002FF6B0(0);
    func_002FDDF8(&D_3D94D8);
    if (done) {
        freeBuff(1, 0x600040, NULL);
        func_002FDD38(&D_3D94D8, 0.0f, 0);
        return -1;
    }
    return frame < 0 ? 0 : frame;
}


void hMovInit() {
    mV = &MovData;
    sceCdDiskReady(0);
    while (!sceCdSearchFile(&mV->source.file, "\\SR.SMV;1"));
}

s32 hMovRunTest() {
    // Only this switch writes movieStep, which starts at zero.
    s32 frame;
    switch (movieStep) {
    case 0:
        hMovStart();
        movieStep++;
        frame = 0;
        break;
    case 1:
        while (!sceGsSyncV(0));
        movieStep++;
        // Fall through to the first frame.
    case 2:
        DPUT_T0_COUNT(0);
        frame = hMovRun();
        if (frame == -1) {
            movieStep = 0;
        }
        while (DGET_T0_COUNT() < 300);
        break;
    }
    return frame;
}

}
