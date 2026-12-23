#ifndef KITWAVE_H
#define KITWAVE_H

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

#endif
