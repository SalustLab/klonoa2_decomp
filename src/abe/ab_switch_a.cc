#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_effecttable.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_qword.h>
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

class CParticleSwitchA : public CObject {
    friend struct SwitchADraw;
    static CSonicModel *ptclModelData;
    s16 m_alpha;
    f32 m_rot;
    f32 m_zoom;
    f32 m_zoomspd;

public:
    struct CCommand {
        s16 m_loop;
        f32 m_alpha;
        f32 m_dalpha;
        f32 m_zoomspd;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    bool Func(CCommand *cmd);
};

CSonicModel *CParticleSwitchA::ptclModelData = NULL;

void CParticleSwitchA::Initialize() {
    ptclModelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    ptclModelData->Init(11);
}

extern "C" void func_002CC678(CGifPacket *pp, CSonicModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleSwitchA::Init(CCommand *cmd) {
    m_rot = -M_PIf + abFRand() * M_TWOPIf;
    m_zoom = 0.0f;
    m_zoomspd = cmd->m_zoomspd;
}

bool CParticleSwitchA::Func(CCommand *cmd) {
    m_rot += 0.01f;
    m_zoom += m_zoomspd;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    }
    m_alpha = (80.0f - m_zoom) * (1.0f / 80.0f) * cmd->m_alpha;
    if (m_alpha <= 0) {
        Delete();
    }
    return true;
}

template void CObjwork<CParticleSwitchA>::CopyToSPAD(void *, CObjwork<CParticleSwitchA> *);

extern "C" s32 OkGetSwitchFlag2(s32 type, s32 id);

class CSwitch {
public:
    s32 id;
    virtual void On() = 0;
    virtual void Off() = 0;
};

class CSwitchManager {
    s32 m_enable;
    s32 m_flag[1];
    s32 m_on[1];
    s32 m_off[1];
    CSwitch *m_switch[32];
    s32 m_count;

public:
    u32 Flags(s32 index) { return m_flag[index]; }
    void Update();
};

void CSwitchManager::Update() {
    s32 change = 0;
    for (s32 i = 0; i < 1; i++) {
        s32 flag = 0;
        for (s32 j = 0; j < 32; j++) {
            if (OkGetSwitchFlag2(5, i * 32 + j) == 1) {
                flag |= 1 << j;
            }
        }
        m_on[i] = ~m_flag[i] & flag;
        m_off[i] = m_flag[i] & ~flag;
        change |= m_on[i] | m_off[i];
        m_flag[i] = flag;

        if (m_on[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_on[i] >> j) & 1) {
                    D_003BC690.Create(i * 32 + j);
                }
            }
        }
        if (m_off[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_off[i] >> j) & 1) {
                    D_003BC690.Delete(i * 32 + j);
                }
            }
        }
    }
    if (change) {
        CSwitch **p = m_switch;
        for (s32 i = 0; i < m_count; i++, p++) {
            CSwitch *sw = *p;
            s32 id = sw->id;
            s32 mask = 1 << (id % 32);
            if (m_on[id / 32] & mask) {
                sw->On();
            } else if (m_off[id / 32] & mask) {
                sw->Off();
            }
        }
    }
}

typedef ParticleSlot<0x10> Particle10;

struct CObjSwitchA {
    u8 unk00[0x30];
    CParticleSwitchA::CCommand m_cmd;
    s32 m_id;
    u8 unk44[0xC];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_dir;
    u8 unk70[0x50];

    static bool Create(OBJWORK *&objw, CObjSwitchA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjSwitchA *)getmem(sizeof(CObjSwitchA));
        objw->stat0 = 6;
        objw->stat1 = 32;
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

extern "C" {

void func_002CD4E0(CObjSwitchA *, OBJWORK *);
void func_002CDB08(CObjSwitchA *, OBJWORK *);
s32 func_002CDED8(CObjSwitchA *, OBJWORK *);
void func_002CEEB0(OBJWORK *);
void func_0026CA70(sceVu0FVECTOR, sceVu0IVECTOR, sceVu0FVECTOR, f32, f32, u64, u64);
void func_00299C10(void *);
void func_00299C18(void *);
void func_00299C20(void *);
void func_002CEE58(OBJWORK *);
void thunk_FUN_002cee58(OBJWORK *);
bool func_002CED48(OBJWORK **, CObjSwitchA **, s32 *);

void func_002CD498(CObjSwitchA *work, OBJWORK *objw) {
    objw->drmiref = objw->dreff = func_002CEEB0;
    func_002CD4E0(work, objw);
    func_002CDB08(work, objw);
}

void func_002CD6E0(CObjSwitchA *work, OBJWORK *objw) {
    if (func_002CDED8(work, objw)) {
        func_0026CA70(objw->posi, work->m_color, work->m_dir, 40.0f, -20.0f, 0x48, 0x73001);
    }
}

void func_002CD1C0(CObjSwitchA *, OBJWORK *, f32 *, s32, s32, s32 *, s32 *, s32);

// 0x002CD754..0x002CD7C4 copies four counts (3, 4, 6, 24) from 0x003F1670.
struct SwitchCounts { s32 values[4]; };
extern const SwitchCounts D_3F1670;

OBJWORK *func_002CD750(OBJWORK *owner, f32 *pos, s32 type, s32 time) {
    SwitchCounts count = D_3F1670;
    s32 blink[4] = { 0, 1, 0, 0 };
    sceVu0IVECTOR color[4][2];
    OBJWORK *objw;
    CObjSwitchA *work;
    color[0][0][0] = 255;
    color[0][0][1] = 192;
    color[0][0][2] = 128;
    color[0][0][3] = 64;
    color[0][1][0] = 128;
    color[0][1][1] = 96;
    color[0][1][2] = 0;
    color[0][1][3] = 0;
    color[1][0][0] = 128;
    color[1][0][1] = 128;
    color[1][0][2] = 255;
    color[1][0][3] = 64;
    color[1][1][0] = 0;
    color[1][1][1] = 0;
    color[1][1][2] = 255;
    color[1][1][3] = 0;
    color[2][0][0] = 128;
    color[2][0][1] = 255;
    color[2][0][2] = 128;
    color[2][0][3] = 64;
    color[2][1][0] = 0;
    color[2][1][1] = 255;
    color[2][1][2] = 0;
    color[2][1][3] = 0;
    color[3][0][0] = 255;
    color[3][0][1] = 64;
    color[3][0][2] = 64;
    color[3][0][3] = 64;
    color[3][1][0] = 128;
    color[3][1][1] = 32;
    color[3][1][2] = 32;
    color[3][1][3] = 0;
    if (!CObjSwitchA::Create(objw, work, owner->posi)) {
        return NULL;
    }
    switch (type) {
        case 24: type = 2; break;
        case 25: type = 1; break;
        case 26: type = 0; break;
        default: type = 3; break;
    }
    func_002CD1C0(work, owner, pos, count.values[type], blink[type], color[type][0], color[type][1], time);
    return objw;
}

void func_002CD9A0(s32 id, s32 time) {
    OBJWORK *objw;
    CObjSwitchA *work;
    if (func_002CED48(&objw, &work, &id)) {
        if (time > 0) {
            work->m_cmd.m_dalpha = work->m_cmd.m_alpha / time;
        } else {
            thunk_FUN_002cee58(objw);
        }
    }
}

void thunk_FUN_002cee58(OBJWORK *objw) {
    func_002CEE58(objw);
}

Particle10 *func_002CDAB8(ParticlePool<Particle10> *work, Particle10 *top) {
    return work->Next(top);
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
ParticleSlot<0x10> *func_00299BC0(ParticlePool<ParticleSlot<0x10> > *, ParticleSlot<0x10> *);
bool func_002CCA68(CParticleSwitchA *, CParticleSwitchA::CCommand *, CSonicModel *, CGifPacket *);
}

struct SwitchADraw {
    typedef CParticleSwitchA Particle;
    typedef CSonicModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_00299BC0((ParticlePool<ParticleSlot<0x10> > *)p, (ParticleSlot<0x10> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002CC678(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002CCA68(p, (CParticleSwitchA::CCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002CDED8(CObjSwitchA *work, OBJWORK *objw) {
    ParticleDraw<SwitchADraw, 4, 50, 0x700004E0, 0x70000500, 0x1C70, 0x30> draw;
    return draw.Draw(work, objw);
}

extern "C" {
bool func_002CECB8(OBJWORK **objw, CObjSwitchA **work, s32 *id, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 32, *index, index))) {
        *work = (CObjSwitchA *)(*objw)->work;
        if ((*work)->m_id == *id) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_002CED48(OBJWORK **objw, CObjSwitchA **work, s32 *id) {
    s32 index = 0;
    return func_002CECB8(objw, work, id, &index);
}

void func_002CED68(void *ptr) {
    freemem(ptr);
}

void func_002CED70(WorkList *list) {
    ClearWork<func_00299C10, func_00299C18>(list);
}

void func_002CEE48(void *ptr) {
    freemem(ptr);
}

void func_002CEE50(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002CEE58(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299C20(manager);
        func_002CEE48(manager);
        abEraseObjwork(objw);
    }
}

void func_002CEEB0(OBJWORK *objw) {
    func_002CD6E0((CObjSwitchA *)objw->work, objw);
}

void func_002CEEC0(void *ptr) {
    freemem(ptr);
}

void OkSetSwitchFlag(s32 type, s32 id);
void OkReSetSwitchFlag(s32 type, s32 id);

void func_002CF4F0(CSwitchManager *manager, s32 id, s32 value, s32 mask) {
    u32 flags = manager->Flags(id / 32) >> (id % 32);
    if (((flags & mask) | value) != mask) {
        OkSetSwitchFlag(5, id);
    } else {
        OkReSetSwitchFlag(5, id);
    }
}

}

extern "C" void func_002CEEC8(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002CEF68(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
