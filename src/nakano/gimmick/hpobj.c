#include "nakano/gimmick/gimsys.h"
#include "harada/hr_main.h"

extern u32 *HitBlocksList2[32];

s32 nkGetGimList(HR_HPMK *hpo) {
    s32 lpx, lpy, lpz;
    f32 gx, gy, gz;
    s32 cnt;
    u32 *hpadr;

    cnt = 0;
    lpx = 0;
    gx = hpo->xs;
    while (lpx < hpo->gcntx) {
        gy = hpo->ys;
        for (lpy = 0; lpy < hpo->gcnty; ) {
            gz = hpo->zs;
            for (lpz = 0; lpz < hpo->gcntz; ) {
                hpadr = hr_hpmk(gx, gy, gz, (u32 *)hpo);
                if (hpadr != NULL)
                    HitBlocksList2[cnt++] = hpadr;
                lpz++;
                gz += hpo->gsize;
            }
            lpy++;
            gy += hpo->gsizey;
        }
        lpx++;
        gx += hpo->gsize;
    }
    return cnt;
}

extern f32 nkGetGimDist(HR_HPMK *hpo, s32 n_prim);

void nkObjPhInit(GIMWORK *gim) {
    if (gim != NULL) {
        s32 count = nkGetGimList((HR_HPMK *)gim->hpo);
        gim->ph_dist = nkGetGimDist((HR_HPMK *)gim->hpo, count);
    }
}
