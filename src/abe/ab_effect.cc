#include "abe/ab_init.h"
#include "abe/ab_drawenv.h"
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

}
