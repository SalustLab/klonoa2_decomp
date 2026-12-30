#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_draw.h"

extern "C" {
#include "nakano/k_math.h"
}

// The laser DMA at 0x28EA98 copies 21 quadwords from 0x64F800.
// The initializer at 0x28E708 writes 16 vertices and two colours.
struct LaserModel {
    struct Point {
        sceVu0FVECTOR v;
        Point() {}
    } point[16];

    struct Colour {
        sceVu0IVECTOR v;
        Colour() {}
        void Set(s32 r, s32 g, s32 b) {
            v[0] = r;
            v[1] = g;
            v[2] = b;
        }
    } colour[2];

    f32 height[2];
    struct TexEnv {
        f32 x, y, w, h, tw, th;
    } env;
    unsigned long tex0;
    s16 texid;

    static void *operator new(unsigned int, void *address) { return address; }
};

extern u128 D_64F800[21];

struct LaserTex0 {
    unsigned long : 26;
    unsigned long TW : 4;
    unsigned long TH : 4;
    unsigned long TCC : 1;
    unsigned long TFX : 2;
    unsigned long : 18;
    unsigned long CSM : 1;
    unsigned long CSA : 5;
    unsigned long CLD : 3;
};

static inline void Get(LaserModel::TexEnv *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    LaserTex0 *tex = (LaserTex0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

extern "C" f32 func_00291330(f32);

struct LaserVertex {
    CFVector stq;
    CIVector rgba __attribute__((aligned(16)));
    CIVector xyz;

    LaserVertex operator=(const LaserVertex &src) {
        ee_copy_qword(&stq, &src.stq);
        ee_copy_qword(&rgba, &src.rgba);
        ee_copy_qword(&xyz, &src.xyz);
        return *this;
    }

    static bool Inside(s32 *xyz) {
        return ((xyz[0] | xyz[1] | (xyz[2] >> 4)) >> 16) == 0;
    }
};

static inline LaserVertex *LaserCap(LaserModel *model, CGifPacket *pp, sceVu0FMATRIX lsm,
                                    sceVu0IVECTOR colour, f32 *alpha, f32 scroll) {
    f32 height = model->height[0];
    LaserVertex *base = (LaserVertex *)pp->m_end;
    LaserVertex *out = base;
    f32 *opacity = alpha;
    s32 i = 0;
    LaserModel::Point *point = model->point;
    for (; i < 16; i++, out++, point++, opacity++) {
        out->stq.s = model->env.x + model->env.w * i * (1.0f / 15.0f);
        out->stq.t = model->env.y + model->env.h * (scroll + height);
        out->stq.q = 1.0f;
        ee_copy_qword(&out->rgba, colour);
        out->rgba.a = *opacity * (1.0f - height);
        point->v[1] = height;
        s32 *v = &out->xyz.x;
        abVu0RotTransPers(v, lsm, point->v, 0);
        bool inside = ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
        v[3] = !inside << 15;
        if (!inside) return NULL;
    }
    pp->m_end = (CGifPacket::CData *)out;
    pp->Terminate(0x412, 3, 0x24D);
    return base;
}

struct LaserCursor {
    LaserVertex *out;
};

static inline LaserVertex *LaserRing(LaserModel *model, volatile LaserCursor *cursor, LaserVertex *prev,
                                     s32 step, sceVu0FMATRIX lsm, sceVu0IVECTOR colour,
                                     f32 (&alpha)[16], f32 height, f32 scroll) {
    LaserVertex *base = cursor->out + 1;
    f32 *opacity = alpha;
    for (s32 i = 0; i < 16; i++, opacity++) {
        *cursor->out = *prev;
        prev += step;
        LaserVertex *slot = cursor->out + 1;
        cursor->out = slot;
        slot->stq.s = model->env.x + model->env.w * i * (1.0f / 15.0f);
        cursor->out->stq.t = model->env.y + model->env.h * (scroll + height);
        cursor->out->stq.q = 1.0f;
        LaserVertex *current = cursor->out;
        ee_copy_qword(&current->rgba, colour);
        current->rgba.a = *opacity * (1.0f - height);
        model->point[i].v[1] = height;
        abVu0RotTransPers(&cursor->out->xyz.x, lsm, model->point[i].v, 0);
        LaserVertex *vertex = cursor->out;
        vertex->xyz.w = !LaserVertex::Inside(&vertex->xyz.x) << 15;
        LaserVertex *next = cursor->out;
        if (!LaserVertex::Inside(&next->xyz.x)) return NULL;
        cursor->out = next + 1;
    }
    return base;
}

static inline void LaserUnitAxis() {
    ((f32 *)0x70000030)[0] = 0.0f;
    ((f32 *)0x70000030)[1] = 1.0f;
    ((f32 *)0x70000030)[2] = 0.0f;
    ((f32 *)0x70000030)[3] = 1.0f;
}

extern "C" s32 func_0028E038(LaserModel *model, CGifPacket *pp, sceVu0FMATRIX lsm, sceVu0FMATRIX lwm,
                             sceVu0IVECTOR colour, f32 scroll, s32 textured) {
    f32 alpha[16];
    ParticleMatrix &world = *(ParticleMatrix *)lwm;
    LaserUnitAxis();
    ee_apply_matrix((f32 *)0x70000030, world.Get(), (f32 *)0x70000030);
    f32 level = func_00291330(((f32 *)0x70000030)[2]) - 0.7f;
    if (level < 0.0f) level = 0.0f;
    else level *= 255.0f;
    for (s32 i = 0; i < 16; i++) {
        f32 *point = (f32 *)0x70000000;
        ((CFVector *)model->point[i].v)->y = 0.0f;
        ee_apply_matrix(point, world.Get(), model->point[i].v);
        if (point[2] < -0.4f) {
            f32 value = (-0.4f - point[2]) * 256.0f;
            if (value < level) value = level;
            alpha[i] = value;
        } else alpha[i] = level;
        alpha[i] *= ((CIVector *)colour)->a * (1.0f / 128.0f);
    }

    LaserVertex *prev = LaserCap(model, pp, lsm, colour, alpha, scroll);
    if (!prev) return 0;
    LaserCursor cursor;
    cursor.out = (LaserVertex *)pp->m_end;
    *cursor.out++ = prev[15];
    s32 j = 1;
    s32 step = 1;
    for (; j < 2; j++, step = 2) {
        prev = LaserRing(model, &cursor, prev, step, lsm, colour, alpha, model->height[j], scroll);
        if (!prev) return 0;
    }
    LaserVertex *last = cursor.out++;
    LaserVertex *end = cursor.out;
    *last = *prev;
    pp->m_end = (CGifPacket::CData *)end;
    pp->Terminate(0x412, 3, 0x24C | ((unsigned long)(u32)textured << 4));
    return 1;
}

extern "C" void func_0028E708(s32 texid) {
    LaserModel *model = (LaserModel *)D_64F800;
    CTexManager *manager = &CTexManager::m_instance;
    model->tex0 = texinfo[manager->Index(texid)].tex0;
    LaserTex0 *tex = (LaserTex0 *)&model->tex0;
    tex->TCC = 0;
    tex->TFX = 3;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
    model->texid = texid;
    Get(&model->env, model->texid);

    f32 angle = -M_PIf;
    s32 i;
    for (i = 0; i < 16; i++) {
        f32 x = _sin(angle);
        f32 z = _cos(angle);
        model->point[i].v[0] = x;
        model->point[i].v[1] = 0.0f;
        model->point[i].v[2] = z;
        model->point[i].v[3] = 1.0f;
        angle += M_TWOPIf / 16;
    }
    for (i = 0; i < 2; i++) model->height[i] = i;
    for (i = 0; i < 2; i++) model->colour[i].Set(255, 255, 255);
}

extern "C" {
void abDrawLaserA3(f32 *, f32 *, s32 *, f32, f32, s32, f32);

void func_0028EA10(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length) {
    abDrawLaserA3(pos, dir, colour, width, length, 1, -width);
}

void func_0028EA20(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length, s32 flare) {
    abDrawLaserA3(pos, dir, colour, width, length, flare, -width);
}
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);

struct LaserDraw {
    static void SetWhite(s32 alpha) {
        ((s32 *)0x70000040)[0] = 255;
        ((s32 *)0x70000040)[1] = 255;
        ((s32 *)0x70000040)[2] = 255;
        ((s32 *)0x70000040)[3] = alpha;
    }

    static void SetOuter(s32 r, s32 g, s32 b, s32 alpha) {
        ((s32 *)0x70000050)[0] = r;
        ((s32 *)0x70000050)[1] = g;
        ((s32 *)0x70000050)[2] = b;
        ((s32 *)0x70000050)[3] = alpha;
    }

    static void FlareAxis() {
        ((f32 *)0x70000000)[0] = 0.0f;
        ((f32 *)0x70000000)[1] = 1.0f;
        ((f32 *)0x70000000)[2] = 0.0f;
        ((f32 *)0x70000000)[3] = 1.0f;
    }

    static void ZAxis() {
        ((f32 *)0x70000010)[0] = 0.0f;
        ((f32 *)0x70000010)[1] = 0.0f;
        ((f32 *)0x70000010)[2] = 1.0f;
        ((f32 *)0x70000010)[3] = 0.0f;
    }

    static void SetScale(f32 *p, f32 x, f32 y, f32 z) {
        p[0] = x;
        p[1] = y;
        p[2] = z;
    }

    static void BuildBasis(sceVu0FMATRIX dst, f32 *x, f32 *y, sceVu0FVECTOR *axes) {
        ee_normalize_vf2(axes[0], x);
        ee_normalize_vf2(axes[1], y);
        func_00243508(axes[2], axes[0], axes[1]);
        f32 *right = axes[0];
        f32 *up = axes[1];
        f32 *forward = axes[2];
        ee_unit_matrix(dst);
        ee_copy_basis_rows(dst, right, up, forward);
    }

    static void ApplyScale(sceVu0FMATRIX dst, f32 *scale) {
        sceVu0FMATRIX m;
        ee_unit_matrix(m);
        m[0][0] = scale[0];
        m[1][1] = scale[1];
        m[2][2] = scale[2];
        ee_mul_matrix(dst, dst, m);
    }

    static void RotateZ(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static void RotateY(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static void RotateX(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static bool Visible(sceVu0FMATRIX mtx) {
        s32 *v = (s32 *)0x70000040;
        abVu0RotTransPers(v, mtx, (f32 *)0x70000000, 0);
        bool inside = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
        return inside;
    }

    static s32 CheckBox(ParticleMatrix &mat) {
        f32 *pos = (f32 *)0x70000000;
        f32 *low = (f32 *)0x70000010;
        f32 *high = (f32 *)0x70000020;
        s32 *v = (s32 *)0x70000040;
        ee_copy_next_qword(pos);
        if (Visible(mat.Get()) && v[3] > 0) return 8;
        pos[0] = high[0];
        if (Visible(mat.Get()) && v[3] > 0) return 7;
        pos[1] = high[1];
        if (Visible(mat.Get()) && v[3] > 0) return 6;
        pos[0] = low[0];
        if (Visible(mat.Get()) && v[3] > 0) return 5;
        pos[2] = high[2];
        if (Visible(mat.Get()) && v[3] > 0) return 4;
        pos[1] = low[1];
        if (Visible(mat.Get()) && v[3] > 0) return 3;
        pos[0] = high[0];
        if (Visible(mat.Get()) && v[3] > 0) return 2;
        // The last corner really copies max.y to x (0x28F6A8 and 0x290AD0).
        pos[0] = high[1];
        if (Visible(mat.Get())) {
            bool positive = v[3] > 0;
            if (positive) return 1;
        }
        return 0;
    }

    // Both draws test the same box but the textured pass uses the outer matrix.
    template<int projection>
    static s32 Check(ParticleBounds *bounds) {
        ee_copy_qword((void *)0x70000010, bounds->min);
        ee_copy_qword((void *)0x70000020, bounds->max);
        sceVu0FVECTOR a, b;
        ee_apply_matrix(a, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000010);
        ee_apply_matrix(b, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000020);
        f32 *cam = (f32 *)0x70000000;
        ee_copy_qword(cam, GameGbl.cam.posi);
        if (a[0] < cam[0] && cam[0] < b[0] &&
            a[1] < cam[1] && cam[1] < b[1] &&
            a[2] < cam[2] && cam[2] < b[2]) return 1;

        f32 step = 2.0f / (2 * bounds->count - 1);
        ParticleMatrix scale, test;
        u16 subdivisions = bounds->count;
        ee_copy_matrix(test.Get(), (void *)projection);
        ee_unit_matrix(scale.Get());
        f32 t = 1.0f - step;
        s32 i = 0;
        s32 limit = (s16)subdivisions;
        while (i < limit) {
            if (CheckBox(test)) return 1;
            scale.rows[0].v[0] = scale.rows[1].v[1] = scale.rows[2].v[2] = t;
            ee_mul_matrix(test.Get(), *(sceVu0FMATRIX *)projection, scale.Get());
            t -= step;
            ++i;
            limit = bounds->count;
        }
        return 0;
    }
};

extern "C" s32 game_count;
extern "C" void abDrawFlaer(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32);

extern "C" void abDrawLaserA3(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length, s32 flare, f32 priority) {
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0xF00001A0;
    dma[0x10 / 4] = (u32)D_64F800;
    dma[0x20 / 4] = 21;
    dma[0] = 0x100;
    CGifPacket packet;
    packet.Init((void *)0x700002F0);
    CGifPacket *pp = &packet;
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    LaserModel *model = (LaserModel *)D_64F800;
    pp->Add(SCE_GS_TEST_2, 0x71001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->tex0);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    ee_copy_qword((void *)0x70000190, dir);
    ((f32 *)0x70000190)[3] = 0.0f;
    LaserDraw::ZAxis();
    func_00243508((f32 *)0x70000180, (f32 *)0x70000010, (f32 *)0x70000190);
    LaserDraw::SetScale((f32 *)0x70000010, width, length, width);
    {
        f32 *scale = (f32 *)0x70000010;
        sceVu0FVECTOR *rows = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *basis = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR axes[3];
        LaserDraw::BuildBasis(basis, (f32 *)0x70000180, (f32 *)0x70000190, axes);
        rows[2][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[0][3] = 0.0f;
        LaserDraw::ApplyScale(basis, scale);
    }
    sceVu0FMATRIX *world = (sceVu0FMATRIX *)0x700000C0;
    ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x70000080, pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x700000C0);
    // Expand the envelope for culling and for the second, coloured pass.
    sceVu0FVECTOR *outer = (sceVu0FVECTOR *)0x70000100;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000100);
    outer[0][0] = 2.0f;
    (*(sceVu0FMATRIX *)0x70000100)[1][1] = 1.2f;
    (*(sceVu0FMATRIX *)0x70000100)[2][2] = 2.0f;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x70000100);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000100, *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000100);

    ParticleBounds bounds;
    ParticleBounds *box = &bounds;
    bounds.min[0] = -1.0f;
    bounds.min[1] = 0.0f;
    bounds.min[2] = -1.0f;
    bounds.min[3] = 1.0f;
    bounds.max[0] = 1.0f;
    bounds.max[1] = 1.0f;
    bounds.max[2] = 1.0f;
    bounds.max[3] = 1.0f;
    box->matrix = world;
    box->count = 1;
    if (!LaserDraw::Check<0x70000100>(box)) return;

    ((f32 *)0x70000010)[0] = 1.0f;
    ((f32 *)0x70000010)[1] = 1.0f;
    ((f32 *)0x70000010)[2] = 1.0f;
    {
        sceVu0FVECTOR axes[3];
        f32 *scale = (f32 *)0x70000010;
        sceVu0FVECTOR *rows = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *basis = (sceVu0FVECTOR *)0x700000C0;
        LaserDraw::BuildBasis(basis, (f32 *)0x70000180, (f32 *)0x70000190, axes);
        rows[2][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[0][3] = 0.0f;
        LaserDraw::ApplyScale(basis, scale);
    }
    {
        sceVu0FMATRIX rotation;
        sceVu0FVECTOR *rot = rotation;
        LaserDraw::RotateZ(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[2]);
        LaserDraw::RotateY(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[1]);
        LaserDraw::RotateX(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[0]);
    }
    sceDmaSync(DmaChtoSPR, 0, 0);
    f32 scroll = 8.0f - (game_count & 127) * (6.0f / 128.0f);
    LaserDraw::SetWhite(colour[3]);
    if (!func_0028E038((LaserModel *)0x700001A0, pp, *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x700000C0,
                       (s32 *)0x70000040, scroll, 1)) return;
    ee_copy_qword((void *)0x70000040, colour);
    if (!func_0028E038((LaserModel *)0x700001A0, pp, *(sceVu0FMATRIX *)0x70000100, *(sceVu0FMATRIX *)0x700000C0,
                       (s32 *)0x70000040, scroll, 1)) return;
    if (!flare) SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();

    f32 *axis = (f32 *)0x70000000;
    LaserDraw::FlareAxis();
    ee_apply_matrix((f32 *)0x70000000, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000);
    f32 intensity;
    if (axis[2] < 0.0f) intensity = axis[2] * axis[2];
    else intensity = 0.0f;
    sceDmaSync(DmaChGIF, 0, 0);
    if (flare) {
        LaserDraw::SetWhite((192 + (s32)(intensity * 60.0f)) * colour[3] / 128);
        LaserDraw::SetOuter(colour[0], colour[1], colour[2], 0);
        abDrawFlaer(pos, width * 2.0f, (s32 *)0x70000040, (s32 *)0x70000050, priority);
        abDrawFlaer(pos, width * 6.0f * (intensity * 0.5f + 1.0f), (s32 *)0x70000040, (s32 *)0x70000050, priority);
    }
}

extern "C" void func_00290100(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length, s32 mode) {
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0xF00001A0;
    dma[0x10 / 4] = (u32)D_64F800;
    dma[0x20 / 4] = 21;
    dma[0] = 0x100;
    CGifPacket packet;
    packet.Init((void *)0x700002F0);
    CGifPacket *pp = &packet;
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, mode ? 0x71001 : 0x31001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    ee_copy_qword((void *)0x70000190, dir);
    ((f32 *)0x70000190)[3] = 0.0f;
    LaserDraw::ZAxis();
    func_00243508((f32 *)0x70000180, (f32 *)0x70000010, (f32 *)0x70000190);
    LaserDraw::SetScale((f32 *)0x70000010, width, length, width);
    {
        f32 *scale = (f32 *)0x70000010;
        sceVu0FVECTOR *rows = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *basis = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR axes[3];
        LaserDraw::BuildBasis(basis, (f32 *)0x70000180, (f32 *)0x70000190, axes);
        rows[2][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[0][3] = 0.0f;
        LaserDraw::ApplyScale(basis, scale);
    }
    sceVu0FMATRIX *world = (sceVu0FMATRIX *)0x700000C0;
    ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x70000080, pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x700000C0);

    ParticleBounds bounds;
    ParticleBounds *box = &bounds;
    bounds.min[0] = -1.0f;
    bounds.min[1] = 0.0f;
    bounds.min[2] = -1.0f;
    bounds.min[3] = 1.0f;
    bounds.max[0] = 1.0f;
    bounds.max[1] = 1.0f;
    bounds.max[2] = 1.0f;
    bounds.max[3] = 1.0f;
    box->matrix = world;
    box->count = 1;
    if (!LaserDraw::Check<0x70000080>(box)) return;

    ((f32 *)0x70000010)[0] = 1.0f;
    ((f32 *)0x70000010)[1] = 1.0f;
    ((f32 *)0x70000010)[2] = 1.0f;
    {
        sceVu0FVECTOR axes[3];
        f32 *scale = (f32 *)0x70000010;
        sceVu0FVECTOR *rows = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *basis = (sceVu0FVECTOR *)0x700000C0;
        LaserDraw::BuildBasis(basis, (f32 *)0x70000180, (f32 *)0x70000190, axes);
        rows[2][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[0][3] = 0.0f;
        LaserDraw::ApplyScale(basis, scale);
    }
    {
        sceVu0FMATRIX rotation;
        sceVu0FVECTOR *rot = rotation;
        LaserDraw::RotateZ(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[2]);
        LaserDraw::RotateY(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[1]);
        LaserDraw::RotateX(rot, *(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, GameGbl.cam.ang[0]);
    }
    sceDmaSync(DmaChtoSPR, 0, 0);
    ee_copy_qword((void *)0x70000040, colour);
    if (!func_0028E038((LaserModel *)0x700001A0, pp, *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x700000C0,
                       (s32 *)0x70000040, 0.0f, 0)) {
        sceDmaSync(DmaChGIF, 0, 0);
        return;
    }
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" {
f32 func_00291330(f32 value) {
    if (!(value > 0.0f)) value = -value;
    return value;
}
}

// The constructor table at 0x331930 points to 0x291350.
extern "C" void __unk_ctor2() {
    new (D_64F800) LaserModel;
}

extern "C" void func_002913A0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00291440(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00291460(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00291468(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
