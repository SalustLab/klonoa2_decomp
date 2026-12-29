#include "vtusr.h"
#include "kit.h"
#include "taro.h"

typedef struct {
    sceVu0FMATRIX view_clip, world_clip;
    sceGsTex0 tex0;
    f32 size, field_8c, field_90, duration;
    s32 count;
    u32 first, limit1, limit2, qwc;
} aoWaveStruct;

u128 *setSprayEnv(u128 *pkt, aoWaveStruct *aoStruct) {
    kitDMAPACKET *tag = (kitDMAPACKET *)pkt;
    kitADDR_DATA *p = (kitADDR_DATA *)(pkt + 1);

    tag->ul[0] = SET_DMACNT(6);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(6, 0);
    p->addr = SCE_GIF_PACKED_AD;
    p->data = SCE_GIF_SET_TAG(5, 1, 0, 0, SCE_GIF_PACKED, 1);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p->data = 0;
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = SCE_GS_SET_CLAMP_1(1, 1, 0, 0, 0, 0);
    p++;
    p->addr = SCE_GS_ALPHA_1;
    p->data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(1, 0, 0, 3, 0, 0, 1, SCE_GS_ZGREATER);
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    return (u128 *)(p + 1);
}

u128 *endSprayEnv(u128 *pkt) {
    kitDMAPACKET *tag = (kitDMAPACKET *)pkt;
    kitADDR_DATA *p = (kitADDR_DATA *)(pkt + 1);

    tag->ul[0] = SET_DMACNT(3);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(3, 0);
    p->addr = SCE_GIF_PACKED_AD;
    p->data = SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1);
    p++;
    p->addr = SCE_GS_ALPHA_1;
    p->data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    return (u128 *)(p + 1);
}
