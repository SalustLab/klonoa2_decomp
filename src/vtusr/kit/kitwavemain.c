#include "kitwave.h"
#include "vtusr.h"
#include "harada/hr_anmdt.h"
#include "okanoyo/okio.h"

extern void kitInitWaveTable(u128 *table);
extern void kitScreenEnvInitialize(kitWaveScreenEnv *env, kitWaveParam *param);
extern void kitSetCounterParam(kitWaveStruct *env, s32 num);
extern void kitMakeLocalMatrix(kitWaveScreenEnv *env);
extern void kitMakeLocalMatrixInv(kitWaveScreenEnv *env);
extern void kitDrawMeshClip(kitWaveScreenEnv *screenenv, kitWaveParam *param);
extern u128 *kitMovieAddTex(u128 *packet, kitWaveParam *param);
extern u128 *kitWaveSetTexEnv(u128 *packet, kitWaveParam *param);
extern u128 *kitWaveSetMatrix(u128 *packet, u128 *m1, u128 *m2, u128 *m3);
extern u128 *func_00235710(u128 *packet, kitWaveParam *param);
extern u128 *kitWaveSetWaveTable(u128 *packet, u128 *table);
extern u128 *func_002360B0(u128 *packet);

typedef struct {
    sceVu0FVECTOR pos[2];
    f32 near_dist[2], far_dist[2];
    sceVu0FVECTOR max_ratio[2], min_ratio[2];
} kitWaveLight;

u128 *func_002345D8(u128 *packet, kitWaveLight *light);
u128 *func_00234768(u128 *packet);
void func_002347C8(kitWaveLight *light, kitWaveScreenEnv *env);

kitWaveStruct *kitWaveInit(vtDataPtr *data) {
    kitWaveStruct *env;
    kitWaveParam *param;
    s32 i;
    char tmp;
    s32 status;

    env = getBuff(1, sizeof(kitWaveStruct), &tmp, &status);
    memset(env, 0, sizeof(kitWaveStruct));
    kitInitWaveTable(env->table);
    env->param_num = *(u32 *)data->wave_data_buf;
    data->wave_data_buf = (u128 *)data->wave_data_buf + 1;
    param = data->wave_data_buf;
    for (i = 0; i < env->param_num; i++) {
        env->param[i] = param++;
        kitScreenEnvInitialize(&env->screenenv[i], env->param[i]);
    }

    data->tex0[0].TFX = 0;
    data->tex0[0].TCC = 1;
    data->tex0[1].TFX = 1;
    data->tex0[1].TCC = 1;
    data->tex0[2].TFX = 0;
    data->tex0[2].TCC = 1;
    env->tex0[0] = *(u64 *)&data->tex0[0];
    env->tex0[1] = *(u64 *)&data->tex0[1];
    env->tex0[2] = *(u64 *)&data->tex0[2];
    env->tex_ajust_x = 0;
    env->tex_ajust_z = 0;
    switch (GameGbl.vision) {
        case 0x0D05:
            env->field_6434 = 0.0f;
            env->field_6438 = 100000.0f;
            env->field_643c = 150.0f;
            env->field_6440 = 200.0f;
            break;
        case 0x0F02:
            env->field_6434 = 220.0f;
            env->field_6438 = 8200.0f;
            env->field_643c = 280.0f;
            env->field_6440 = 600.0f;
            break;
        case 0x0F08:
            env->field_6434 = 250.0f;
            env->field_6438 = 8200.0f;
            env->field_643c = 280.0f;
            env->field_6440 = 500.0f;
            break;
        default:
            env->field_6434 = 250.0f;
            env->field_6438 = 8200.0f;
            env->field_643c = 280.0f;
            env->field_6440 = 600.0f;
            break;
    }
    return env;
}

u128 *kitExecWave(u128 *tmp) {
    sceVu0FMATRIX m;
    s32 i;
    s32 add_tex_flag = 0;

    for (i = 0; i < vtWaveGlobal.kitstruct->param_num; i++) {
        if (!vtWaveGlobal.kitstruct->param[i]->draw_enable)
            continue;

        kitSetCounterParam(vtWaveGlobal.kitstruct, i);
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].camera_p = *(u128 *)vtWaveGlobal.cam_posi;
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].camera_rot = *(u128 *)vtWaveGlobal.cam_rot;
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].world_view[0] = *(u128 *)GameGbl.wvm[0];
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].world_view[1] = *(u128 *)GameGbl.wvm[1];
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].world_view[2] = *(u128 *)GameGbl.wvm[2];
        *(u128 *)vtWaveGlobal.kitstruct->screenenv[i].world_view[3] = *(u128 *)GameGbl.wvm[3];
        kitMakeLocalMatrix(&vtWaveGlobal.kitstruct->screenenv[i]);
        kitMakeLocalMatrixInv(&vtWaveGlobal.kitstruct->screenenv[i]);
        kitDrawMeshClip(&vtWaveGlobal.kitstruct->screenenv[i], vtWaveGlobal.kitstruct->param[i]);

        sceVu0UnitMatrix(m);
        m[1][0] = -vtWaveGlobal.kitstruct->param[i]->shear;
        sceVu0MulMatrix(vtWaveGlobal.kitstruct->screenenv[i].local_screen,
                        vtWaveGlobal.kitstruct->screenenv[i].local_screen, m);

        if (vtWaveGlobal.kitstruct->param[i]->multitex == 1 && !add_tex_flag) {
            tmp = kitMovieAddTex(tmp, vtWaveGlobal.kitstruct->param[i]);
            add_tex_flag = 1;
        }
        tmp = kitWaveSetTexEnv(tmp, vtWaveGlobal.kitstruct->param[i]);
        tmp = kitWaveSetMatrix(tmp, (u128 *)vtWaveGlobal.kitstruct->screenenv[i].local_screen,
                               (u128 *)vtWaveGlobal.kitstruct->screenenv[i].local_light,
                               (u128 *)vtWaveGlobal.kitstruct->screenenv[i].light_color);
        tmp = func_00235710(tmp, vtWaveGlobal.kitstruct->param[i]);
        tmp = kitWaveSetWaveTable(tmp, vtWaveGlobal.kitstruct->table);
        if (vtWaveGlobal.kitstruct->field_6430 == 0) {
            tmp = func_002360B0(tmp);
        } else {
            func_002347C8((kitWaveLight *)vtWaveGlobal.kitstruct->field_63c0, &vtWaveGlobal.kitstruct->screenenv[i]);
            tmp = func_002345D8(tmp, (kitWaveLight *)vtWaveGlobal.kitstruct->field_63c0);
            tmp = func_00234768(tmp);
        }
    }
    return tmp;
}

u128 *func_002345D8(u128 *packet, kitWaveLight *light) {
    kitDMAPACKET *tmp = (kitDMAPACKET *)packet;

    tmp->ul[0] = SET_DMACNT(8);
    tmp->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tmp->ui[3] = SCE_VIF1_SET_UNPACK(0x30, 8, 0xC, 0);
    tmp++;

    SETVEC(tmp->fl, light->pos[0][0], light->pos[0][1], light->pos[0][2], light->pos[0][3]);
    tmp++;
    tmp->fl[0] = 1.0f / (light->far_dist[0] - light->near_dist[0]);
    tmp->fl[1] = light->far_dist[0];
    tmp->fl[2] = tmp->fl[3] = 0.0f;
    tmp++;
    tmp->fl[0] = light->max_ratio[0][0] - light->min_ratio[0][0];
    tmp->fl[1] = light->max_ratio[0][1] - light->min_ratio[0][1];
    tmp->fl[2] = light->max_ratio[0][2] - light->min_ratio[0][2];
    tmp->fl[3] = 0.0f;
    tmp++;
    SETVEC(tmp->fl, light->min_ratio[0][0], light->min_ratio[0][1], light->min_ratio[0][2], 0.0f);
    tmp++;

    SETVEC(tmp->fl, light->pos[1][0], light->pos[1][1], light->pos[1][2], light->pos[1][3]);
    tmp++;
    tmp->fl[0] = 1.0f / (light->far_dist[1] - light->near_dist[1]);
    tmp->fl[1] = light->far_dist[1];
    tmp->fl[2] = 0.0f;
    tmp->fl[3] = 0.0f;
    tmp++;
    tmp->fl[0] = light->max_ratio[1][0] - light->min_ratio[1][0];
    tmp->fl[1] = light->max_ratio[1][1] - light->min_ratio[1][1];
    tmp->fl[2] = light->max_ratio[1][2] - light->min_ratio[1][2];
    tmp->fl[3] = 0.0f;
    tmp++;
    SETVEC(tmp->fl, light->min_ratio[1][0], light->min_ratio[1][1], light->min_ratio[1][2], 0.0f);
    tmp++;
    return (u128 *)tmp;
}

extern u8 D_330720[];
extern u8 D_331878[];

u128 *func_00234768(u128 *packet) {
    kitDMAPACKET *tmp = (kitDMAPACKET *)packet;
    u32 size = ((u32)D_331878 - (u32)D_330720) >> 4;

    tmp->ul[0] = SET_DMAREF2(size, D_330720);
    tmp->ui[2] = 0;
    tmp->ui[3] = SCE_VIF1_SET_FLUSH(0);
    tmp++;
    tmp->ul[0] = SET_DMACNT(0);
    tmp->ui[2] = SCE_VIF_CODE(0, 0, 0x15, 0);
    tmp->ui[3] = SCE_VIF1_SET_FLUSH(0);
    return (u128 *)(tmp + 1);
}

void func_002347C8(kitWaveLight *light, kitWaveScreenEnv *env) {
    sceVu0FVECTOR pos, v;

    switch (hrmapoff) {
        case 1:
            SETVEC(v, hrvlight[0].x, hrvlight[0].y, hrvlight[0].z, 1.0f);
            sceVu0ApplyMatrix(pos, env->world_local, v);
            sceVu0CopyVector(light->pos[0], pos);
            SETVEC(light->max_ratio[0], hrvlight[0].r, hrvlight[0].g, hrvlight[0].b, 1.0f);
            SETVEC(light->min_ratio[0], hrvlight[0].ri, hrvlight[0].gi, hrvlight[0].bi, 1.0f);
            light->far_dist[0] = hrvlight[0].f;
            light->near_dist[0] = hrvlight[0].n;
            *(u128 *)light->pos[1] = 0;
            *(u128 *)light->max_ratio[1] = 0;
            *(u128 *)light->min_ratio[1] = 0;
            light->far_dist[1] = 1.0f;
            light->near_dist[1] = 0.0f;
            break;
        case 2:
            SETVEC(v, hrvlight[0].x, hrvlight[0].y, hrvlight[0].z, 1.0f);
            sceVu0ApplyMatrix(pos, env->world_local, v);
            sceVu0CopyVector(light->pos[0], pos);
            SETVEC(light->max_ratio[0], hrvlight[0].r, hrvlight[0].g, hrvlight[0].b, 1.0f);
            SETVEC(light->min_ratio[0], hrvlight[0].ri, hrvlight[0].gi, hrvlight[0].bi, 1.0f);
            light->far_dist[0] = hrvlight[0].f;
            light->near_dist[0] = hrvlight[0].n;

            SETVEC(v, hrvlight[1].x, hrvlight[1].y, hrvlight[1].z, 1.0f);
            sceVu0ApplyMatrix(pos, env->world_local, v);
            sceVu0CopyVector(light->pos[1], pos);
            SETVEC(light->max_ratio[1], hrvlight[1].r, hrvlight[1].g, hrvlight[1].b, 1.0f);
            SETVEC(light->min_ratio[1], hrvlight[1].ri, hrvlight[1].gi, hrvlight[1].bi, 1.0f);
            light->far_dist[1] = hrvlight[1].f;
            light->near_dist[1] = hrvlight[1].n;
            break;
        default:
            *(u128 *)light->pos[0] = 0;
            *(u128 *)light->max_ratio[0] = 0;
            *(u128 *)light->min_ratio[0] = 0;
            light->far_dist[0] = light->near_dist[0] = 0.0f;
            *(u128 *)light->pos[1] = 0;
            *(u128 *)light->max_ratio[1] = 0;
            *(u128 *)light->min_ratio[1] = 0;
            light->far_dist[1] = light->near_dist[1] = 0.0f;
            break;
    }
}

void func_00234A18(void) {
    printf("--- POINT LIGHT STATUS ---\n");
    printf("NUM = %d\n", hrmapoff);
    printf("[LIGHT1]\n");
    printf("POS %f,%f,%f\n", hrvlight[0].x, hrvlight[0].y, hrvlight[0].z);
    printf("RGB(MAX RATIO) %f,%f,%f\n", hrvlight[0].r, hrvlight[0].g, hrvlight[0].b);
    printf("FAR %f NEAR %f\n", hrvlight[0].f, hrvlight[0].n);
    printf("RGB(MIN RATIO) %f,%f,%f\n", hrvlight[0].ri, hrvlight[0].gi, hrvlight[0].bi);
    printf("[LIGHT2]\n");
    printf("POS %f,%f,%f\n", hrvlight[1].x, hrvlight[1].y, hrvlight[1].z);
    printf("RGB (MAX RATIO) %f,%f,%f\n", hrvlight[1].r, hrvlight[1].g, hrvlight[1].b);
    printf("FAR %f NEAR %f\n", hrvlight[1].f, hrvlight[1].n);
    printf("RGB(MIN RATIO) %f,%f,%f\n", hrvlight[1].ri, hrvlight[1].gi, hrvlight[1].bi);
}
