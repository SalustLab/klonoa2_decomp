#include "abe/ab_drawenv.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/main.h"
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

extern "C" void func_00273A70(f32 *pos);
extern "C" void func_00276020(OBJWORK *objw);
extern "C" void func_00276030(void *data);

struct TrailPoint {
    sceVu0FVECTOR v;
    operator f32 *() { return v; }
};

// The demo CZanzou2<16> stores the ring at +0x10 and its head at +0x110.
struct HanabitamaTrail {
    u8 unk[0x10];
    TrailPoint m_trail[16];
    s16 m_head;
    u16 m_count;
};

class CObjHanabitamaA {
    HanabitamaTrail trail;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
    sceVu0IVECTOR m_color;
    f32 m_gravity;

public:
    void Init(f32 *pos, f32 *speed, s32 *color);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
    void OnDrEff(OBJWORK *objw);

    static bool Create(OBJWORK *&objw, CObjHanabitamaA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHanabitamaA *)getmem(sizeof(CObjHanabitamaA));
        objw->stat0 = 6;
        objw->stat1 = 23;
        objw->work = work;
        objw->bun0 = 0;
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

void CObjHanabitamaA::Init(f32 *pos, f32 *speed, s32 *color) {
    ee_copy_qword(m_pos, pos);
    ee_copy_qword(m_speed, speed);
    m_gravity = 0.5f;
    ee_copy_qword(m_color, color);
    trail.m_head = 0;
    trail.m_count = 16;
    TrailPoint *tail = trail.m_trail;
    for (s32 i = 16; i; i--) {
        ee_copy_qword(tail->v, m_pos);
        tail++;
    }
    CSound::On(0x0012C06402A09B02L, pos, 0);
}

void CObjHanabitamaA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjHanabitamaA::OnMain(OBJWORK *objw) {
    ee_add_xyzw(m_pos, m_pos, m_speed);
    m_speed[1] += m_gravity;
    f32 scale = m_speed[1] * 0.5f;
    f32 x = abFRand() * scale;
    f32 y = abFRand() * scale;
    f32 z = abFRand() * scale;
    ((f32 *)SPR_MEM)[0] = x;
    ((f32 *)SPR_MEM)[1] = y;
    ((f32 *)SPR_MEM)[2] = z;
    ((f32 *)SPR_MEM)[3] = 0.0f;
    ee_add_xyzw((f32 *)SPR_MEM, m_pos, (f32 *)SPR_MEM);
    s32 mask = trail.m_count - 1;
    trail.m_head = (trail.m_head + mask) & mask;
    ee_copy_qword(trail.m_trail[trail.m_head].v, (f32 *)SPR_MEM);
    if (m_speed[1] > 0.0f && objw) {
        objw->bun0 = 2;
    }
    if (--m_color[3] < 2) {
        objw->dreff = NULL;
    }
}

void CObjHanabitamaA::OnDelete(OBJWORK *objw) {
    func_00273A70(m_pos);
    func_00276030(this);
    abEraseObjwork(objw);
}

extern "C" sceVu0FMATRIX camrev;
extern "C" void func_002D9A38(f32 *, sceVu0FMATRIX, f32 *);
extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

struct TrailVertex {
    sceVu0IVECTOR v;
    TrailVertex() {}
    bool Valid() { return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0; }
    bool Visible() { return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00; }
};

struct TrailMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

extern "C" void func_00276008(TrailVertex *&a, TrailVertex *&b);

static inline f32 *ProjectTrailPoint(sceVu0FVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    func_002D9A38(dst, matrix, src);
    return dst;
}

static inline f32 *TrailCross(sceVu0FVECTOR delta, sceVu0FVECTOR axis) {
    func_00243508(delta, delta, axis);
    return delta;
}

void CObjHanabitamaA::OnDrEff(OBJWORK *objw) {
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0xF0001BA0;
    dma[0x10 / 4] = (u32)this;
    dma[0x20 / 4] = sizeof(CObjHanabitamaA) / 16;
    dma[0] = 0x100;

    CGifPacket pack;
    pack.Init((void *)0x70000180);
    CGifPacket *pp = &pack;
    CObjHanabitamaA *work = (CObjHanabitamaA *)0x70001BA0;
    s32 *color = work->m_color;
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pp->SendFromSPAD();
    s32 buf = 1;
    pp->m_buf = (CGifPacket::CData *)(0x70000180 + buf * 0xD10);
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    sceDmaSync(DmaChtoSPR, 0, 0);

    TrailVertex vertices[2][3];
    TrailVertex *a = vertices[0];
    TrailVertex *b = vertices[1];
    s32 curr, next;
    s32 initialAlpha = ((volatile s32 *)color)[3];
    sceVu0FVECTOR delta, point, start, end;
    TrailMatrix mat;
    s32 alpha[2];
    s32 fade = initialAlpha / (s16)work->trail.m_count;

    // Measure the projected width at the head of the trail.
    ee_unit_matrix(mat.Get());
    mat.rows[0].v[0] = mat.rows[1].v[1] = mat.rows[2].v[2] = 10.0f;
    ee_mul_matrix(mat.Get(), camrev, mat.Get());
    ee_translate_matrix(mat.Get(), mat.Get(), work->trail.m_trail[work->trail.m_head]);
    ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());
    {
        sceVu0FVECTOR origin;
        origin[0] = 0.0f;
        origin[1] = 0.0f;
        origin[2] = 0.0f;
        origin[3] = 1.0f;
        ProjectTrailPoint(delta, mat.Get(), origin);
    }
    {
        TrailPoint unitX;
        unitX.v[0] = 1.0f;
        unitX.v[1] = 0.0f;
        unitX.v[2] = 0.0f;
        unitX.v[3] = 1.0f;
        ProjectTrailPoint(point, mat.Get(), unitX);
    }
    ee_sub_xyzw(delta, delta, point);
    ee_mul_xyzw(delta, delta, delta);
    f32 width = _sqrt(delta[0] + delta[1] + delta[3]);
    f32 step = width / (s16)work->trail.m_count;

    abVu0RotTransPers(a[0].v, GameGbl.wsm, work->trail.m_trail[work->trail.m_head], 0);
    TrailVertex *head = a;
    ee_copy_qword(head[1].v, head[0].v);
    ee_copy_qword(head[2].v, head[0].v);
    alpha[0] = color[3];
    alpha[1] = color[3] - fade;
    curr = work->trail.m_head;
    next = (curr + 1) & ((s16)work->trail.m_count - 1);

    for (s32 i = 1; i < (s16)work->trail.m_count; i++) {
        CGifPacket::CData *r = pp->m_end;
        abVu0RotTransPers(b[1].v, GameGbl.wsm, work->trail.m_trail[next], 0);
        ProjectTrailPoint(start, GameGbl.wsm, work->trail.m_trail[curr]);
        ProjectTrailPoint(end, GameGbl.wsm, work->trail.m_trail[next]);
        ee_sub_xyzw(delta, end, start);
        {
            sceVu0FVECTOR axis;
            axis[0] = 0.0f;
            axis[1] = 0.0f;
            axis[2] = 1.0f;
            axis[3] = 1.0f;
            ee_normalize_vf2(delta, TrailCross(delta, axis));
        }
        width -= step;
        delta[0] *= width;
        delta[1] *= width * 0.5f;
        ee_add_xyzw(point, end, delta);
        TrailVertex *vtx = b;
        ee_ftoi4_vf2(vtx[0].v, point);
        s32 z = vtx[1].v[2];
        vtx[0].v[2] = z;
        ee_scale_xyzw(delta, delta, -1.0f);
        ee_add_xyzw(point, end, delta);
        ee_ftoi4_vf2(vtx[2].v, point);
        vtx[2].v[2] = z;

        // The strip draws a triangle only if all three vertices are valid and at least one is visible.
        s32 visible = 0, valid = 0;
        for (s32 j = 0; j < 3; j++) {
            TrailVertex *v = a;
            for (s32 k = 0; k < 2; k++) {
                valid = (valid >> 1) | (v[j].Valid() << 2);
                visible = (visible >> 1) | (v[j].Visible() << 2);
                ee_copy_qword(&r[0], color);
                r[0].word[3] = j == 1 ? alpha[k] : 0;
                ee_copy_qword(&r[1], v[j].v);
                r[1].word[3] = (valid != 7 || !visible) << 15;
                r += 2;
                v = b;
            }
        }
        pp->m_end = r;
        pp->Terminate(0x41, 2, 0x34C);
        func_00276008(a, b);
        alpha[0] = alpha[1];
        alpha[1] -= fade;
        curr = next;
        next = (next + 1) & ((s16)work->trail.m_count - 1);
    }

    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    buf ^= 1;
    pp->m_buf = (CGifPacket::CData *)(0x70000180 + buf * 0xD10);
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_00275ED0(f32 *pos) {
    OBJWORK *objw;
    CObjHanabitamaA *work;
    if (!CObjHanabitamaA::Create(objw, work, pos)) {
        return;
    }
    objw->drmiref = objw->dreff = func_00276020;
    sceVu0IVECTOR color;
    sceVu0FVECTOR speed;
    // 0x00275F5C..0x00275FBC still advances the seed twice before using a fixed colour.
    abRand();
    s32 channel = (u16)(abRand() % 3U);
    (void)channel;
    color[0] = 255;
    color[1] = 128;
    color[2] = 64;
    color[3] = 100;
    speed[0] = 0.0f;
    speed[1] = -50.0f;
    speed[2] = 0.0f;
    speed[3] = 0.0f;
    work->Init(pos, speed, color);
}

extern "C" void func_00276000(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_00276008(TrailVertex *&a, TrailVertex *&b) {
    TrailVertex *tmp = a;
    a = b;
    b = tmp;
}

extern "C" void func_00276020(OBJWORK *objw) {
    ((CObjHanabitamaA *)objw->work)->OnDrEff(objw);
}

extern "C" void func_00276030(void *data) {
    freemem(data);
}

extern "C" void func_00276038(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002760D8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002760F8(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00276100(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00276108(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
