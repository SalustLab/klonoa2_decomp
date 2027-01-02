#include "nakano/raycrs.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "harada/hr_main.h"

extern u32 *HitBlocksList2[32];

s32 GetHitBlocks2(sceVu0FVECTOR v0, sceVu0FVECTOR v1, HR_HPMK *hpo, sceVu0FMATRIX mat) {
    sceVu0FVECTOR ray;
    sceVu0FVECTOR fw0;
    sceVu0FVECTOR fw1;
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;
    sceVu0FVECTOR vmin;
    sceVu0FVECTOR vmax;
    sceVu0FVECTOR stb; // start block
    sceVu0FVECTOR edb; // end block
    sceVu0IVECTOR vi;
    sceVu0FVECTOR vf;
    f32 lpx;
    f32 lpy;
    f32 lpz;
    s32 cnt;
    f32 gw, gh;
    sceVu0FVECTOR hps;
    sceVu0FMATRIX invm;
    u32 *hpadr;

    sceVu0InversMatrix(invm, mat);
    sceVu0ApplyMatrix(vf0, invm, v0);
    sceVu0ApplyMatrix(vf1, invm, v1);

    sceVu0SubVector(ray, vf1, vf0);
    SETVEC(hps, hpo->xs, hpo->ys, hpo->zs, 1.0f);
    fw0[0] = vf0[0] - hps[0];
    fw0[1] = vf0[1] - hps[1];
    fw0[2] = vf0[2] - hps[2];
    fw1[0] = vf1[0] - hps[0];
    fw1[1] = vf1[1] - hps[1];
    fw1[2] = vf1[2] - hps[2];

    if (fw0[0] > fw1[0]) {
        vmax[0] = fw0[0];
        vmin[0] = fw1[0];
    } else {
        vmax[0] = fw1[0];
        vmin[0] = fw0[0];
    }

    if (fw0[1] > fw1[1]) {
        vmax[1] = fw0[1];
        vmin[1] = fw1[1];
    } else {
        vmax[1] = fw1[1];
        vmin[1] = fw0[1];
    }

    if (fw0[2] > fw1[2]) {
        vmax[2] = fw0[2];
        vmin[2] = fw1[2];
    } else {
        vmax[2] = fw1[2];
        vmin[2] = fw0[2];
    }

    gw = hpo->gsize;
    gh = hpo->gsizey;

    stb[0] = vmin[0] / gw;
    stb[1] = vmin[1] / gh;
    stb[2] = vmin[2] / gw;
    sceVu0FTOI0Vector(vi, stb);
    vi[0] *= hpo->gsize;
    vi[1] *= hpo->gsizey;
    vi[2] *= hpo->gsize;
    sceVu0ITOF0Vector(stb, vi);

    edb[0] = vmax[0] / gw;
    edb[1] = vmax[1] / gh;
    edb[2] = vmax[2] / gw;
    sceVu0FTOI0Vector(vi, edb);
    vi[0] *= hpo->gsize;
    vi[1] *= hpo->gsizey;
    vi[2] *= hpo->gsize;
    sceVu0ITOF0Vector(edb, vi);

    cnt = 0;

    if (stb[0] < 0.0)
        stb[0] = 0.0f;
    if (stb[1] < 0.0)
        stb[1] = 0.0f;
    if (stb[2] < 0.0)
        stb[2] = 0.0f;

    vf[0] = hpo->gsize * hpo->gcntx;
    vf[1] = hpo->gsizey * hpo->gcnty;
    vf[2] = hpo->gsize * hpo->gcntz;
    if (edb[0] >= vf[0])
        edb[0] = vf[0] - gw;
    if (edb[1] >= vf[1])
        edb[1] = vf[1] - gh;
    if (edb[2] >= vf[2])
        edb[2] = vf[2] - gw;

    {
        // The retail build still checks the three grid divisions for zero.
        s32 block0 = (s32)stb[0] / hpo->gsize;
        s32 block1 = (s32)stb[1] / hpo->gsizey;
        s32 block2 = (s32)stb[2] / hpo->gsize;
    }

    stb[0] = hpo->xs;
    stb[1] = hpo->ys;
    stb[2] = hpo->zs;
    edb[0] = hpo->gsize * hpo->gcntx + stb[0];
    edb[1] = hpo->gsizey * hpo->gcnty + stb[1];
    edb[2] = hpo->gsize * hpo->gcntz + stb[2];

    for (lpz = stb[2]; lpz <= edb[2]; lpz += gw) {
        for (lpy = stb[1]; lpy <= edb[1]; lpy += gh) {
            for (lpx = stb[0]; lpx <= edb[0]; lpx += gw) {
                GdCheck(ray[0], fw0[0], lpx, lpx + gw);
                GdCheck(ray[1], fw0[1], lpy, lpy + gh);
                GdCheck(ray[2], fw0[2], lpz, lpz + gw);
                hpadr = hr_hpmk(
                    lpx + gw / 2.0f + hps[0],
                    lpy + gh / 2.0f + hps[1],
                    lpz + gw / 2.0f + hps[2],
                    (u32 *)hpo
                );
                if (hpadr != NULL) {
                    HitBlocksList2[cnt] = hpadr;
                    cnt++;
                }
            }
        }
    }

    return cnt;
}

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

f32 nkGetGimDist(HR_HPMK *hpo, s32 n_prim) {
    s32 i;
    s32 lp0;
    s32 nloop;
    u32 *prim;
    u32 *p_pd;
    sceVu0FVECTOR trans;
    sceVu0FVECTOR vf0;
    sceVu0IVECTOR vi;
    s16 *vp;
    f32 dist = 0.0f;

    for (i = 0; i < n_prim; i++) {
        prim = HitBlocksList2[i];
        if (*prim == 0)
            continue;
        p_pd = (u32 *)prim[1];
        p_pd++;
        ((u32 *)trans)[0] = *p_pd++;
        ((u32 *)trans)[1] = *p_pd++;
        ((u32 *)trans)[2] = *p_pd++;
        trans[3] = 1.0f;

        while (((u8 *)p_pd)[3] == 0x69) {
            nloop = ((u8 *)p_pd)[2];
            vp = (s16 *)p_pd + 2;
            for (lp0 = 0; lp0 < nloop; lp0++) {
                vi[0] = *vp++;
                vi[1] = *vp++;
                vi[2] = *vp++;
                ee_itof4_noreorder(vf0, vi);
                vf0[0] += trans[0];
                vf0[1] += trans[1];
                vf0[2] += trans[2];
                vf0[3] = vf0[0] * vf0[0] + vf0[1] * vf0[1] + vf0[2] * vf0[2];
                if (dist < vf0[3])
                    dist = vf0[3];
            }
            if (nloop & 1)
                vp++;
            p_pd = (u32 *)vp;
            p_pd += 5;
        }
    }

    return ee_sqrt_a2(dist);
}

void nkObjPhInit(GIMWORK *gim) {
    if (gim != NULL) {
        s32 count = nkGetGimList((HR_HPMK *)gim->hpo);
        gim->ph_dist = nkGetGimDist((HR_HPMK *)gim->hpo, count);
    }
}

f32 RayCrsObj(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, HR_HPMK *hpo, sceVu0FMATRIX mat) {
    sceVu0FVECTOR muki, vf;
    s32 lp0;
    f32 near = 65535.0f;
    f32 dist;
    f32 len;
    s32 n_prim;
    sceVu0FMATRIX mmat, lsmat;

    n_prim = nkGetGimList(hpo);
    sceVu0SubVector(muki, vec1, vec0);
    ee_square(vf, muki);
    /* The result in f0 is discarded before normalization. */
    len = ee_sqrt_f0_transfer(vf[0] + vf[1] + vf[2]);
    sceVu0Normalize(vf, muki);
    NorMat(mmat, vf);
    sceVu0ApplyMatrix(vf, mmat, vec0);
    sceVu0MulMatrix(mmat, mmat, mat);
    sceVu0MulMatrix(lsmat, GameGbl.wsm, mat);

    for (lp0 = 0; lp0 < n_prim; lp0++) {
        dist = ChkHpObj(vf, mmat, HitBlocksList2[lp0]);
        if (dist < near)
            near = dist;
    }
    return near;
}

f32 nkObjPolyHit(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox) {
    s32 i;
    f32 dist;
    f32 near = 65535.0f;
    OBJWORK *objw;
    OBJWORK *mbox;
    OBJWORK *klo = GameGbl.klonoa;
    GIMWORK *gim;
    sceVu0FVECTOR vf;

    objw = SysGbl.objwork;
    mbox = NULL;
    for (i = 0; i < SysGbl.n_objw; i++, objw++) {
        if (!objw->gimmick)
            continue;
        gim = (GIMWORK *)objw->gimmick;
        if (gim->ph_dist != 0.0f) {
            f32 ret;

            sceVu0SubVector(vf, objw->posi, klo->posi);
            ee_square_noreorder(vf, vf);
            ret = ee_sqrt(vf[0] + vf[1] + vf[2]);
            if (ret > gim->ph_dist + 48.0f)
                continue;
        }
        dist = RayCrsObj(vec0, vec1, (HR_HPMK *)gim->hpo, gim->hpo_mat);
        if (dist < near) {
            near = dist;
            mbox = objw;
        }
    }
    *movebox = mbox;
    return near;
}
