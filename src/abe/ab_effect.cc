#include "abe/ab_init.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "taka/tk_effect.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/main.h"
#include "nakano/k_math.h"
#include "harada/hr_mirr.h"

extern sceVu0FMATRIX camrev;
extern sceGsDrawEnv2 D_3BFE50;
static sceVu0FVECTOR abMirrorSavedAng;
static sceVu0FVECTOR abMirrorSavedPos;

extern void abDrawAllShadows();
extern void abClearShadowMatrixTable();

extern void abStageInitB();
extern void abAreaInit();
extern void func_00287A98();

void abEffectInit() {
    abStageInitA();
    abStageInitB();
    abAreaInit();
}

void abMirrorBegin() {
    ee_copy_qword(abMirrorSavedPos, GameGbl.cam.posi);
    ee_copy_qword(abMirrorSavedAng, GameGbl.cam.ang);
    ee_copy_qword(GameGbl.cam.posi, hfmcam.mpos);
    ee_copy_qword(GameGbl.cam.ang, hfmcam.mang);

    ee_unit_matrix(camrev);
    {
        sceVu0FMATRIX rot;
        f32 a = hfmcam.mang[2];
        a = -a;
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);

        a = hfmcam.mang[0];
        a = -a;
        sn = _sin(a);
        cs = _cos(a);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);

        a = hfmcam.mang[1];
        a = -a;
        sn = _sin(a);
        cs = _cos(a);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);
    }

    draw_env = &D_3BFE50;
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

void abMirrorEnd() {
    f32 *pos = abMirrorSavedPos;
    ee_copy_qword(GameGbl.cam.posi, pos);
    f32 *ang = abMirrorSavedAng;
    ee_copy_qword(GameGbl.cam.ang, ang);

    ee_unit_matrix(camrev);
    {
        sceVu0FMATRIX rot;
        f32 a = GameGbl.cam.ang[2];
        a = -a;
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);

        a = GameGbl.cam.ang[0];
        a = -a;
        sn = _sin(a);
        cs = _cos(a);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);

        a = GameGbl.cam.ang[1];
        a = -a;
        sn = _sin(a);
        cs = _cos(a);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);
    }

    draw_env = ((GameGbl.fr - 1) & 1) ? &GameGbl.db.draw12 : &GameGbl.db.draw02;
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

}

struct abe_sys {
    static kPadDATA *kpd0;
    static kPadDATA *kpd1;
};

struct AbSys {
    static void Update();
};

struct CGateManager {
    WorkList::Node gates;
    void Update();
};

class CSwitchManager {
public:
    static CSwitchManager m_instance;
    void Update();
};

extern "C" {
extern s32 game_count;
extern CGateManager D_3BC7A0;

void abEffectMain(kPadDATA *pad0, kPadDATA *pad1) {
    AbSys::Update();
    abe_sys::kpd0 = pad0;
    abe_sys::kpd1 = pad1;
    if (game_count >= 3) {
        D_3BC7A0.Update();
        CSwitchManager::m_instance.Update();
    }
}

void abAlphaFill(int alpha) {
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    pack.Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pack.Add(SCE_GS_ALPHA_2, 0x4A);
    pack.Add(SCE_GS_TEST_2, 0x30000);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pack.Add(SCE_GS_RGBAQ, (unsigned long)alpha << 24);
    pack.Add(SCE_GS_XYZ2, 0x79006C00);
    pack.Add(SCE_GS_XYZ2, 0x87009400UL);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0x246);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

void abEff2Begin() {
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
    abDrawAllShadows();
    abClearShadowMatrixTable();
}

void abEff2End() {
    TkMainLoop(!GameGbl.pause_flag);
    func_00287A98();
}

static inline CGifPacket::CData *StartSprite(CGifPacket *pp, unsigned long regs, s32 nreg, long prim) {
    pp->m_giftag1->dword[0] &= ~0x8000UL;
    pp->m_giftag1 = pp->m_giftag0;
    s32 count = pp->m_end - pp->m_giftag0 - 1;
    if (nreg != 1) {
        count /= nreg;
    }
    pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(count, 1, 1, prim, SCE_GIF_PACKED, nreg);
    pp->m_giftag0->dword[1] = regs;
    CGifPacket::CData *data = pp->m_end;
    pp->m_giftag0 = data++;
    return data;
}

static inline void FinishSprite(CGifPacket *pp, CGifPacket::CData *previous, unsigned long regs, s32 nreg, long prim) {
    previous->dword[0] &= ~0x8000UL;
    pp->m_giftag1 = pp->m_giftag0;
    s32 count = pp->m_end - pp->m_giftag0 - 1;
    if (nreg != 1) {
        count /= nreg;
    }
    pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(count, 1, 1, prim, SCE_GIF_PACKED, nreg);
    pp->m_giftag0->dword[1] = regs;
    pp->m_giftag0 = pp->m_end++;
}

void abScreenFlush(CGifPacket *pp, s32 *color) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    struct REGS {
        sceVu0IVECTOR rgba;
        sceVu0IVECTOR xyz;
    };
    REGS *regs = (REGS *)StartSprite(pp, SCE_GIF_PACKED_AD, 1, 0);
    regs[0].xyz[0] = 0x6C00;
    regs[0].xyz[1] = 0x7900;
    regs[0].xyz[2] = 0;
    regs[0].xyz[3] = 0;
    REGS *end = regs + 1;
    ee_copy_qword(end->rgba, color);
    ++end;
    regs[1].xyz[0] = 0x9400;
    CGifPacket::CData *previous = pp->m_giftag1;
    pp->m_end = (CGifPacket::CData *)end;
    regs[1].xyz[1] = 0x8700;
    regs[1].xyz[3] = 0;
    regs[1].xyz[2] = 0;
    FinishSprite(pp, previous, 0x41, 2, 0x246);
}

}

// The template copies after abScreenFlush use 0x30-byte slots. JetimoA
// calls the first Next at 0x280598 and HamonB the second at 0x271AC4.
typedef ParticleSlot<0x30> EffectSlot;
typedef ParticlePool<EffectSlot> EffectPool;

extern "C" void func_00253828(ParticleStorage<EffectSlot> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" EffectSlot *func_002538D0(ParticleStorage<EffectSlot> *pool, EffectSlot *top) {
    ParticleStorage<EffectSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    EffectSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" EffectSlot *func_00253960(EffectPool *pool, EffectSlot *top) {
    return pool->Next(top);
}

extern "C" void func_002539B0(ParticleStorage<EffectSlot> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" EffectSlot *func_00253A58(ParticleStorage<EffectSlot> *pool, EffectSlot *top) {
    ParticleStorage<EffectSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    EffectSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_00253AE8(EffectPool *pool, void *addr, EffectPool *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" EffectSlot *func_00253BE8(EffectPool *pool, EffectSlot *top) {
    return pool->Next(top);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_00253C38(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_002551C8(void *data) {
    freemem(data);
}

extern "C" void func_002551D0(void *node) {
    freemem(node);
}

extern "C" void func_002551D8(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

extern "C" void func_002552B0(ParticleStorage<ParticleSlot<0x40> > *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ParticleSlot<0x40> *func_00255350(ParticleStorage<ParticleSlot<0x40> > *pool, ParticleSlot<0x40> *top) {
    ParticleStorage<ParticleSlot<0x40> >::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ParticleSlot<0x40> *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void __unk_ctor0() {
}

extern "C" void func_002553E8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00255488(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002554A8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002554B0(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
