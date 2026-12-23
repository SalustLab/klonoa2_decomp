#include "ab_object.h"
#include "abe/ab_packet.h"

extern "C" {
#include "abe/ab_access.h"
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
}

extern sceVu0FMATRIX camrev;

static CIVector effect_color[2] = {
    CIVector(128, 128, 128, 96),
    CIVector(64, 64, 64, 96)
};

int main2() {
    CFVector yeet(1.0f, 1.0f, 1.0f, 1.0f);
    CObjEbWaveA a;
    return 0;
}

class CSonicModel {
    u128 m_header;
    sceVu0FVECTOR m_point[24];
    sceVu0IVECTOR m_color[24];
    unsigned long m_tex0;
    s16 m_texid;

public:
    void Init(s32 texid) {
        m_texid = texid;
        m_tex0 = texinfo[CTexManager::m_instance.Index(texid)].tex0;
        f32 a = -M_PIf;
        sceVu0FVECTOR *p = m_point;
        for (s32 i = 0; i < 24; i++, p++) {
            f32 c = _cos(a);
            f32 s = _sin(a);
            (*p)[0] = c;
            (*p)[1] = 0.0f;
            (*p)[2] = s;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 24;
        }
    }
};

CSonicModel *CObjEbWaveA::modelData = NULL;

void CObjEbWaveA::Initialize() {
    modelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel) * 3, NULL, NULL);
    modelData[0].Init(11);
    modelData[1].Init(22);
    modelData[2].Init(11);
}

void CObjEbWaveA::OnMain(OBJWORK *objw) {
    m_zoom += m_width * 0.06f;
    m_width *= 0.76f;
    m_color[3] -= 5;
    if (m_color[3] < 5 && objw != NULL) {
        objw->bun0 = 2;
    }
}

class CObjEcWaveA : public CObjEbWaveA {
    OBJWORK *m_mochifuku;

public:
    void Init(sceVu0FVECTOR *posi, f32 zoom);
};

void CObjEcWaveA::Init(sceVu0FVECTOR *posi, f32 zoom) {
    m_mochifuku = abGetMochifuku(0);
    m_posi = posi;
    m_zoom = zoom;
    m_camrev = &camrev;
    m_width = 1.0f;
    m_texture = 0;
    m_color[0] = 128;
    m_color[1] = 128;
    m_color[2] = 128;
    m_color[3] = 0;
}

extern "C" void abSetEbWaveA2(sceVu0FVECTOR posi, sceVu0FMATRIX direction, f32 zoom, CIVector *color, s32 tex);

extern "C" void abSetEbWaveA(sceVu0FVECTOR posi, f32 zoom) {
    abSetEbWaveA2(posi, camrev, zoom, effect_color, 0);
}
