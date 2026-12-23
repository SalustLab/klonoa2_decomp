#include "common.h"
#include "abe/ab_object.h"

extern u16 rndnum;

static inline u16 abRand() {
    return rndnum = rndnum * 109 + 1021;
}

static inline f32 abFRand(s32 base = 256) {
    return (f32)(abRand() % (base + 1)) / base;
}

class CObjItemptclB {
protected:
    static const s32 D_ALPHA = 6;
    static const s32 LOOP = 16;
    static const f32 ROT = 0.1f;
    static const f32 SCALE = 3.0f;

    CIVector m_color __attribute__((aligned(16)));
    CIVector m_color2[LOOP];
    f32 m_rot;
    f32 m_drot;
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_roty;
    f32 m_rotz;
    f32 m_scale[LOOP];

    void InitSub(f32 dzoom);

public:
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

class CObjItemptclC {
protected:
    static const s32 N_CIRCLE = 3;
    CObjItemptclB m_itemptclB[N_CIRCLE];

public:
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

void CObjItemptclB::InitSub(f32 dzoom) {
    m_rot = -M_PIf;
    m_drot = ROT;
    m_zoom = 0.0f;
    m_dzoom = dzoom;
    m_roty = -M_PIf + abFRand() * M_TWOPIf;
    m_rotz = -M_PIf + abFRand() * M_TWOPIf;
    for (s32 i = 0; i < LOOP; i++) {
        m_scale[i] = (abFRand() * 10.0f + 1.0f) * SCALE;
    }
}

void CObjItemptclB::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjItemptclB::OnMain(OBJWORK *objw) {
    m_color.a -= D_ALPHA;
    if (m_color.a < D_ALPHA && objw != NULL) {
        objw->bun0 = 2;
    }
    m_rot += ROT;
    m_zoom += m_dzoom;
    m_dzoom *= 0.98f;
    m_drot *= 0.99f;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    } else if (m_rot < -M_PIf) {
        m_rot += M_TWOPIf;
    }
}

void CObjItemptclC::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjItemptclC::OnMain(OBJWORK *objw) {
    // Retail stops at +0x2E0, the start of the last element.
    CObjItemptclB *p = m_itemptclB;
    do {
        p->OnMain(objw);
    } while ((s32)++p < (s32)&m_itemptclB[N_CIRCLE - 1]);
}
