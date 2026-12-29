#include "okanoyo/okinit.h"
#include "okanoyo/okmain.h"
#include "nakano/main.h"
#include "okanoyo/okprofile.h"
#include "okanoyo/okprint.h"

extern void OkTexAllocInit(s16 tbp);

s32 *pfdatap[6] = {
    &fontDispID,
    &GameGbl.vision,
    NULL,
    &nkDG.opflag,
    &nkDG.map_draw_flag,
    NULL
};
OKDEBDATAEX testdb = {};

void OkMainInit(s32 argc, char *argv[]) {
    char tmp[256];
    char filename[256];
    OKDEBDATAEX *debp;

    OkZakoFuncOn = 1;
    prgBufPtr[0] = NULL;
    okDebData.debp = &testdb;
    debp = okDebData.debp;
    debp->okzcom_mode = 0;

    if ((profileflag & 1) != 0) {
        fontDispID = profile.fontID;
    }
    if ((profileflag & 2) != 0) {
        GameGbl.vision = (profile.menuID & 0xFF00) / 0x1000 * 0xA00
                       + (profile.menuID & 0xFF00) % 0x1000 + (profile.menuID & 0xFF);
    }
    if ((profileflag & 8) != 0) {
        nkDG.opflag = okProfile.kloDmg;
    }
    if ((profileflag & 16) != 0) {
        nkDG.map_draw_flag = okProfile.plnMod;
    }

    OkTexAllocInit(0x3e00);
    OkPrintDataLoad();
    OkDefaultSysInit(640, 224, 16, 8);
    OkHtimeClrAll();
    fontDispID = 0;
    GameGbl.vision = 0x0100;
    debp->zak_com.tetton2_upspd = 0x1600;
    debp->zak_com.tetton2_upmax = 0x5000;
    debp->zak_com.tetton2_dwspd = 0x200;
    debp->zak_com.tetton2_dwmax = 0x5800;
    debp->zak_com.tetton2_mcspd = 0x300;
    debp->zak_com.tetton2_mcmax = 0x3800;
    debp->zak_com.tetton2_count = 0x1a0;
    debp->zak_com.tetton2_ypmax = 0x4f0;
    debp->zak_com.gomgumi_cntmax = 0x40;
    debp->zak_com.gomgumi_ydown = 0x10000;
    debp->zak_com.gomgumi_mdown = 0x10000;
    debp->zak_com.gomgumi_nobih = 0x80000;
    debp->zak_com.trmprn_upspd0 = 0;
    debp->zak_com.trmprn_upspd1 = 0;
    debp->zak_com.jetimo_upspd = 0;
    debp->zak_com.jetimo_acctim = 0x32;
    debp->zak_com.jetimo_livtim = 0;
    debp->zak_com.jetimo_dietim = 0;
    debp->zak_com.klonoa_dwmax = 0;
    debp->zak_com.rocketmuu_pspd = 0;
}
