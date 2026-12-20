#include "kit.h"
#include "taro.h"

typedef struct {
    sceVu0FVECTOR camera_p, camera_zd, camera_yd, camera_rot;
    sceVu0FVECTOR light0, light1, light2, light_rot;
    sceVu0FVECTOR color0, color1, color2, ambient;
    sceVu0FVECTOR obj_trans, obj_rot;
    sceVu0FMATRIX local_world, world_view, view_screen;
    sceVu0FMATRIX normal_light, local_color, local_screen;
    sceVu0FMATRIX local_light, light_color, local_view, screen_local;
    sceVu0FMATRIX view_world, world_local, view_local;
} kitWaveScreenEnv;

typedef struct {
    sceVu0FVECTOR trans, rot;
    sceVu0FVECTOR light0, light1, light2;
    sceVu0FVECTOR color0, color1, color2, ambient, fogcol;
    u8 draw_enable, prim, lod, mmesh;
    u8 basetex, fog, multitex, headtex, headtexval, heightajust, basetexarea;
    f32 planesizex, planesizez, meshsizex, meshsizez, height;
    f32 intervalx, intervalz, radiusx, radiusz, texajust;
    f32 speedx, speedz, shear;
    f32 basetexspeedx, basetexspeedz, multitexspeedx, multitexspeedz;
    f32 random, ajust_h_far, ajust_h_near, ajust_h_val, alphablend;
} kitWaveParam;

typedef struct {
    kitWaveScreenEnv screenenv[20];
    kitWaveParam *param[20];
    u128 table[256];
    sceVu0FVECTOR cbase;
    u32 x_mesh, z_mesh;
    s32 tex_ajust_x, tex_ajust_z;
    f32 tex_scroll_x[20], tex_scroll_z[20];
    u32 param_num, current;
    u64 tex0[3];
    f32 countx, countz, radiusx, radiusz;
    u8 field_63c0[0x70];
    s8 field_6430;
    f32 field_6434, field_6438, field_643c, field_6440;
} kitWaveStruct;

typedef struct {
    u32 vision;
    u8 wave_flag, movie_flag, splash_flag, pause;
    u32 fr, odev, count;
    sceVu0FVECTOR cam_posi, cam_rot;
    kitWaveStruct *kitstruct;
    taroMovieStruct *tarostruct[8];
    void *aostruct;
} vtWaveStruct;

extern vtWaveStruct vtWaveGlobal;

void kitInitWaveTable(u128 *table) {
    s32 i;
    f32 *p = (f32 *)table;
    f32 step = 6.283f / 256.0f;

    for (i = 0; i < 256; i++, p += 4) {
        p[0] = sinf(step * i + (0.01f - (f32)rand() / RAND_MAX * 0.01f)) * 1.5f;
        p[1] = cosf(step * i + (0.01f - (f32)rand() / RAND_MAX * 0.01f)) * 1.5f;
        p[2] = sinf(step * (i + 1)) * 1.5f - sinf(step * i) * 1.5f;
        p[3] = cosf(step * (i + 1)) * 1.5f - cosf(step * i) * 1.5f;
    }
}

u128* kitMovieAddTex(u128 *packet, kitWaveParam *param) {
    kitDMAPACKET *tmp = (kitDMAPACKET *)packet;
    sceGsTex0 tex0;
    vtIDEC_MOVIE *movie;

    *(u64 *)&tex0 = vtWaveGlobal.kitstruct->tex0[1];
    movie = &vtWaveGlobal.tarostruct[6]->movie;

    if (!vtWaveGlobal.pause) {
        vtWaveGlobal.kitstruct->tex_ajust_x -= param->multitexspeedx;
        vtWaveGlobal.kitstruct->tex_ajust_x %= (u32)pow(2, movie->tw) << 4;
        vtWaveGlobal.kitstruct->tex_ajust_z -= param->multitexspeedz;
        vtWaveGlobal.kitstruct->tex_ajust_z %= (u32)pow(2, movie->th) << 4;
    }

    tmp->ul[0] = SET_DMACNT(23);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_DIRECT(23, 0);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(21, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 1, 1, 0, 1, 0, 1, 0, 0), SCE_GIF_PACKED, 1);
    tmp->ad.addr = SCE_GIF_PACKED_AD;
    tmp++;
    tmp->ad.addr = SCE_GS_FRAME_1;
    tmp->ad.data = SCE_GS_SET_FRAME_1(movie->texbp >> 5, movie->texbw, SCE_GS_PSMCT32, 0xF0000000);
    tmp++;
    tmp->ad.addr = SCE_GS_XYOFFSET_1;
    tmp->ad.data = SCE_GS_SET_XYOFFSET(0x6C00, 0x7900);
    tmp++;
    tmp->ad.addr = SCE_GS_SCISSOR_1;
    tmp->ad.data = SCE_GS_SET_SCISSOR(0, (u32)pow(2, movie->tw) - 1, 0, (u32)pow(2, movie->th) - 1);
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    tmp++;
    tmp->ad.addr = SCE_GS_ZBUF_1;
    tmp->ad.data = SCE_GS_SET_ZBUF_1(0x8C, 0xA, 1);
    tmp++;
    tmp->ad.addr = SCE_GS_TEX0_1;
    tmp->ad.data = vtWaveGlobal.kitstruct->tex0[1];
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.addr = SCE_GS_TEX1_1;
    tmp->ad.data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_CLAMP_1;
    tmp->ad.data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_ALPHA_1;
    tmp->ad.data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_FBA_1;
    tmp->ad.data = SCE_GS_SET_FBA_1(0);
    tmp++;
    tmp->ad.addr = SCE_GS_RGBAQ;
    tmp->ad.data = SCE_GS_SET_RGBAQ(128, 128, 128, 128, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_UV;
    tmp->ad.data = SCE_GS_SET_UV(((u32)pow(2, movie->tw) << 4) + 8 + vtWaveGlobal.kitstruct->tex_ajust_x,
                            ((u32)pow(2, movie->th) << 4) + 8 + vtWaveGlobal.kitstruct->tex_ajust_z);
    tmp++;
    tmp->ad.addr = SCE_GS_XYZ3;
    tmp->ad.data = SCE_GS_SET_XYZ3(0x6C00, 0x7900, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_UV;
    tmp->ad.data = SCE_GS_SET_UV(((u32)pow(2, movie->tw) << 4) + ((u32)pow(2, (*(u64 *)&tex0 >> 26) & 0xF) << 4) +
                            8 + vtWaveGlobal.kitstruct->tex_ajust_x,
                            ((u32)pow(2, movie->th) << 4) + ((u32)pow(2, (*(u64 *)&tex0 >> 30) & 0xF) << 4) +
                            8 + vtWaveGlobal.kitstruct->tex_ajust_z);
    tmp++;
    tmp->ad.addr = SCE_GS_XYZ2;
    tmp->ad.data = SCE_GS_SET_XYZ2((0x6C0 + (u32)pow(2, movie->tw)) << 4,
                              (0x790 + (u32)pow(2, movie->th)) << 4, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    tmp++;
    tmp->ad.addr = SCE_GS_FRAME_1;
    tmp->ad.data = (vtWaveGlobal.fr & 1) == 0 ? SCE_GS_SET_FRAME_1(0x46, 10, SCE_GS_PSMCT32, 0xF0000000) :
                                    SCE_GS_SET_FRAME_1(0, 10, SCE_GS_PSMCT32, 0xF0000000);
    tmp++;
    tmp->ad.addr = SCE_GS_XYOFFSET_1;
    tmp->ad.data = (vtWaveGlobal.odev & 1) == 0 ? SCE_GS_SET_XYOFFSET(0x6C00, 0x7908) :
                                      SCE_GS_SET_XYOFFSET(0x6C00, 0x7900);
    tmp++;
    tmp->ad.addr = SCE_GS_SCISSOR_1;
    tmp->ad.data = SCE_GS_SET_SCISSOR(0, 639, 0, 223);
    tmp++;
    tmp->ad.addr = SCE_GS_ZBUF_1;
    tmp->ad.data = SCE_GS_SET_ZBUF_1(0x8C, 0xA, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    return (u128 *)(tmp + 1);
}

u128* kitWaveSetTexEnv(u128 *packet, kitWaveParam *param) {
    kitDMAPACKET *tag = (kitDMAPACKET *)packet;
    kitADDR_DATA *p = (kitADDR_DATA *)(packet + 1);

    tag->ul[0] = SET_DMACNT(7);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_DIRECT(7, 0);
    p->data = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_ALPHA_1;
    p->data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    p++;
    p->addr = SCE_GS_FBA_1;
    p->data = SCE_GS_SET_FBA_1(0);
    p++;
    p->addr = SCE_GS_FOGCOL;
    p->data = (u64)(param->fogcol[0] * 255.0f) | (u64)(param->fogcol[1] * 255.0f) << 8 |
              (u64)(param->fogcol[2] * 255.0f) << 16;
    return (u128 *)(p + 1);
}

u128* kitWaveSetMatrix(u128 *packet, u128 *m1, u128 *m2, u128 *m3) {
    kitDMAPACKET *tag;

    tag = (kitDMAPACKET *)packet;
    tag->ul[0] = SET_DMACNT(1);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = 0;
    tag++;
    tag->ui[0] = SCE_VIF_CODE(0, 0, 5, 0);
    tag->ui[1] = 0;
    tag->ui[2] = SCE_VIF_CODE(0, 0, 0x20, 0);
    tag->ui[3] = 0;
    tag++;
    tag->ul[0] = SET_DMACNT(12);
    tag->ui[2] = SCE_VIF1_SET_STCYCL(4, 4, 0);
    tag->ui[3] = SCE_VIF1_SET_UNPACK(0, 12, 0xC, 0);
    packet[3] = m1[0];
    packet[4] = m1[1];
    packet[5] = m1[2];
    packet[6] = m1[3];
    packet[7] = m2[0];
    packet[8] = m2[1];
    packet[9] = m2[2];
    packet[10] = m2[3];
    packet[11] = m3[0];
    packet[12] = m3[1];
    packet[13] = m3[2];
    packet[14] = m3[3];
    return packet + 15;
}

u64 kitGetMovieClamp(s32 num);

u128* func_00235710(u128 *packet, kitWaveParam *param) {
    kitDMAPACKET *tmp = (kitDMAPACKET *)packet;
    s32 i;
    vtIDEC_MOVIE *movie = &vtWaveGlobal.tarostruct[6]->movie;
    f32 radius1 = vtWaveGlobal.kitstruct->radiusx;
    f32 radius2 = vtWaveGlobal.kitstruct->radiusz;
    f32 countx = vtWaveGlobal.kitstruct->countx;
    f32 countz = vtWaveGlobal.kitstruct->countz;
    f32 *tex_scroll_x = &vtWaveGlobal.kitstruct->tex_scroll_x[vtWaveGlobal.kitstruct->current];
    f32 *tex_scroll_z = &vtWaveGlobal.kitstruct->tex_scroll_z[vtWaveGlobal.kitstruct->current];

    if (!vtWaveGlobal.pause) {
        *tex_scroll_x -= param->basetexspeedx;
        *tex_scroll_z -= param->basetexspeedz;
        *tex_scroll_x = *tex_scroll_x > 1.0f ? *tex_scroll_x - 1.0f : *tex_scroll_x;
        *tex_scroll_x = *tex_scroll_x < 0.0f ? *tex_scroll_x + 1.0f : *tex_scroll_x;
        *tex_scroll_z = *tex_scroll_z > 1.0f ? *tex_scroll_z - 1.0f : *tex_scroll_z;
        *tex_scroll_z = *tex_scroll_z < 0.0f ? *tex_scroll_z + 1.0f : *tex_scroll_z;
    }

    tmp->ul[0] = SET_DMACNT(25);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(12, 25, 0xC, 0);
    tmp++;
    for (i = 1; i < 8; i++) {
        tmp->fl[0] = 0.1f / i;
        tmp->fl[1] = 0.0f;
        tmp->fl[2] = 0.1f / i;
        tmp->fl[3] = tmp->fl[0] * 0.5f;
        tmp++;
    }
    tmp->ui[0] = 19;
    tmp->fl[3] = vtWaveGlobal.kitstruct->field_6434;
    tmp++;
    tmp->ui[0] = 43;
    tmp->fl[3] = 1536.0f;
    tmp++;
    tmp->ui[0] = 79;
    tmp->fl[3] = 2048.0f;
    tmp++;
    tmp->fl[3] = vtWaveGlobal.kitstruct->field_6438;
    tmp++;
    SETVEC(tmp->fl, -param->texajust, -param->texajust, 1.0f, 1.0f);
    tmp++;
    tmp->fl[2] = 255.0f / (vtWaveGlobal.kitstruct->field_6440 - vtWaveGlobal.kitstruct->field_643c);
    tmp->fl[3] = -(vtWaveGlobal.kitstruct->field_643c * 255.0f) /
                 (vtWaveGlobal.kitstruct->field_6440 - vtWaveGlobal.kitstruct->field_643c);
    tmp++;
    tmp->fl[0] = radius1 * 2.0f * param->height * 2.0f;
    tmp->fl[1] = 1.0f / (tmp->fl[0] * tmp->fl[0]);
    tmp->fl[2] = -(f32)param->headtexval;
    tmp->fl[3] = 128.0f;
    tmp++;
    SETVEC(tmp->fl, param->height, 6.283f, 1.0f / 6.283f, 6.283f / 4.0f);
    tmp++;
    SETVEC(tmp->fl, 1608.0f, 1886.0f, 2488.0f, 2230.0f);
    tmp++;
    tmp->ui[0] = 0x200;
    tmp++;
    tmp->ui[0] = 0x2C0;
    tmp->fl[1] = param->meshsizex;
    tmp->fl[2] = param->meshsizez;
    tmp->fl[3] = 0.0f;
    tmp++;
    SETVEC(tmp->fl, radius2, param->intervalx, radius1, param->intervalz);
    tmp++;
    tmp->ui[0] = param->lod;
    tmp->ui[1] = vtWaveGlobal.kitstruct->x_mesh;
    tmp->ui[2] = vtWaveGlobal.kitstruct->z_mesh;
    tmp->ui[3] = 0x8000;
    tmp++;
    SETVEC(tmp->fl, 0.0f, 6.283f, 1.0f / 6.283f, -256.0f);
    tmp++;
    tmp->fl[0] = countx;
    tmp->fl[1] = countz;
    tmp++;
    SETVEC(tmp->fl, vtWaveGlobal.kitstruct->cbase[0], 0.0f, vtWaveGlobal.kitstruct->cbase[2], 1.0f);
    tmp++;
    tmp->fl[0] = 0.0f;
    tmp->fl[1] = 1.0f / (param->ajust_h_near - param->ajust_h_far);
    tmp->fl[2] = param->ajust_h_far;
    if (!param->heightajust) {
        tmp->fl[3] = 0.0f;
    } else {
        tmp->fl[3] = param->ajust_h_val;
    }
    tmp++;
    SETVEC(tmp->fl, *tex_scroll_x, *tex_scroll_z, 0.0f, 0.0f);
    tmp++;

    tmp->ul[0] = SET_DMACNT(7);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(0x200, 7, 0xC, 0);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(5, 0, 0, 0, SCE_GIF_PACKED, 1);
    tmp->ad.addr = SCE_GIF_PACKED_AD;
    tmp++;
    switch (param->basetex) {
        case 2:
            tmp->ad.addr = SCE_GS_TEX0_1;
            tmp->ad.data = SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMCT32, movie->tw, movie->th,
                                          1, 0, 0, 0, 0, 0, 0);
            break;
        case 1:
            tmp->ad.addr = SCE_GS_TEX0_1;
            tmp->ad.data = vtWaveGlobal.kitstruct->tex0[2];
            break;
        case 0:
            tmp->ad.addr = SCE_GS_RGBAQ;
            tmp->ad.data = 0;
            break;
    }
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    tmp++;
    tmp->ad.addr = SCE_GS_ALPHA_1;
    tmp->ad.data = SCE_GS_SET_ALPHA_1(0, 1, 2, 1, (u32)(param->alphablend * 128.0f));
    tmp++;
    tmp->ad.addr = SCE_GS_CLAMP_1;
    tmp->ad.data = kitGetMovieClamp(param->basetexarea);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(0, 1 - param->headtex, 1,
                                    SCE_GS_SET_PRIM(param->prim, 1, param->basetex ? 1 : 0, param->fog, 1, 0, 0, 0, 0),
                                    SCE_GIF_PACKED, 3);
    tmp->ad.addr = 0x412;
    tmp++;

    tmp->ul[0] = SET_DMACNT(7);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(0x200 + 0x13, 7, 0xC, 0);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(5, 0, 0, 0, SCE_GIF_PACKED, 1);
    tmp->ad.addr = SCE_GIF_PACKED_AD;
    tmp++;
    tmp->ad.addr = SCE_GS_TEX0_1;
    tmp->ad.data = vtWaveGlobal.kitstruct->tex0[0];
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL);
    tmp++;
    tmp->ad.addr = SCE_GS_ALPHA_1;
    tmp->ad.data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_CLAMP_1;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(0, 1, 1, SCE_GS_SET_PRIM(param->prim, 1, 1, param->fog, 1, 0, 0, 0, 0),
                                    SCE_GIF_PACKED, 3);
    tmp->ad.addr = 0x412;
    tmp++;

    tmp->ul[0] = SET_DMACNT(7);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(0x2C0, 7, 0xC, 0);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(5, 0, 0, 0, SCE_GIF_PACKED, 1);
    tmp->ad.addr = SCE_GIF_PACKED_AD;
    tmp++;
    switch (param->basetex) {
        case 2:
            tmp->ad.addr = SCE_GS_TEX0_1;
            tmp->ad.data = SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMCT32, movie->tw, movie->th,
                                          1, 0, 0, 0, 0, 0, 0);
            break;
        case 1:
            tmp->ad.addr = SCE_GS_TEX0_1;
            tmp->ad.data = vtWaveGlobal.kitstruct->tex0[2];
            break;
        case 0:
            tmp->ad.addr = SCE_GS_RGBAQ;
            tmp->ad.data = 0;
            break;
    }
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    tmp++;
    tmp->ad.addr = SCE_GS_ALPHA_1;
    tmp->ad.data = SCE_GS_SET_ALPHA_1(0, 1, 2, 1, (u32)(param->alphablend * 128.0f));
    tmp++;
    tmp->ad.addr = SCE_GS_CLAMP_1;
    tmp->ad.data = kitGetMovieClamp(param->basetexarea);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(0, 1 - param->headtex, 1,
                                    SCE_GS_SET_PRIM(param->prim, 1, param->basetex ? 1 : 0, param->fog, 1, 0, 0, 0, 0),
                                    SCE_GIF_PACKED, 3);
    tmp->ad.addr = 0x412;
    tmp++;

    tmp->ul[0] = SET_DMACNT(7);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(0x2C0 + 0x13, 7, 0xC, 0);
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(5, 0, 0, 0, SCE_GIF_PACKED, 1);
    tmp->ad.addr = SCE_GIF_PACKED_AD;
    tmp++;
    tmp->ad.addr = SCE_GS_TEX0_1;
    tmp->ad.data = vtWaveGlobal.kitstruct->tex0[0];
    tmp++;
    tmp->ad.addr = SCE_GS_TEXFLUSH;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.addr = SCE_GS_TEST_1;
    tmp->ad.data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGEQUAL);
    tmp++;
    tmp->ad.addr = SCE_GS_ALPHA_1;
    tmp->ad.data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    tmp++;
    tmp->ad.addr = SCE_GS_CLAMP_1;
    tmp->ad.data = 0;
    tmp++;
    tmp->ad.data = SCE_GIF_SET_TAG(0, 1, 1, SCE_GS_SET_PRIM(param->prim, 1, 1, param->fog, 1, 0, 0, 0, 0),
                                    SCE_GIF_PACKED, 3);
    tmp->ad.addr = 0x412;
    tmp++;

    return (u128 *)tmp;
}

u128* kitWaveSetWaveTable(u128 *packet, u128 *table) {
    kitDMAPACKET *tag;

    tag = (kitDMAPACKET *)packet;
    tag->ul[0] = SET_DMAREF2(128, table);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_UNPACK(0x50, 128, 0xC, 0);
    tag++;
    tag->ul[0] = SET_DMAREF2(128, table + 128);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_UNPACK(0xD0, 128, 0xC, 0);
    return (u128 *)(tag + 1);
}

extern u8 D_32F6D0[];
extern u8 D_330728[];

u128* func_002360B0(u128 *packet) {
    kitDMAPACKET *tmp = (kitDMAPACKET *)packet;
    u32 size = ((u32)D_330728 - (u32)D_32F6D0) >> 4;

    tmp->ul[0] = SET_DMAREF2(size, D_32F6D0);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_FLUSH(0);
    tmp++;
    tmp->ul[0] = SET_DMACNT(0);
    tmp->ui[2] = SCE_VIF_CODE(0, 0, 0x15, 0);
    tmp->ui[3] = SCE_VIF1_SET_FLUSH(0);
    return (u128 *)(tmp + 1);
}

void kitMakeLocalMatrix(kitWaveScreenEnv *env) {
    sceVu0FMATRIX m;

    sceVu0MulMatrix(m, env->world_view, env->local_world);
    sceVu0CopyMatrix(env->local_view, m);
    sceVu0CopyMatrix(env->view_screen, GameGbl.vsm);
    sceVu0MulMatrix(env->local_screen, GameGbl.vsm, m);
}

void sceVu0RotCameraMatrix(sceVu0FMATRIX m, sceVu0FVECTOR p, sceVu0FVECTOR zd, sceVu0FVECTOR yd, sceVu0FVECTOR rot) {
    sceVu0FMATRIX r;
    sceVu0FVECTOR z, y, pos;

    sceVu0UnitMatrix(r);
    sceVu0RotMatrixX(r, r, rot[0]);
    sceVu0RotMatrixY(r, r, rot[1]);
    sceVu0RotMatrixZ(r, r, rot[2]);
    sceVu0ApplyMatrix(z, r, zd);
    sceVu0ApplyMatrix(y, r, yd);
    sceVu0ApplyMatrix(pos, r, p);
    sceVu0CameraMatrix(m, pos, z, y);
}

void kitScreenEnvInitialize(kitWaveScreenEnv *env, kitWaveParam *param) {
    sceVu0FMATRIX m, rot;
    sceVu0FVECTOR l0, l1, l2;

    *(u128 *)env->obj_trans = *(u128 *)param->trans;
    *(u128 *)env->obj_rot = *(u128 *)param->rot;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrix(env->local_world, m, env->obj_rot);
    SETVEC(env->light_rot, 0.0f, 0.0f, 0.0f, 0.0f);
    sceVu0UnitMatrix(rot);
    sceVu0RotMatrixX(rot, rot, env->light_rot[0]);
    sceVu0RotMatrixY(rot, rot, env->light_rot[1]);
    sceVu0RotMatrixZ(rot, rot, env->light_rot[2]);
    *(u128 *)env->light0 = *(u128 *)param->light0;
    *(u128 *)env->light1 = *(u128 *)param->light1;
    *(u128 *)env->light2 = *(u128 *)param->light2;
    sceVu0ApplyMatrix(l0, rot, env->light0);
    sceVu0ApplyMatrix(l1, rot, env->light1);
    sceVu0ApplyMatrix(l2, rot, env->light2);
    sceVu0NormalLightMatrix(env->normal_light, l0, l1, l2);
    env->normal_light[3][3] = 1.0f;
    *(u128 *)env->color0 = *(u128 *)param->color0;
    *(u128 *)env->color1 = *(u128 *)param->color1;
    *(u128 *)env->color2 = *(u128 *)param->color2;
    *(u128 *)env->ambient = *(u128 *)param->ambient;
    sceVu0LightColorMatrix(env->light_color, env->color0, env->color1, env->color2, env->ambient);
    sceVu0MulMatrix(env->local_light, env->normal_light, env->local_world);
    sceVu0TransMatrix(env->local_world, env->local_world, env->obj_trans);
    sceVu0CopyMatrix(env->view_screen, GameGbl.vsm);
}

u128* kitDrawGrid(u128 *packet, kitWaveScreenEnv *screenenv) {
    sceVu0FVECTOR x, y, z, origin;
    sceVu0IVECTOR ix, iy, iz, io;
    sceVu0FMATRIX m, unit;
    kitDMAPACKET *tag;
    kitADDR_DATA *p;

    sceVu0UnitMatrix(m);
    sceVu0UnitMatrix(unit);
    sceVu0TransMatrix(m, m, screenenv->obj_trans);
    sceVu0MulMatrix(m, screenenv->world_view, m);
    sceVu0MulMatrix(m, GameGbl.vsm, m);

    SETVEC(origin, 0.0f, 0.0f, 0.0f, 1.0f);
    SETVEC(x, 300.0f, 0.0f, 0.0f, 1.0f);
    SETVEC(y, 0.0f, 300.0f, 0.0f, 1.0f);
    SETVEC(z, 0.0f, 0.0f, 300.0f, 1.0f);

    tag = (kitDMAPACKET *)packet;
    tag->ul[0] = SET_DMACNT(10);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(10, 0);
    p = (kitADDR_DATA *)(packet + 1);

    sceVu0ApplyMatrix(origin, m, origin);
    sceVu0ApplyMatrix(x, m, x);
    sceVu0ApplyMatrix(y, m, y);
    sceVu0ApplyMatrix(z, m, z);
    origin[3] = 1.0f / origin[3];
    x[3] = 1.0f / x[3];
    y[3] = 1.0f / y[3];
    z[3] = 1.0f / z[3];
    origin[0] *= origin[3];
    origin[1] *= origin[3];
    origin[2] *= origin[3];
    x[0] *= x[3];
    x[1] *= x[3];
    x[2] *= x[3];
    y[0] *= y[3];
    y[1] *= y[3];
    y[2] *= y[3];
    z[0] *= z[3];
    z[1] *= z[3];
    z[2] *= z[3];

    sceVu0FTOI4Vector(io, origin);
    io[2] >>= 4;
    sceVu0FTOI4Vector(ix, x);
    ix[2] >>= 4;
    sceVu0FTOI4Vector(iy, y);
    iy[2] >>= 4;
    sceVu0FTOI4Vector(iz, z);
    iz[2] >>= 4;

    p->data = SCE_GIF_SET_TAG(9, 1, 1, SCE_GS_PRIM_LINE, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = SCE_GS_SET_RGBAQ(255, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(io[0], io[1], io[2]);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(ix[0], ix[1], ix[2]);
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = SCE_GS_SET_RGBAQ(0, 255, 0, 0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(io[0], io[1], io[2]);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(iy[0], iy[1], iy[2]);
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = SCE_GS_SET_RGBAQ(0, 0, 255, 0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(io[0], io[1], io[2]);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(iz[0], iz[1], iz[2]);
    return (u128 *)(p + 1);
}

u128* kitMovieDraw(u128 *tmp, u32 offx, u32 offy, u32 lx, u32 ly, s32 movieNo) {
    kitDMAPACKET *tag = (kitDMAPACKET *)tmp;
    kitADDR_DATA *p = (kitADDR_DATA *)tmp;

    if (vtWaveGlobal.tarostruct[movieNo] == NULL) {
        return tmp;
    }

    tag->ul[0] = SET_DMACNT(11);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(11, 0);
    p++;
    p->data = SCE_GIF_SET_TAG(10, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 1, 1, 0, 0, 0, 1, 0, 0), SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p++;
    p->addr = SCE_GS_TEX0_1;
    p->data = SCE_GS_SET_TEX0(vtWaveGlobal.tarostruct[movieNo]->movie.texbp, vtWaveGlobal.tarostruct[movieNo]->movie.texbw,
                              SCE_GS_PSMCT32, vtWaveGlobal.tarostruct[movieNo]->movie.tw,
                              vtWaveGlobal.tarostruct[movieNo]->movie.th, 1, 1, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(8, 8);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(offx, offy, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(((u32)pow(2, vtWaveGlobal.tarostruct[movieNo]->movie.tw) << 4) + 8,
                            ((u32)pow(2, vtWaveGlobal.tarostruct[movieNo]->movie.th) << 4) + 8);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(offx + lx, offy + ly, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    return (u128 *)(p + 1);
}

void kitDrawMeshClip(kitWaveScreenEnv *screenenv, kitWaveParam *param) {
    s32 i, j;
    sceVu0FMATRIX m2;
    f32 x_mesh_min, x_mesh_max, z_mesh_min, z_mesh_max;
    f32 w;
    sceVu0FVECTOR v_tmp[2], v_max, v_min, cmax, cmin, cbbox[8];

    v_tmp[0][0] = param->planesizex;
    v_tmp[0][1] = 0.0f;
    v_tmp[0][2] = param->planesizez;
    w = 1.0f;
    v_tmp[1][0] = -v_tmp[0][0];
    v_tmp[1][1] = 0.0f;
    v_tmp[1][2] = -v_tmp[0][2];
    v_tmp[0][3] = w;
    v_tmp[1][3] = w;
    v_max[0] = v_tmp[0][0] > v_tmp[1][0] ? v_tmp[0][0] : v_tmp[1][0];
    v_max[2] = v_tmp[0][2] > v_tmp[1][2] ? v_tmp[0][2] : v_tmp[1][2];
    v_min[0] = v_tmp[0][0] < v_tmp[1][0] ? v_tmp[0][0] : v_tmp[1][0];
    v_min[2] = v_tmp[0][2] < v_tmp[1][2] ? v_tmp[0][2] : v_tmp[1][2];

    sceVu0UnitMatrix(m2);
    SETVEC(cbbox[0], 1000.0f, 1000.0f, 800.0f, 1.0f);
    SETVEC(cbbox[1], -1000.0f, 1000.0f, 800.0f, 1.0f);
    SETVEC(cbbox[2], -1000.0f, -1000.0f, 800.0f, 1.0f);
    SETVEC(cbbox[3], 1000.0f, -1000.0f, 800.0f, 1.0f);
    SETVEC(cbbox[4], 4000.0f, 4000.0f, 12000.0f, 1.0f);
    SETVEC(cbbox[5], -4000.0f, 4000.0f, 12000.0f, 1.0f);
    SETVEC(cbbox[6], -4000.0f, -4000.0f, 12000.0f, 1.0f);
    SETVEC(cbbox[7], 4000.0f, -4000.0f, 12000.0f, 1.0f);
    for (i = 0; i < 8; i++) {
        sceVu0ApplyMatrix(cbbox[i], screenenv->view_local, cbbox[i]);
        cbbox[i][3] = 1.0f;
    }

    *(u128 *)cmax = *(u128 *)cbbox[0];
    *(u128 *)cmin = *(u128 *)cbbox[0];
    for (i = 1; i < 8; i++) {
        for (j = 0; j < 3; j += 2) {
            cmax[j] = cmax[j] > cbbox[i][j] ? cmax[j] : cbbox[i][j];
            cmin[j] = cmin[j] < cbbox[i][j] ? cmin[j] : cbbox[i][j];
        }
    }
    cmax[1] = cmin[1] = 0.0f;
    cmax[3] = cmin[3] = 1.0f;
    cmin[0] = cmin[0] < v_min[0] ? v_min[0] : cmin[0];
    cmin[2] = cmin[2] < v_min[2] ? v_min[2] : cmin[2];
    cmax[0] = cmax[0] > v_max[0] ? v_max[0] : cmax[0];
    cmax[2] = cmax[2] > v_max[2] ? v_max[2] : cmax[2];
    if (cmin[0] > cmax[0]) {
        cmin[0] = cmax[0];
    }
    if (cmin[2] > cmax[2]) {
        cmin[2] = cmax[2];
    }

    x_mesh_min = cmin[0] / (param->meshsizex * 0.1f);
    z_mesh_min = cmin[2] / (param->meshsizez * 0.1f);
    x_mesh_max = cmax[0] / (param->meshsizex * 0.1f);
    z_mesh_max = cmax[2] / (param->meshsizez * 0.1f);
    vtWaveGlobal.kitstruct->z_mesh = (s32)(x_mesh_max - x_mesh_min) + 16;
    vtWaveGlobal.kitstruct->x_mesh = (s32)(z_mesh_max - z_mesh_min) + 16;
    vtWaveGlobal.kitstruct->cbase[0] = ((s32)x_mesh_min - 8) * 0.1f;
    vtWaveGlobal.kitstruct->cbase[2] = ((s32)z_mesh_min - 8) * 0.1f;
}

u128* func_00236EE0(u128 *tmp, u32 offx, u32 offy, u32 lx, u32 ly, u64 tex0, u32 u, u32 v,
                    u32 abe, u64 alpha, u64 color) {
    kitDMAPACKET *tag = (kitDMAPACKET *)tmp;
    kitADDR_DATA *p = (kitADDR_DATA *)tmp;

    tag->ul[0] = SET_DMACNT(13);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(13, 0);
    p++;
    p->data = SCE_GIF_SET_TAG(12, 1, 1, 0x11E | (abe << 6), SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p++;
    p->addr = SCE_GS_TEX0_1;
    p->data = tex0;
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = color;
    p++;
    p->addr = SCE_GS_ALPHA_1;
    p->data = alpha;
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(8, 8);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(offx, offy, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV((u << 4) + 8, (v << 4) + 8);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(offx + lx, offy + ly, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    return (u128 *)(p + 1);
}

void kitMakeLocalMatrixInv(kitWaveScreenEnv *env) {
    sceVu0InversMatrix(env->view_world, env->world_view);
    sceVu0InversMatrix(env->world_local, env->local_world);
    sceVu0InversMatrix(env->view_local, env->local_view);
}

void kitSetCounterParam(kitWaveStruct *env, s32 num) {
    if (!vtWaveGlobal.wave_flag || vtWaveGlobal.kitstruct->param_num < num) {
        return;
    }

    env->current = num;
    env->countx = vtWaveGlobal.count / vtWaveGlobal.kitstruct->param[num]->speedx + 1000.0f;
    env->countz = vtWaveGlobal.count / vtWaveGlobal.kitstruct->param[num]->speedz + 1000.0f;
    env->radiusx = vtWaveGlobal.kitstruct->param[num]->radiusx +
                   sinf(vtWaveGlobal.count / 60.0f) * 2.0f * vtWaveGlobal.kitstruct->param[num]->random * 2.0f;
    env->radiusz = vtWaveGlobal.kitstruct->param[num]->radiusz;
}

u128* kitDrawWaveHeight(u128 *packet, sceVu0FVECTOR *vec, s32 num) {
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;
    sceVu0IVECTOR iv;
    kitDMAPACKET *tag;
    kitADDR_DATA *p;

    sceVu0UnitMatrix(m);
    sceVu0CopyMatrix(m, vtWaveGlobal.kitstruct->screenenv[num].local_screen);
    tag = (kitDMAPACKET *)packet;
    tag->ul[0] = SET_DMACNT(4);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(4, 0);
    p = (kitADDR_DATA *)(packet + 1);

    sceVu0ApplyMatrix(v, m, *vec);
    v[3] = 1.0f / v[3];
    v[0] *= v[3];
    v[1] *= v[3];
    v[2] *= v[3];
    sceVu0FTOI4Vector(iv, v);
    iv[2] >>= 4;

    p->data = SCE_GIF_SET_TAG(3, 1, 1, SCE_GS_PRIM_SPRITE, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = SCE_GS_SET_RGBAQ(255, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(iv[0], iv[1], iv[2]);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(iv[0] + 32, iv[1] + 32, iv[2]);
    return (u128 *)(p + 1);
}

s32 kitGetWaveDrawFlag(s32 num) {
    if (!vtWaveGlobal.wave_flag) {
        return -1;
    }
    if (num < vtWaveGlobal.kitstruct->param_num) {
        return vtWaveGlobal.kitstruct->param[num]->draw_enable;
    }
    return -1;
}

s32 kitWaveDrawEnable(s32 num) {
    if (!vtWaveGlobal.wave_flag) {
        return -1;
    }
    if (num >= vtWaveGlobal.kitstruct->param_num) {
        return -1;
    }
    vtWaveGlobal.kitstruct->param[num]->draw_enable = 1;
    return 1;
}

s32 kitWaveDrawDisable(s32 num) {
    if (!vtWaveGlobal.wave_flag) {
        return -1;
    }
    if (num >= vtWaveGlobal.kitstruct->param_num) {
        return -1;
    }
    vtWaveGlobal.kitstruct->param[num]->draw_enable = 0;
    return 1;
}

u64 kitGetMovieClamp(s32 num) {
    vtIDEC_MOVIE *movie = &vtWaveGlobal.tarostruct[6]->movie;

    switch (num) {
        case 1:
            return SCE_GS_SET_CLAMP_1(3, 0, pow(2, movie->tw - 1) - 1, 0,
                                      0, 0);
        case 2:
            return SCE_GS_SET_CLAMP_1(3, 0, pow(2, movie->tw - 1) - 1, pow(2, movie->tw - 1),
                                      0, 0);
        case 3:
            return SCE_GS_SET_CLAMP_1(3, 3, pow(2, movie->tw - 1) - 1, 0,
                                      pow(2, movie->th - 1) - 1, 0);
        case 4:
            return SCE_GS_SET_CLAMP_1(3, 3, pow(2, movie->tw - 1) - 1, 0,
                                      pow(2, movie->th - 1) - 1, pow(2, movie->th - 1));
        case 5:
            return SCE_GS_SET_CLAMP_1(3, 3, pow(2, movie->tw - 1) - 1, pow(2, movie->tw - 1),
                                      pow(2, movie->th - 1) - 1, 0);
        case 6:
            return SCE_GS_SET_CLAMP_1(3, 3, pow(2, movie->tw - 1) - 1, pow(2, movie->tw - 1),
                                      pow(2, movie->th - 1) - 1, pow(2, movie->th - 1));
        case 0:
        default:
            return 0;
    }
}

inline void kitCalcWaveHeight(sceVu0FVECTOR *vec_new, sceVu0FVECTOR *vec_org, s32 num) {
    sceVu0FVECTOR v;
    f32 cos_val, sin_val;

    sceVu0ApplyMatrix(*vec_new, vtWaveGlobal.kitstruct->screenenv[num].world_local, *vec_org);
    sceVu0ApplyMatrix(v, vtWaveGlobal.kitstruct->screenenv[num].world_local, *vec_org);
    (*vec_new)[0] = (*vec_new)[0] * vtWaveGlobal.kitstruct->param[num]->intervalx + vtWaveGlobal.kitstruct->countx;
    (*vec_new)[1] = 0.0f;
    (*vec_new)[2] = (*vec_new)[2] * vtWaveGlobal.kitstruct->param[num]->intervalz + vtWaveGlobal.kitstruct->countz;
    (*vec_new)[3] = 1.0f;

    cos_val = cosf((*vec_new)[0]) * vtWaveGlobal.kitstruct->radiusx;
    sin_val = sinf((*vec_new)[0]) * vtWaveGlobal.kitstruct->radiusz;
    (*vec_new)[0] = v[0] - sin_val;
    (*vec_new)[1] = cos_val;
    cos_val = cosf((*vec_new)[2]) * vtWaveGlobal.kitstruct->radiusx;
    sin_val = sinf((*vec_new)[2]) * vtWaveGlobal.kitstruct->radiusz;
    (*vec_new)[1] = cos_val + (*vec_new)[1];
    (*vec_new)[2] = v[2] - sin_val;
    (*vec_new)[2] = vtWaveGlobal.kitstruct->param[num]->height * (*vec_new)[2];
}

inline f32 kitGetWaveHeight(sceVu0FVECTOR *vec) {
    sceVu0FVECTOR v;

    if (!vtWaveGlobal.wave_flag) {
        return 0.0f;
    }

    kitCalcWaveHeight(&v, vec, vtWaveGlobal.kitstruct->current);
    sceVu0ApplyMatrix(v, vtWaveGlobal.kitstruct->screenenv[vtWaveGlobal.kitstruct->current].local_world, v);
    return v[1];
}
