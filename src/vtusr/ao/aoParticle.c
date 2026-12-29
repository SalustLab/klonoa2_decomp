#include "vtusr.h"
#include "okanoyo/okio.h"
#include "vtusr/kit/kitwave.h"

typedef struct {
    sceVu0FMATRIX view_clip, world_clip;
    sceGsTex0 tex0;
    f32 size, field_8c, field_90, duration;
    s32 count;
    u32 first, limit1, limit2, qwc;
} aoWaveStruct;

extern u128 *setSprayEnv(u128 *pkt, aoWaveStruct *ao);
extern u32 *DrawParticle(u32 *pkt, aoWaveStruct *ao);

extern s32 SetParam(vtDataPtr *data);
extern void aoVu0ViewClipMatrix(sceVu0FMATRIX m, f32, f32, f32, f32, f32);
extern u128 D_3E9C00[], Ao_particle_end[];

void *aoWaveInit(vtDataPtr *data) {
    s32 status;
    aoWaveStruct *s = getBuff(1, sizeof(aoWaveStruct), NULL, &status);

    if (status == -1) {
        printf("ao struct alloc fail\n");
        return NULL;
    }
    memset(s, 0, sizeof(aoWaveStruct));
    if (vtWaveGlobal.vision == 0x100) {
        s->count = SetParam(data);
        s->first = 0;
        s->limit2 = s->count * 0.65f;
        s->limit1 = s->count * 0.55f;
        s->size = 3000.0f;
        s->duration = 40.0f;
        s->field_8c = 63000.0f;
        s->field_90 = 3000.0f;
    } else if (vtWaveGlobal.vision == 0x102) {
        s->count = SetParam(data);
        s->first = 3;
        s->limit2 = s->count * 0.78f;
        s->limit1 = s->count * 0.63f;
        s->size = 7400.0f;
        s->duration = 50.0f;
        s->field_8c = 50000.0f;
        s->field_90 = 3400.0f;
    }
    if (s->count == -1) {
        return NULL;
    }
    aoVu0ViewClipMatrix(s->view_clip, 768.0f, 2160.0f, 512.0f, 0.1f, 65535.0f);
    s->tex0 = data->tex0[3];
    s->qwc = (((u32)Ao_particle_end - (u32)D_3E9C00) >> 4) + 1;
    return s;
}

u128 *aoExecWave(u128 *pkt) {
    aoWaveStruct *s = vtWaveGlobal.aostruct;

    sceVu0MulMatrix(s->world_clip, s->view_clip, GameGbl.wvm);
    pkt = setSprayEnv(pkt, vtWaveGlobal.aostruct);
    pkt = (u128 *)DrawParticle((u32 *)pkt, vtWaveGlobal.aostruct);
    return pkt;
}

void aoWaveEnd(void) {
}
