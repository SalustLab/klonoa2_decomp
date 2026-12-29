#include "ht_bcommon.h"

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_clear;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void htWhichStageSet(s32 gvsn);
extern void htWhichBossSet(s32 vsn);
extern void htBoss04KlonoaControlMain(sceVu0FVECTOR kspd);
extern void htBoss1702KlonoaControlMain(sceVu0FVECTOR kspd);
extern void htBossMeter(void);

void ht_InitGbl(void) {
    ht_g_boss = NULL;
    htInitRand(SysGbl.irqc);
    htWhichStageSet(GameGbl.vision);
}

void ht_InitGblArea(void) {
    htWhichBossSet(GameGbl.vision);
}

void ht_MainGbl(void) {
}

void ht_GblBoss04CalledByKlonoa(sceVu0FVECTOR kspd) {
    if (GameGbl.vision == 0x1800) {
        htBoss04KlonoaControlMain(kspd);
    } else {
        htBoss1702KlonoaControlMain(kspd);
    }
}

s32 ht_CheckBossEnd(void) {
    if (ht_g_boss == NULL) {
        return 0;
    }
    return ht_g_boss->f_clear;
}

void ht_GblDrawScreen(void) {
    if (ht_g_boss != NULL && ht_g_boss->f_meter != 0) {
        htBossMeter();
    }
}
