#include "kitfire.h"
#include "okanoyo/okio.h"
#include "sdk/eeregs.h"
#include "sdk/ee_vu0.h"

extern kitFireStruct *D_3FBE40;

void func_0022F228(void);
void func_0022CED0(void);
extern void kitVu0ViewClipMatrix(sceVu0FMATRIX vc, f32 scrw, f32 scrh, f32 scrz, f32 zmin, f32 zmax);

extern f32 kitVu0InnerProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
extern void kitSetBaseVec(kitFireStruct *env);
extern void kitSetInversBaseVec(kitFireStruct *env);
extern void func_002322D8(kitFireStruct *env, s32 *turn, s32 max);
extern u8 D_3FBE38[8];

void func_0022DDC8(kitFireParam *param, u8 *alpha);
void func_0022DF58(kitFireParam *param, u8 *alpha);
void func_0022E0E8(kitFireParam *param, u8 *alpha);
void func_0022E278(kitFireParam *param, u8 *alpha);
void func_0022E408(kitFireParam *param, u8 *alpha);
void func_0022E5B8(kitFireParam *param, u8 *alpha);
void func_0022E768(kitFireParam *param, u8 *alpha);
void func_0022E918(kitFireParam *param, u8 *alpha);
void func_0022EAC8(kitFireParam *param, s32 num_base);
void func_0022F290(kitFireParam *param, f32 *inner);

extern kitFireStruct *kitfirestructGBL;

/* Retail 0x0022C3A8 resets the vertex count, packet index and two scratchpad cursors. */
extern u32 D_3FC4E4;
extern u8 D_3FC4E8;
extern u8 D_3FC4E9;
extern u8 D_3FC4EA;
extern kitDMAPACKET *D_3FC4EC;
extern kitDMAPACKET *D_3FC4F0;

u8 *func_0022CBF8(u8 *packet, u8 *pos, u8 *data);
extern u8 *Init_CarSel_White(u8 *packet, s32 type);
void func_0022C818(void);

void func_0022BF18(void) {
    while (*D2_CHCR & 0x100) {
    }
}

void func_0022BF48(void *packet, u32 size) {
    u32 address = (u32)packet;
    if (address & 0x70000000) {
        address = (address & 0x0FFFFFFF) | 0x80000000;
    }
    while (*D2_CHCR & 0x100) {
    }
    if (size) {
        *D2_MADR = address;
        *D2_QWC = size >> 4;
        *D2_CHCR = 0x100;
    }
}

void func_0022BFC8(void) {
    while (*D8_CHCR & 0x100) {
    }
}

void func_0022BFF8(void) {
    while (*D9_CHCR & 0x100) {
    }
}

void func_0022C028(u16 *ipu, u8 gs[][4]) {
    s32 i;
    u32 red, green, blue, alpha;

    for (i = 0; i < 16; i++) {
        red = gs[i][0];
        green = gs[i][1];
        blue = gs[i][2];
        alpha = gs[i][3];
        red >>= 3;
        green >>= 3;
        blue >>= 3;
        alpha >>= 7;
        ipu[i] = red | (green << 5) | (blue << 10) | (alpha << 15);
    }
}

u64 func_0022C098(s32 type) {
    vtIDEC_MOVIE *movie = &vtFireGlobal.tarostruct->movie;

    switch (type) {
        case 0:
            return SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->texbp + 72, movie->cpsm, movie->csm, movie->csa, movie->cld);
        case 1:
            return SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->texbp + 73, movie->cpsm, movie->csm, movie->csa + 1, movie->cld);
        case 2:
            return SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->cbp, movie->cpsm, movie->csm, movie->csa, movie->cld);
        case 3:
            return SCE_GS_SET_TEX0(movie->texbp, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->texbp + 73, movie->cpsm, movie->csm, movie->csa + 1, movie->cld);
        case 4:
            return SCE_GS_SET_TEX0(movie->texbp + 64, 1, SCE_GS_PSMT4, 6, 6, 1, 0,
                                   movie->texbp + 74, movie->cpsm, movie->csm, movie->csa, movie->cld);
        case 5:
            return SCE_GS_SET_TEX0(movie->texbp + 64, movie->texbw, SCE_GS_PSMT4, 6, 6, 1, 0,
                                   movie->texbp + 75, movie->cpsm, movie->csm, movie->csa + 3, movie->cld);
        case 6:
            return SCE_GS_SET_TEX0(movie->texbp + 32, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->texbp + 72, movie->cpsm, movie->csm, movie->csa, movie->cld);
        case 7:
            return SCE_GS_SET_TEX0(movie->texbp + 32, movie->texbw, SCE_GS_PSMT4, movie->tw, movie->th, 1, 0,
                                   movie->texbp + 73, movie->cpsm, movie->csm, movie->csa + 1, movie->cld);
    }
    /* Both loops in vtInitFire limit the index to 0 through 7. */
}

void func_0022C3A8(void) {
    D_3FC4E4 = 0;
    D_3FC4E8 = 0;
    D_3FC4E9 = 0;
    D_3FC4EC = (kitDMAPACKET *)0x70001000;
    D_3FC4F0 = (kitDMAPACKET *)0x70000300;
}

void func_0022C3D0(void) {
    s32 count;
    s32 n;
    s32 remaining;
    sceVu0FVECTOR vec[3];

    if (D_3FC4E4) {
        count = D_3FC4E4 % 120;
        if (count) {
            count = 120 - count;
            n = count / 12;
            while (n) {
                D_3FC4F0->in[0] = D_3FC4EA;
                D_3FC4F0++;
                D_3FC4E9++;
                n--;
            }
            remaining = count;
            sceVu0CopyVector(vec[0], D_3FC4EC[-3].fl);
            sceVu0CopyVector(vec[1], D_3FC4EC[-2].fl);
            sceVu0CopyVector(vec[2], D_3FC4EC[-1].fl);
            while (remaining) {
                sceVu0CopyVector(D_3FC4EC->fl, vec[0]);
                D_3FC4EC++;
                sceVu0CopyVector(D_3FC4EC->fl, vec[1]);
                D_3FC4EC++;
                sceVu0CopyVector(D_3FC4EC->fl, vec[2]);
                D_3FC4EC++;
                remaining -= 3;
            }
        }
        func_0022C818();
        D_3FC4E8 = 1 - D_3FC4E8;
        D_3FC4EC = (kitDMAPACKET *)0x70001000;
        D_3FC4F0 = (kitDMAPACKET *)0x70000300;
    }
}

u128 *func_0022C510(u128 *packet) {
    kitADDR_DATA *p = (kitADDR_DATA *)packet;

    p->data = SCE_GIF_SET_TAG(7, 1, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_2;
    p->data = SCE_GS_SET_TEST_2(1, 5, 1, 0, 0, 0, 1, 3);
    p++;
    p->addr = SCE_GS_ALPHA_2;
    p->data = SCE_GS_SET_ALPHA_2(0, 1, 0, 1, 0);
    p++;
    p->addr = SCE_GS_CLAMP_2;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX0_2;
    p->data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[0];
    p++;
    p->addr = SCE_GS_TEXA;
    p->data = SCE_GS_SET_TEXA(0, 1, 128);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p++;
    p->addr = SCE_GS_TEX1_2;
    p->data = SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0);
    return (u128 *)(p + 1);
}

u128 *func_0022C5A8(u128 *packet) {
    kitADDR_DATA *p = (kitADDR_DATA *)packet;

    p->data = SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_2;
    p->data = SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 1, 3);
    p++;
    p->addr = SCE_GS_ZBUF_2;
    p->data = SCE_GS_SET_ZBUF_2(0x8c, 10, 0);
    return (u128 *)(p + 1);
}

void func_0022C5F0(sceVu0FMATRIX m) {
    kitDMAPACKET *p = (kitDMAPACKET *)0x70000000;

    p->ul128 = *(u128 *)m[0];
    p++;
    p->ul128 = *(u128 *)m[1];
    p++;
    p->ul128 = *(u128 *)m[2];
    p++;
    p->ul128 = *(u128 *)m[3];
    p++;
    p->ad.data = SCE_GIF_SET_TAG(4, 0, 1, 0x25c, SCE_GIF_PACKED, 3);
    p->ad.addr = 0x421;
    p++;
    p->ad.data = SCE_GIF_SET_TAG(4, 1, 1, 0x25c, SCE_GIF_PACKED, 3);
    p->ad.addr = 0x421;
    p += 3;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[0];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[1];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[2];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[3];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[4];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[5];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[6];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[7];
    p++;
    p->ad.data = SCE_GIF_SET_TAG(2, 0, 1, 0x25c, SCE_GIF_PACKED, 1);
    p->ad.addr = SCE_GIF_PACKED_AD;
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
}

void func_0022C7F8(void) {
    ee_load_matrix_vf1((sceVu0FVECTOR *)0x70000000);
}

void func_0022C818(void) {
    u8 *packet;
    u8 *pos;
    u8 *data;
    s32 i;
    s32 j;

    packet = (u8 *)(!D_3FC4E8 ? 0x70002000 : 0x70002A00);
    func_0022C7F8();
    packet = func_0022CBF8(packet, (u8 *)0x70001020, (u8 *)0x70000FA0);
    packet = func_0022CBF8(packet, (u8 *)0x70001050, (u8 *)0x70000FD0);
    pos = (u8 *)0x70001080;
    data = (u8 *)0x70001000;
    packet = (u8 *)(!D_3FC4E8 ? 0x70002000 : 0x70002A00);
    for (i = 0; i < 10; i++) {
        packet = Init_CarSel_White(packet, ((kitDMAPACKET *)0x70000300)[i].in[0]);
        for (j = 0; j < 4; j++) {
            packet = func_0022CBF8(packet, pos, data);
            pos += 48;
            data += 48;
        }
    }
    func_0022BF18();
    func_0022BF48((void *)(!D_3FC4E8 ? 0x70002000 : 0x70002A00),
                  !D_3FC4E8 ? packet - (u8 *)0x70002000 : packet - (u8 *)0x70002A00);
}

void func_0022C968(f32 x, f32 y, f32 z, f32 w) {
    if (D_3FC4E4 % 120 == 0 && D_3FC4E4) {
        func_0022C818();
        D_3FC4E8 = 1 - D_3FC4E8;
        D_3FC4EC = (kitDMAPACKET *)0x70001000;
        D_3FC4F0 = (kitDMAPACKET *)0x70000300;
    }
    *(f32 *)D_3FC4EC = x;
    D_3FC4EC->fl[1] = y;
    D_3FC4EC->fl[2] = z;
    D_3FC4EC->fl[3] = w;
    D_3FC4EC++;
    D_3FC4E4++;
}

void func_0022CA30(u32 r, u32 g, u32 b, u32 a) {
    if (D_3FC4E4 % 120 == 0 && D_3FC4E4) {
        func_0022C818();
        D_3FC4E8 = 1 - D_3FC4E8;
        D_3FC4EC = (kitDMAPACKET *)0x70001000;
        D_3FC4F0 = (kitDMAPACKET *)0x70000300;
    }
    *(u32 *)D_3FC4EC = r;
    D_3FC4EC->ui[1] = g;
    D_3FC4EC->ui[2] = b;
    D_3FC4EC->ui[3] = a;
    D_3FC4EC++;
    D_3FC4E4++;
}

void func_0022CAF8(s32 count) {
    sceVu0FVECTOR vec[3];

    sceVu0CopyVector(vec[0], D_3FC4EC[-3].fl);
    sceVu0CopyVector(vec[1], D_3FC4EC[-2].fl);
    sceVu0CopyVector(vec[2], D_3FC4EC[-1].fl);
    while (count) {
        sceVu0CopyVector(D_3FC4EC->fl, vec[0]);
        D_3FC4EC++;
        sceVu0CopyVector(D_3FC4EC->fl, vec[1]);
        D_3FC4EC++;
        sceVu0CopyVector(D_3FC4EC->fl, vec[2]);
        D_3FC4EC++;
        count -= 3;
    }
}

void func_0022CB98(s32 type) {
    D_3FC4F0->in[0] = type;
    D_3FC4EA = type;
    D_3FC4F0++;
    D_3FC4E9++;
}

void func_0022CBC0(s32 count) {
    while (count) {
        D_3FC4F0->in[0] = D_3FC4EA;
        D_3FC4F0++;
        D_3FC4E9++;
        count--;
    }
}

u8 *func_0022CBF8(u8 *packet, u8 *pos, u8 *data) {
    ee_fire_vertex(packet, pos, data, (sceVu0FVECTOR *)0x70000000);
    return packet + 48;
}

u8 *Init_CarSel_White(u8 *packet, s32 type) {
    kitDMAPACKET *base = (kitDMAPACKET *)0x70000000;

    ee_fire_packet(packet, base, base + type);
    return packet + 64;
}

kitFireStruct *func_0022CC78(s32 fire_max, s32 particle_max, f32 zmin, f32 zmax,
                            f32 lod_near, f32 lod_far, f32 alpha_near, f32 alpha_far) {
    kitFireStruct *env;
    char tmp;
    s32 status;
    s32 i;

    env = getBuff(1, sizeof(kitFireStruct), &tmp, &status);
    env->fire_max = fire_max;
    env->particle_max = particle_max;
    env->zmin = zmin;
    env->zmax = zmax;
    env->lod_near = lod_near;
    env->lod_far = lod_far;
    env->lod_scale = 1.0f / (lod_far - lod_near);
    env->alpha_near = alpha_near;
    env->alpha_far = alpha_far;
    env->alpha_scale = 1.0f / (alpha_far - alpha_near);
    env->param = getBuff(1, fire_max * sizeof(kitFireParam), &tmp, &status);
    for (i = 0; i < env->fire_max; i++) {
        s32 *turn;

        env->param[i].particle = getBuff(1, env->particle_max * 4 * sizeof(kitFireParticle), &tmp, &status);
        turn = getBuff(1, env->particle_max * 4 * sizeof(s32), &tmp, &status);
        env->param[i].turn[0] = turn;
        env->param[i].turn[1] = turn + env->particle_max;
        env->param[i].turn[2] = turn + env->particle_max * 2;
        env->param[i].turn[3] = turn + env->particle_max * 3;
    }
    env->turn = getBuff(1, env->fire_max * sizeof(s32), &tmp, &status);
    D_3FBE40 = env;
    func_0022CED0();
    func_0022F228();
    kitVu0ViewClipMatrix(D_3FBE40->view_clip, 640.0f, 480.0f, 512.0f, D_3FBE40->zmin, D_3FBE40->zmax);
    FlushCache(0);
    return env;
}

void func_0022CED0(void) {
    if (vtFireGlobal.fire_flag) {
        D_3FBE40->f_num = 0;
        D_3FBE40->base_num = 0;
    }
}

s32 kitSetFireCpu(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type) {
    kitFireParam *param;
    f32 rate;
    s32 i;

    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (D_3FBE40->f_num >= D_3FBE40->fire_max) {
        printf("***** WARNING : Too Much Fire (CPU) *****\n");
        return -1;
    }
    param = &D_3FBE40->param[D_3FBE40->f_num];
    sceVu0CopyVector(param->center, vec);
    param->center[3] = 1.0f;
    SETVECTOR(param->fire_size, size[0] * 60.0f, size[1] * -75.0f, size[2] * 60.0f, 1.0f);
    SETVECTOR(param->bbox[0], param->center[0] + param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[1], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[2], param->center[0] + param->fire_size[0],
              param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[3], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[4], param->center[0] + param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[5], param->center[0] - param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[6], param->center[0] + param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[7], param->center[0] - param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
    rate = particle > 1.0f ? 1.0f : particle;
    param->particle_max = D_3FBE40->particle_max * rate;
    for (i = 0; i < param->particle_max * 4; i++) {
        func_00231898(param, i, 1);
    }
    for (i = 0; i < D_3FBE40->particle_max; i++) {
        param->turn[0][i] = i;
        param->turn[1][i] = i;
        param->turn[2][i] = i;
        param->turn[3][i] = i;
    }
    param->enable = 1;
    param->type = type;
    param->pattern = (FIRE_RAND(D_3FBE40) > 0.25f ? D_3FBE40->f_num :
                      (s32)(FIRE_RAND(D_3FBE40) * 2.0f)) & 1;
    param->tex = param->type == 0 ? (param->pattern ? 6 : 0) : (param->pattern == 0 ? 1 : 7);
    param->base_tex = param->type == 0 ? 4 : 5;
    D_3FBE40->turn[D_3FBE40->f_num] = D_3FBE40->f_num;
    D_3FBE40->f_num++;
    return D_3FBE40->f_num - 1;
}

s32 kitChangeFireCpu(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type, s32 idx) {
    kitFireParam *param;
    f32 rate;
    s32 i;

    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (idx >= D_3FBE40->f_num || idx < 0) {
        printf("***** WARNING : Invalid Chage Fire Index (CPU) *****\n");
        return -1;
    }
    param = &D_3FBE40->param[idx];
    sceVu0CopyVector(param->center, vec);
    param->center[3] = 1.0f;
    SETVECTOR(param->fire_size, size[0] * 60.0f, size[1] * -75.0f, size[2] * 60.0f, 1.0f);
    SETVECTOR(param->bbox[0], param->center[0] + param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[1], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[2], param->center[0] + param->fire_size[0],
              param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[3], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[4], param->center[0] + param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[5], param->center[0] - param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[6], param->center[0] + param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[7], param->center[0] - param->fire_size[0],
              param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
    rate = particle > 1.0f ? 1.0f : particle;
    param->particle_max = D_3FBE40->particle_max * rate;
    for (i = 0; i < param->particle_max * 4; i++) {
        func_00231898(param, i, 1);
    }
    for (i = 0; i < D_3FBE40->particle_max; i++) {
        param->turn[0][i] = i;
        param->turn[1][i] = i;
        param->turn[2][i] = i;
        param->turn[3][i] = i;
    }
    param->type = type;
    return idx;
}

s32 func_0022D4C0(u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= D_3FBE40->f_num) {
        return -1;
    }
    D_3FBE40->param[idx].enable = 1;
    return 1;
}

s32 func_0022D508(u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= D_3FBE40->f_num) {
        return -1;
    }
    D_3FBE40->param[idx].enable = 0;
    return 1;
}

s32 func_0022D550(u32 idx) {
    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (idx < D_3FBE40->f_num) {
        return D_3FBE40->param[idx].enable;
    }
    return -1;
}

s32 func_0022D598(sceVu0FVECTOR vec, u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= D_3FBE40->f_num) {
        return -1;
    }
    printf("GET VAL\n");
    sceVu0CopyVector(vec, D_3FBE40->param[idx].center);
    return 1;
}

void func_0022D618(void) {
    u128 *end;
    f32 inner[2];
    f32 alpha_re[4];
    u8 alpha[9];
    u8 base_alpha[9];
    s32 *turn = D_3FBE40->turn;
    sceVu0FVECTOR inner_vecf_baseplate[3] = {
        { 0.0f, 1.0f, 0.0f, 1.0f },
        { 0.7071f, 0.0f, 0.7071f, 1.0f },
        { 0.7071f, 0.0f, -0.7071f, 1.0f }
    };
    f32 inner_baseplate[3];
    sceVu0FVECTOR view_vec = { 0.0f, 0.0f, 1.0f, 1.0f };
    kitFireParam *param;
    s32 i, j;

    if (!D_3FBE40->f_num) {
        return;
    }
    FlushCache(0);
    sceVu0CopyMatrix(D_3FBE40->world_view, GameGbl.d_wvm);
    sceVu0InversMatrix(D_3FBE40->view_world, GameGbl.d_wvm);
    sceVu0CopyMatrix(D_3FBE40->world_screen, GameGbl.d_wsm);
    sceVu0MulMatrix(D_3FBE40->world_clip, D_3FBE40->view_clip, D_3FBE40->world_view);
    sceVu0CopyVector(D_3FBE40->camera_pos, GameGbl.cam.posi);
    D_3FBE40->camera_pos[3] = 1.0f;
    sceVu0ApplyMatrix(D_3FBE40->camera_pos_v, D_3FBE40->world_view, D_3FBE40->camera_pos);
    if (!vtFireGlobal.pause) {
        u32 which = (u32)(FIRE_RAND(D_3FBE40) * 4.0f);
        D_3FBE38[which + 4] = (u32)(FIRE_RAND(D_3FBE40) * 8.0f);
    }
    func_0022C3A8();
    func_0022BF18();
    end = func_0022C510(SPR_MEM);
    func_0022BF48(SPR_MEM, (u32)end - (u32)SPR_MEM);
    kitSetBaseVec(D_3FBE40);
    kitSetInversBaseVec(D_3FBE40);
    for (i = 0; i < 3; i++) {
        sceVu0ApplyMatrix(inner_vecf_baseplate[i], D_3FBE40->world_view, inner_vecf_baseplate[i]);
        sceVu0SubVector(inner_vecf_baseplate[i], inner_vecf_baseplate[i], D_3FBE40->center_w2v);
        inner_baseplate[i] = kitVu0InnerProduct(view_vec, inner_vecf_baseplate[i]);
    }
    inner_baseplate[0] = inner_baseplate[0] > 0.0f ? inner_baseplate[0] : -inner_baseplate[0];
    if (inner_baseplate[0] < 0.25f) {
        alpha_re[0] = -inner_baseplate[1] * inner_baseplate[0];
        alpha_re[1] = -inner_baseplate[2] * inner_baseplate[0];
        alpha_re[2] = inner_baseplate[0] * inner_baseplate[1];
        alpha_re[3] = inner_baseplate[0] * inner_baseplate[2];
    } else {
        alpha_re[0] = (inner_baseplate[0] - 0.25f - inner_baseplate[1]) * inner_baseplate[0];
        alpha_re[1] = (inner_baseplate[0] - 0.25f - inner_baseplate[2]) * inner_baseplate[0];
        alpha_re[2] = (inner_baseplate[0] - 0.25f + inner_baseplate[1]) * inner_baseplate[0];
        alpha_re[3] = (inner_baseplate[1] - 0.25f + inner_baseplate[2]) * inner_baseplate[0];
    }
    for (i = 0; i < 4; i++) {
        alpha_re[i] = alpha_re[i] > 0.0f ? (alpha_re[0] < 1.0f ? alpha_re[i] : 1.0f) : 0.0f;
        base_alpha[i + 1] = alpha_re[i] * 96.0f + 0.0f;
        base_alpha[i + 5] = alpha_re[i] * 160.0f + 0.0f;
    }
    base_alpha[0] = (base_alpha[1] + base_alpha[2] + base_alpha[3] + base_alpha[4]) / 4;
    func_002322D8(D_3FBE40, turn, D_3FBE40->f_num);
    func_0022BF18();
    func_0022C5F0(D_3FBE40->world_screen);
    for (i = 0; i < D_3FBE40->f_num; i++) {
        if (D_3FBE40->param[turn[i]].field_ce == 1) {
            continue;
        }
        param = &D_3FBE40->param[turn[i]];
        if (!param->enable) {
            continue;
        }
        func_0022F290(param, inner);
        for (j = 0; j < 9; j++) {
            alpha[j] = base_alpha[j] * param->lod_f;
        }
        func_0022E408(param, alpha);
        func_0022E5B8(param, alpha);
        func_0022E768(param, alpha);
        func_0022E918(param, alpha);
        D_3FBE38[0] = D_3FBE38[2] = abs((s32)(inner[1] * 128.0f * param->lod_f));
        D_3FBE38[1] = D_3FBE38[3] = abs((s32)(inner[0] * 128.0f * param->lod_f));
        if (inner[0] >= 0.0f && inner[1] >= 0.0f) {
            func_0022EAC8(param, 0);
            func_0022DDC8(param, D_3FBE38);
            func_0022DF58(param, D_3FBE38);
            func_0022EAC8(param, 1);
            func_0022EAC8(param, 3);
            func_0022E0E8(param, D_3FBE38);
            func_0022E278(param, D_3FBE38);
            func_0022EAC8(param, 2);
        } else if (inner[0] <= 0.0f && inner[1] >= 0.0f) {
            func_0022EAC8(param, 1);
            func_0022DF58(param, D_3FBE38);
            func_0022E0E8(param, D_3FBE38);
            func_0022EAC8(param, 0);
            func_0022EAC8(param, 2);
            func_0022DDC8(param, D_3FBE38);
            func_0022E278(param, D_3FBE38);
            func_0022EAC8(param, 3);
        } else if (inner[0] <= 0.0f && inner[1] <= 0.0f) {
            func_0022EAC8(param, 2);
            func_0022E0E8(param, D_3FBE38);
            func_0022E278(param, D_3FBE38);
            func_0022EAC8(param, 1);
            func_0022EAC8(param, 3);
            func_0022DDC8(param, D_3FBE38);
            func_0022DF58(param, D_3FBE38);
            func_0022EAC8(param, 0);
        } else {
            func_0022EAC8(param, 3);
            func_0022DDC8(param, D_3FBE38);
            func_0022E278(param, D_3FBE38);
            func_0022EAC8(param, 0);
            func_0022EAC8(param, 2);
            func_0022DF58(param, D_3FBE38);
            func_0022E0E8(param, D_3FBE38);
            func_0022EAC8(param, 1);
        }
    }
    func_0022C3D0();
    func_0022BF18();
    end = func_0022C5A8(SPR_MEM);
    func_0022BF48(SPR_MEM, (u32)end - (u32)SPR_MEM);
    func_0022BF18();
}

void func_0022DDC8(kitFireParam *param, u8 *alpha) {
    u32 a = (u8)(alpha[0] > alpha[4] ? alpha[4] : alpha[0]);

    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(1.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(1.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022DF58(kitFireParam *param, u8 *alpha) {
    u32 a = (u8)(alpha[1] > alpha[5] ? alpha[5] : alpha[1]);

    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(1.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[1]);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[1]);
    func_0022C968(1.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E0E8(kitFireParam *param, u8 *alpha) {
    u32 a = (u8)(alpha[2] > alpha[6] ? alpha[6] : alpha[2]);

    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[2]);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[2]);
    func_0022C968(0.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E278(kitFireParam *param, u8 *alpha) {
    u32 a = (u8)(alpha[3] > alpha[7] ? alpha[7] : alpha[3]);

    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (u32)a);
    func_0022C968(0.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[3]);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[3]);
    func_0022C968(0.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E408(kitFireParam *param, u8 *alpha) {
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[1] + alpha[2]) * 0.5f);
    func_0022C968(1.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[1] + alpha[4]) * 0.5f);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[1]);
    func_0022C968(1.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E5B8(kitFireParam *param, u8 *alpha) {
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[1] + alpha[2]) * 0.5f);
    func_0022C968(1.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[2] + alpha[3]) * 0.5f);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[2]);
    func_0022C968(1.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] + param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E768(kitFireParam *param, u8 *alpha) {
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[3] + alpha[4]) * 0.5f);
    func_0022C968(0.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[2] + alpha[3]) * 0.5f);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[3]);
    func_0022C968(0.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022E918(kitFireParam *param, u8 *alpha) {
    func_0022CA30(128, 128, 128, alpha[0]);
    func_0022C968(0.5f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[3] + alpha[4]) * 0.5f);
    func_0022C968(0.0f, 0.8f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
    func_0022CA30(128, 128, 128, (alpha[4] + alpha[1]) * 0.5f);
    func_0022C968(0.5f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CA30(128, 128, 128, alpha[4]);
    func_0022C968(0.0f, 0.0f, 1.0f, 1.0f);
    func_0022C968(param->center[0] - param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    func_0022CB98(param->tex);
}

void func_0022EAC8(kitFireParam *param, s32 num_base) {
    sceVu0FVECTOR point[8192];
    u8 alpha;
    s32 i, j, tmp;
    f32 z_val[8192];
    s32 num;
    u8 color[3];
    s32 life, life_max_div_4;
    s32 sort_sw, sort_cnt;
    f32 rate;

    for (num = num_base, i = 0; i < param->particle_max; i++, num += 4) {
        if ((param->particle[num].life += vtFireGlobal.pause ^ 1) > param->particle[num].life_max) {
            func_00231898(param, num, 0);
        }
        point[i][0] = param->particle[num].start[0] + param->particle[num].p_vec[0] * param->particle[num].life;
        point[i][1] = param->particle[num].start[1] + param->particle[num].p_vec[1] * param->particle[num].life;
        point[i][2] = param->particle[num].start[2] + param->particle[num].p_vec[2] * param->particle[num].life;
        point[i][3] = 1.0f;
        z_val[i] = point[i][0] * D_3FBE40->basevec_w2v[0][2] +
                   point[i][1] * D_3FBE40->basevec_w2v[1][2] +
                   point[i][2] * D_3FBE40->basevec_w2v[2][2];
    }
    sort_cnt = param->lod;
    while (sort_cnt > 1) {
        sort_sw = 0;
        for (i = 0; i < sort_cnt - 1; i++) {
            j = i + 1;
            if (z_val[param->turn[num_base][i]] < z_val[param->turn[num_base][j]]) {
                tmp = param->turn[num_base][i];
                param->turn[num_base][i] = param->turn[num_base][j];
                param->turn[num_base][j] = tmp;
                sort_sw = j;
            }
        }
        sort_cnt = sort_sw;
    }

    for (i = 0; i < param->lod; i++) {
        life = param->particle[param->turn[num_base][i] * 4 + num_base].life;
        life_max_div_4 = param->particle[param->turn[num_base][i] * 4 + num_base].life_max * 0.25f;
        rate = 1.0f / life_max_div_4;
        switch ((s32)(life * rate)) {
            case 0:
                alpha = life * rate * 36.0f;
                color[0] = color[1] = color[2] = 128;
                break;
            case 1:
                alpha = (life_max_div_4 * 2 - life) * rate * 36.0f;
                color[0] = (life - life_max_div_4) * rate + 128.0f;
                color[1] = color[2] = 256 - color[0];
                break;
            case 2:
                alpha = (life - life_max_div_4 * 2) * rate * 36.0f * 0.5f;
                color[0] = 64;
                color[1] = color[2] = 8;
                break;
            default:
                alpha = (life_max_div_4 * 4 - life + 5) * rate * 36.0f * 0.5f;
                color[0] = 64;
                color[1] = color[2] = 8;
                break;
        }
        func_0022CA30(color[0], color[1], color[2], alpha);
        func_0022C968(0.0f, 0.0f, 1.0f, 1.0f);
        func_0022C968(point[param->turn[num_base][i]][0] + D_3FBE40->basevec_v2w_p[0][0] - D_3FBE40->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] + D_3FBE40->basevec_v2w_p[0][1] - D_3FBE40->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] + D_3FBE40->basevec_v2w_p[0][2] - D_3FBE40->basevec_v2w_p[1][2], 1.0f);
        func_0022CA30(color[0], color[1], color[2], alpha);
        func_0022C968(0.0f, 1.0f, 1.0f, 1.0f);
        func_0022C968(point[param->turn[num_base][i]][0] + D_3FBE40->basevec_v2w_p[0][0] + D_3FBE40->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] + D_3FBE40->basevec_v2w_p[0][1] + D_3FBE40->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] + D_3FBE40->basevec_v2w_p[0][2] + D_3FBE40->basevec_v2w_p[1][2], 1.0f);
        func_0022CA30(color[0], color[1], color[2], alpha);
        func_0022C968(1.0f, 0.0f, 1.0f, 1.0f);
        func_0022C968(point[param->turn[num_base][i]][0] - D_3FBE40->basevec_v2w_p[0][0] - D_3FBE40->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] - D_3FBE40->basevec_v2w_p[0][1] - D_3FBE40->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] - D_3FBE40->basevec_v2w_p[0][2] - D_3FBE40->basevec_v2w_p[1][2], 1.0f);
        func_0022CA30(color[0], color[1], color[2], alpha);
        func_0022C968(1.0f, 1.0f, 1.0f, 1.0f);
        func_0022C968(point[param->turn[num_base][i]][0] - D_3FBE40->basevec_v2w_p[0][0] + D_3FBE40->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] - D_3FBE40->basevec_v2w_p[0][1] + D_3FBE40->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] - D_3FBE40->basevec_v2w_p[0][2] + D_3FBE40->basevec_v2w_p[1][2], 1.0f);
        func_0022CB98(param->base_tex);
    }
}

void func_0022F228(void) {
    s32 i;

    for (i = 0; i < 128; i++) {
        D_3FBE40->rand_table[i] = (f32)rand() / RAND_MAX;
    }
}

void func_0022F290(kitFireParam *param, f32 *inner) {
    sceVu0FVECTOR inner_vec[2];
    sceVu0FVECTOR cp_vec;

    sceVu0Normalize(cp_vec, param->center_v);
    sceVu0ApplyMatrix(cp_vec, D_3FBE40->view_world, cp_vec);
    SETVECTOR(inner_vec[0], 1.0f, 0.0f, 0.0f, 1.0f);
    SETVECTOR(inner_vec[1], 0.0f, 0.0f, 1.0f, 1.0f);
    inner[0] = kitVu0InnerProduct(cp_vec, inner_vec[0]);
    inner[1] = kitVu0InnerProduct(cp_vec, inner_vec[1]);
}
