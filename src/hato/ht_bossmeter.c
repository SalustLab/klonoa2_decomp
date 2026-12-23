#include "hato.h"
#include "nakano/main.h"

typedef struct {
    u64 tex0;
    s32 px, py;
    s32 gpx, gpy, gpw, gph;
} HT_METER_FIRE;

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    u8 pad3c[0x34];
    s32 hit_max, hit_2nd, tar_dmg, now_dmg;
    s32 bm_mode, bm_sub, bm_counter, bm_chg_dmg;
    s32 f_chuboss, bm_last, bm_len_max, bm_pad00;
    f32 bm_len, bm_len_tar, bm_wid, bm_dd;
    sceVu0FVECTOR bm_color, bm_coltar;
    HT_METER_FIRE tex_fire[16];
} HT_GBL_BOSS;

typedef struct {
    qword_uni *buf;
    qword_uni *dmatag;
    qword_uni *giftag;
    s32 size;
    u32 nloop;
} htGifPacket;

extern HT_GBL_BOSS *ht_g_boss;
extern void htTexEnvSet4(s32 tex, s32 flg);
extern htGifPacket *htGifPacketInit(htGifPacket *pack, qword_uni *buf);
extern void htGifPacketAdd4(htGifPacket *pack, u32 a, u32 b, u32 c, u32 d);
extern void htGifPacketAdd4E(htGifPacket *pack, u32 a, u32 b, u32 c, u32 d);
extern void htNormalVectorFromPos3(sceVu0FVECTOR norm, sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR p2);
extern void htDrawSpriteTex2(s32 sx, s32 sy, s32 ww, s32 hh, u64 tex0, s32 px, s32 py);
extern void htDrawSpriteTex3(s32 sx, s32 sy, s32 ww, s32 hh, u64 tex0, s32 px, s32 py);

void htSetFireTexture(HT_GBL_BOSS *gboss) {
    HT_METER_FIRE *tex;

    tex = &gboss->tex_fire[0];
    tex->tex0 = 0x2004FE05D541A640;
    tex->gpx = 0;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[1];
    tex->tex0 = 0x2004FE25D941A640;
    tex->gpx = 32;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[2];
    tex->tex0 = 0x2004FE85DD41A640;
    tex->gpx = 64;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[3];
    tex->tex0 = 0x2004FEA5DD41A640;
    tex->gpx = 96;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[4];
    tex->tex0 = 0x2004FC45E141A640;
    tex->gpx = 128;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[5];
    tex->tex0 = 0x2004FC65E141A640;
    tex->gpx = 160;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[6];
    tex->tex0 = 0x2004FCC5E141A640;
    tex->gpx = 192;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[7];
    tex->tex0 = 0x2004FCE5E141A640;
    tex->gpx = 224;
    tex->gpy = 56;
    tex->gpw = 32;
    tex->gph = 48;

    tex = &gboss->tex_fire[8];
    tex->tex0 = 0x2004FE466541A640;
    tex->gpx = 344;
    tex->gpy = 216;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[9];
    tex->tex0 = 0x2004FE666541A640;
    tex->gpx = 344;
    tex->gpy = 280;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[10];
    tex->tex0 = 0x2004FEC66541A640;
    tex->gpx = 264;
    tex->gpy = 280;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[11];
    tex->tex0 = 0x2004FEE66541A640;
    tex->gpx = 304;
    tex->gpy = 280;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[12];
    tex->tex0 = 0x2004FD066541A640;
    tex->gpx = 264;
    tex->gpy = 216;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[13];
    tex->tex0 = 0x2004FD266541A640;
    tex->gpx = 304;
    tex->gpy = 216;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[14];
    tex->tex0 = 0x2004FD85E541A640;
    tex->gpx = 296;
    tex->gpy = 56;
    tex->gpw = 40;
    tex->gph = 64;

    tex = &gboss->tex_fire[15];
    tex->tex0 = 0x2004FDA5E541A640;
    tex->gpx = 256;
    tex->gpy = 56;
    tex->gpw = 40;
    tex->gph = 64;
}

static void htCalcColBM(sceVu0FVECTOR norm, sceVu0FMATRIX light_mtx, sceVu0FMATRIX color_mtx,
                        s32 *rr, s32 *gg, s32 *bb, s32 *aa, s32 f_abe) {
    sceVu0FVECTOR tvec, cvec;

    sceVu0ApplyMatrix(tvec, light_mtx, norm);
    sceVu0MulVector(tvec, tvec, tvec);
    sceVu0ApplyMatrix(cvec, color_mtx, tvec);
    sceVu0ClampVector(cvec, cvec, 0.0f, 1.0f);
    if (f_abe) {
        *rr = cvec[0] * 128.0f;
        *gg = cvec[1] * 128.0f;
        *bb = cvec[2] * 128.0f;
        *aa = 64;
    } else {
        *rr = cvec[0] * 255.0f;
        *gg = cvec[1] * 255.0f;
        *bb = cvec[2] * 255.0f;
        *aa = 128;
    }
}

static void htDrawBossMeterN(s32 f_abe, sceVu0FVECTOR org_pos, sceVu0FVECTOR rot, f32 glen, f32 gwid,
                             s32 rotn, sceVu0FMATRIX normal_light, sceVu0FMATRIX light_color) {
    htGifPacket pack0;
    htGifPacket *pp;
    sceVu0FMATRIX lmat, view;
    sceVu0IVECTOR iv[3];
    s32 rr, gg, bb, aa;
    s32 i;
    sceVu0FMATRIX local_light;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR pos[6];
    f32 theta, sin_1, cos_1, len;
    s32 x_max = 6;
    sceVu0FMATRIX mtx = {
        { 600.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 300.0f, 0.0f, 0.0f },
        { 2048.0f, 2048.0f, -25.0f, 1.0f },
        { 0.0f, 0.0f, 1677724.0f, 0.0f }
    };

    htTexEnvSet4(0, f_abe);
    rot[1] = rotn * M_TWOPIf / 256.0f - M_PIf;
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0MulMatrix(local_light, normal_light, lmat);
    sceVu0TransMatrix(lmat, lmat, org_pos);
    sceVu0MulMatrix(view, mtx, lmat);

    len = glen * 0.1f;
    SETVEC(pos[0], 0.0f, 0.0f, 0.0f, 1.0f);
    SETVEC(pos[5], 0.0f, glen, 0.0f, 1.0f);
    SETVEC(pos[1], 0.0f, len, gwid, 1.0f);
    SETVEC(pos[3], 0.0f, glen - len, gwid, 1.0f);
    pos[2][1] = len;
    pos[2][3] = 1.0f;
    pos[4][1] = glen - len;
    pos[4][3] = 1.0f;

    pp = htGifPacketInit(&pack0, SPR_MEM);
    for (i = 0; i < x_max; i++) {
        theta = -M_TWOPIf * (i + 1) / x_max;
        sin_1 = sinf(theta);
        cos_1 = cosf(theta);
        pos[2][0] = gwid * sin_1;
        pos[2][2] = gwid * cos_1;
        pos[4][0] = gwid * sin_1;
        pos[4][2] = gwid * cos_1;

        htNormalVectorFromPos3(norm, pos[0], pos[2], pos[1]);
        htCalcColBM(norm, local_light, light_color, &rr, &gg, &bb, &aa, f_abe);
        sceVu0RotTransPers(iv[0], view, pos[0], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[0][0], iv[0][1], iv[0][2], 0);
        sceVu0RotTransPers(iv[1], view, pos[1], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[1][0], iv[1][1], iv[1][2], 0);
        sceVu0RotTransPers(iv[2], view, pos[2], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[2][0], iv[2][1], iv[2][2], 0);

        htNormalVectorFromPos3(norm, pos[1], pos[2], pos[3]);
        htCalcColBM(norm, local_light, light_color, &rr, &gg, &bb, &aa, f_abe);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[1][0], iv[1][1], iv[1][2], 0);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[2][0], iv[2][1], iv[2][2], 0);
        sceVu0RotTransPers(iv[0], view, pos[3], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[0][0], iv[0][1], iv[0][2], 0);
        sceVu0RotTransPers(iv[1], view, pos[4], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[1][0], iv[1][1], iv[1][2], 0);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[2][0], iv[2][1], iv[2][2], 0);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[0][0], iv[0][1], iv[0][2], 0);

        htNormalVectorFromPos3(norm, pos[5], pos[3], pos[4]);
        htCalcColBM(norm, local_light, light_color, &rr, &gg, &bb, &aa, f_abe);
        sceVu0RotTransPers(iv[2], view, pos[5], 1);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[2][0], iv[2][1], iv[2][2], 0);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[1][0], iv[1][1], iv[1][2], 0);
        htGifPacketAdd4(pp, rr, gg, bb, aa);
        htGifPacketAdd4E(pp, iv[0][0], iv[0][1], iv[0][2], 0);

        pos[1][0] = pos[2][0];
        pos[1][2] = pos[2][2];
        pos[3][0] = pos[4][0];
        pos[3][2] = pos[4][2];
    }

    pp->giftag->u_u64[0] = SCE_GIF_SET_TAG(pp->nloop, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRI, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
    pp->giftag->u_u64[1] = SCE_GS_RGBAQ | SCE_GS_XYZ2 << 4;
    pp->dmatag->u_u32[0] = DMAend | (pp->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pp->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

static void htDrawFire(s32 counter) {
    s32 n = (counter >> 2) & 7;
    s32 x, y;
    HT_METER_FIRE *tex;

    if (ht_g_boss->now_dmg != ht_g_boss->tar_dmg) {
        n += 8;
        x = 572;
        y = 0;
    } else {
        x = 575;
        y = 8;
    }
    tex = &ht_g_boss->tex_fire[n];
    htDrawSpriteTex2(x, y, tex->gpw, tex->gph, tex->tex0, tex->gpx, tex->gpy);
}

void htDrawBossMeter(sceVu0FVECTOR org_pos, sceVu0FVECTOR rot, f32 glen, f32 gwid, f32 dd,
                     sceVu0FVECTOR color0, s32 counter) {
    sceVu0FVECTOR ambient = { 0.3f, 0.3f, 0.3f, 1.0f };
    sceVu0FVECTOR light0 = { 0.0f, -1.0f, 0.0f, 0.0f };
    sceVu0FVECTOR light1 = { 0.0f, 1.0f, 0.0f, 0.0f };
    sceVu0FVECTOR light2 = { 0.0f, 0.0f, 1.0f, 0.0f };
    sceVu0FMATRIX normal_light, light_color;
    sceVu0FVECTOR color1 = { 0.0f, 0.0f, 0.0f, 1.0f };
    sceVu0FVECTOR color2 = { 0.0f, 0.0f, 0.0f, 1.0f };
    sceVu0FVECTOR ambient2 = { 0.3f, 0.3f, 0.3f, 1.0f };
    sceVu0FVECTOR light3 = { 0.0f, 0.0f, -0.5f, 0.0f };
    sceVu0FVECTOR light4 = { 0.0f };
    sceVu0FVECTOR light5 = { 0.0f };
    sceVu0FMATRIX normal_light2, light_color2;
    s32 rotn;

    sceVu0NormalLightMatrix(normal_light, light0, light1, light2);
    sceVu0LightColorMatrix(light_color, color0, color0, color0, ambient);
    sceVu0NormalLightMatrix(normal_light2, light3, light4, light5);
    sceVu0LightColorMatrix(light_color2, color0, color1, color2, ambient2);
    rotn = counter & 0xFF;
    htDrawBossMeterN(0, org_pos, rot, glen, gwid, rotn, normal_light2, light_color2);
    htDrawBossMeterN(1, org_pos, rot, glen, gwid + dd, rotn, normal_light, light_color);
    if (ht_g_boss->f_chuboss == 0) {
        htDrawSpriteTex3(340, 10, 280, 56, 0x2004F8C62541A640, 0, 144);
        htDrawFire(counter);
    } else {
        htDrawSpriteTex3(341, 11, 160, 48, 0x2004F8062141A640, 0, 144);
    }
}

static void htSetDamageParaColLen(HT_GBL_BOSS *gboss) {
    sceVu0FVECTOR color;
    s32 now_dmg = ht_g_boss->now_dmg;
    s32 tar_dmg = ht_g_boss->tar_dmg;
    s32 hit_max = ht_g_boss->hit_max;
    s32 chg_dmg = ht_g_boss->bm_chg_dmg;
    s32 last = ht_g_boss->bm_last;
    s32 len_max = ht_g_boss->bm_len_max;

    if (hit_max - now_dmg <= last) {
        SETVEC(color, 1.0f, 0.0f, 0.0f, 1.0f);
        if (chg_dmg == hit_max) {
            ht_g_boss->bm_len_tar = len_max * (hit_max - tar_dmg) / hit_max;
        } else {
            ht_g_boss->bm_len_tar = len_max * (hit_max - tar_dmg) / (hit_max - chg_dmg);
        }
    } else if (now_dmg < chg_dmg) {
        SETVEC(color, 0.0f, 1.0f, 0.5f, 1.0f);
        ht_g_boss->bm_len_tar = len_max * (chg_dmg - tar_dmg) / chg_dmg;
    } else {
        SETVEC(color, 1.0f, 0.25f, 1.0f, 1.0f);
        if (chg_dmg == hit_max) {
            ht_g_boss->bm_len_tar = len_max * (hit_max - tar_dmg) / hit_max;
        } else {
            ht_g_boss->bm_len_tar = len_max * (hit_max - tar_dmg) / (hit_max - chg_dmg);
        }
    }
    sceVu0CopyVector(ht_g_boss->bm_coltar, color);
    if (ht_g_boss->bm_len_tar < 0.0f)
        ht_g_boss->bm_len_tar = 0.0f;
}

void htSetDamagePara(HT_GBL_BOSS *gboss, s32 now_dmg, s32 hit_max, s32 chg_meter) {
    sceVu0FVECTOR color;

    if (gboss == NULL)
        return;

    gboss->now_dmg = now_dmg;
    gboss->tar_dmg = now_dmg;
    gboss->hit_max = hit_max;
    gboss->bm_chg_dmg = chg_meter;
    gboss->bm_len_max = 260;
    gboss->bm_last = 2;
    gboss->f_chuboss = 0;
    if (ht_g_boss->f_meter == 0) {
        gboss->bm_len = 0.0f;
        gboss->bm_wid = 14.0f;
        gboss->bm_dd = 10.0f;
        gboss->bm_mode = 1;
        gboss->bm_counter = 0;
        SETVEC(color, 0.0f, 0.0f, 0.0f, 1.0f);
        sceVu0CopyVector(ht_g_boss->bm_color, color);
    }
    htSetDamageParaColLen(gboss);
    ht_g_boss->f_meter = 1;
}

void htSetDamageParaCB(HT_GBL_BOSS *gboss, s32 now_dmg, s32 hit_max, s32 chg_meter) {
    sceVu0FVECTOR color;

    if (gboss == NULL)
        return;

    gboss->now_dmg = now_dmg;
    gboss->tar_dmg = now_dmg;
    gboss->hit_max = hit_max;
    gboss->bm_chg_dmg = chg_meter;
    gboss->bm_len_max = 160;
    gboss->bm_last = 1;
    gboss->f_chuboss = 1;
    if (ht_g_boss->f_meter == 0) {
        gboss->bm_len = 0.0f;
        gboss->bm_wid = 14.0f;
        gboss->bm_dd = 10.0f;
        gboss->bm_mode = 1;
        gboss->bm_counter = 0;
        SETVEC(color, 0.0f, 0.0f, 0.0f, 1.0f);
        sceVu0CopyVector(ht_g_boss->bm_color, color);
    }
    htSetDamageParaColLen(gboss);
    ht_g_boss->f_meter = 1;
}

void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 now_dmg) {
    sceVu0FVECTOR tar, now;
    s32 i;
    f32 step, sign;

    if (gboss == NULL)
        return;

    sceVu0CopyVector(tar, ht_g_boss->bm_coltar);
    sceVu0CopyVector(now, ht_g_boss->bm_color);
    for (i = 0; i < 4; i++) {
        if (now[i] != tar[i]) {
            step = tar[i] - now[i] < 0.0f ? -0.0625f : 0.0625f;
            now[i] = step + now[i];
            if (now[i] < 0.0f)
                now[i] = 0.0f;
            if (now[i] > 1.0f)
                now[i] = 1.0f;
            sign = tar[i] - now[i] < 0.0f ? -1.0f : 1.0f;
            if (step * sign < 0.0f)
                now[i] = tar[i];
        }
    }
    sceVu0CopyVector(ht_g_boss->bm_color, now);
    if (gboss->tar_dmg != now_dmg) {
        gboss->tar_dmg = now_dmg;
        htSetDamageParaColLen(gboss);
    }
}

static void htBossMeterInit(HT_GBL_BOSS *gboss) {
    gboss->bm_mode++;
}

static void htBossMeterMain(HT_GBL_BOSS *gboss) {
    if (GameGbl.pause_flag == 0) {
        gboss->bm_counter++;
        if (gboss->bm_len != gboss->bm_len_tar) {
            gboss->bm_counter += 3;
            if (gboss->bm_len < gboss->bm_len_tar) {
                gboss->bm_len += 1.0f;
            } else {
                gboss->bm_len -= 1.0f;
            }
            if (gboss->bm_len == gboss->bm_len_tar) {
                gboss->now_dmg = gboss->tar_dmg;
                htSetDamageParaColLen(gboss);
            }
        }
    }
    if (ht_g_boss->f_chuboss == 0) {
        sceVu0FVECTOR pos = { 310.0f, -240.0f, 770.0f, 1.0f };
        sceVu0FVECTOR rot = { 0.0f, 0.0f, M_PI_2f, 1.0f };
        htDrawBossMeter(pos, rot, gboss->bm_len, 14.0f, 10.0f, gboss->bm_color, gboss->bm_counter);
    } else {
        sceVu0FVECTOR pos = { 210.0f, -240.0f, 770.0f, 1.0f };
        sceVu0FVECTOR rot = { 0.0f, 0.0f, M_PI_2f, 1.0f };
        htDrawBossMeter(pos, rot, gboss->bm_len, 10.0f, 7.0f, gboss->bm_color, gboss->bm_counter);
    }
}

static void htBossMeterNull(HT_GBL_BOSS *gboss) {
}

void (*ObjBossMeterTbl[])(HT_GBL_BOSS *) = {
    htBossMeterNull,
    htBossMeterInit,
    htBossMeterMain,
    NULL
};

void htBossMeter(void) {
    s32 mode = ht_g_boss->bm_mode;

    ObjBossMeterTbl[mode](ht_g_boss);
}
