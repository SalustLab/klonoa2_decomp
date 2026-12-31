#include "vtusr.h"
#include <ee_vu0.h>
#include "taro.h"
#include "harada/h_vpm2.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"

// SetParam builds a pointer table over 0x50-byte spray records.
typedef struct {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rgba;
    f32 size, field_24, field_28, scale, field_30;
    s32 dist, height, timer, start, end;
    u8 active, initial, level;
} aoParticle;

typedef struct {
    sceVu0FMATRIX view_clip, world_clip;
    sceGsTex0 tex0;
    f32 size, field_8c, field_90, duration;
    s32 count;
    u32 first, limit1, limit2, qwc;
} aoWaveStruct;

typedef struct {
    u32 vision;
    u8 wave_flag, movie_flag, splash_flag, pause;
    u32 fr, odev, count;
    sceVu0FVECTOR cam_posi, cam_rot;
    struct kitWaveStruct *kitstruct;
    taroMovieStruct *tarostruct[8];
    aoWaveStruct *aostruct;
} vtWaveStruct;

typedef struct {
    u8 nloop, cut60, cut30;
    f32 scr_z;
    VPCLIP clip;
} aoParticleData;

extern vtWaveStruct vtWaveGlobal;
extern u8 D_3E9C00[] __attribute__((section(".vudata")));
extern void kitSetCounterParam(struct kitWaveStruct *env, s32 num);
extern f32 kitGetWaveHeight(sceVu0FVECTOR *vec);
extern s32 calc_dist_vu0(sceVu0FVECTOR pos, sceVu0FVECTOR cam);

static aoParticleData data = { 0 };
static aoParticle **param __attribute__((aligned(16))) = NULL;
static aoParticle *p_param __attribute__((aligned(16))) = NULL;

static u32 *set_common_data(u32 *pkt, aoWaveStruct *ao);
static u32 *set_particle(u32 *pkt, u32 i, aoWaveStruct *ao);
static void increment_ptcl(u32 i, aoWaveStruct *ao);
static void check_timing(u32 i, aoWaveStruct *ao);
static void sort_obj(aoWaveStruct *ao);
static void combsort(s32 left, s32 right);

void aoVu0ViewClipMatrix(sceVu0FMATRIX m, f32 width, f32 height, f32 scr, f32 near_z, f32 far_z) {
    f32 depth = far_z - near_z;
    ee_clip_basis(m);
    m[0][0] = 2.0f * scr / width;
    m[1][1] = 2.0f * scr / height;
    m[2][2] = (far_z + near_z) / depth;
    m[3][2] = -2.0f * far_z * near_z / depth;
    m[2][3] = 1.0f;
    m[3][3] = 0.0f;
}

u32 *DrawParticle(u32 *pkt, aoWaveStruct *ao) {
    u32 *tag;
    u32 i;
    s32 qwc;

    if (data.scr_z != GameGbl.cam.scr_z) {
        h_vp_init(&data.clip, GameGbl.cam.scr_z, 0.0f, 65536.0f, -512.0f, 0.0f, -1024.0f, 1);
    }
    data.scr_z = GameGbl.cam.scr_z;
    sort_obj(ao);

    *pkt++ = SET_DMACNT(16);
    *pkt++ = 0;
    *pkt++ = SCE_VIF1_SET_FLUSH(0);
    *pkt++ = SCE_VIF1_SET_STCYCL(4, 4, 0);
    *pkt++ = SCE_VIF_CODE(0, 0, 0x20, 0); // STMASK
    *pkt++ = 0;
    *pkt++ = SCE_VIF_CODE(0, 0, 5, 0); // STMOD
    pkt = set_common_data(pkt, ao);

    vtWaveGlobal.count -= 42;
    kitSetCounterParam(vtWaveGlobal.kitstruct, 0);
    *pkt++ = DMAref | ao->qwc;
    *pkt++ = (u32)D_3E9C00;
    *pkt++ = 0;
    *pkt++ = 0;

    tag = pkt++;
    *pkt++ = 0;
    *pkt++ = SCE_VIF1_SET_MSCAL(0, 0);
    *pkt++ = SCE_VIF1_SET_BASE(13, 0);
    *pkt++ = SCE_VIF1_SET_OFFSET(506, 0);
    *pkt++ = SCE_VIF1_SET_FLUSHE(0);
    *pkt++ = SCE_VIF1_SET_NOP(0);
    *pkt++ = SCE_VIF1_SET_NOP(0);

    for (i = ao->first; i < ao->count; i++) {
        if (h_vpo_vclip(&cvpm, param[i]->pos, GameGbl.wvm)) {
            param[i]->active = 0;
            param[i]->timer = param[i]->end;
            param[i]->rgba[3] = 0.0f;
        } else if (param[i]->active == 1) {
            increment_ptcl(i, ao);
        } else {
            check_timing(i, ao);
        }
        pkt = set_particle(pkt, i, ao);
    }
    qwc = pkt - tag - 1;
    qwc >>= 2;
    qwc &= 0xFF;
    *tag = SET_DMACNT(qwc);
    vtWaveGlobal.count += 42;
    kitSetCounterParam(vtWaveGlobal.kitstruct, 0);
    return pkt;
}

static u32 *set_common_data(u32 *pkt, aoWaveStruct *ao) {
    u32 i, j;
    u32 *clip;
    f32 *p;
    sceGsTex0 tex0 = ao->tex0;

    *pkt++ = SCE_VIF1_SET_UNPACK(0, 15, 0xC, 0);
    clip = pkt + 16;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            *pkt++ = *(u32 *)&GameGbl.wsm[i][j];
            *clip++ = *(u32 *)&ao->world_clip[i][j];
        }
    }
    pkt = clip;

    p = (f32 *)pkt;
    p[0] = 0.82f;
    p[1] = 0.88f;
    p[2] = 0.89f;
    p[4] = 0.72f;
    p[5] = 0.8f;
    p[6] = 0.76f;
    p[8] = 0.67f;
    p[9] = 0.68f;
    p[10] = 0.69f;
    p[12] = 0.7f;
    p[13] = 2823.1233f;
    p[14] = 1.0f;
    if (vtWaveGlobal.vision == 0x100) {
        p[3] = 0.02f;
        p[7] = 0.024f;
        p[11] = 0.028f;
        p[15] = 0.038f;
    } else if (vtWaveGlobal.vision == 0x102) {
        p[3] = 0.0045f;
        p[7] = 0.0065f;
        p[11] = 0.0085f;
        p[15] = 0.0105f;
    }
    pkt += 16;

    tex0.TFX = SCE_GS_MODULATE;
    tex0.TCC = 1;
    tex0.CSA = 5;
    *pkt++ = *(u64 *)&tex0;
    *pkt++ = *(u64 *)&tex0 >> 32;
    *pkt++ = 0;
    *pkt++ = 0;

    *pkt++ = 1;
    *pkt++ = 0x102B4000;
    *pkt++ = SCE_GS_TEX0_1;
    *pkt++ = 0;
    *pkt++ = 0x8000 | data.nloop;
    *pkt++ = 0x502B4000;
    *pkt++ = 0x42412; // ST, RGBAQ, XYZF2, ST, XYZF2
    *pkt++ = 0;
    return pkt;
}

static u32 *set_particle(u32 *pkt, u32 i, aoWaveStruct *ao) {
    f32 *p;
    s32 n;

    *pkt++ = SCE_VIF1_SET_UNPACK(0x8000, 7, 0xC, 0);
    p = (f32 *)pkt;
    p[0] = param[i]->pos[0];
    p[1] = param[i]->pos[1];
    p[2] = param[i]->pos[2];
    if (i < data.cut30) {
        p[3] = 0.0f;
    } else if (i < data.cut60) {
        p[3] = 1.0f;
    } else {
        p[3] = -1.0f;
    }

    p[4] = p[5] = param[i]->size;
    p[6] = ao->field_8c;
    p[7] = ao->field_90;
    p[8] = param[i]->rgba[0];
    p[9] = param[i]->rgba[1];
    p[10] = param[i]->rgba[2];
    p[11] = param[i]->rgba[3];
    p[12] = 70.0f;
    p[13] = 50.0f;
    p[14] = 45.0f;
    p[15] = param[i]->field_30;
    p[16] = 3.8f;
    p[17] = ao->duration;
    p[18] = 3.0f;
    p[19] = param[i]->field_28;
    p[20] = 0.25f;
    p[21] = param[i]->level;
    p[22] = param[i]->timer - ao->duration;
    p[23] = 0.5f;
    p[24] = 2.7f;
    p[25] = param[i]->field_24;
    p[26] = 0.0f;
    p[27] = 3.4f;
    pkt += 28;

    *pkt++ = SCE_VIF_CODE(7, 0, 0x15, 0); // MSCALF
    for (n = ((u32)pkt >> 2) & 3; n > 0; n--) {
        *pkt++ = SCE_VIF1_SET_NOP(0);
    }
    return pkt;
}

static void increment_ptcl(u32 i, aoWaveStruct *ao) {
    s32 n = ao->count - i;
    f32 fade;

    if (param[i]->timer < param[i]->end) {
        if (!vtWaveGlobal.pause) {
            param[i]->timer++;
            param[i]->size = ao->size * param[i]->scale + ao->size;
            fade = n * 4;
            param[i]->rgba[0] = param[i]->rgba[1] = param[i]->rgba[2] = 200.0f - fade;
            param[i]->rgba[3] = 120.0f - fade * 0.4f;

            if (SysGbl.proc_hcnt > 230) {
                if (i < ao->limit2) {
                    param[i]->rgba[3] -= 8.0f;
                    param[i]->level -= 3;
                } else {
                    param[i]->rgba[3] -= 5.0f;
                }
            } else if (SysGbl.proc_hcnt > 185) {
                if (i < ao->limit1) {
                    param[i]->rgba[3] -= 5.0f;
                    param[i]->level -= 2;
                } else {
                    param[i]->rgba[3] -= 2.0f;
                }
            } else if (SysGbl.proc_hcnt > 180) {
                param[i]->rgba[3] -= 1.0f;
            }
            if (param[i]->level < 3) {
                param[i]->level = 3;
            }
        }
    } else {
        param[i]->active = 0;
        param[i]->timer = param[i]->end;
        param[i]->rgba[3] = 0.0f;
    }
}

static void check_timing(u32 i, aoWaveStruct *ao) {
    sceVu0FVECTOR pos = { param[i]->pos[0], 0.0f, param[i]->pos[2], 1.0f };
    s32 height = kitGetWaveHeight(&pos);

    if (height > 350) {
        if (height < param[i]->height) {
            param[i]->active = 1;
            param[i]->timer = param[i]->start;
            param[i]->level = param[i]->initial - (ao->count - i) / 4;
        }
    } else {
        param[i]->timer = param[i]->end;
    }
    param[i]->height = height;
}

static void sort_obj(aoWaveStruct *ao) {
    s32 i;
    s32 mcn = GetMichinori(&GameGbl.klonoa->rtw) >> 12;

    if ((vtWaveGlobal.vision == 0x100 &&
         (mcn < 630 || (mcn > 2324 && mcn < 2654) || (mcn > 3447 && mcn < 3771) ||
          (mcn > 5520 && mcn < 5835))) ||
        (vtWaveGlobal.vision == 0x102 &&
         (mcn < 469 || (mcn > 1296 && mcn < 1360) || (mcn > 1151 && mcn < 1241) ||
          (mcn > 7072 && mcn < 8037)))) {
        for (i = 0; i < ao->count; i++) {
            param[i]->dist = calc_dist_vu0(param[i]->pos, GameGbl.cam.posi);
        }
        combsort(0, ao->count - 1);
    }
}

static void combsort(s32 left, s32 right) {
    s32 i, j;
    s32 gap = right - left;
    s32 swapped;
    aoParticle *tmp;

    if (gap <= 0) {
        return;
    }

    do {
        if (gap != 1) {
            if ((gap = gap * 10 / 13) == 10 || gap == 9) {
                gap = 11;
            }
        }
        // Retail never sets this flag on a swap.
        swapped = 0;
        for (i = left, j = i + gap; j <= right; i++, j++) {
            if (param[i]->dist < param[j]->dist) {
                tmp = param[i];
                param[i] = param[j];
                param[j] = tmp;
            }
        }
    } while (swapped || gap > 1);
}

s32 SetParam(vtDataPtr *ptr) {
    s32 count;
    s32 ret;
    s32 i;

    data.nloop = *((s32 *)ptr->spray_data_buf)++;
    count = *((s32 *)ptr->spray_data_buf)++;
    data.cut30 = count * 0.3f;
    data.cut60 = count * 0.6f;

    param = NULL;
    p_param = NULL;
    param = getBuff(1, count * sizeof(aoParticle *), NULL, &ret);
    if (ret == -1) {
        printf("ao param alloc fail\n");
        return -1;
    }
    p_param = getBuff(1, count * sizeof(aoParticle), NULL, &ret);
    if (ret == -1) {
        printf("ao p_param alloc fail\n");
        return -1;
    }

    memcpy(p_param, ptr->spray_data_buf, count * sizeof(aoParticle));
    for (i = 0; i < count; i++) {
        param[i] = &p_param[i];
    }

    h_vp_init(&data.clip, GameGbl.cam.scr_z, 0.0f, 65536.0f, -512.0f, 0.0f, -1024.0f, 1);
    data.scr_z = GameGbl.cam.scr_z;
    return count;
}

s32 calc_dist_vu0(sceVu0FVECTOR pos, sceVu0FVECTOR cam) {
    sceVu0FVECTOR dist;
    ee_dist_squared_xz(dist, pos, cam);
    return (s32)dist[0];
}
