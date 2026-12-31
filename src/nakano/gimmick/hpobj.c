#include "nakano/raycrs.h"
#include "sdk/ee_vu0.h"
#include "nakano/gimmick/gimsys.h"
#include "harada/hr_main.h"

extern u32 *HitBlocksList2[32];

f32 ChkHpObj(sceVu0FVECTOR vec, sceVu0FMATRIX mat, u32 *prim) {
    s32 *p_pd;
    sceVu0FVECTOR trans;
    s32 nloop;
    s32 lp0;
    s16 *vp;
    sceVu0FVECTOR vf;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    f32 dist;
    f32 near = 65535.0f;
    sceVu0FVECTOR v[3];
    sceVu0FVECTOR va;
    sceVu0FVECTOR vb;
    sceVu0FVECTOR nor;

    sceVu0FTOI0Vector(vi, vec);
    sceVu0CopyVector(pos, vec);
    if (*prim == 0)
        return near;

    p_pd = (s32 *)prim[1];
    p_pd++;

    ((s32 *)trans)[0] = *p_pd++;
    ((s32 *)trans)[1] = *p_pd++;
    ((s32 *)trans)[2] = *p_pd++;
    trans[3] = 1.0f;

    while (1) {
        s32 read = *p_pd;
        if ((read >> 0x18 & 0xFF) != 0x69) {
            break;
        }
        nloop = read >> 0x10 & 0xFF;
        vp = (s16 *)p_pd + 2;
        for (lp0 = 0; lp0 < 2; lp0++) {
            vi[0] = *vp++;
            vi[1] = *vp++;
            vi[2] = *vp++;
            ee_itof4(vf, vi);
            vf[3] = 1.0f;
            vf[0] += trans[0];
            vf[1] += trans[1];
            vf[2] += trans[2];
            sceVu0ApplyMatrix(v[lp0], mat, vf);
        }

        for (lp0 = 2; lp0 < nloop; lp0++) {
            vi[0] = *vp++;
            vi[1] = *vp++;
            vi[2] = *vp++;
            ee_itof4(vf, vi);
            vf[3] = 1.0f;
            vf[0] += trans[0];
            vf[1] += trans[1];
            vf[2] += trans[2];
            sceVu0ApplyMatrix(v[2], mat, vf);
            sceVu0SubVector(va, v[1], v[0]);
            sceVu0SubVector(vb, v[2], v[1]);
            sceVu0OuterProduct(nor, va, vb);
            sceVu0Normalize(nor, nor);

            if ((lp0 & 1) != 0) {
                nor[0] = -nor[0];
                nor[1] = -nor[1];
                nor[2] = -nor[2];
            }

            if (nor[2] <= 0.0f)
                goto next_vertex;

            dist = -((pos[0] - v[0][0]) * nor[0] + (pos[1] - v[0][1]) * nor[1] + (pos[2] - v[0][2]) * nor[2]) / nor[2];
            if ((lp0 & 1) == 0) {
                if (CalcNClip(v[0], v[1], pos) < 0.0f || CalcNClip(v[1], pos, v[2]) > 0.0f || CalcNClip(pos, v[2], v[0]) < 0.0f)
                    goto next_vertex;
            } else {
                if (CalcNClip(v[0], v[1], pos) > 0.0f || CalcNClip(v[1], pos, v[2]) < 0.0f || CalcNClip(pos, v[2], v[0]) > 0.0f)
                    goto next_vertex;
            }

            if (dist >= 0.0f && dist < near) {
                near = dist;
            }

            next_vertex:
            sceVu0CopyVector(v[0], v[1]);
            sceVu0CopyVector(v[1], v[2]);
        }

        if ((nloop & 1) != 0) {
            vp++;
        }
        p_pd = (s32 *)vp;
        p_pd += 5;

        if ((*p_pd >> 0x18) != 0x69)
            break;
    }

    return near;
}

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
