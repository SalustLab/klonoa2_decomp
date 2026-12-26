#include "abe/ab_houshi_a.h"
#include "abe/ab_drawenv.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/main.h"

extern s32 hr_abeoff;
extern void abAlphaFill(int alpha);
extern OBJWORK *D_3FBFD0[2];
extern void func_002AD6A0(void *work);
extern void func_002772E0(void *work);
}

extern "C" void abInitCameraEffect() {
    if (D_3FBFD0[0]) {
        for (s32 i = 0; i < 2; i++) {
            func_002AD6A0(D_3FBFD0[i]->work);
        }
    }
    if (CObjHoushiA::m_objw) {
        func_002772E0(CObjHoushiA::m_objw->work);
    }
}

static inline void CopyFrame(CGifPacket *pack, s32 sbp, s32 width) {
    pack->Add(SCE_GS_BITBLTBUF, SCE_GS_SET_BITBLTBUF(sbp, width, 0, 0x1680, width, 0));
    pack->Add(SCE_GS_TRXPOS, 0);
    pack->Add(SCE_GS_TRXREG, SCE_GS_SET_TRXREG(640, 224));
    pack->Add(SCE_GS_TRXDIR, 2);
}

extern "C" void func_0024C970() {
    if (hr_abeoff) {
        return;
    }
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    abAlphaFill(0);
    unsigned long sbp = draw_env->frame2.FBP << 5;
    CopyFrame(&pack, sbp, 10);
    pack.Add(SCE_GS_FRAME_2, SCE_GS_SET_FRAME(0xB4, 10, 0, 0));
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

static inline CGifPacket *DrawFrame(CGifPacket *pack, CGifPacket::CData *uv, CGifPacket::CData *xy) {
    for (s32 i = 0; i < 2; ++i) {
        pack->Add(SCE_GS_UV, SCE_GS_SET_UV((s32)uv[i].word[0], (s32)uv[i].word[1]));
        pack->Add(SCE_GS_XYZ2, SCE_GS_SET_XYZ((s32)xy[i].word[0], (s32)xy[i].word[1], 0));
    }
    pack->Terminate(SCE_GIF_PACKED_AD, 1, 0x356);
    sceDmaSync(DmaChGIF, 0, 0);
    SetDrawEnv(pack);
    return pack;
}

extern "C" void func_0024C3C8() {
    if (hr_abeoff) {
        return;
    }
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    unsigned long sbp = draw_env->frame2.FBP << 5;
    CopyFrame(&pack, sbp, 10);
    pack.Add(SCE_GS_ALPHA_2, 0x54);
    pack.Add(SCE_GS_TEST_2, 0x31001);
    pack.Add(SCE_GS_TEXFLUSH, 0);
    pack.Add(SCE_GS_TEX0_2, 0xA28029680UL);
    pack.Add(SCE_GS_TEX1_2, 0x60);
    pack.Add(SCE_GS_CLAMP_2, 0);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CGifPacket::CData uv[2], xy[2];
    SETVEC(uv[0].word, 0x108, 0x88, 0, 0);
    SETVEC(uv[1].word, 0x2708, 0xD88, 0, 0);
    SETVEC(xy[0].word, 0x6C00, 0x7900 + (GameGbl.inter << 3), 0, 0);
    SETVEC(xy[1].word, 0x9400, 0x8700 + (GameGbl.inter << 3), 0, 0);
    pack.Add(SCE_GS_RGBAQ, 0xFFFFFF);
    DrawFrame(&pack, uv, xy)->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_0024CB08() {
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    pack.Add(SCE_GS_FRAME_2, *(unsigned long *)&draw_env->frame2);
    pack.Add(SCE_GS_ALPHA_2, 0x44);
    pack.Add(SCE_GS_TEST_2, 0x31001);
    pack.Add(SCE_GS_TEXFLUSH, 0);
    pack.Add(SCE_GS_TEX0_2, 0x628029680UL);
    pack.Add(SCE_GS_TEX1_2, 0x60);
    pack.Add(SCE_GS_CLAMP_2, 0);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CGifPacket::CData uv[2], xy[2];
    uv[0].word[0] = 8;
    uv[0].word[1] = 8;
    uv[1].word[0] = 0x2808;
    uv[1].word[1] = 0xE08;
    xy[0].word[0] = 0x6C00;
    xy[0].word[1] = 0x7900 + (GameGbl.inter << 3);
    xy[1].word[0] = 0x9400;
    xy[1].word[1] = 0x8700 + (GameGbl.inter << 3);
    pack.Add(SCE_GS_RGBAQ, 0x80808080UL);
    DrawFrame(&pack, uv, xy)->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}
