#include "ab_jigen_a.h"
#include "abe/ab_util.h"

#include "abe/ab_particle_model.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/main.h"
    void abJigenDraw(OBJWORK *objw, JIGEN_WORK *jgnw) {
        // TODO
    }

    OBJWORK *abSetTsumujiA(OBJWORK *);

    struct JigenTsumuji {
        u8 unk[0x60];
        sceVu0FMATRIX matrix;

        void RotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
            sceVu0FMATRIX rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_y(rot, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }

        void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
            sceVu0FMATRIX rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_x(rot, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }
    };

    static void ObjInit(OBJWORK *objw, JIGEN_WORK *w) {
        w->m_prev_scale = 0;
        w->bun0 = 1;
        w->m_count = 1.0f;
        w->m_particle = NULL;
    }

    static void ObjMain(OBJWORK *objw, JIGEN_WORK *w) {
        w->m_count -= 0.01f;
        if (w->m_count <= 0.0f)
            w->m_count += 1.0f;
        s32 scale = objw->reg5;
        s32 target = objw->reg4;
        s32 prev = w->m_prev_scale;
        if (!w->m_particle && prev <= 0 && scale > 0) {
            w->m_particle = abSetTsumujiA(objw);
        } else if (w->m_particle && prev >= target && scale < target) {
            if (w->m_particle)
                w->m_particle->bun0 = 2;
            w->m_particle = NULL;
        }
        w->m_prev_scale = scale;
        if (w->m_particle) {
            JigenTsumuji *work = (JigenTsumuji *)w->m_particle->work;
            ((f32 *)0x70000000)[0] = 0.0f;
            ((f32 *)0x70000000)[1] = 0.0f;
            ((f32 *)0x70000000)[2] = -0.3f;
            ((f32 *)0x70000000)[3] = 1.0f;
            sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x700000C0;
            ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
            ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000);
            mat[0][0] = 75.0f;
            (*(sceVu0FMATRIX *)0x700000C0)[1][1] = 75.0f;
            (*(sceVu0FMATRIX *)0x700000C0)[2][2] = 50.0f;
            work->RotateY(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->rot[1]);
            work->RotateX(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->rot[0]);
            ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->posi);
            ee_copy_matrix(work->matrix, (void *)0x700000C0);
        }
    }

    static void ObjDelete(OBJWORK *objw, JIGEN_WORK *w) {}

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

// The static initialiser at 0x002840B8 stores these bounds at 0x0064F7F0 and 0x0064F7E0.
static CFVector vMax(-1.0f, -1.0f, -2.0f, 1.0f);
static CFVector vMin(1.0f, 1.0f, 0.0f, 1.0f);

extern "C" void func_00284108(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002841A8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

// The tail jump at 0x002841B0 targets 0x00304B78. The demo gives three vector arguments.
extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);
extern "C" void func_002841B0(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
