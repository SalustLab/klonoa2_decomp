#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
}

class CParticleTakiA : public CObject {
public:
    u8 unk02[0x152];
    f32 m_width;
    u8 unk158[0x48];
} __attribute__((aligned(16)));

class CObjTakiA;

extern "C" CObjTakiA *func_002D08D8();
extern "C" CParticleTakiA *func_002D0B78(CObjTakiA *work, sceVu0FVECTOR *line, s32 end);
extern "C" void abRegistShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);

extern "C" void abSetTakiA(sceVu0FVECTOR *line, s32 end, sceVu0IVECTOR color) {
    CObjTakiA *work = func_002D08D8();
    if (work) {
        CParticleTakiA *p = func_002D0B78(work, line, end);
        sceVu0FVECTOR pos;
        ee_add_xyzw(pos, line[end - 3], line[end - 2]);
        ee_scale_xyzw(pos, pos, 0.5f);
        abRegistShibukiA(pos, p->m_width * 0.75f, _sqrt(p->m_width), p->m_width * 0.003f, color);
    }
}

template void CObjwork<CParticleTakiA>::CopyToSPAD(void *, CObjwork<CParticleTakiA> *);
