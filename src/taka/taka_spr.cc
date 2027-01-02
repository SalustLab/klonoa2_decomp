#include "tk_rtti.h"
#include "taka_spr.h"

#include <libdma.h>
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include <cmath>
#include <eekernel.h>
#include "gbl.h"
#include "taka_mem.h"

extern "C" s32 rand();

static inline void ResetPoint(sceVu0FVECTOR p) {
    p[0] = 0.0f;
    p[1] = 0.0f;
    p[2] = 0.0f;
    p[3] = 1.0f;
}

extern "C" GifAD *func_002E3920(GifPacket *packet);
extern "C" GifAD *func_002E39B8(GifPacket *packet);
extern "C" GifAD *func_002E3A50(GifPacket *packet);
extern "C" GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices);
extern "C" void func_002E4488(GifPacket *packet, sceDmaChan *channel);

// Retail 0x002E2164 passes the destination, matrix, input vector and mode.
extern "C" void sceVu0RotTransPers(sceVu0IVECTOR dst, sceVu0FMATRIX m, sceVu0FVECTOR src, s32 mode);

static inline void EndPacket(GifPacket *packet, s32 flags) {
    if (packet->tag) {
        u64 loops = packet->loops;
        packet->tag->data = packet->value | (loops | flags);
        packet->tag = 0;
    }
    *(u64 *)packet->unkC = (u32)(packet->size | 0x70000000);
}

extern "C" GifAD *func_002E3888(GifPacket *packet);
extern "C" GifAD *func_002E3AE8(GifPacket *packet);
extern "C" GifAD *func_002E3B80(GifPacket *packet);
extern "C" GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);
extern "C" void func_002E4470(sceVu0FMATRIX m, sceVu0FVECTOR pos);

// 0x002E08A4 copies the scale matrix to the billboard transform.
// 0x002E0904 pre-multiplies it by GameGbl.wsm.
extern "C" void sceVu0CopyMatrix(sceVu0FMATRIX dst, sceVu0FMATRIX src);
extern "C" void sceVu0MulMatrix(sceVu0FMATRIX dst, sceVu0FMATRIX a, sceVu0FMATRIX b);

static inline void BeginPacket(GifPacket *packet) {
    packet->size = 0;
    packet->pos = 1;
    packet->unkC = (s32)packet->base;
    packet->tag = 0;
    packet->loops = 0;
}

static inline void BeginPacket(GifPacket *packet, GifAD *base) {
    packet->base = base;
    BeginPacket(packet);
}

static inline SpriteQuad *BeginBillboard(TakaBillSprite *spr, GifPacket *packet) {
    BeginPacket(packet);
    func_002E3888(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    func_002E3AE8(packet)->data = spr->clamp.value;
    func_002E3B80(packet)->data = spr->tex;
    SpriteQuad *v = (SpriteQuad *)func_002E3CB0(packet, 0x240, 1);
    v->color = spr->color;
    return v;
}

static inline void SetVector(sceVu0FVECTOR p, f32 x, f32 y, f32 z, f32 w) {
    p[0] = x;
    p[1] = y;
    p[2] = z;
    p[3] = w;
}

extern "C" void func_002E0578(sceVu0FMATRIX m) {
    sceVu0UnitMatrix(m);
}

TakaSprBase::TakaSprBase() {
    type = 0;
    next = NULL;
}

extern "C" void func_002E05A0(TakaSprBase *spr) {
    taka_Mem.Free(spr);
}

TakaBillSprite::TakaBillSprite() {
    color.Set(128, 128, 128, 128);
    test = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    alpha.Set(0, 1, 0, 1, 128);
    clamp.bits.wms = 0;
    clamp.bits.wmt = 0;
    SetVector(scale, 1, 1, 1, 1);
    points = NULL;
    uv = NULL;
}

extern "C" void func_002E0848(TakaBillSprite *spr, GifPacket *packet) {
    if (!spr->points || !spr->uv) {
        return;
    }
    sceVu0IVECTOR p;
    sceVu0FMATRIX scale, m;
    sceVu0UnitMatrix(scale);
    scale[0][0] = spr->scale[0];
    scale[1][1] = spr->scale[1];
    scale[2][2] = spr->scale[2];
    sceVu0CopyMatrix(m, scale);
    sceVu0RotMatrixX(m, m, -GameGbl.cam.ang[0]);
    sceVu0RotMatrixY(m, m, -GameGbl.cam.ang[1]);
    sceVu0RotMatrixZ(m, m, -GameGbl.cam.ang[2]);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);

    SpriteQuad *v = BeginBillboard(spr, packet);
    sceVu0RotTransPers(p, m, spr->points[0], 1);
    v->vertices[0].uv.Set(spr->uv[0].u, spr->uv[0].v);
    v->vertices[0].xyz.Set(p[0], p[1], p[2]);
    sceVu0RotTransPers(p, m, spr->points[1], 1);
    v->vertices[1].uv.Set(spr->uv[1].u, spr->uv[1].v);
    v->vertices[1].xyz.Set(p[0], p[1], p[2]);
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

TakaBillSprite2::TakaBillSprite2() {
}

static inline s32 InView(sceVu0IVECTOR p) {
    s32 mask = 0;
    if (p[0] >= 0x6C00) mask |= 2;
    if (p[0] <= 0x9400) mask |= 4;
    if (p[1] >= 0x7900) mask |= 8;
    if (p[1] <= 0x8700) mask |= 16;
    if (mask == 0x1E) {
        return 1;
    }
    return 0;
}

extern "C" void func_002E0B08(TakaBillSprite2 *spr, GifPacket *packet) {
    if (!spr->points || !spr->uv) {
        return;
    }
    sceVu0IVECTOR p[2];
    sceVu0FMATRIX scale, m;
    sceVu0UnitMatrix(scale);
    scale[0][0] = spr->scale[0];
    scale[1][1] = spr->scale[1];
    scale[2][2] = spr->scale[2];
    sceVu0CopyMatrix(m, scale);
    sceVu0RotMatrixX(m, m, -GameGbl.cam.ang[0]);
    sceVu0RotMatrixY(m, m, -GameGbl.cam.ang[1]);
    sceVu0RotMatrixZ(m, m, -GameGbl.cam.ang[2]);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);

    s32 visible = 0;
    for (s32 i = 0; i < 2; i++) {
        sceVu0RotTransPers(p[i], m, spr->points[i], 1);
        visible += InView(p[i]);
    }
    if (!visible) {
        return;
    }
    SpriteQuad *v = BeginBillboard(spr, packet);
    v->vertices[0].uv.Set(spr->uv[0].u, spr->uv[0].v);
    v->vertices[0].xyz.Set(p[0][0], p[0][1], p[0][2]);
    v->vertices[1].uv.Set(spr->uv[1].u, spr->uv[1].v);
    v->vertices[1].xyz.Set(p[1][0], p[1][1], p[1][2]);
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

TakaGenkiRing::TakaGenkiRing() {
    color.Set(128, 128, 128, 128);
    alpha.Set(0, 1, 0, 1, 128);
    test = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    segments = (s32)(GameGbl.cam.scr_z / 16.0f);
    ResetPoint(pos);
    radius = 100;
    uv[0].u = uv[0].v = 0;
    uv[1].u = uv[1].v = 0;
    unk54 = 0;
}

extern "C" f32 _sin(f32 angle);
extern "C" f32 _cos(f32 angle);

static inline f32 &GetX(sceVu0FVECTOR point) {
    return point[0];
}

static inline f32 &GetY(sceVu0FVECTOR point) {
    return point[1];
}

static inline f32 &GetZ(sceVu0FVECTOR point) {
    return point[2];
}

extern "C" GifAD *func_002E3D70(GifPacket *packet);
extern "C" GifAD *func_002E3E08(GifPacket *packet, u16 prim, s32 vertices);
extern "C" GifAD *func_002E3EC0(GifPacket *packet, u16 prim, s32 vertices);

// The GIF PACKED format uses one quadword each for XYZ2 and UV.
struct RingXYZ {
    union {
        struct {
            u16 x, padX, y, padY;
            s32 z;
            u32 adc;
        } coords;
        u128 value;
    };

    void Set(u16 x, u16 y, s32 z, u32 adc) {
        coords.x = x;
        coords.y = y;
        coords.z = z;
        coords.adc = adc << 15;
    }
};

struct RingUV {
    union {
        struct {
            u16 u, padU, v, padV;
            u32 pad[2];
        } coords;
        u128 value;
    };

    void Set(u16 u, u16 v) {
        coords.u = u;
        coords.v = v;
    }
};

struct RingVertex {
    RingUV uv;
    RingXYZ xyz;
};

struct RingSideVertex {
    u8 r, padR[3], g, padG[3], b, padB[3], a, padA[3];
    RingXYZ xyz;

    void SetColor(const SpriteColor &color) {
        r = color.r;
        g = color.g;
        b = color.b;
        a = color.a;
    }
};

extern "C" void func_002E0EF8(TakaGenkiRing *spr, GifPacket *packet, f32 height) {
    sceVu0FVECTOR points[2];
    f32 c, s;
    sceVu0FMATRIX m;
    sceVu0IVECTOR p;
    u16 x, y;
    u32 mask;
    func_002E0578(m);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);
    BeginPacket(packet);
    func_002E3888(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    func_002E3AE8(packet)->data = 0;
    func_002E3B80(packet)->data = spr->tex;
    *(SpriteColor *)func_002E3D70(packet) = spr->color;
    RingVertex *v = (RingVertex *)func_002E3E08(packet, 0x240, 130);
    mask = 0;
    GetY(points[0]) = points[1][1] = height;
    points[1][3] = 1.0f;
    points[0][3] = 1.0f;
    for (s32 i = 0; i < 64; i++) {
        f32 angle = (i - 32) * 3.1415927f / 32.0f;
        c = _cos(angle);
        s = _sin(angle);
        GetZ(points[1]) = spr->radius * s;
        GetX(points[1]) = spr->radius * c;
        GetX(points[0]) = (spr->radius - 40.0f) * c;
        GetZ(points[0]) = (spr->radius - 40.0f) * s;
        x = spr->uv[0].u + i * 256;
        y = spr->uv[0].v;
        sceVu0RotTransPers(p, m, points[0], 1);
        v->uv.Set(x, y + spr->uv[1].v);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;

        sceVu0RotTransPers(p, m, points[1], 1);
        v->uv.Set(x, y);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;
    }
    // Close the strip with the first pair of points.
    {
        f32 angle = -3.1415927f;
        c = _cos(angle);
        s = _sin(angle);
        GetZ(points[1]) = spr->radius * s;
        GetX(points[1]) = spr->radius * c;
        GetX(points[0]) = (spr->radius - 40.0f) * c;
        GetZ(points[0]) = (spr->radius - 40.0f) * s;
        x = spr->uv[0].u + 0x4000;
        y = spr->uv[0].v;
        sceVu0RotTransPers(p, m, points[0], 1);
        v->uv.Set(x, y + spr->uv[1].v);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;

        sceVu0RotTransPers(p, m, points[1], 1);
        v->uv.Set(x, y);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

extern "C" void func_002E1480(TakaGenkiRing *spr, GifPacket *packet, f32 top, f32 bottom) {
    sceVu0FVECTOR a, b;
    f32 c, s;
    SpriteColor color;
    sceVu0FMATRIX m;
    sceVu0IVECTOR p;
    u32 mask = 0;
    func_002E0578(m);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);
    color.Set(92, 0, 88, spr->color.a);
    BeginPacket(packet, packet->base);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    RingSideVertex *v = (RingSideVertex *)func_002E3EC0(packet, 0x240, 130);
    a[1] = top;
    b[1] = bottom;
    b[3] = 1.0f;
    a[3] = 1.0f;
    for (s32 i = 0; i < 64; i++) {
        f32 angle = (i - 32) * 3.1415927f / 32.0f;
        c = _cos(angle);
        s = _sin(angle);
        GetX(a) = GetX(b) = spr->radius * c;
        GetZ(a) = GetZ(b) = spr->radius * s;
        sceVu0RotTransPers(p, m, a, 1);
        v->SetColor(color);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;

        sceVu0RotTransPers(p, m, b, 1);
        v->SetColor(color);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;
    }
    // Close the strip with the first pair of points.
    {
        f32 angle = -3.1415927f;
        c = _cos(angle);
        s = _sin(angle);
        GetX(a) = GetX(b) = spr->radius * c;
        GetZ(a) = GetZ(b) = spr->radius * s;
        sceVu0RotTransPers(p, m, a, 1);
        v->SetColor(color);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
        ++v;

        sceVu0RotTransPers(p, m, b, 1);
        v->SetColor(color);
        mask = (mask << 1) | InView(p);
        v->xyz.Set(p[0], p[1], p[2], !(mask & 7));
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

extern "C" void func_002E19D0(TakaGenkiRing *spr, GifPacket *packet) {
    func_002E0EF8(spr, packet, 0.0f);
    func_002E0EF8(spr, packet, -15.0f);
    func_002E1480(spr, packet, 0.0f, -15.0f);
}

TakaElmes::TakaElmes() {
    alpha.Set(0, 1, 0, 1, 128);
    test = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    colors[0].Set(128, 128, 128, 200);
    colors[1].Set(128, 128, 128, 0);
    ResetPoint(pos);
    SetVector(scale, 1, 1, 1, 0);
    angle = 0;
    points = NULL;
}

extern "C" void func_002E1B28(TakaElmes *spr, GifPacket *packet) {
    if (!spr->points) {
        return;
    }
    sceVu0IVECTOR pos;
    sceVu0FMATRIX m;
    func_002E0578(m);
    f32 (*diag)[4] = m;
    diag[0][0] = spr->scale[0];
    diag[1][1] = spr->scale[1];
    diag[2][2] = spr->scale[2];
    sceVu0RotMatrixZ(m, m, spr->angle);
    sceVu0RotMatrixX(m, m, -GameGbl.cam.ang[0]);
    sceVu0RotMatrixY(m, m, -GameGbl.cam.ang[1]);
    sceVu0RotMatrixZ(m, m, -GameGbl.cam.ang[2]);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);

    BeginPacket(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    SpriteVertex *v = (SpriteVertex *)func_002E3F78(packet, 0x240, 4);
    for (s32 i = 0; i < 4; i++, v++) {
        sceVu0RotTransPers(pos, m, spr->points[i], 1);
        v->color = spr->colors[i >> 1];
        v->xyz.Set(pos[0], pos[1], pos[2]);
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

TakaBachi2::TakaBachi2() {
    alpha.Set(0, 2, 0, 1, 128);
    test = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    colors[0].Set(128, 128, 128, 60);
    colors[1].Set(40, 40, 128, 30);
    SetVector(scale, 6, 6, 6, 0);
    ResetPoint(pos);
    SetVector(direction, 0, 0, -1, 1);
    sceVu0FVECTOR *p = points;
    for (s32 i = 0; i < 12; i++, p++) {
        (*p)[3] = 1.0f;
    }
}

extern "C" void func_002E1E88(TakaBachi2 *spr) {
    ResetPoint(spr->points[0]);

    sceVu0FVECTOR *p = spr->points;
    for (s32 i = 0; i < 11; i++, p++) {
        p[1][0] = p[0][0] + (rand() % 1000) / 100.0f - 5.0f;
        p[1][1] = p[0][1] + (rand() % 1000) / 100.0f - 5.0f;
        p[1][2] = p[0][2] - (rand() % 200) / 100.0f - 3.0f;
    }
}

extern "C" f32 _atan2(f32 y, f32 x);

static inline f32 DistanceXZ(const TakaBachi2 *spr) {
    return sqrt(spr->direction[0] * spr->direction[0] + spr->direction[2] * spr->direction[2]);
}

extern "C" void func_002E1FD0(TakaBachi2 *spr, sceVu0FMATRIX m) {
    f32 distance = DistanceXZ(spr);
    f32 x = _atan2(spr->direction[1], distance);
    f32 y = -_atan2(spr->direction[2], spr->direction[0]) - 1.57079637f;
    if (y < -3.14159274f) {
        y += 6.28318548f;
    }
    sceVu0RotMatrixX(m, m, x);
    sceVu0RotMatrixY(m, m, y);
}

extern "C" void func_002E20A8(TakaBachi2 *spr, GifPacket *packet, sceVu0FVECTOR *points, sceVu0FMATRIX m) {
    BeginPacket(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    SpriteVertex *v = (SpriteVertex *)func_002E3F78(packet, 0x240, 24);
    for (s32 i = 0; i < 24; i++, points++, v++) {
        sceVu0IVECTOR pos;
        sceVu0RotTransPers(pos, m, *points, 1);
        v->color = spr->colors[i & 1];
        v->xyz.Set(pos[0], pos[1], pos[2]);
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

extern "C" void func_002E2248(TakaBachi2 *spr, GifPacket *packet) {
    sceVu0FVECTOR points[12][2];
    s32 i;
    sceVu0FMATRIX matrix;
    sceVu0FMATRIX &m = matrix;
    func_002E0578(m);
    m[0][0] = spr->scale[0];
    m[1][1] = spr->scale[1];
    m[2][2] = spr->scale[2];
    ee_normalize_xyz(spr->direction);
    func_002E1FD0(spr, m);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);

    for (i = 0; i < 12; i++) {
        ee_copy_qword_t6(points[i][0], spr->points[i]);
        points[i][0][0] -= 0.2f;
        ee_copy_qword_t6(points[i][1], spr->points[i]);
        points[i][1][0] += 1.0f;
    }
    func_002E20A8(spr, packet, points[0], m);

    for (i = 0; i < 12; i++) {
        ee_copy_qword_t6(points[i][0], spr->points[i]);
        points[i][0][0] += 0.2f;
        ee_copy_qword_t6(points[i][1], spr->points[i]);
        points[i][1][0] += -1.0f;
    }
    func_002E20A8(spr, packet, points[0], m);

    for (i = 0; i < 12; i++) {
        ee_copy_qword_t6(points[i][0], spr->points[i]);
        points[i][0][1] -= 0.2f;
        ee_copy_qword_t6(points[i][1], spr->points[i]);
        points[i][1][1] += 1.0f;
    }
    func_002E20A8(spr, packet, points[0], m);

    for (i = 0; i < 12; i++) {
        ee_copy_qword_t6(points[i][0], spr->points[i]);
        points[i][0][1] += 0.2f;
        ee_copy_qword_t6(points[i][1], spr->points[i]);
        points[i][1][1] += -1.0f;
    }
    func_002E20A8(spr, packet, points[0], m);
}

TakaHitBit::TakaHitBit() {
    color.Set(128, 128, 128, 128);
    alpha.Set(0, 1, 0, 1, 128);
    test = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    SetVector(scale, 1, 1, 1, 0);
    ResetPoint(pos);
    radius = 10;
    inner = 8;
    uv[0].u = uv[0].v = 0;
    uv[1].u = uv[1].v = 0;
}

extern "C" GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices);

struct HitVertex {
    SpriteColor color;
    TakaSprUV uv;
    u32 pad;
    SpriteXYZ xyz;
};

extern "C" void func_002E25A8(TakaHitBit *spr, GifPacket *packet) {
    f32 inner = spr->radius < spr->inner ? spr->radius : spr->inner;
    sceVu0FVECTOR points[2];
    f32 c, s;
    sceVu0FMATRIX scale, m;
    sceVu0IVECTOR p;
    sceVu0UnitMatrix(scale);
    scale[0][0] = spr->scale[0];
    scale[1][1] = spr->scale[1];
    scale[2][2] = spr->scale[2];
    sceVu0CopyMatrix(m, scale);
    sceVu0RotMatrixX(m, m, -GameGbl.cam.ang[0]);
    sceVu0RotMatrixY(m, m, -GameGbl.cam.ang[1]);
    sceVu0RotMatrixZ(m, m, -GameGbl.cam.ang[2]);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);

    BeginPacket(packet);
    func_002E3888(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    func_002E3AE8(packet)->data = 0;
    func_002E3B80(packet)->data = spr->tex;
    HitVertex *v = (HitVertex *)func_002E4030(packet, 0x240, 34);
    u16 x, y = spr->uv[0].v;
    f32 z = 0.0f;
    points[1][2] = z;
    points[0][2] = z;
    points[1][3] = 1.0f;
    points[0][3] = 1.0f;
    for (s32 i = 0; i < 16; i++) {
        f32 angle = (i - 8) * 3.1415927f / 8.0f;
        c = _cos(angle);
        s = _sin(angle);
        GetY(points[1]) = spr->radius * s;
        GetX(points[1]) = spr->radius * c;
        GetX(points[0]) = (spr->radius - inner) * c;
        GetY(points[0]) = (spr->radius - inner) * s;
        x = spr->uv[0].u + (spr->uv[1].u / 16) * i;
        sceVu0RotTransPers(p, m, points[0], 1);
        v->color = spr->color;
        v->uv.Set(x, y);
        v->xyz.Set(p[0], p[1], p[2]);
        ++v;

        sceVu0RotTransPers(p, m, points[1], 1);
        v->color = spr->color;
        v->uv.Set(x, y + spr->uv[1].v - 16);
        v->xyz.Set(p[0], p[1], p[2]);
        ++v;
    }
    // Close the strip with the first pair of points.
    {
        f32 angle = -3.1415927f;
        c = _cos(angle);
        s = _sin(angle);
        GetY(points[1]) = spr->radius * s;
        GetX(points[1]) = spr->radius * c;
        GetX(points[0]) = (spr->radius - inner) * c;
        GetY(points[0]) = (spr->radius - inner) * s;
        x = spr->uv[1].u - 16 + spr->uv[0].u;
        sceVu0RotTransPers(p, m, points[0], 1);
        v->color = spr->color;
        v->uv.Set(x, y);
        v->xyz.Set(p[0], p[1], p[2]);
        ++v;

        sceVu0RotTransPers(p, m, points[1], 1);
        v->color = spr->color;
        v->uv.Set(x, y + spr->uv[1].v - 16);
        v->xyz.Set(p[0], p[1], p[2]);
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

TakaSmoke::TakaSmoke() {
    color.Set(128, 128, 128, 128);
    phase = rand() % 255 + 1;
    SetVector(scale, 1, 1, 1, 0);
    ResetPoint(pos);
}

static sceVu0FVECTOR D_3C04E0[2] = {
    { -30.0f, -30.0f, 0.0f, 1.0f },
    {  30.0f,  30.0f, 0.0f, 1.0f }
};

extern "C" void func_002E2AD8(TakaSmoke *spr, GifPacket *packet) {
    sceVu0IVECTOR p[2];
    sceVu0FMATRIX scale, m;
    sceVu0UnitMatrix(scale);
    scale[0][0] = spr->scale[0];
    scale[1][1] = spr->scale[1];
    scale[2][2] = spr->scale[2];
    sceVu0CopyMatrix(m, scale);
    sceVu0RotMatrixX(m, m, -GameGbl.cam.ang[0]);
    sceVu0RotMatrixY(m, m, -GameGbl.cam.ang[1]);
    sceVu0RotMatrixZ(m, m, -GameGbl.cam.ang[2]);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(m, GameGbl.wsm, m);
    sceVu0RotTransPers(p[0], m, D_3C04E0[0], 1);
    sceVu0RotTransPers(p[1], m, D_3C04E0[1], 1);

    BeginPacket(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E3888(packet);
    func_002E39B8(packet)->data = SCE_GS_SET_TEST_2(1, 0, 0, 1, 0, 0, 1, 1);
    ((SpriteAlpha *)func_002E3A50(packet))->Set(0, 2, 0, 1, 128);
    func_002E3AE8(packet)->data = 0;
    func_002E3B80(packet)->data = spr->tex[0];
    SpriteQuad *v = (SpriteQuad *)func_002E3CB0(packet, 0x240, 1);
    v->color.Set(0, 0, 0, spr->color.a);
    v->vertices[0].uv.Set(spr->uv[0].u, spr->uv[0].v);
    v->vertices[0].xyz.Set(p[0][0], p[0][1], p[0][2]);
    v->vertices[1].uv.Set(spr->uv[0].u + ((spr->width - 1) << 4), spr->uv[0].v + ((spr->height - 1) << 4));
    v->vertices[1].xyz.Set(p[1][0], p[1][1], p[1][2]);

    func_002E3888(packet);
    func_002E39B8(packet)->data = SCE_GS_SET_TEST_2(1, 0, 0, 3, 0, 0, 1, 3);
    ((SpriteAlpha *)func_002E3A50(packet))->Set(0, 2, 1, 1, 128);
    func_002E3AE8(packet)->data = 0;
    func_002E3B80(packet)->data = spr->tex[1];
    v = (SpriteQuad *)func_002E3CB0(packet, 0x240, 2);
    v->color = spr->color;
    v->vertices[0].uv.Set(spr->uv[1].u + spr->phase * 2, spr->uv[1].v);
    v->vertices[0].xyz.Set(p[0][0], p[0][1], p[0][2]);
    v->vertices[1].uv.Set(spr->uv[1].u + ((spr->width - 1) << 4) + spr->phase * 2,
                          spr->uv[1].v + ((spr->height - 1) << 4));
    v->vertices[1].xyz.Set(p[1][0], p[1][1], p[1][2]);
    v++;
    v->color = spr->color;
    v->vertices[0].uv.Set(spr->uv[1].u, spr->uv[1].v + spr->phase * 3);
    v->vertices[0].xyz.Set(p[0][0], p[0][1], p[0][2]);
    v->vertices[1].uv.Set(spr->uv[1].u + ((spr->width - 1) << 4),
                          spr->uv[1].v + ((spr->height - 1) << 4) + spr->phase * 3);
    v->vertices[1].xyz.Set(p[1][0], p[1][1], p[1][2]);
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

TakaBarrier::TakaBarrier() {
    ResetPoint(pos);
    radius = 128.0f;
    angle = 3.1415927f;
    SetVector(lights[0], 1.5f, -1.5f, 0.5f, 0.0f);
    SetVector(lights[1], 1.5f, -0.5f, 0.5f, 0.0f);
    SetVector(lights[2], -1.5f, -0.5f, 0.5f, 0.0f);
    SetVector(colors[0], 0.6f, 0.2f, 0.0f, 1.0f);
    SetVector(colors[1], 0.5f, 1.0f, 0.5f, 1.0f);
    SetVector(colors[2], 0.8f, 0.3f, 0.3f, 1.0f);
    SetVector(colors[3], 0.2f, 0.2f, 0.2f, 0.0f);
}

// 0x002E30E0 and 0x002E30F8 build the light matrices from three directions
// and four colours. 0x002E315C normalises the first direction.
extern "C" void sceVu0NormalLightMatrix(sceVu0FMATRIX dst, sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c);
extern "C" void sceVu0LightColorMatrix(sceVu0FMATRIX dst, sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c, sceVu0FVECTOR d);
extern "C" void sceVu0Normalize(sceVu0FVECTOR dst, sceVu0FVECTOR src);

extern "C" void func_002E30A8(TakaBarrier *spr) {
    sceVu0FMATRIX m, normal, color, light;
    func_002E0578(m);
    sceVu0NormalLightMatrix(normal, spr->lights[0], spr->lights[1], spr->lights[2]);
    sceVu0LightColorMatrix(color, spr->colors[0], spr->colors[1], spr->colors[2], spr->colors[3]);
    sceVu0MulMatrix(light, normal, m);
    sceVu0MulMatrix(light, GameGbl.wvm, light);
    func_002E4470(m, spr->pos);
    sceVu0MulMatrix(spr->wsm, GameGbl.wsm, m);
    sceVu0MulMatrix(spr->wvm, GameGbl.wvm, m);
    sceVu0Normalize(spr->direction, spr->lights[0]);
}

extern "C" void func_002E3180(TakaBarrier *spr, sceVu0FVECTOR pos, SpriteColor *color) {
    // The direction is normalised at 0x002E315C. The unused vector before
    // normal at sp+0x10 is inferred from the observed stack layout.
    sceVu0FVECTOR light, normal;
    f32 value;
    sceVu0Normalize(normal, pos);
    f32 diffuse = sceVu0InnerProduct(normal, spr->direction);
    diffuse = diffuse < 0.0f ? 0.0f : diffuse;
    f32 spec = diffuse * diffuse;
    spec *= spec;
    spec *= spec;
    spec *= spec;
    f32 ambient = 0.2f;
    value = spr->colors[0][0] * diffuse + spr->colors[1][0] * spec;
    value += spr->colors[0][0] * ambient;
    value = value > 1.0f ? 1.0f : value;
    color->r = (u8)(255.0f * value);
    value = spr->colors[0][1] * diffuse + spr->colors[1][1] * spec;
    value += spr->colors[0][1] * ambient;
    value = value > 1.0f ? 1.0f : value;
    color->g = (u8)(255.0f * value);
    value = spr->colors[0][2] * diffuse + spr->colors[1][2] * spec;
    value += spr->colors[0][2] * ambient;
    value = value > 1.0f ? 1.0f : value;
    color->b = (u8)(255.0f * value);
    color->q = 0.0f;
}

extern "C" u8 func_002E32D0(TakaBarrier *spr, f32 angle) {
    u8 alpha = 128;
    if (angle <= spr->angle) return alpha;
    if (angle >= spr->angle + 0.31415927f) return 0;
    s32 fade = (s32)((angle - spr->angle) / 0.31415927f * 128.0f);
    alpha -= fade;
    return alpha;
}

extern "C" void func_002E3340(TakaBarrier *spr, GifPacket *packet, f32 r0, f32 r1, f32 y0, f32 y1, f32 a0, f32 a1) {
    sceVu0FVECTOR points[2];
    sceVu0IVECTOR p;
    f32 c, s;
    func_002E30A8(spr);
    u8 alpha0 = func_002E32D0(spr, a0);
    u8 alpha1 = func_002E32D0(spr, a1);
    BeginPacket(packet);
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = SCE_GS_SET_TEST_2(1, 6, 0, 0, 0, 0, 1, 3);
    ((SpriteAlpha *)func_002E3A50(packet))->Set(0, 2, 0, 1, 128);
    SpriteVertex *v = (SpriteVertex *)func_002E3F78(packet, 0x240, 66);
    points[0][1] = y0;
    points[1][1] = y1;
    points[0][3] = points[1][3] = 1.0f;
    for (s32 i = 0; i < 32; i++) {
        f32 angle = (i - 16) * 3.14159274f / 16.0f;
        c = _cos(angle);
        s = _sin(angle);
        GetX(points[0]) = r0 * c;
        GetZ(points[0]) = r0 * s;
        GetX(points[1]) = r1 * c;
        GetZ(points[1]) = r1 * s;
        sceVu0RotTransPers(p, spr->wsm, points[0], 1);
        v->xyz.Set(p[0], p[1], p[2]);
        func_002E3180(spr, points[0], &v->color);
        v->color.a = alpha0;
        v++;
        sceVu0RotTransPers(p, spr->wsm, points[1], 1);
        v->xyz.Set(p[0], p[1], p[2]);
        func_002E3180(spr, points[1], &v->color);
        v->color.a = alpha1;
        v++;
    }
    f32 angle = -3.14159274f;
    c = _cos(angle);
    s = _sin(angle);
    GetX(points[0]) = r0 * c;
    GetZ(points[0]) = r0 * s;
    GetX(points[1]) = r1 * c;
    GetZ(points[1]) = r1 * s;
    sceVu0RotTransPers(p, spr->wsm, points[0], 1);
    v->xyz.Set(p[0], p[1], p[2]);
    func_002E3180(spr, points[0], &v->color);
    v->color.a = alpha0;
    v++;
    sceVu0RotTransPers(p, spr->wsm, points[1], 1);
    v->xyz.Set(p[0], p[1], p[2]);
    func_002E3180(spr, points[1], &v->color);
    v->color.a = alpha1;

    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

extern "C" void func_002E3740(TakaBarrier *spr, GifPacket *packet) {
    if (spr->angle == 0.0f) {
        return;
    }

    for (s32 i = 0; i < 16; i++) {
        f32 a0 = i * 3.14159274f / 16.0f;
        f32 y0 = spr->radius * _cos(a0);
        f32 r0 = spr->radius * _sin(a0);
        f32 a1, y1, r1;
        if (i == 15) {
            y1 = -spr->radius;
            a1 = 3.14159274f;
            r1 = 0.0f;
        } else {
            a1 = (i + 1) * 3.14159274f / 16.0f;
            y1 = spr->radius * _cos(a1);
            r1 = spr->radius * _sin(a1);
        }
        func_002E3340(spr, packet, r0, r1, y0, y1, a0, a1);
    }
}

extern "C" GifAD *func_002E3888(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

extern "C" GifAD *func_002E3920(GifPacket *packet) {
    return packet->Add(SCE_GS_ZBUF_2);
}

extern "C" GifAD *func_002E39B8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_2);
}

extern "C" GifAD *func_002E3A50(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_2);
}

extern "C" GifAD *func_002E3AE8(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_2);
}

extern "C" GifAD *func_002E3B80(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_2);
}

extern "C" GifAD *func_002E3C18(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

extern "C" GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

extern "C" GifAD *func_002E3D70(GifPacket *packet) {
    return packet->Add(SCE_GS_RGBAQ);
}

extern "C" GifAD *func_002E3E08(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<32, 0x2000000000008000UL, 0x53>(vertices);
}

extern "C" GifAD *func_002E3EC0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x4;
    return packet->Begin<32, 0x2000000000008000UL, 0x51>(vertices);
}

extern "C" GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0xC;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

extern "C" GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

extern "C" s32 func_002E40F0(TakaSprBase *spr, sceVu0IVECTOR p) {
    return InView(p);
}

extern "C" s32 func_002E4140(TakaSprBase *spr, sceVu0IVECTOR p) {
    return InView(p);
}

extern "C" {

extern DerivedTypeInfo D_6656D8;

TypeInfo *func_002E4190() {
    if (!D_6656D8.name) {
        func_002E4430();
        __rtti_si(&D_6656D8, "11TakaBarrier", &D_3FC8C8);
    }
    return &D_6656D8;
}

extern DerivedTypeInfo D_665708;

TypeInfo *func_002E41E0() {
    if (!D_665708.name) {
        func_002E4430();
        __rtti_si(&D_665708, "9TakaSmoke", &D_3FC8C8);
    }
    return &D_665708;
}

extern DerivedTypeInfo D_6656C8;

TypeInfo *func_002E4230() {
    if (!D_6656C8.name) {
        func_002E4430();
        __rtti_si(&D_6656C8, "10TakaHitBit", &D_3FC8C8);
    }
    return &D_6656C8;
}

extern DerivedTypeInfo D_6656E8;

TypeInfo *func_002E4280() {
    if (!D_6656E8.name) {
        func_002E4430();
        __rtti_si(&D_6656E8, "10TakaBachi2", &D_3FC8C8);
    }
    return &D_6656E8;
}

extern DerivedTypeInfo D_665718;

TypeInfo *func_002E42D0() {
    if (!D_665718.name) {
        func_002E4430();
        __rtti_si(&D_665718, "9TakaElmes", &D_3FC8C8);
    }
    return &D_665718;
}

extern DerivedTypeInfo D_665728;

TypeInfo *func_002E4320() {
    if (!D_665728.name) {
        func_002E4430();
        __rtti_si(&D_665728, "13TakaGenkiRing", &D_3FC8C8);
    }
    return &D_665728;
}

extern DerivedTypeInfo D_665738;
TypeInfo *func_002E43C0();
extern DerivedTypeInfo D_6656F8;

TypeInfo *func_002E4370() {
    if (!D_6656F8.name) {
        func_002E43C0();
        __rtti_si(&D_6656F8, "15TakaBillSprite2", &D_665738);
    }
    return &D_6656F8;
}

TypeInfo *func_002E43C0() {
    if (!D_665738.name) {
        func_002E4430();
        __rtti_si(&D_665738, "14TakaBillSprite", &D_3FC8C8);
    }
    return &D_665738;
}

TakaSprBase *func_002E4410(TakaSprBase *spr) {
    return spr->next;
}

s32 func_002E4418(TakaSprBase *spr) {
    return spr->type;
}

void func_002E4420(TakaSprBase *spr, TakaSprBase *next) {
    spr->next = next;
}

void func_002E4428(TakaSprBase *spr, s32 type) {
    spr->type = type;
}

TypeInfo *func_002E4430() {
    if (!D_3FC8C8.name) {
        __rtti_user(&D_3FC8C8, "11TakaSprBase");
    }
    return &D_3FC8C8;
}

}

// 0x002E4474 passes m as both the destination and source.
extern "C" void sceVu0TransMatrix(sceVu0FMATRIX dst, sceVu0FMATRIX src, sceVu0FVECTOR pos);

extern "C" void func_002E4470(sceVu0FMATRIX m, sceVu0FVECTOR pos) {
    sceVu0TransMatrix(m, m, pos);
}

extern "C" void func_002E4480(sceVu0FMATRIX m) {
    sceVu0UnitMatrix(m);
}

extern "C" void func_002E4488(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}
