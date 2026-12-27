#include "ab_object.h"
#include "abe/ab_particle_model.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "abe/ab_access.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"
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

CSonicModel *CObjEbWaveA::modelData = NULL;

void CObjEbWaveA::Initialize() {
    modelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel) * 3, NULL, NULL);
    modelData[0].Init(11);
    modelData[1].Init(22);
    modelData[2].Init(11);
}

void CObjEbWaveA::Init(sceVu0FVECTOR *posi, sceVu0FMATRIX direction, f32 zoom, sceVu0IVECTOR color, f32 width, s32 tex) {
    m_texture = tex;
    m_posi = posi;
    m_zoom = zoom;
    m_width = width;
    ee_copy_qword(m_color, color);
    if (!direction) {
        m_camrev = &camrev;
    } else {
        m_camrev = &m_direction;
        ee_copy_matrix(m_direction, direction);
    }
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

extern "C" void abSetEbWaveA2(sceVu0FVECTOR posi, sceVu0FMATRIX direction, CIVector *color, f32 zoom, s32 tex);

extern "C" void abSetEbWaveA(sceVu0FVECTOR posi, f32 zoom) {
    abSetEbWaveA2(posi, camrev, effect_color, zoom, 0);
}

template <class T, int id>
struct WaveCreator {
    static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = id;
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

extern "C" void func_0025DCC8(OBJWORK *);
extern "C" void func_0025DCD8(OBJWORK *);

extern "C" void abSetEbWaveA2(sceVu0FVECTOR posi, sceVu0FMATRIX direction, CIVector *color, f32 zoom, s32 tex) {
    OBJWORK *objw;
    CObjEbWaveA *work;
    if (WaveCreator<CObjEbWaveA, CObjEbWaveA::STAT1>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCD8;
        objw->drmiref = func_0025DCD8;
        work->Init(&objw->posi, direction, 0.0f, &color->r, zoom * 400.0f, tex);
    }
}

extern "C" void abSetEcWaveA(sceVu0FVECTOR posi, f32 zoom) {
    OBJWORK *objw;
    CObjEcWaveA *work;
    if (WaveCreator<CObjEcWaveA, 27>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCC8;
        objw->drmiref = func_0025DCC8;
        work->Init((sceVu0FVECTOR *)posi, zoom * 100.0f);
    }
}

extern "C" void abSetShabonWave(f32 *posi, f32 scale) {
    OBJWORK *objw;
    CObjEbWaveA *work;
    if (WaveCreator<CObjEbWaveA, CObjEbWaveA::STAT1>::Create(objw, work, posi)) {
        objw->dreff = func_0025DCD8;
        objw->drmiref = func_0025DCD8;
        work->Init(&objw->posi, camrev, scale, &effect_color[1].r, scale * 2, 1);
    }
}
