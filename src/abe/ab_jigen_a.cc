#include "ab_jigen_a.h"

#include "abe/ab_particle_model.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"

extern "C" {
    void abJigenDraw(OBJWORK *objw, JIGEN_WORK *jgnw) {
        // TODO
    }

    extern void (*__abJigenAnimeTbl[])(OBJWORK *, JIGEN_WORK *);

    void abJigenAnime(OBJWORK *objw, JIGEN_WORK *jgnw) {
        __abJigenAnimeTbl[jgnw->bun0](objw, jgnw);
    }

    void func_00283D90(JIGEN_WORK *jgnw) {
        if (jgnw->m_particle) {
            jgnw->m_particle->bun0 = 2;
        }
    }
}

struct CJigenModel {
    sceVu0FVECTOR m_point_top;
    sceVu0FVECTOR m_point[4][12];
    sceVu0IVECTOR m_color[2][5];
    unsigned long m_tex0;
    s16 m_texid;

    void Init() {
        f32 r[4] = {0.2f, 0.6f, 1.0f, 2.0f};
        f32 z[5] = {-1.8f, -0.6f, 0.0f, -0.1f, -0.75f};
        m_texid = 4;
        m_tex0 = texinfo[CTexManager::m_instance.Index(4)].tex0;
        m_color[0][0][0] = 0;
        m_color[0][0][1] = 0;
        m_color[0][0][2] = 0;
        m_color[0][0][3] = 127;
        m_color[0][1][0] = 0;
        m_color[0][1][1] = 0;
        m_color[0][1][2] = 0;
        m_color[0][1][3] = 127;
        m_color[0][2][0] = 32;
        m_color[0][2][1] = 32;
        m_color[0][2][2] = 32;
        m_color[0][2][3] = 127;
        m_color[0][3][0] = 96;
        m_color[0][3][1] = 96;
        m_color[0][3][2] = 96;
        m_color[0][3][3] = 127;
        m_color[0][4][0] = 64;
        m_color[0][4][1] = 64;
        m_color[0][4][2] = 64;
        m_color[0][4][3] = 0;
        m_color[1][0][0] = 0;
        m_color[1][0][1] = 0;
        m_color[1][0][2] = 0;
        m_color[1][0][3] = 0;
        m_color[1][1][0] = 0;
        m_color[1][1][1] = 0;
        m_color[1][1][2] = 0;
        m_color[1][1][3] = 127;
        m_color[1][2][0] = 0;
        m_color[1][2][1] = 32;
        m_color[1][2][2] = 64;
        m_color[1][2][3] = 127;
        m_color[1][3][0] = 64;
        m_color[1][3][1] = 128;
        m_color[1][3][2] = 128;
        m_color[1][3][3] = 127;
        m_color[1][4][0] = 0;
        m_color[1][4][1] = 64;
        m_color[1][4][2] = 128;
        m_color[1][4][3] = 0;

        m_point_top[0] = 0.0f;
        m_point_top[1] = 0.0f;
        m_point_top[2] = -3.0f;
        m_point_top[3] = 1.0f;
        sceVu0FVECTOR (*points)[12] = m_point;
        for (s32 j = 0; j < 4; j++) {
            f32 a = M_PIf;
            sceVu0FVECTOR *p = points[j];
            for (s32 i = 0; i < 12; i++, p++) {
                f32 x = _cos(a) * r[j];
                f32 y = _sin(a) * r[j];
                f32 depth = z[j];
                (*p)[0] = x;
                (*p)[1] = y;
                (*p)[2] = depth;
                (*p)[3] = 1.0f;
                a -= M_TWOPIf / 12;
            }
        }
    }
};

struct CHoshiModel {
    u128 m_header;
    sceVu0FVECTOR m_point[8];
    void Init() {
        m_point[0][0] = 0.0f;
        m_point[0][1] = 0.0f;
        m_point[0][2] = 0.0f;
        m_point[0][3] = 1.0f;
        f32 a = -M_PIf;
        sceVu0FVECTOR *start = m_point + 1;
        sceVu0FVECTOR *p = start;
        s32 i;
        for (i = 0; i < 6; i++, p++) {
            f32 x = _cos(a);
            f32 y = _sin(a);
            (*p)[0] = x;
            (*p)[1] = y;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 6;
        }
        ee_copy_qword(m_point[i + 1], *start);
    }
};

CJigenModel *jigenModel = NULL;
CJigenModel *jigenModelData = NULL;
static CHoshiModel *hoshiModel;
static CHoshiModel *hoshiModelData;

extern "C" void abInitJigen(s8 *buffer) {
    jigenModel = jigenModelData = (CJigenModel *)getBuff(1, sizeof(CJigenModel), NULL, NULL);
    jigenModel->Init();
    hoshiModel = hoshiModelData = (CHoshiModel *)getBuff(1, sizeof(CHoshiModel), NULL, NULL);
    hoshiModel->Init();
}
