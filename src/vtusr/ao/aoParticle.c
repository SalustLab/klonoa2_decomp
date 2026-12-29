#include "vtusr.h"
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

u128 *aoExecWave(u128 *pkt) {
    aoWaveStruct *s = vtWaveGlobal.aostruct;

    sceVu0MulMatrix(s->world_clip, s->view_clip, GameGbl.wvm);
    pkt = setSprayEnv(pkt, vtWaveGlobal.aostruct);
    pkt = (u128 *)DrawParticle((u32 *)pkt, vtWaveGlobal.aostruct);
    return pkt;
}

void aoWaveEnd(void) {
}
