#include "kitfire.h"
#include "okanoyo/okio.h"
#include "sdk/ee_vu0.h"

typedef struct {
    u32 vision;
    u8 wave_flag, movie_flag, splash_flag, pause;
    u32 fr, odev, count;
    sceVu0FVECTOR cam_posi, cam_rot;
    void *kitstruct;
    taroMovieStruct *tarostruct[8];
    void *aostruct;
} vtWaveStruct;

extern vtWaveStruct vtWaveGlobal;

extern kitFireStruct *kitfirestructGBL;
extern void func_00233DF0(u32 r, u32 g, u32 b, u32 a);
extern void func_00233D28(f32 x, f32 y, f32 z, f32 w);
extern void func_00233FB0(s32 type);
extern void func_002340A8(sceVu0FMATRIX m);
extern void func_002340C0(sceVu0FVECTOR dst, sceVu0FVECTOR src);
extern s32 func_002340E0(sceVu0FVECTOR *bbox);
extern u8 D_32F400[];
extern u8 D_32F6D8[];
extern u8 D_3FBE50[8];
extern u128 *func_00233B00(u128 *packet, sceVu0FMATRIX m);
extern u128 *func_00233CE0(u128 *packet, u8 *prog, u32 size);
extern u128 *func_002339E8(u128 *packet);
extern u128 *func_00233A98(u128 *packet);
extern void func_00233750(u128 *packet);
extern u128 *func_002337E0(void);
extern f32 kitVu0InnerProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
void kitCalcInnerVal(kitFireParam *param, f32 *inner);
void func_002305B8(kitFireParam *param, u8 *alpha, s32 num);

void func_00233020(kitFireBase *param, u8 *alpha, s32 num);
void func_00232F48(u8 *alpha);
void kitSetBaseVec(kitFireStruct *env);
void kitSetInversBaseVec(kitFireStruct *env);
void func_002322D8(kitFireStruct *env, s32 *turn, s32 max);
void func_00230B30(kitFireParam *param, u8 *alpha, s32 num);
void func_00231168(kitFireParam *param, s32 num_base);
void func_0022F670(void);
void func_00232270(void);
void kitVu0ViewClipMatrix(sceVu0FMATRIX vc, f32 scrw, f32 scrh, f32 scrz, f32 zmin, f32 zmax);

static inline s32 kitFireBufferSize(s32 count, s32 fire_max, s32 bytes) {
    s32 size = fire_max * bytes;

    return count * size;
}

kitFireStruct *func_0022F328(s32 fire_max, s32 field_4b4, s32 particle_max,
                            f32 zmin, f32 zmax, f32 lod_near, f32 lod_far,
                            f32 alpha_near, f32 alpha_far) {
    kitFireStruct *env;
    char tmp;
    s32 status;
    s32 i;
    s32 nfire;

    env = getBuff(1, sizeof(kitFireStruct), &tmp, &status);
    env->fire_max = fire_max;
    env->field_4b4 = field_4b4;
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
    env->base = getBuff(1, env->fire_max * sizeof(kitFireBase), &tmp, &status);
    env->turn = getBuff(1, env->fire_max * sizeof(s32), &tmp, &status);

    nfire = env->fire_max;
    env->packet[0] = getBuff(1, kitFireBufferSize(env->particle_max * 4 + 8, nfire, 12 * sizeof(u128)), &tmp, &status);
    env->packet[1] = getBuff(1, kitFireBufferSize(env->particle_max * 4 + 8, env->fire_max, 12 * sizeof(u128)), &tmp, &status);
    env->tags[0] = getBuff(1, kitFireBufferSize(env->particle_max * 4 + 8, env->fire_max, sizeof(u128)), &tmp, &status);
    env->tags[1] = getBuff(1, kitFireBufferSize(env->particle_max * 4 + 8, env->fire_max, sizeof(u128)), &tmp, &status);

    kitfirestructGBL = env;
    func_0022F670();
    func_00232270();
    kitVu0ViewClipMatrix(kitfirestructGBL->view_clip, 640.0f, 480.0f, 512.0f,
                         kitfirestructGBL->zmin, kitfirestructGBL->zmax);
    FlushCache(0);
    return env;
}

void func_0022F670(void) {
    if (vtFireGlobal.fire_flag) {
        kitfirestructGBL->f_num = 0;
        kitfirestructGBL->base_num = 0;
    }
}

s32 func_0022F690(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type) {
    kitFireParam *param;
    f32 rate;
    s32 i;

    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (kitfirestructGBL->f_num >= kitfirestructGBL->fire_max) {
        printf("***** WARNING : Too Much Fire (VU1) *****\n");
        return -1;
    }
    param = &kitfirestructGBL->param[kitfirestructGBL->f_num];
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
    param->particle_max = kitfirestructGBL->particle_max * rate;
    for (i = 0; i < param->particle_max * 4; i++) {
        func_00231898(param, i, 1);
    }
    for (i = 0; i < kitfirestructGBL->particle_max; i++) {
        param->turn[0][i] = i;
        param->turn[1][i] = i;
        param->turn[2][i] = i;
        param->turn[3][i] = i;
    }
    param->enable = 1;
    param->type = type;
    param->pattern = (FIRE_RAND(kitfirestructGBL) > 0.25f ? kitfirestructGBL->f_num :
                      (s32)(FIRE_RAND(kitfirestructGBL) * 2.0f)) & 1;
    param->tex = param->type == 0 ? (param->pattern ? 6 : 0) : (param->pattern == 0 ? 1 : 7);
    param->base_tex = param->type == 0 ? 4 : 5;
    kitfirestructGBL->turn[kitfirestructGBL->f_num] = kitfirestructGBL->f_num;
    kitfirestructGBL->f_num++;
    return kitfirestructGBL->f_num - 1;
}

s32 func_0022F9F8(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type, s32 idx) {
    kitFireParam *param;
    f32 rate;
    s32 i;

    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (idx >= kitfirestructGBL->f_num || idx < 0) {
        printf("***** WARNING : Too Much Fire (VU1) *****\n");
        return -1;
    }
    param = &kitfirestructGBL->param[idx];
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
    param->particle_max = kitfirestructGBL->particle_max * rate;
    for (i = 0; i < param->particle_max * 4; i++) {
        func_00231898(param, i, 1);
    }
    for (i = 0; i < kitfirestructGBL->particle_max; i++) {
        param->turn[0][i] = i;
        param->turn[1][i] = i;
        param->turn[2][i] = i;
        param->turn[3][i] = i;
    }
    param->type = type;
    return idx;
}

s32 func_0022FC60(u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= kitfirestructGBL->f_num) {
        return -1;
    }
    kitfirestructGBL->param[idx].enable = 1;
    return 1;
}

s32 func_0022FCA8(u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= kitfirestructGBL->f_num) {
        return -1;
    }
    kitfirestructGBL->param[idx].enable = 0;
    return 1;
}

s32 func_0022FCF0(u32 idx) {
    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    if (idx < kitfirestructGBL->f_num) {
        return kitfirestructGBL->param[idx].enable;
    }
    return -1;
}

s32 func_0022FD38(sceVu0FVECTOR vec, u32 idx) {
    if (!vtFireGlobal.fire_flag || idx >= kitfirestructGBL->f_num) {
        return -1;
    }
    sceVu0CopyVector(vec, kitfirestructGBL->param[idx].center);
    return 1;
}

u128 *kitExecFireMovieSend(u128 *packet) {
    if ((vtFireGlobal.fr & 2) && !vtFireGlobal.pause) {
        vtIPU_decode(&vtFireGlobal.tarostruct->movie);
        vtIPU_syncDecode(&vtFireGlobal.tarostruct->movie);
    }
    return vtIPU_mkDmaTagOfSendTexVIF(packet, vtFireGlobal.tarostruct->movie.cscBuff[vtFireGlobal.tarostruct->movie.currentBufNo],
                                       &vtFireGlobal.tarostruct->movie);
}

u128 *func_0022FE08(u128 *packet_in) {
    u128 *packet = packet_in;
    f32 inner[2];
    f32 alpha_re[4];
    u8 base_alpha[9];
    s32 *turn = kitfirestructGBL->turn;
    sceVu0FVECTOR inner_vecf_baseplate[3] = {
        { 0.0f, 1.0f, 0.0f, 1.0f },
        { 0.7071f, 0.0f, 0.7071f, 1.0f },
        { 0.7071f, 0.0f, -0.7071f, 1.0f }
    };
    f32 inner_baseplate[3];
    sceVu0FVECTOR view_vec = { 0.0f, 0.0f, 1.0f, 1.0f };
    kitFireParam *param;
    s32 i;

    if (!kitfirestructGBL->f_num) {
        return packet_in;
    }
    FlushCache(0);
    sceVu0CopyMatrix(kitfirestructGBL->world_view, GameGbl.wvm);
    sceVu0InversMatrix(kitfirestructGBL->view_world, GameGbl.wvm);
    sceVu0CopyMatrix(kitfirestructGBL->world_screen, GameGbl.wsm);
    sceVu0MulMatrix(kitfirestructGBL->world_clip, kitfirestructGBL->view_clip, kitfirestructGBL->world_view);
    sceVu0CopyVector(kitfirestructGBL->camera_pos, GameGbl.cam.posi);
    kitfirestructGBL->camera_pos[3] = 1.0f;
    sceVu0ApplyMatrix(kitfirestructGBL->camera_pos_v, kitfirestructGBL->world_view, kitfirestructGBL->camera_pos);
    if (!vtFireGlobal.pause) {
        u32 which = (u32)(FIRE_RAND(kitfirestructGBL) * 4.0f);

        D_3FBE50[which + 4] = (u32)(FIRE_RAND(kitfirestructGBL) * 8.0f);
    }
    packet = func_00233B00(packet, kitfirestructGBL->world_screen);
    packet = func_00233CE0(packet, D_32F400, ((u32)D_32F6D8 - (u32)D_32F400) >> 4);
    packet = func_002339E8(packet);
    kitSetBaseVec(kitfirestructGBL);
    kitSetInversBaseVec(kitfirestructGBL);
    for (i = 0; i < 3; i++) {
        sceVu0ApplyMatrix(inner_vecf_baseplate[i], kitfirestructGBL->world_view, inner_vecf_baseplate[i]);
        sceVu0SubVector(inner_vecf_baseplate[i], inner_vecf_baseplate[i], kitfirestructGBL->center_w2v);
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
    func_002322D8(kitfirestructGBL, turn, kitfirestructGBL->f_num);
    func_00233750(packet);
    func_00232F48(base_alpha);
    for (i = 0; i < kitfirestructGBL->f_num; i++) {
        if (kitfirestructGBL->param[turn[i]].field_ce == 1) {
            continue;
        }
        param = &kitfirestructGBL->param[turn[i]];
        if (!param->enable) {
            continue;
        }
        kitCalcInnerVal(param, inner);
        func_00230B30(param, base_alpha, 0);
        func_00230B30(param, base_alpha, 1);
        func_00230B30(param, base_alpha, 2);
        func_00230B30(param, base_alpha, 3);
        D_3FBE50[0] = D_3FBE50[2] = abs((s32)(inner[1] * 128.0f));
        D_3FBE50[1] = D_3FBE50[3] = abs((s32)(inner[0] * 128.0f));
        if (inner[0] >= 0.0f && inner[1] >= 0.0f) {
            func_00231168(param, 0);
            func_002305B8(param, D_3FBE50, 0);
            func_002305B8(param, D_3FBE50, 1);
            func_00231168(param, 1);
            func_00231168(param, 3);
            func_002305B8(param, D_3FBE50, 2);
            func_002305B8(param, D_3FBE50, 3);
            func_00231168(param, 2);
        } else if (inner[0] <= 0.0f && inner[1] >= 0.0f) {
            func_00231168(param, 1);
            func_002305B8(param, D_3FBE50, 1);
            func_002305B8(param, D_3FBE50, 2);
            func_00231168(param, 0);
            func_00231168(param, 2);
            func_002305B8(param, D_3FBE50, 0);
            func_002305B8(param, D_3FBE50, 3);
            func_00231168(param, 3);
        } else if (inner[0] <= 0.0f && inner[1] <= 0.0f) {
            func_00231168(param, 2);
            func_002305B8(param, D_3FBE50, 2);
            func_002305B8(param, D_3FBE50, 3);
            func_00231168(param, 1);
            func_00231168(param, 3);
            func_002305B8(param, D_3FBE50, 0);
            func_002305B8(param, D_3FBE50, 1);
            func_00231168(param, 0);
        } else {
            func_00231168(param, 3);
            func_002305B8(param, D_3FBE50, 0);
            func_002305B8(param, D_3FBE50, 3);
            func_00231168(param, 0);
            func_00231168(param, 2);
            func_002305B8(param, D_3FBE50, 1);
            func_002305B8(param, D_3FBE50, 2);
            func_00231168(param, 1);
        }
    }
    packet = func_002337E0();
    return func_00233A98(packet);
}

void func_002305B8(kitFireParam *param, u8 *alpha, s32 num) {
    s32 min_alpha = (u8)(alpha[num] > alpha[num + 4] ? alpha[num + 4] : alpha[num]);
    u32 center_alpha = min_alpha;

    switch (num) {
        case 0:
            func_00233DF0(128, 128, 128, center_alpha);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, min_alpha);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            break;
        case 1:
            func_00233DF0(128, 128, 128, center_alpha);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, min_alpha);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2] + param->fire_size[2], 1.0f);
            break;
        case 2:
            func_00233DF0(128, 128, 128, center_alpha);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, min_alpha);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            break;
        case 3:
            func_00233DF0(128, 128, 128, center_alpha);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, min_alpha);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[num]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1] + param->fire_size[1], param->center[2] - param->fire_size[2], 1.0f);
            break;
    }
    func_00233FB0(param->type != 0);
}

void func_00230B30(kitFireParam *param, u8 *alpha, s32 num) {
    switch (num) {
        case 0:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[1] + alpha[2]) * 0.5f);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[1] + alpha[4]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[1]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            break;
        case 1:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[1] + alpha[2]) * 0.5f);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[2] + alpha[3]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[2]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            break;
        case 2:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[3] + alpha[4]) * 0.5f);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[2] + alpha[3]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[3]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            break;
        case 3:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[3] + alpha[4]) * 0.5f);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[4] + alpha[1]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[4]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            break;
    }
    func_00233FB0(param->type != 0);
}

void func_00231168(kitFireParam *param, s32 num_base) {
    sceVu0FVECTOR point[32];
    u8 alpha;
    s32 i, j, tmp;
    f32 z_val[32];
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
        z_val[i] = point[i][0] * kitfirestructGBL->basevec_w2v[0][2] +
                   point[i][1] * kitfirestructGBL->basevec_w2v[1][2] +
                   point[i][2] * kitfirestructGBL->basevec_w2v[2][2];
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
        func_00233DF0(color[0], color[1], color[2], alpha);
        func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
        func_00233D28(point[param->turn[num_base][i]][0] + kitfirestructGBL->basevec_v2w_p[0][0] - kitfirestructGBL->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] + kitfirestructGBL->basevec_v2w_p[0][1] - kitfirestructGBL->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] + kitfirestructGBL->basevec_v2w_p[0][2] - kitfirestructGBL->basevec_v2w_p[1][2], 1.0f);
        func_00233DF0(color[0], color[1], color[2], alpha);
        func_00233D28(0.0f, 1.0f, 1.0f, 1.0f);
        func_00233D28(point[param->turn[num_base][i]][0] + kitfirestructGBL->basevec_v2w_p[0][0] + kitfirestructGBL->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] + kitfirestructGBL->basevec_v2w_p[0][1] + kitfirestructGBL->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] + kitfirestructGBL->basevec_v2w_p[0][2] + kitfirestructGBL->basevec_v2w_p[1][2], 1.0f);
        func_00233DF0(color[0], color[1], color[2], alpha);
        func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
        func_00233D28(point[param->turn[num_base][i]][0] - kitfirestructGBL->basevec_v2w_p[0][0] - kitfirestructGBL->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] - kitfirestructGBL->basevec_v2w_p[0][1] - kitfirestructGBL->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] - kitfirestructGBL->basevec_v2w_p[0][2] - kitfirestructGBL->basevec_v2w_p[1][2], 1.0f);
        func_00233DF0(color[0], color[1], color[2], alpha);
        func_00233D28(1.0f, 1.0f, 1.0f, 1.0f);
        func_00233D28(point[param->turn[num_base][i]][0] - kitfirestructGBL->basevec_v2w_p[0][0] + kitfirestructGBL->basevec_v2w_p[1][0],
                      point[param->turn[num_base][i]][1] - kitfirestructGBL->basevec_v2w_p[0][1] + kitfirestructGBL->basevec_v2w_p[1][1],
                      point[param->turn[num_base][i]][2] - kitfirestructGBL->basevec_v2w_p[0][2] + kitfirestructGBL->basevec_v2w_p[1][2], 1.0f);
        func_00233FB0(param->type == 0 ? 4 : 5);
    }
}

void func_00231898(kitFireParam *param, s32 num, s32 init) {
    sceVu0FVECTOR point;
    s32 generator_val;
    sceVu0FVECTOR outside_vec;
    sceVu0FVECTOR generator;

    switch (num % 4) {
        case 0:
            SETVECTOR(outside_vec, 1.0f, 0.0f, 1.0f, 0.0f);
            break;
        case 1:
            SETVECTOR(outside_vec, -1.0f, 0.0f, 1.0f, 0.0f);
            break;
        case 2:
            SETVECTOR(outside_vec, -1.0f, 0.0f, -1.0f, 0.0f);
            break;
        case 3:
            SETVECTOR(outside_vec, 1.0f, 0.0f, -1.0f, 0.0f);
            break;
    }
    generator_val = FIRE_RAND(kitfirestructGBL) * 4.0f;
    switch (generator_val) {
        case 0:
            SETVECTOR(generator, param->fire_size[0] * 0.4f, param->fire_size[1] * -0.1f,
                      param->fire_size[2] * 0.4f, 0.0f);
            param->particle[num].p_vec[0] = FIRE_RAND(kitfirestructGBL) * param->fire_size[0] / 60.0f * 0.4f * -outside_vec[0];
            param->particle[num].p_vec[1] = (FIRE_RAND(kitfirestructGBL) * 0.5f + 0.5f) * param->fire_size[1] / 75.0f * 1.1f;
            param->particle[num].p_vec[2] = FIRE_RAND(kitfirestructGBL) * param->fire_size[2] / 60.0f * 0.4f * -outside_vec[2];
            param->particle[num].p_vec[3] = 0.0f;
            break;
        case 1:
            SETVECTOR(generator, param->fire_size[0] * 0.2f, param->fire_size[1] * -0.1f,
                      param->fire_size[2] * 0.2f, 0.0f);
            param->particle[num].p_vec[0] = (FIRE_RAND(kitfirestructGBL) * 0.5f - 0.25f) * param->fire_size[0] / 60.0f * 0.4f;
            param->particle[num].p_vec[1] = (FIRE_RAND(kitfirestructGBL) * 0.5f + 1.0f) * param->fire_size[1] / 75.0f * 1.1f;
            param->particle[num].p_vec[2] = (FIRE_RAND(kitfirestructGBL) * 0.5f - 0.25f) * param->fire_size[2] / 60.0f * 0.4f;
            param->particle[num].p_vec[3] = 0.0f;
            break;
        case 2:
            SETVECTOR(generator, param->fire_size[0] * 0.2f, param->fire_size[1] * -0.1f,
                      param->fire_size[2] * 0.4f, 0.0f);
            param->particle[num].p_vec[0] = FIRE_RAND(kitfirestructGBL) * param->fire_size[0] / 60.0f * 0.4f * outside_vec[0];
            param->particle[num].p_vec[1] = (FIRE_RAND(kitfirestructGBL) * 0.5f + 0.5f) * param->fire_size[1] / 75.0f * 1.1f;
            param->particle[num].p_vec[2] = FIRE_RAND(kitfirestructGBL) * param->fire_size[2] / 60.0f * 0.4f * -outside_vec[2];
            param->particle[num].p_vec[3] = 0.0f;
            break;
        case 3:
            SETVECTOR(generator, param->fire_size[0] * 0.4f, param->fire_size[1] * -0.1f,
                      param->fire_size[2] * 0.2f, 0.0f);
            param->particle[num].p_vec[0] = FIRE_RAND(kitfirestructGBL) * param->fire_size[0] / 60.0f * 0.4f * -outside_vec[0];
            param->particle[num].p_vec[1] = (FIRE_RAND(kitfirestructGBL) * 0.5f + 0.5f) * param->fire_size[1] / 75.0f * 1.1f;
            param->particle[num].p_vec[2] = FIRE_RAND(kitfirestructGBL) * param->fire_size[2] / 60.0f * 0.4f * outside_vec[2];
            param->particle[num].p_vec[3] = 0.0f;
            break;
    }

    SETVECTOR(point, outside_vec[0] * generator[0], outside_vec[1] * generator[1], outside_vec[2] * generator[2], 0.0f);
    sceVu0AddVector(param->particle[num].start, param->center, point);
    param->particle[num].life_max = param->fire_size[1] * 1.1f * 0.8f / param->particle[num].p_vec[1] *
                                    (FIRE_RAND(kitfirestructGBL) * 0.2f + 0.8f);
    if (!init) {
        param->particle[num].life = 0;
    } else {
        param->particle[num].life = param->particle[num].life_max * FIRE_RAND(kitfirestructGBL);
    }
}

void func_00232270(void) {
    s32 i;

    for (i = 0; i < 128; i++) {
        kitfirestructGBL->rand_table[i] = (f32)rand() / RAND_MAX;
    }
}

void func_002322D8(kitFireStruct *env, s32 *turn, s32 max) {
    s32 i, j;
    u32 last;
    f32 lod;

    func_002340A8(env->world_view);
    for (i = 0; i < max; i++) {
        func_002340C0(env->param[i].center_v, env->param[i].center);
        lod = (env->lod_far - env->param[i].center_v[2]) * env->lod_scale;
        lod = lod > 1.0f ? 1.0f : lod < 0.0f ? 0.0f : lod;
        env->param[i].lod = lod * env->param[i].particle_max;
        lod = (env->alpha_far - env->param[i].center_v[2]) * env->alpha_scale;
        env->param[i].lod_f = lod > 1.0f ? 1.0f : lod < 0.0f ? 0.0f : lod;
    }
    last = max;
    while (last > 1) {
        last = 0;
        for (i = 0; i < max - 1; i++) {
            if (env->param[turn[i]].center_v[2] < env->param[turn[i + 1]].center_v[2]) {
                j = turn[i];
                turn[i] = turn[i + 1];
                turn[i + 1] = j;
                last = i + 1;
            }
        }
    }
    func_002340A8(env->world_clip);
    for (i = 0; i < max; i++) {
        env->param[i].field_ce = func_002340E0(env->param[i].bbox);
    }
}

void kitSetBaseVec(kitFireStruct *env) {
    SETVECTOR(env->center_w2v, 0.0f, 0.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(env->center_w2v, env->world_view, env->center_w2v);
    SETVECTOR(env->basevec_w2v[0], 1.0f, 0.0f, 0.0f, 1.0f);
    SETVECTOR(env->basevec_w2v[1], 0.0f, 1.0f, 0.0f, 1.0f);
    SETVECTOR(env->basevec_w2v[2], 0.0f, 0.0f, 1.0f, 1.0f);
    sceVu0ApplyMatrix(env->basevec_w2v[0], env->world_view, env->basevec_w2v[0]);
    sceVu0ApplyMatrix(env->basevec_w2v[1], env->world_view, env->basevec_w2v[1]);
    sceVu0ApplyMatrix(env->basevec_w2v[2], env->world_view, env->basevec_w2v[2]);
    sceVu0SubVector(env->basevec_w2v[0], env->basevec_w2v[0], env->center_w2v);
    sceVu0SubVector(env->basevec_w2v[1], env->basevec_w2v[1], env->center_w2v);
    sceVu0SubVector(env->basevec_w2v[2], env->basevec_w2v[2], env->center_w2v);
}

void kitSetInversBaseVec(kitFireStruct *env) {
    SETVECTOR(env->center_v2w, 0.0f, 0.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(env->center_v2w, env->view_world, env->center_v2w);
    SETVECTOR(env->basevec_v2w[0], 1.0f, 0.0f, 0.0f, 1.0f);
    SETVECTOR(env->basevec_v2w[1], 0.0f, 1.0f, 0.0f, 1.0f);
    SETVECTOR(env->basevec_v2w[2], 0.0f, 0.0f, 1.0f, 1.0f);
    sceVu0ApplyMatrix(env->basevec_v2w[0], env->view_world, env->basevec_v2w[0]);
    sceVu0ApplyMatrix(env->basevec_v2w[1], env->view_world, env->basevec_v2w[1]);
    sceVu0ApplyMatrix(env->basevec_v2w[2], env->view_world, env->basevec_v2w[2]);
    sceVu0SubVector(env->basevec_v2w[0], env->basevec_v2w[0], env->center_v2w);
    sceVu0SubVector(env->basevec_v2w[1], env->basevec_v2w[1], env->center_v2w);
    sceVu0SubVector(env->basevec_v2w[2], env->basevec_v2w[2], env->center_v2w);
    env->basevec_v2w_p[0][0] = env->basevec_v2w[0][0] * 17.5f;
    env->basevec_v2w_p[0][1] = env->basevec_v2w[0][1] * 17.5f;
    env->basevec_v2w_p[0][2] = env->basevec_v2w[0][2] * 17.5f;
    env->basevec_v2w_p[0][3] = 1.0f;
    env->basevec_v2w_p[1][0] = env->basevec_v2w[1][0] * 17.5f;
    env->basevec_v2w_p[1][1] = env->basevec_v2w[1][1] * 17.5f;
    env->basevec_v2w_p[1][2] = env->basevec_v2w[1][2] * 17.5f;
    env->basevec_v2w_p[1][3] = 1.0f;
}

void kitCalcInnerVal(kitFireParam *param, f32 *inner) {
    sceVu0FVECTOR inner_vec[2];
    sceVu0FVECTOR cp_vec;

    sceVu0Normalize(cp_vec, param->center_v);
    sceVu0ApplyMatrix(cp_vec, kitfirestructGBL->view_world, cp_vec);
    SETVECTOR(inner_vec[0], 1.0f, 0.0f, 0.0f, 1.0f);
    SETVECTOR(inner_vec[1], 0.0f, 0.0f, 1.0f, 1.0f);
    inner[0] = ee_inner_product_xyz(cp_vec, inner_vec[0]);
    inner[1] = ee_inner_product_xyz(cp_vec, inner_vec[1]);
}

void kitVu0ViewClipMatrix(sceVu0FMATRIX vc, f32 scrw, f32 scrh, f32 scrz, f32 zmin, f32 zmax) {
    sceVu0UnitMatrix(vc);
    vc[0][0] = 2.0f * scrz / scrw;
    vc[1][1] = 2.0f * scrz / scrh;
    vc[2][2] = (zmax + zmin) / (zmax - zmin);
    vc[3][2] = -2.0f * zmax * zmin / (zmax - zmin);
    vc[2][3] = 1.0f;
    vc[3][3] = 0.0f;
}

u128 *func_00232908(u128 *tmp, u32 offx, u32 offy, u32 lx, u32 ly, s32 movieNo, u64 tex0, u64 tex_clut) {
    kitDMAPACKET *tag = (kitDMAPACKET *)tmp;
    kitADDR_DATA *p = (kitADDR_DATA *)tmp;

    if (vtWaveGlobal.tarostruct[movieNo] == NULL) {
        return tmp;
    }

    tag->ul[0] = SET_DMACNT(20);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(20, 0);
    p++;
    p->data = SCE_GIF_SET_TAG(19, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 1, 1, 0, 0, 0, 1, 0, 0), SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p++;
    p->addr = SCE_GS_RGBAQ;
    p->data = SCE_GS_SET_RGBAQ(128, 128, 128, 128, 1);
    p++;
    p->addr = SCE_GS_TEX0_1;
    p->data = tex0;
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
    p->addr = SCE_GS_TEX0_1;
    p->data = SCE_GS_SET_TEX0(tex_clut, 1, SCE_GS_PSMCT32, 3, 1, 1, 1, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(offx, offy + ly, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(8 << 4, 2 << 4);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(offx + (64 << 4), offy + ly + (32 << 4), 0xFFFFFF);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    return (u128 *)(p + 1);
}

u128 *func_00232CB8(u128 *tmp, u32 offx, u32 offy, u32 lx, u32 ly, u64 tex_clut) {
    kitDMAPACKET *tag = (kitDMAPACKET *)tmp;
    kitADDR_DATA *p = (kitADDR_DATA *)tmp;

    tag->ul[0] = SET_DMACNT(12);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(12, 0);
    p++;
    p->data = SCE_GIF_SET_TAG(11, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 1, 1, 0, 0, 0, 1, 0, 0), SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p++;
    p->addr = SCE_GS_TEX0_1;
    p->data = SCE_GS_SET_TEX0(tex_clut, 1, SCE_GS_PSMCT32, 3, 1, 1, 1, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(0, 0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(0, 0);
    p++;
    p->addr = SCE_GS_XYZ3;
    p->data = SCE_GS_SET_XYZ3(offx, offy, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_UV;
    p->data = SCE_GS_SET_UV(8 << 4, 2 << 4);
    p++;
    p->addr = SCE_GS_XYZ2;
    p->data = SCE_GS_SET_XYZ2(offx + lx, offy + ly, 0xFFFFFF);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    return (u128 *)(p + 1);
}

s32 func_00232DD8(sceVu0FVECTOR vec, sceVu0FVECTOR size, u8 type) {
    kitFireBase *param;

    if (!vtFireGlobal.fire_flag) {
        return -1;
    }
    param = &kitfirestructGBL->base[kitfirestructGBL->base_num];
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
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[5], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] + param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[6], param->center[0] + param->fire_size[0],
              param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    SETVECTOR(param->bbox[7], param->center[0] - param->fire_size[0],
              param->center[1], param->center[2] - param->fire_size[2], 1.0f);
    param->enable = 1;
    param->type = type;
    kitfirestructGBL->base_num++;
    return kitfirestructGBL->base_num - 1;
}

void func_00232F48(u8 *alpha) {
    kitFireBase *param;
    s32 i;

    for (i = 0; i < kitfirestructGBL->base_num; i++) {
        param = &kitfirestructGBL->base[i];
        func_002340A8(kitfirestructGBL->world_clip);
        if (func_002340E0(param->bbox) != 1) {
            func_00233020(param, alpha, 0);
            func_00233020(param, alpha, 1);
            func_00233020(param, alpha, 2);
            func_00233020(param, alpha, 3);
        }
    }
}

void func_00233020(kitFireBase *param, u8 *alpha, s32 num) {
    switch (num) {
        case 0:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[5] + alpha[6]) * 0.5f);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[5] + alpha[8]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[5]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            break;
        case 1:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[5] + alpha[6]) * 0.5f);
            func_00233D28(1.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[6] + alpha[7]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[6]);
            func_00233D28(1.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] + param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            break;
        case 2:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[7] + alpha[8]) * 0.5f);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[6] + alpha[7]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[7]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2] - param->fire_size[2], 1.0f);
            break;
        case 3:
            func_00233DF0(128, 128, 128, alpha[0]);
            func_00233D28(0.5f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[7] + alpha[8]) * 0.5f);
            func_00233D28(0.0f, 0.8f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2], 1.0f);
            func_00233DF0(128, 128, 128, (alpha[8] + alpha[5]) * 0.5f);
            func_00233D28(0.5f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            func_00233DF0(128, 128, 128, alpha[8]);
            func_00233D28(0.0f, 0.0f, 1.0f, 1.0f);
            func_00233D28(param->center[0] - param->fire_size[0], param->center[1], param->center[2] + param->fire_size[2], 1.0f);
            break;
    }
    func_00233FB0(param->type == 0 ? 2 : 3);
}

u128 *func_00233660(u128 *packet, u128 *image, u32 dbp) {
    kitDMAPACKET *tag = (kitDMAPACKET *)packet;
    kitADDR_DATA *p = (kitADDR_DATA *)packet;

    tag->ul[0] = SET_DMACNT(6);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_DIRECT(6, 0);
    p++;
    p->data = SCE_GIF_SET_TAG(4, 0, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_BITBLTBUF;
    p->data = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, 1, SCE_GS_PSMT4);
    p++;
    p->addr = SCE_GS_TRXREG;
    p->data = SCE_GS_SET_TRXREG(64, 64);
    p++;
    p->addr = SCE_GS_TRXPOS;
    p->data = SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_TRXDIR;
    p->data = SCE_GS_SET_TRXDIR(0);
    p++;
    p->data = SCE_GIF_SET_TAG(128, 1, 0, 0, SCE_GIF_IMAGE, 1);
    p->addr = SCE_GIF_PACKED_AD;
    tag = (kitDMAPACKET *)++p;
    tag->ul[0] = SET_DMAREF2(128, image);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_DIRECT(128, 0);
    return (u128 *)(tag + 1);
}
