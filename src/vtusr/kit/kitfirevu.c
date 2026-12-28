#include "kitfire.h"
#include "sdk/ee_vu0.h"

extern kitFireStruct *kitfirestructGBL;
extern kitDMAPACKET *D_3FC4F4;
extern u32 D_3FC4F8;
extern s32 D_3FC4FC;
extern u8 D_3FC500;
extern u8 D_3FC501;
extern u8 D_3FC502;
extern kitDMAPACKET *D_3FC504;
extern kitDMAPACKET *D_3FC508;
extern kitDMAPACKET *D_3FC50C;
extern kitDMAPACKET *D_3FC510;

kitDMAPACKET *func_00233F58(kitDMAPACKET *p);
kitDMAPACKET *func_00234010(kitDMAPACKET *p);
kitDMAPACKET *func_00234088(kitDMAPACKET *p);

void func_00233750(u128 *packet) {
    D_3FC4F4 = (kitDMAPACKET *)packet;
    D_3FC4F8 = 0;
    D_3FC4FC = 0;
    D_3FC501 = 0;
    D_3FC500 = !D_3FC500;
    D_3FC504 = (kitDMAPACKET *)((u32)kitfirestructGBL->packet[D_3FC500] | 0x20000000);
    D_3FC508 = (kitDMAPACKET *)((u32)kitfirestructGBL->packet[D_3FC500] | 0x20000000);
    D_3FC50C = (kitDMAPACKET *)((u32)kitfirestructGBL->tags[D_3FC500] | 0x20000000);
    D_3FC510 = (kitDMAPACKET *)((u32)kitfirestructGBL->tags[D_3FC500] | 0x20000000);
}

static inline void RepeatFireVertices(s32 count) {
    sceVu0FVECTOR vec[3];

    sceVu0CopyVector(vec[0], D_3FC504[-3].fl);
    sceVu0CopyVector(vec[1], D_3FC504[-2].fl);
    sceVu0CopyVector(vec[2], D_3FC504[-1].fl);
    while (count) {
        sceVu0CopyVector(D_3FC504->fl, vec[0]);
        D_3FC504++;
        sceVu0CopyVector(D_3FC504->fl, vec[1]);
        D_3FC504++;
        sceVu0CopyVector(D_3FC504->fl, vec[2]);
        D_3FC504++;
        count -= 3;
    }
}

static inline void RepeatFireTypes(s32 count) {
    while (count) {
        D_3FC50C->in[0] = D_3FC502;
        D_3FC50C++;
        D_3FC501++;
        count--;
    }
}

static inline kitDMAPACKET *FireVertexTag(kitDMAPACKET *p) {
    p->ul[0] = 0;
    p->ul[0] = SET_DMAREF(120, (u32)D_3FC508);
    p->ui[2] = 0;
    // Each UNPACK reads the VU bank separately at 0x00233918 and 0x00233974.
    p->ui[3] = SCE_VIF1_SET_UNPACK(!*(volatile s32 *)&D_3FC4FC ? 0x180 : 0x100, 120, 0xC, 0);
    p++;
    D_3FC508 = D_3FC504;
    return p;
}

static inline kitDMAPACKET *FireTypeTag(kitDMAPACKET *p) {
    p->ul[0] = 0;
    p->ul[0] = SET_DMAREF((u64)D_3FC501, (u32)D_3FC510);
    p->ui[2] = 0;
    p->ui[3] = SCE_VIF1_SET_UNPACK(!D_3FC4FC ? 0x40 : 0x30, D_3FC501, 0xC, 0);
    p++;
    D_3FC501 = 0;
    D_3FC510 = D_3FC50C;
    return p;
}

static inline kitDMAPACKET *FireFlush(kitDMAPACKET *p) {
    p->ul[0] = SET_DMACNT(0);
    p->ui[2] = SCE_VIF1_SET_FLUSH(0);
    p->ui[3] = SCE_VIF_CODE(0, 0, 0x17, 0);
    return p + 1;
}

u128 *func_002337E0(void) {
    s32 last;

    if (!D_3FC4F8) {
        return (u128 *)D_3FC4F4;
    }
    last = D_3FC4F8 % 120;
    if (last) {
        last = 120 - last;
        RepeatFireTypes(last / 12);
        RepeatFireVertices(last);
    }
    D_3FC4F4 = FireVertexTag(D_3FC4F4);
    D_3FC4F4 = FireTypeTag(D_3FC4F4);
    D_3FC4F4 = FireFlush(D_3FC4F4);
    D_3FC508 = D_3FC504;
    return (u128 *)D_3FC4F4;
}

u128 *func_002339E8(u128 *packet) {
    kitDMAPACKET *tag = (kitDMAPACKET *)packet;
    kitADDR_DATA *p = (kitADDR_DATA *)(packet + 1);

    tag->ul[0] = SET_DMACNT(8);
    tag->ui[2] = 0;
    tag->ui[3] = SCE_VIF1_SET_DIRECT(8, 0);

    p->data = SCE_GIF_SET_TAG(7, 1, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(1, 5, 1, 0, 0, 0, 1, 3);
    p++;
    p->addr = SCE_GS_ALPHA_1;
    p->data = SCE_GS_SET_ALPHA_1(0, 1, 0, 1, 0);
    p++;
    p->addr = SCE_GS_CLAMP_1;
    p->data = 0;
    p++;
    p->addr = SCE_GS_TEX0_1;
    p->data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[0];
    p++;
    p->addr = SCE_GS_TEXA;
    p->data = SCE_GS_SET_TEXA(0, 1, 128);
    p++;
    p->addr = SCE_GS_TEXFLUSH;
    p++;
    p->addr = SCE_GS_TEX1_1;
    p->data = SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0);
    return (u128 *)(p + 1);
}

u128 *func_00233A98(u128 *packet) {
    kitDMAPACKET *tag = (kitDMAPACKET *)packet;
    kitADDR_DATA *p = (kitADDR_DATA *)(packet + 1);

    tag->ul[0] = SET_DMACNT(3);
    tag->ui[2] = SCE_VIF1_SET_FLUSH(0);
    tag->ui[3] = SCE_VIF1_SET_DIRECT(3, 0);

    p->data = SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1);
    p->addr = SCE_GIF_PACKED_AD;
    p++;
    p->addr = SCE_GS_TEST_1;
    p->data = SCE_GS_SET_TEST_1(0, 0, 0, 0, 0, 0, 1, 3);
    p++;
    p->addr = SCE_GS_ZBUF_1;
    p->data = SCE_GS_SET_ZBUF_1(0x8c, 10, 0);
    return (u128 *)(p + 1);
}

u128 *func_00233B00(u128 *packet, sceVu0FMATRIX m) {
    kitDMAPACKET *p = (kitDMAPACKET *)packet;

    p->ul[0] = SET_DMACNT(1);
    p->ui[2] = SCE_VIF1_SET_FLUSH(0);
    p->ui[3] = 0;
    p++;
    p->ui[0] = SCE_VIF_CODE(0, 0, 5, 0);
    p->ui[1] = 0;
    p->ui[2] = SCE_VIF_CODE(0, 0, 0x20, 0);
    p->ui[3] = 0;
    p++;
    p->ul[0] = SET_DMACNT(25);
    p->ui[2] = SCE_VIF1_SET_STCYCL(4, 4, 0);
    p->ui[3] = SCE_VIF1_SET_UNPACK(0, 23, 0xC, 0);
    p++;
    p->ul128 = *(u128 *)m[0];
    p++;
    p->ul128 = *(u128 *)m[1];
    p++;
    p->ul128 = *(u128 *)m[2];
    p++;
    p->ul128 = *(u128 *)m[3];
    p++;
    p->ad.data = SCE_GIF_SET_TAG(4, 0, 1, 0x5c, SCE_GIF_PACKED, 3);
    p->ad.addr = 0x421;
    p++;
    p->ad.data = SCE_GIF_SET_TAG(4, 1, 1, 0x5c, SCE_GIF_PACKED, 3);
    p->ad.addr = 0x421;
    p++;
    p->ui[0] = 0x180;
    p->ui[1] = 0x2A0;
    p->ui[2] = 0x60;
    p->ui[3] = 0x40;
    p++;
    p->ui[0] = 0x100;
    p->ui[1] = 0x200;
    p->ui[3] = 0x30;
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[0];
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[1];
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[2];
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[3];
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[4];
    p++;
    p->ad.addr = SCE_GS_TEX0_1;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[5];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[6];
    p++;
    p->ad.addr = SCE_GS_TEX0_2;
    p->ad.data = ((u64 *)((u8 *)kitfirestructGBL + 0x450))[7];
    p++;
    p->ad.data = SCE_GIF_SET_TAG(2, 0, 1, 0x5c, SCE_GIF_PACKED, 1);
    p->ad.addr = SCE_GIF_PACKED_AD;
    p++;
    p->ad.addr = SCE_GS_ZBUF_1;
    p->ad.data = SCE_GS_SET_ZBUF_1(0x8c, 10, 0);
    p++;
    p->ad.addr = SCE_GS_ZBUF_1;
    p->ad.data = SCE_GS_SET_ZBUF_1(0x8c, 10, 0);
    p++;
    p->ad.addr = SCE_GS_ZBUF_1;
    p->ad.data = SCE_GS_SET_ZBUF_1(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_1;
    p->ad.data = SCE_GS_SET_ZBUF_1(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_1;
    p->ad.data = SCE_GS_SET_ZBUF_1(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 1);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 0);
    p++;
    p->ad.addr = SCE_GS_ZBUF_2;
    p->ad.data = SCE_GS_SET_ZBUF_2(0x8c, 10, 0);
    return (u128 *)(p + 1);
}

u128 *func_00233CE0(u128 *packet, u8 *prog, u32 size) {
    kitDMAPACKET *p = (kitDMAPACKET *)packet;

    p->ul[0] = SET_DMAREF2(size, (u32)prog);
    p->ui[2] = 0;
    p->ui[3] = SCE_VIF1_SET_FLUSH(0);
    p++;
    p->ul[0] = SET_DMACNT(0);
    p->ui[2] = SCE_VIF1_SET_FLUSH(0);
    p->ui[3] = SCE_VIF1_SET_MSCAL(0, 0);
    return (u128 *)(p + 1);
}

void func_00233D28(f32 x, f32 y, f32 z, f32 w) {
    if (D_3FC4F8 % 120 == 0 && D_3FC4F8) {
        D_3FC4F4 = func_00233F58(D_3FC4F4);
        D_3FC4F4 = func_00234010(D_3FC4F4);
        D_3FC4F4 = func_00234088(D_3FC4F4);
        D_3FC4FC = 1 - D_3FC4FC;
    }
    *(f32 *)D_3FC504 = x;
    D_3FC504->fl[1] = y;
    D_3FC504->fl[2] = z;
    D_3FC504->fl[3] = w;
    D_3FC504++;
    D_3FC4F8++;
}

void func_00233DF0(u32 r, u32 g, u32 b, u32 a) {
    if (D_3FC4F8 % 120 == 0 && D_3FC4F8) {
        D_3FC4F4 = func_00233F58(D_3FC4F4);
        D_3FC4F4 = func_00234010(D_3FC4F4);
        D_3FC4F4 = func_00234088(D_3FC4F4);
        D_3FC4FC = 1 - D_3FC4FC;
    }
    *(u32 *)D_3FC504 = r;
    D_3FC504->ui[1] = g;
    D_3FC504->ui[2] = b;
    D_3FC504->ui[3] = a;
    D_3FC504++;
    D_3FC4F8++;
}

void func_00233EB8(s32 count) {
    RepeatFireVertices(count);
}

kitDMAPACKET *func_00233F58(kitDMAPACKET *p) {
    return FireVertexTag(p);
}

void func_00233FB0(s32 type) {
    D_3FC50C->in[0] = type;
    D_3FC502 = type;
    D_3FC50C++;
    D_3FC501++;
}

void func_00233FD8(s32 count) {
    RepeatFireTypes(count);
}

kitDMAPACKET *func_00234010(kitDMAPACKET *p) {
    return FireTypeTag(p);
}

kitDMAPACKET *func_00234088(kitDMAPACKET *p) {
    return FireFlush(p);
}

void func_002340A8(sceVu0FMATRIX m) {
    ee_load_matrix_vf1(m);
}

void func_002340C0(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    ee_apply_matrix_vf1(dst, src);
}
