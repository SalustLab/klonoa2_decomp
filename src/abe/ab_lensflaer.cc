#include "abe.h"
#include "abe/ab_heap.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/k_math.h"
}

struct FlareModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[18];

    void Init() {
        m_point[0][0] = 0.0f;
        m_point[0][1] = 0.0f;
        m_point[0][2] = 0.0f;
        m_point[0][3] = 1.0f;
        f32 a = -M_PIf;
        sceVu0FVECTOR *start = m_point + 1;
        sceVu0FVECTOR *p = start;
        s32 i;
        for (i = 0; i < 16; i++, p++) {
            f32 x = _cos(a);
            f32 y = _sin(a);
            (*p)[0] = x;
            (*p)[1] = y;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 16;
        }
        ee_copy_qword(m_point[i + 1], *start);
    }
};

static FlareModel *flareModelData;
static FlareModel *flareModel;

extern "C" void abInitLensFlaer() {
    flareModel = flareModelData = (FlareModel *)getBuff(1, sizeof(FlareModel), NULL, NULL);
    flareModel->Init();
}
