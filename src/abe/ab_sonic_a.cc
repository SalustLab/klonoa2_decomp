#include "abe/ab_object.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_model.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/main.h"
}

CSonicModel *CObjSonicA::modelData = NULL;

void CObjSonicA::Initialize() {
    modelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    modelData->Init(22);
}

static inline void SetColor(sceVu0IVECTOR color, s32 r, s32 g, s32 b, s32 a) {
    color[0] = r;
    color[1] = g;
    color[2] = b;
    color[3] = a;
}

void CObjSonicA::Init(f32 zoom, s32 alpha) {
    m_zoom = zoom;
    SetColor(m_color, 28, 24, 10, alpha);
}

void CObjSonicA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjSonicA::OnMain(OBJWORK *objw) {
    m_zoom += 48.0f;
    m_color[3] -= 2;
    if (m_color[3] < 2 && objw != NULL) {
        objw->bun0 = 2;
    }
}

void CObjSonicA::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

struct SonicWork {
    static bool Create(OBJWORK *&objw, CObjSonicA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjSonicA *)getmem(sizeof(CObjSonicA));
        objw->stat0 = 6;
        objw->stat1 = CObjSonicA::STAT1;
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

extern "C" void func_002C90E0(CObjSonicA *, OBJWORK *);
extern "C" void func_002C9888(OBJWORK *);

extern "C" void func_002C97B8(sceVu0FVECTOR pos) {
    OBJWORK *objw;
    CObjSonicA *work;
    if (!SonicWork::Create(objw, work, pos))
        return;
    objw->drmiref = objw->dreff = func_002C9888;
    work->Init(0.0f, 128);
}

extern "C" void func_002C9880(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002C9888(OBJWORK *objw) {
    func_002C90E0((CObjSonicA *)objw->work, objw);
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m0, sceVu0FVECTOR v1, s32 mode);

struct SonicRegs {
    CIVector uv, rgba;
    sceVu0IVECTOR xyz;
    bool Visible() {
        return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
    }
};

extern "C" bool func_002C98A0(CSonicModel *model, CGifPacket *pp, sceVu0FMATRIX *lsm,
                              CIVector *color0, CIVector *color1, s32 n, s32 tex) {
    s32 step = 24 / n;
    s32 flg_z = 0, flg_xy = 0;
    IENV env;
    Get(&env, model->m_texid);
    SonicRegs *regs = (SonicRegs *)pp->m_end;
    for (s32 i = 0; i <= 24; i += step) {
        for (s32 j = 0; j < 2; regs++, j++) {
            flg_z >>= 1;
            flg_xy >>= 1;
            s32 *v = regs->xyz;
            regs->uv.x = (env.x << 4) + (env.w << 4) * j;
            regs->uv.y = (env.y << 4) + (env.h << 2) * i;
            ee_copy_qword(&regs->rgba, j == 0 ? color0 : color1);
            // Retail adds the point stride before skipping the one-qword model header.
            u32 offset = (i % 24) * sizeof(sceVu0FVECTOR);
            f32 *src = ((sceVu0FVECTOR *)(offset + (u32)model))[1];
            abVu0RotTransPers(v, lsm[j], src, 0);
            s32 x = v[0], y = v[1], z = v[2];
            if (((x | y | (z >> 4)) >> 16) == 0) flg_z |= 4;
            if (regs->Visible()) flg_xy |= 4;
            v[3] = (!(flg_z == 7 && flg_xy != 0)) << 15;
        }
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x413, 3, SCE_GS_SET_PRIM(4, 1, tex, 0, 1, 0, 1, 1, 0));
    return true;
}

extern "C" void func_002C9BD0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002C9C70(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
