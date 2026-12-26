#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"

extern "C" {
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "nakano/objfunc.h"
#include "abe/ab_access.h"
}

class CParticleElvilA : public CObject {
    static CLightningModel *ptclModelData;

    CLightningModel::CParam m_param;
    s16 m_life;
    f32 m_rotz;
    f32 m_roty;

public:
    struct CCommand {
        u8 unk[0x114];
        f32 m_len;
    };

    static void Initialize();
    void Init(CCommand *cmd);
};

CLightningModel *CParticleElvilA::ptclModelData = NULL;

void CParticleElvilA::Initialize() {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(18);
}

extern "C" void func_00256150(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleElvilA::Init(CCommand *cmd) {
    m_life = abRand() % 16;
    m_rotz = -M_PIf + abFRand() * M_TWOPIf;
    m_roty = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_width[0] = 0.0f;
    m_param.m_scale = cmd->m_len;
    m_param.m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_end = m_param.m_begin = 4;
    m_param.m_width[2] = m_param.m_width[1] = 1.0f;
}

template CParticleElvilA *CObjwork<CParticleElvilA>::Next(CParticleElvilA *);
template void CObjwork<CParticleElvilA>::CopyToSPAD(void *, CObjwork<CParticleElvilA> *);

struct CObjElvilA {
    u8 unk00[0x140];
    OBJWORK *m_parent;
    u8 unk144[0x7C];

    static bool Create(OBJWORK *&objw, CObjElvilA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjElvilA *)getmem(sizeof(CObjElvilA));
        objw->work = work;
        objw->stat0 = 6;
        objw->stat1 = 36;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

struct CObjElvilC {
    u8 unk00[0x140];
    OBJWORK *m_parent;
};

extern "C" {

void func_00256B18(CObjElvilA *, OBJWORK *, f32, s32, sceVu0FVECTOR, sceVu0IVECTOR, sceVu0IVECTOR, f32, s32);
void func_00256D60(CObjElvilA *, f32, s32, sceVu0IVECTOR, sceVu0IVECTOR, s32);
void func_00256F90(CObjElvilA *, OBJWORK *);
void func_00259AE0(CObjElvilC *, OBJWORK *);
void func_0025BAE8(void *, OBJWORK *);
OBJWORK *func_00257180(OBJWORK *, f32, s32, sceVu0FVECTOR, sceVu0IVECTOR, sceVu0IVECTOR, f32, s32);
bool func_002589B0(OBJWORK **, CObjElvilA **, OBJWORK **);
bool func_00258BA8(OBJWORK **, CObjElvilC **, OBJWORK **);
void func_00258AC0(OBJWORK *);
void func_00258CB8(OBJWORK *);
void func_00258D30(OBJWORK *);
void func_00258D40(void *);

void func_002570C8(OBJWORK *elvil) {
    sceVu0FVECTOR posi;
    posi[0] = 0;
    posi[1] = 0;
    posi[2] = 0;
    posi[3] = 0;
    sceVu0IVECTOR color0;
    color0[0] = 255;
    color0[1] = 255;
    color0[2] = 64;
    color0[3] = 32;
    sceVu0IVECTOR color1;
    color1[0] = 128;
    color1[1] = 128;
    color1[2] = 0;
    color1[3] = 0;
    func_00257180(elvil, 30.0f, 64, posi, color0, color1, -50.0f, 0);
}

void func_00257148(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilA *work;
    if (func_002589B0(&objw, &work, &elvil)) {
        func_00258AC0(objw);
    }
}

OBJWORK *func_00257180(OBJWORK *parent, f32 len, s32 create, sceVu0FVECTOR posi, sceVu0IVECTOR color0,
                       sceVu0IVECTOR color1, f32 offset, s32 life) {
    OBJWORK *objw;
    CObjElvilA *work;
    if (!CObjElvilA::Create(objw, work)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_00258D30;
    func_00256B18(work, parent, len, create, posi, color0, color1, offset, life);
    return objw;
}

void thunk_FUN_00258ac0(OBJWORK *objw) {
    func_00258AC0(objw);
}

void func_002572A8() {
    OBJWORK *objw;
    CObjElvilA *work;
    OBJWORK *klonoa = abGetKlonoa(0);
    if (func_002589B0(&objw, &work, &klonoa)) {
        func_00258AC0(objw);
    }
    if (CObjElvilA::Create(objw, work)) {
        objw->drmiref = objw->dreff = func_00258D30;
        sceVu0FVECTOR posi;
        posi[0] = 0;
        posi[1] = -30.0f;
        posi[2] = 0;
        posi[3] = 0;
        sceVu0IVECTOR color0;
        color0[0] = 255;
        color0[1] = 255;
        color0[2] = 128;
        color0[3] = 64;
        sceVu0IVECTOR color1;
        color1[0] = 48;
        color1[1] = 48;
        color1[2] = 0;
        color1[3] = 0;
        func_00256B18(work, klonoa, 50.0f, 256, posi, color0, color1, -50.0f, 0);
    }
}


void func_00257638(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilA *work;
    CObjElvilC *other;
    OBJWORK *targets[2];
    targets[0] = abGetKlonoa(0);
    targets[1] = elvil;
    sceVu0IVECTOR color0;
    color0[0] = 128;
    color0[1] = 128;
    color0[2] = 32;
    color0[3] = 128;
    sceVu0IVECTOR color1;
    color1[0] = 64;
    color1[1] = 64;
    color1[2] = 0;
    color1[3] = 0;
    for (s32 i = 0; i < 2; i++) {
        if (func_002589B0(&objw, &work, &targets[i])) {
            func_00256D60(work, 30.0f, 64, color0, color1, 90);
        }
    }
    if (func_00258BA8(&objw, &other, &elvil)) {
        func_00258CB8(objw);
    }
}

bool func_00258920(OBJWORK **objw, CObjElvilA **work, OBJWORK **parent, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 36, *index, index))) {
        *work = (CObjElvilA *)(*objw)->work;
        if ((*work)->m_parent == *parent) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_002589B0(OBJWORK **objw, CObjElvilA **work, OBJWORK **parent) {
    s32 index = 0;
    return func_00258920(objw, work, parent, &index);
}

void func_002589D0(void *ptr) {
    freemem(ptr);
}

void func_002589D8(WorkList *list) {
    ClearWork<func_00258D40, func_002589D0>(list);
}

void func_00258AB0(void *ptr) {
    freemem(ptr);
}

void func_00258AB8(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00258AC0(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002589D8(list);
        func_00258AB0(list);
        abEraseObjwork(objw);
    }
}

bool func_00258B18(OBJWORK **objw, CObjElvilC **work, OBJWORK **parent, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 37, *index, index))) {
        *work = (CObjElvilC *)(*objw)->work;
        if ((*work)->m_parent == *parent) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_00258BA8(OBJWORK **objw, CObjElvilC **work, OBJWORK **parent) {
    s32 index = 0;
    return func_00258B18(objw, work, parent, &index);
}

void func_00258BC8(void *ptr) {
    freemem(ptr);
}

void func_00258BD0(void *ptr) {
    freemem(ptr);
}

void func_00258BD8(WorkList *list) {
    ClearWork<func_00258BC8, func_00258BD0>(list);
}

void func_00258CB0(void *ptr) {
    freemem(ptr);
}

void func_00258CB8(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00258BD8(list);
        func_00258CB0(list);
        abEraseObjwork(objw);
    }
}

void func_00258D10(OBJWORK *objw) {
    func_0025BAE8(objw->work, objw);
}

void func_00258D20(OBJWORK *objw) {
    func_00259AE0((CObjElvilC *)objw->work, objw);
}

void func_00258D30(OBJWORK *objw) {
    func_00256F90((CObjElvilA *)objw->work, objw);
}

void func_00258D40(void *ptr) {
    freemem(ptr);
}

void func_00258D48(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_00258DE8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

}
