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
    u64 tex0[8];
    f32 zmin, zmax, lod_near, lod_far, lod_scale;
    f32 alpha_near, alpha_far, alpha_scale;
    s32 fire_max, field_4b4, particle_max, f_num, base_num;
    u8 base_alpha[5], rand_num, pause;
} kitFireStruct;

typedef struct {
    u32 vision;
    u8 fire_flag, pause;
    u32 fr, odev, count;
    /* vtInitFire sets the palette flag at +0x14, renderers at +0x18
       and movie pointers at +0x20. */
    u8 sent;
    kitFireStruct *renderers[2];
    vtIDEC_MOVIE *movie[2];
} vtFireStruct;

extern vtFireStruct vtFireGlobal;
extern kitFireStruct *func_0022F328(s32 fire_max, s32 field_4b4, s32 particle_max,
                                  f32 zmin, f32 zmax, f32 lod_near, f32 lod_far,
                                  f32 alpha_near, f32 alpha_far);
extern kitFireStruct *func_0022CC78(s32 fire_max, s32 particle_max, f32 zmin, f32 zmax,
                                  f32 lod_near, f32 lod_far, f32 alpha_near, f32 alpha_far);
extern void func_0022C028(u16 *ipu, u8 gs[][4]);
extern u64 func_0022C098(s32 type);
extern void func_0022F670(void);
extern void func_0022CED0(void);
extern void func_00231898(kitFireParam *param, s32 num, s32 init);

#define FIRE_RAND(env) ((env)->rand_table[(env)->rand_num = (env)->rand_num < 127 ? (env)->rand_num + 1 : 0])

#endif
