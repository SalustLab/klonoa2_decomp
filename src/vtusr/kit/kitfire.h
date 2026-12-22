#ifndef KITFIRE_H
#define KITFIRE_H

#include "kit.h"
#include "vtusr/taro/taro_movie.h"

typedef struct {
    sceVu0FVECTOR start, p_vec;
    u32 life, life_max;
} kitFireParticle;

typedef struct {
    sceVu0FVECTOR center, center_v, bbox[8], fire_size;
    s32 *turn[4];
    kitFireParticle *particle;
    u16 lod, particle_max;
    f32 lod_f;
    u8 type, enable, field_ce, tex, base_tex, pattern;
} kitFireParam;

typedef struct {
    sceVu0FVECTOR center, fire_size, bbox[8];
    u8 enable, type;
} kitFireBase;

typedef struct {
    sceVu0FMATRIX world_view, view_world, world_screen, view_clip, world_clip;
    sceVu0FVECTOR camera_pos, camera_pos_v, center_w2v, center_v2w;
    sceVu0FVECTOR basevec_w2v[3], basevec_w2s[3], basevec_v2w[3], basevec_v2w_p[2];
    kitFireParam *param;
    kitFireBase *base;
    u128 *packet[2], *tags[2];
    f32 rand_table[128];
    s32 *turn;
    u8 field_44c[0x44];
    f32 zmin, zmax, lod_near, lod_far, lod_scale;
    f32 alpha_near, alpha_far, alpha_scale;
    s32 fire_max, field_4b4, particle_max, f_num, base_num;
    u8 base_alpha[5], rand_num, pause;
} kitFireStruct;

typedef struct {
    u32 vision;
    u8 fire_flag, pause;
    u32 fr, odev, count;
    kitFireStruct *kitstruct;
    u8 field_18[8];
    taroMovieStruct *tarostruct;
} vtFireStruct;

extern vtFireStruct vtFireGlobal;
extern void func_00231898(kitFireParam *param, s32 num, s32 init);

#define FIRE_RAND(env) ((env)->rand_table[(env)->rand_num = (env)->rand_num < 127 ? (env)->rand_num + 1 : 0])

#endif
