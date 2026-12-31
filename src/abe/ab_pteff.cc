#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "objwork.h"
#include "harada.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

struct PtEffect {
    u16 id;
    u16 active;
    OBJWORK *obj;
    OBJWORK *obj2;
    OBJWORK *obj3;
    void *data;
};

class PtEffectManager {
    PtEffect *m_table;

public:
    static PtEffectManager *Instance();
    void Initialize();
    PtEffect *Search(s32);
    PtEffect *Search(s32 id, u16 active);
    void Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data);
    void Delete(PtEffect *effect);
    void SearchAndDelete(void *obj);
};

static PtEffectManager instance;

PtEffectManager *PtEffectManager::Instance() {
    return &instance;
}

void PtEffectManager::Initialize() {
    m_table = (PtEffect *)getmem(sizeof(PtEffect) * 64);
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        p->id = 0;
        p->active = 0;
        p->obj = NULL;
        p->obj2 = NULL;
        p->obj3 = NULL;
        p->data = NULL;
    }
}

PtEffect *PtEffectManager::Search(s32) {
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        if (p->id != 0) {
            return p;
        }
    }
    return NULL;
}

PtEffect *PtEffectManager::Search(s32 id, u16 active) {
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        if (p->id == id && p->active == active) {
            return p;
        }
    }
    return NULL;
}

void PtEffectManager::Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data) {
    PtEffect *p = Search(0, 0);
    if (p) {
        p->id = id;
        p->active = 1;
        p->obj = obj;
        p->obj2 = obj2;
        p->obj3 = obj3;
        p->data = data;
    }
}

void PtEffectManager::Delete(PtEffect *p) {
    p->id = 0;
    p->active = 0;
    p->obj = NULL;
    p->obj2 = NULL;
    p->obj3 = NULL;
    p->data = NULL;
}

void PtEffectManager::SearchAndDelete(void *obj) {
    PtEffect *p;
    for (p = m_table; p < m_table + 64; p++) {
        if (p->obj == obj) {
            p->obj = NULL;
        } else if (p->obj2 == obj) {
            p->obj2 = NULL;
        } else if (p->obj3 == obj) {
            p->obj3 = NULL;
        } else if (p->data == obj) {
            p->data = NULL;
        }
    }
    // Retail checks the entry past the end of the table (0x002A7C60).
    if (!p->obj && !p->obj2 && !p->obj3 && !p->data) {
        Delete(p);
    }
}

extern "C" void abPtEffectManagerInitialize() {
    PtEffectManager::Instance()->Initialize();
}

extern "C" {
void func_002AAE48(OBJWORK *);
void func_0026DE48(OBJWORK *);
void func_0027C780();
void abDeletePtEffect(PTEFC id);
}

extern sceVu0FVECTOR Pt2600_FlushOrg[4];

namespace AbFunc {
void abSetAuraCScale(OBJWORK *objw, f32 scale);
}

extern "C" {
void abLocateFlaerA(OBJWORK *objw, sceVu0FVECTOR pos);
void abLocateSmokeE(OBJWORK *objw, sceVu0FVECTOR pos);
void abLocateKazedama(OBJWORK *objw, sceVu0FVECTOR pos);
void abUpdateLaser1208(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR dir);
void taka_LocatePtEffect(OBJWORK *objw, sceVu0FVECTOR pos);
void TkSetPpEffectParam(s32 id, sceVu0FVECTOR pos);
}

namespace AbFunc {
void abDeleteAuraC(OBJWORK *);
}

struct CObjBubbleA;

static inline f32 abFRand(f32 min, f32 max) {
    return min + abFRand() * (max - min);
}

static inline void SetRippleDirection(sceVu0FVECTOR v, f32 x, f32 z) {
    SETVEC(v, x, -1.0f, z, 0.0f);
}

class CFhmObj;

class CXsiManager {
public:
    CFhmObj *m_data;

    static CXsiManager *Instance();
    OBJWORK *Load(s32 id);
};

namespace AbFunc {
OBJWORK *abSetAuraC(f32 *pos, s32 type);
}

extern "C" {
void func_00243508(f32 *, f32 *, f32 *);
void abSetEbWaveA2(sceVu0FVECTOR, sceVu0FMATRIX, CIVector *, f32, s32);
OBJWORK *func_0026DB38(f32 *, f32, f32, f32, f32, f32, s32 *, s32 *, s32, s32, s32);
OBJWORK *func_0026DCD0(f32 *, f32, f32, f32, f32, f32, s32 *, s32 *, s32, s32, s32);
OBJWORK *func_002C87E8(f32 *, f32 *, f32, s32 *, s32, s32);
OBJWORK *func_002C87F8(f32 *, f32 *, f32, s32 *, f32, s32, s32);
void func_00270530(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0IVECTOR, f32, f32);
OBJWORK *_abSetSmokeC2(f32 *, f32 *, f32, s32, s32 *, s32, s32);
CObjBubbleA *func_00245DE8(f32 *, f32, f32, f32, s32);
OBJWORK *func_0028DEA8(f32 *, f32 *, s32, f32, f32, s32 *, s32);
s32 TkAddPpEffect(s32, sceVu0FVECTOR);
// abSetPtEffect keeps the three return values at 0x002A88B8, 0x002A88D8 and 0x002A8900.
OBJWORK *func_002CC420(f32 *, f32 *, f32, s32, f32, f32, s32 *);
void func_0025FAF8(f32 *, f32, f32, s32, s32);
OBJWORK *func_00257180(OBJWORK *, f32, s32, sceVu0FVECTOR, sceVu0IVECTOR, sceVu0IVECTOR, f32, s32);
OBJWORK *func_00268EA0(f32 *, f32 *, f32, f32, s32 *);
OBJWORK *func_00287F78(f32 *, s32 *, s32 *, s32 *, s32);
OBJWORK *taka_SetPtEffect(s32);
OBJWORK *SetTitleKumo();

static inline void SetMatrixVz(sceVu0FMATRIX rotation, f32 *normal) {
    sceVu0FVECTOR basis[3];
    sceVu0FVECTOR *axes = basis;
    ee_normalize_vf2(basis[2], normal);
    basis[1][0] = 0.0f;
    axes[1][1] = 0.9999f;
    axes[1][2] = 0.001f;
    f32 *right = rotation[0];
    f32 *up = rotation[1];
    f32 *forward = rotation[2];
    func_00243508(basis[0], basis[1], basis[2]);
    ee_normalize_vf2(basis[0], basis[0]);
    func_00243508(basis[1], basis[2], basis[0]);
    f32 *x = basis[0];
    f32 *y = basis[1];
    f32 *z = basis[2];
    ee_unit_matrix(rotation);
    ee_copy_qword(right, x);
    ee_copy_qword_pair(up, y, forward, z);
    rotation[2][3] = 0.0f;
    rotation[1][3] = 0.0f;
    rotation[0][3] = 0.0f;
}

OBJWORK *abSetPtEffect(PTEFC id, sceVu0FVECTOR posi) {
    OBJWORK *objw = NULL;
    OBJWORK *objw2 = NULL;
    OBJWORK *objw3 = NULL;
    void *data = NULL;

    switch (id) {
        case PT3901_HAMON4: {
            f32 zoom[] = {0.045f, 0.05f, 0.05f, 0.055f};
            sceVu0IVECTOR color[4];
            SETVEC(color[0], 16, 255, 16, 48);
            SETVEC(color[1], 0, 48, 255, 48);
            SETVEC(color[2], 192, 192, 0, 48);
            SETVEC(color[3], 255, 0, 0, 56);
            s32 i = 0;
            for (;;) {
                SetRippleDirection((f32 *)SPR_MEM, abFRand(-0.3f, 0.3f), abFRand(-0.3f, 0.3f));
                sceVu0FVECTOR *rotation = (sceVu0FVECTOR *)0x70000080;
                SetMatrixVz(rotation, (f32 *)SPR_MEM);
                abSetEbWaveA2(posi, rotation, (CIVector *)color[i], zoom[i], 2);
                if (++i >= 4) break;
            }
            break;
        }
        case PT0100_LTBALL: {
            sceVu0IVECTOR inner;
            SETVEC(inner, 192, 224, 255, 0);
            sceVu0IVECTOR outer;
            SETVEC(outer, 32, 96, 128, 0);
            objw = func_0026DB38(posi, 180.0f, 6.0f, -4.0f, -0.025f, -5.0f, inner, outer, 16, 3, 0);
            break;
        }
        case PT0100_RINGLT:
            break;
        case PT2600_BFOG:
            objw = AbFunc::abSetAuraC(posi, 32);
            break;
        case PT0104_RINGOUT: {
            sceVu0IVECTOR inner;
            SETVEC(inner, 192, 224, 255, 0);
            sceVu0IVECTOR outer;
            SETVEC(outer, 32, 96, 128, 0);
            objw = func_0026DB38(posi, 15.0f, 6.0f, 0.0f, 2.0f, -5.0f, inner, outer, 16, 32, 0);
            break;
        }
        case PT0207_LIGHT: {
            sceVu0IVECTOR inner;
            SETVEC(inner, 255, 224, 192, 0);
            sceVu0IVECTOR outer;
            SETVEC(outer, 128, 112, 32, 0);
            objw = func_0026DB38(posi, 20.0f, 3.0f, -4.0f, -0.025f, 0.0f, inner, outer, 8, 3, 0);
            break;
        }
        case PT0706_SMOKE: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 4.0f, -2.0f, 0.0f, 0.0f);
            sceVu0FVECTOR origin;
            SETVEC(origin, 0.0f, 0.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 32, 32, 32, 128);
            objw = func_002C87E8(NULL, speed, 2.5f, color, 400, 1);
            abLocateSmokeE(objw, posi);
            break;
        }
        case PT0104_KANE: {
            sceVu0FVECTOR pos;
            sceVu0FVECTOR dir;
            f32 *direction = dir;
            dir[0] = -0.1f;
            dir[1] = -1.0f;
            dir[2] = 0.0f;
            ee_copy_qword(pos, posi);
            pos[3] = 1.0f;
            sceVu0IVECTOR color;
            SETVEC(color, 16, 60, 64, 0);
            func_00270530(pos, direction, color, 0.015f, dir[2]);
            break;
        }
        case PT0706_JOUKI: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.0f, -1.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 32, 32, 32, 128);
            objw = _abSetSmokeC2(posi, speed, 4.0f, 8, color, 228, 0);
            break;
        }
        case PT2100_SMOKE: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.0f, -0.2f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 240, 240, 240, 56);
            objw = _abSetSmokeC2(posi, speed, 3.7f, 5, color, 600, 2);
            break;
        }
        case PT2301_SMOKE: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.0f, -3.6f, 0.5f, 0.0f);
            sceVu0FVECTOR origin;
            SETVEC(origin, 0.0f, 0.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 32, 32, 32, 64);
            objw = func_002C87F8(NULL, speed, 1.0f, color, 0.025f, 120, 1);
            abLocateSmokeE(objw, posi);
            break;
        }
        case PT2400_SMOKE: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.0f, -2.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 32, 32, 32, 128);
            objw = _abSetSmokeC2(posi, speed, 4.0f, 6, color, 180, 0);
            break;
        }
        case PT040A_SMOKE: {
            sceVu0FVECTOR pos;
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.0f, -1.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            s32 *rgba = color;
            SETVEC(color, 64, 64, 64, 128);
            s32 count = 4;
            f32 scale = 3.5f;
            s32 type = 0;
            s32 life = 160;
            ee_copy_qword(pos, posi);
            pos[1] -= 30.0f;
            _abSetSmokeC2(pos, speed, scale, count, rgba, life, type);
            SETVEC(color, 255, 160, 32, 128);
            speed[1] = -0.65f;
            _abSetSmokeC2(posi, speed, 2.5f, 4, rgba, 90, 0);
            break;
        }
        case PT0706_LTOFF0:
            objw = CXsiManager::Instance()->Load(1);
            break;
        case PT0706_LTOFF1:
            objw = CXsiManager::Instance()->Load(2);
            break;
        case PT0706_LTOFF2:
            objw = CXsiManager::Instance()->Load(3);
            break;
        case PT0706_AWAN: {
            sceVu0FVECTOR pos;
            SETVEC(pos, -3.5f, 100.0f, -257.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.3f, 32);
            CXsiManager::Instance()->Load(4);
            break;
        }
        case PT0706_AWAB: {
            sceVu0FVECTOR pos;
            SETVEC(pos, -3.5f, 100.0f, -257.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.6f, 8);
            CXsiManager::Instance()->Load(4);
            break;
        }
        case PT0706_AWAN1: {
            sceVu0FVECTOR pos;
            SETVEC(pos, -197.5f, 100.0f, 139.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.3f, 32);
            CXsiManager::Instance()->Load(5);
            break;
        }
        case PT0706_AWAB1: {
            sceVu0FVECTOR pos;
            SETVEC(pos, -197.5f, 100.0f, 139.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.6f, 8);
            CXsiManager::Instance()->Load(5);
            break;
        }
        case PT0706_AWAN2: {
            sceVu0FVECTOR pos;
            SETVEC(pos, 175.0f, 100.0f, 170.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.3f, 32);
            CXsiManager::Instance()->Load(6);
            break;
        }
        case PT0706_AWAB2: {
            sceVu0FVECTOR pos;
            SETVEC(pos, 175.0f, 100.0f, 170.0f, 1.0f);
            data = func_00245DE8(pos, 160.0f, 400.0f, -0.6f, 8);
            CXsiManager::Instance()->Load(6);
            break;
        }
        case PT1208_HASIRA:
        case PT1208_HASIRA1:
        case PT1208_HASIRA2:
        case PT1208_HASIRA3: {
            s32 cycle = id == PT1208_HASIRA ? 30 : 1;
            sceVu0IVECTOR color;
            SETVEC(color, 64, 200, 255, 128);
            sceVu0FVECTOR target;
            SETVEC(target, 0.0f, -1.0f, 0.01f, 1.0f);
            ee_add_xyz(target, posi, target);
            objw = func_0028DEA8(posi, target, cycle, 200.0f, 3000.0f, color, 0);
            break;
        }
        case PT1306_HAKK: {
            sceVu0IVECTOR inner;
            SETVEC(inner, 192, 224, 255, 0);
            sceVu0IVECTOR outer;
            SETVEC(outer, 32, 96, 128, 0);
            objw = func_0026DB38(posi, 1200.0f, 0.0f, 0.0f, 0.0f, 0.0f, inner, outer, 8, 2, 0);
            break;
        }
        case PT2700_FUJN: {
            sceVu0IVECTOR inner;
            SETVEC(inner, 255, 224, 192, 0);
            sceVu0IVECTOR outer;
            SETVEC(outer, 128, 96, 32, 0);
            objw = func_0026DCD0(posi, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f, inner, outer, 8, 2, 0);
            TkAddPpEffect(id, posi);
            break;
        }
        case PT1400_YURA: {
            sceVu0IVECTOR color[3];
            s32 *color0 = color[0];
            SETVEC(color[0], 255, 32, 64, 160);
            s32 *color1 = color[1];
            SETVEC(color[1], 240, 128, 206, 160);
            s32 *color2 = color[2];
            SETVEC(color[2], 64, 32, 222, 160);
            sceVu0FVECTOR target;
            SETVEC(target, 0.0f, -1.0f, 0.01f, 1.0f);
            ee_add_xyz(target, posi, target);
            objw = func_002CC420(posi, target, 0.08f, 120, 1800.0f, 25000.0f, color0);
            objw2 = func_002CC420(posi, target, 0.05f, 230, 1800.0f, 25000.0f, color1);
            objw3 = func_002CC420(posi, target, 0.08f, 130, 1800.0f, 25000.0f, color2);
            break;
        }
        case PT1502_BAKUH:
            func_0025FAF8(posi, 70.0f, 10.0f, 4, 0);
            break;
        case PT1500_SMOKE:
        case PT1500_SMOKE1:
        case PT1500_SMOKE2:
        case PT1500_SMOKE3:
        case PT1500_SMOKE4:
        case PT1500_SMOKE5: {
            sceVu0FVECTOR speed;
            SETVEC(speed, 0.5f, -4.0f, 0.0f, 0.0f);
            sceVu0FVECTOR origin;
            SETVEC(origin, 0.0f, 0.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            SETVEC(color, 32, 32, 32, 48);
            objw = func_002C87F8(NULL, speed, 1.5f, color, 0.025f, 150, 1);
            abLocateSmokeE(objw, posi);
            break;
        }
        case PT4004_SPAK: {
            sceVu0IVECTOR color0;
            SETVEC(color0, 255, 224, 128, 64);
            sceVu0IVECTOR color1;
            SETVEC(color1, 128, 112, 32, 0);
            objw = func_00257180(NULL, 7.5f, 128, posi, color0, color1, 0.0f, 0);
            break;
        }
        case PT4004_SMOKE:
            func_0025FAF8(posi, 40.0f, 5.0f, 8, 30);
            break;
        case PT4004_FIRE: {
            sceVu0FVECTOR dir;
            SETVEC(dir, 0.0f, -1.0f, 0.0f, 0.0f);
            sceVu0IVECTOR color;
            color[0] = 255;
            color[1] = 96;
            color[2] = 64;
            objw = func_00268EA0(posi, dir, 100.0f, 20.0f, color);
            break;
        }
        case PT2100_KDAMA: {
            sceVu0IVECTOR color0;
            SETVEC(color0, 128, 255, 255, 128);
            sceVu0IVECTOR color1;
            SETVEC(color1, 0, 128, 128, 64);
            sceVu0IVECTOR color2;
            SETVEC(color2, 0, 200, 200, 96);
            objw = func_00287F78(posi, color0, color1, color2, 4);
            break;
        }
        case PT2700_KDAMA: {
            sceVu0IVECTOR color0;
            SETVEC(color0, 128, 255, 255, 128);
            sceVu0IVECTOR color1;
            SETVEC(color1, 0, 128, 128, 64);
            sceVu0IVECTOR color2;
            SETVEC(color2, 0, 200, 200, 96);
            objw = func_00287F78(posi, color0, color1, color2, 32);
            break;
        }
        case PT1306_RSHOT:
        case PT2301_REOSHOT:
        case PT2700_REOSHOT: {
            sceVu0IVECTOR color0;
            SETVEC(color0, 255, 192, 255, 128);
            sceVu0IVECTOR color1;
            SETVEC(color1, 200, 0, 200, 64);
            sceVu0IVECTOR color2;
            SETVEC(color2, 200, 0, 200, 64);
            objw = func_00287F78(posi, color0, color1, color2, 32);
            break;
        }
        case PT2301_AWA0:
            func_00245DE8(posi, 80.0f, 55.0f, -0.3f, 8);
            CXsiManager::Instance()->Load(1);
            CXsiManager::Instance()->Load(4);
            break;
        case PT2301_AWA1:
            func_00245DE8(posi, 18.0f, 80.0f, -0.3f, 8);
            CXsiManager::Instance()->Load(2);
            CXsiManager::Instance()->Load(5);
            break;
        case PT2301_AWA2:
            func_00245DE8(posi, 18.0f, 80.0f, -0.3f, 8);
            CXsiManager::Instance()->Load(3);
            CXsiManager::Instance()->Load(6);
            break;
        case PT2301_GRA0:
            CXsiManager::Instance()->Load(1);
            break;
        case PT2301_GRA1:
            CXsiManager::Instance()->Load(2);
            break;
        case PT2301_GRA2:
            CXsiManager::Instance()->Load(3);
            break;
        case PT2600_FLUSH0:
        case PT2600_FLUSH1:
        case PT2600_FLUSH2:
        case PT2600_FLUSH3:
        case PT2600_FLUSH0S:
        case PT2600_FLUSH1S:
        case PT2600_FLUSH2S:
        case PT2600_FLUSH3S: {
            sceVu0IVECTOR color[4];
            SETVEC(color[0], 16, 240, 16, 96);
            SETVEC(color[1], 240, 240, 16, 96);
            SETVEC(color[2], 240, 16, 16, 96);
            SETVEC(color[3], 16, 32, 255, 96);
            s32 cycle = id < PT2600_FLUSH0S ? 15 : 1;
            s32 i = id < PT2600_FLUSH0S ? id - PT2600_FLUSH0 : id - PT2600_FLUSH0S;
            sceVu0FVECTOR target;
            ee_sub_xyzw(target, posi, Pt2600_FlushOrg[i]);
            ee_add_xyzw(target, posi, target);
            // 0x002A8DBC adds the same byte offset used to select the flush origin.
            s32 *rgba = (s32 *)(i * sizeof(sceVu0IVECTOR) + (u32)color);
            objw = func_0028DEA8(posi, target, cycle, 1.25f, 80.0f, rgba, 0);
            break;
        }
        case PT2100_ELEM:
        case PT4001_ECOL0:
        case PT4001_ECOL1:
        case PT4001_ECOL2:
        case PT4001_ECOL3:
        case PT2700_BARI:
        case PT2200_ELEM:
        case PT2300_ELEM:
        case PT2400_ELEM:
        case PT2100_ELEMS:
        case PT2200_ELEMS:
        case PT2300_ELEMS:
        case PT2400_ELEMS:
        case PT0207_VISI:
        case PT2700_ELEM:
        case PT2700_ELEMS:
        case PT1507_BAKUH:
            objw = taka_SetPtEffect(id);
            break;
        case PTTITLE_KUMO:
            objw = SetTitleKumo();
            break;
        default:
            if (TkAddPpEffect(id, posi)) {
                objw = (OBJWORK *)0x800;
            }
            break;
    }
    if (objw || objw2 || objw3 || data) {
        PtEffectManager::Instance()->Add(id, objw, objw2, objw3, data);
    }
    return objw;
}
}

extern "C" {
void func_0026DCA0(OBJWORK *, s32);
void func_00245E68(CObjBubbleA *);
void func_002C8978(OBJWORK *);
void func_002CC560(OBJWORK *);
void func_002880A0(OBJWORK *);
void abSetEbWaveA(f32 *, f32);
void func_0028DFE8(OBJWORK *);
void TkRemovePpEffect(s32);
void thunk_FUN_00258ac0(OBJWORK *);
void func_00268FB8(OBJWORK *);
// 0x002A8FF4 passes the effect ID. The Taka implementation ignores it.
void taka_DeletePtEffect(s32);
void EraseTitleKumo(OBJWORK *);

void abDeletePtEffect(PTEFC id) {
    PtEffect *p;
    while ((p = PtEffectManager::Instance()->Search(id, 1))) {
        switch (id) {
            case PT0100_LTBALL:
                func_0026DCA0(p->obj, -1);
                p->active = 0;
                return;
            case PT0104_RINGOUT:
            case PT0207_LIGHT:
                func_0026DCA0(p->obj, -2);
                p->active = 0;
                return;
            case PT0706_JOUKI:
            case PT2100_SMOKE:
            case PT2400_SMOKE:
                p->active = 0;
                return;
            case PT0706_LTOFF0:
            case PT0706_LTOFF1:
            case PT0706_LTOFF2:
                if (p->obj) p->obj->bun0 = 2;
                break;
            case PT0706_AWAN:
            case PT0706_AWAB:
            case PT0706_AWAN1:
            case PT0706_AWAB1:
            case PT0706_AWAN2:
            case PT0706_AWAB2:
                func_00245E68((CObjBubbleA *)p->data);
                break;
            case PT0706_SMOKE:
            case PT1500_SMOKE:
            case PT1500_SMOKE1:
            case PT1500_SMOKE2:
            case PT1500_SMOKE3:
            case PT1500_SMOKE4:
            case PT1500_SMOKE5:
                func_002C8978(p->obj);
                break;
            case PT1306_HAKK:
                func_0026DCA0(p->obj, -2);
                break;
            case PT1400_YURA:
                func_002CC560(p->obj);
                func_002CC560(p->obj2);
                func_002CC560(p->obj3);
                break;
            case PT2700_KDAMA:
                func_002880A0(p->obj);
                break;
            case PT2100_KDAMA:
                func_002880A0(p->obj);
                abSetEbWaveA(p->obj->posi, 0.3f);
                break;
            case PT1306_RSHOT:
            case PT2301_REOSHOT:
            case PT2700_REOSHOT:
                func_002880A0(p->obj);
                abSetEbWaveA(p->obj->posi, 1.0f);
                break;
            case PT2600_FLUSH0:
            case PT2600_FLUSH1:
            case PT2600_FLUSH2:
            case PT2600_FLUSH3:
            case PT1208_HASIRA:
            case PT2600_FLUSH0S:
            case PT2600_FLUSH1S:
            case PT2600_FLUSH2S:
            case PT2600_FLUSH3S:
            case PT1208_HASIRA1:
            case PT1208_HASIRA2:
            case PT1208_HASIRA3:
                func_0028DFE8(p->obj);
                break;
            case PT2600_BFOG:
                AbFunc::abDeleteAuraC(p->obj);
                break;
            case PT2700_FUJN:
                TkRemovePpEffect(id);
                break;
            case PT4004_SPAK:
                thunk_FUN_00258ac0(p->obj);
                break;
            case PT4004_FIRE:
                func_00268FB8(p->obj);
                break;
            case PT2100_ELEM:
            case PT4001_ECOL0:
            case PT4001_ECOL1:
            case PT4001_ECOL2:
            case PT4001_ECOL3:
            case PT2700_BARI:
            case PT2200_ELEM:
            case PT2300_ELEM:
            case PT2400_ELEM:
            case PT2100_ELEMS:
            case PT2200_ELEMS:
            case PT2300_ELEMS:
            case PT2400_ELEMS:
            case PT0207_VISI:
            case PT2700_ELEM:
            case PT2700_ELEMS:
            case PT1507_BAKUH:
                taka_DeletePtEffect(id);
                break;
            case PTTITLE_KUMO:
                EraseTitleKumo(p->obj);
                break;
            default:
                TkRemovePpEffect(id);
                break;
        }
        PtEffectManager::Instance()->Delete(p);
    }
}
}

extern "C" void abLocatePtEffect(s32 id, sceVu0FVECTOR pos) {
    // The demo records vf0 at sp+0. Retail keeps the FLUSH direction at sp+0x10.
    sceVu0FVECTOR vf0;
    // The comparisons at 0x002A9080..0x002A90A8 leave the result unused.
    bool isOrigin = pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f && pos[3] == 1.0f;

    PtEffect *p = PtEffectManager::Instance()->Search(id, 1);
    if (!p) {
        return;
    }
    switch (id) {
        case PT0100_LTBALL:
        case PT0104_RINGOUT:
        case PT0207_LIGHT:
            abLocateFlaerA(p->obj, pos);
            break;
        case PT0706_SMOKE:
        case PT1500_SMOKE:
        case PT1500_SMOKE1:
        case PT1500_SMOKE2:
        case PT1500_SMOKE3:
        case PT1500_SMOKE4:
        case PT1500_SMOKE5:
            abLocateSmokeE(p->obj, pos);
            break;
        case PT2100_KDAMA:
        case PT1306_RSHOT:
        case PT2301_REOSHOT:
        case PT2700_REOSHOT:
        case PT2700_KDAMA:
            abLocateKazedama(p->obj, pos);
            break;
        case PT2600_FLUSH0:
        case PT2600_FLUSH1:
        case PT2600_FLUSH2:
        case PT2600_FLUSH3:
        case PT2600_FLUSH0S:
        case PT2600_FLUSH1S:
        case PT2600_FLUSH2S:
        case PT2600_FLUSH3S: {
            s32 i = id < PT2600_FLUSH0S ? id - PT2600_FLUSH0 : id - PT2600_FLUSH0S;
            sceVu0FVECTOR dir;
            ee_sub_xyzw(dir, pos, Pt2600_FlushOrg[i]);
            abUpdateLaser1208(p->obj, pos, dir);
            break;
        }
        case PT2600_BFOG:
            if (pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f) {
                AbFunc::abSetAuraCScale(p->obj, 20.0f);
            }
            break;
        case PT2100_ELEM:
        case PT4001_ECOL0:
        case PT4001_ECOL1:
        case PT4001_ECOL2:
        case PT4001_ECOL3:
        case PT2700_BARI:
        case PT2200_ELEM:
        case PT2300_ELEM:
        case PT2400_ELEM:
        case PT2100_ELEMS:
        case PT2200_ELEMS:
        case PT2300_ELEMS:
        case PT2400_ELEMS:
        case PT0207_VISI:
        case PT2700_ELEM:
        case PT2700_ELEMS:
        case PT1507_BAKUH:
            taka_LocatePtEffect(p->obj, pos);
            break;
        default:
            TkSetPpEffectParam(id, pos);
            break;
    }
}

extern "C" void abCleanUpPtEffect() {
    PtEffect *p;
    while ((p = PtEffectManager::Instance()->Search(0)) != NULL) {
        switch (p->id) {
            case PT0706_JOUKI:
            case PT2100_SMOKE:
            case PT2400_SMOKE:
                func_002AAE48(p->obj);
                break;
            case PT0100_LTBALL:
            case PT0104_RINGOUT:
            case PT0207_LIGHT:
            case PT1306_HAKK:
            case PT2700_FUJN:
                func_0026DE48(p->obj);
                func_0027C780();
                break;
            default:
                abDeletePtEffect((PTEFC)p->id);
                break;
        }
        PtEffectManager::Instance()->Delete(p);
    }
}

extern "C" {
// The two Next loops and the transfer at 0x002A96A4 use 0x30-byte slots.
typedef ParticleSlot<0x30> PtSlot;

void func_002A9360(ParticleStorage<PtSlot> *pool, s32 n) {
    pool->Reset(n);
}

PtSlot *func_002A9408(ParticleStorage<PtSlot> *pool, PtSlot *top) {
    ParticleStorage<PtSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    PtSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

PtSlot *func_002A9498(ParticlePool<PtSlot> *pool, PtSlot *top) {
    return pool->Next(top);
}

void func_002A94E8(ParticleStorage<PtSlot> *pool, s32 n) {
    pool->Reset(n);
}

PtSlot *func_002A9590(ParticleStorage<PtSlot> *pool, PtSlot *top) {
    ParticleStorage<PtSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    PtSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

void func_002A9620(ParticlePool<PtSlot> *pool, void *addr, ParticlePool<PtSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

PtSlot *func_002A9720(ParticlePool<PtSlot> *pool, PtSlot *top) {
    return pool->Next(top);
}

void func_002551C8(void *);
void func_002551D0(void *);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002A9770(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" {
void func_002AAD00(void *ptr) {
    freemem(ptr);
}

void func_002AAD08(void *ptr) {
    freemem(ptr);
}

void func_002AAD10(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

void func_002AADE8(void *data) {
    freemem(data);
}

void func_002AADF0(WorkList::Node *node) {
    ClearPool<func_002AADE8>(node);
}

void func_002AAE38(void *data) {
    freemem(data);
}

void func_002AAE40(OBJWORK *objw) {
    objw->stat0 = 0;
}
}

extern "C" void func_002AAE48(OBJWORK *objw) {
    if (objw) {
        WorkList::Node *node = (WorkList::Node *)objw->work;
        func_002AADF0(node);
        func_002AAE38(node);
        abEraseObjwork(objw);
    }
}

extern "C" void func_002AAEA0(void *data) {
    freemem(data);
}

extern "C" void func_0026DE38(void *);

extern "C" void func_002AAEA8(OBJWORK *objw) {
    if (objw) {
        func_0026DE38(objw->work);
        abEraseObjwork(objw);
    }
}

static inline void SetOrigin(sceVu0FVECTOR v, f32 x, f32 y, f32 z) {
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = 1.0f;
}

extern "C" void func_002AAEE8() {
    sceVu0FVECTOR *origin = Pt2600_FlushOrg;
    SetOrigin(*origin, 34, 120, 5);
    SetOrigin(*++origin, -16, 10, 0);
    SetOrigin(*++origin, -10, -3, -7);
    SetOrigin(*++origin, 0, 0, 50);
}

// The gp-relative returns establish the addresses only, as in ab_smoke_b.cc.
extern "C" u8 D_3FC730;
extern "C" u8 D_3FC728;

extern "C" void *func_002AAF90() {
    return &D_3FC730;
}

extern "C" void *func_002AAFA0() {
    return &D_3FC728;
}

extern "C" void func_002AAFB0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002AB050(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002AB070(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002AB078(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
