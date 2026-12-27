#include "abe/ab_drawenv.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "abe/ab_access.h"
#include "nakano/k_math.h"
#include "nakano/main.h"

extern s32 game_count;
extern OBJWORK *klonoa[2];
extern f32 gravity;
extern sceVu0FMATRIX camrev;
extern sceVu0FVECTOR camcheck;
extern sceVu0FVECTOR taki_offset;
extern sceVu0FVECTOR taki_scroll;
extern sceGsDrawEnv2 D_3BFE50;

void abInitCameraEffect();
}

struct abe_sys {
    static kPadDATA *kpd0;
    static kPadDATA *kpd1;
};

struct AbSys {
    static void Initialize();
    static void Update();
};

void AbSys::Initialize() {
    game_count = 0;
    taki_offset[0] = taki_offset[1] = 0.0f;
    taki_offset[3] = taki_offset[2] = 0.0f;
    taki_scroll[0] = 0.0f;
    taki_scroll[1] = -0.008f;
    taki_scroll[2] = 0.0f;
    taki_scroll[3] = 0.0f;
    D_3BFE50 = GameGbl.db.draw02;
    struct Frame {
        unsigned long base : 9;
        unsigned long : 7;
        unsigned long width : 6;
        unsigned long : 2;
        unsigned long format : 6;
        unsigned long : 2;
        unsigned long mask : 32;
    };
    Frame *frame = (Frame *)&D_3BFE50.frame2;
    frame->base = 0xB4;
    frame->width = 10;
    frame->format = 0;
    frame->mask = 0;
    ((u16 *)&D_3BFE50.xyoffset2)[0] = 0x6C00;
    ((u16 *)&D_3BFE50.xyoffset2)[2] = 0x7900;
    abe_sys::kpd0 = abe_sys::kpd1 = NULL;
}

void AbSys::Update() {
    game_count += !GameGbl.pause_flag;
    gravity = _cos(GameGbl.cam.ang[2]);
    ee_unit_matrix(camrev);

    {
        sceVu0FMATRIX rot;
        f32 angle = -GameGbl.cam.ang[2];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);
    }

    {
        sceVu0FMATRIX rot;
        f32 angle = -GameGbl.cam.ang[0];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);
    }

    {
        sceVu0FMATRIX rot;
        f32 angle = -GameGbl.cam.ang[1];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(camrev, rot, camrev);
    }

    klonoa[0] = abGetKlonoa(0);
    draw_env = ((GameGbl.fr - 1) & 1) ? &GameGbl.db.draw12 : &GameGbl.db.draw02;
    ee_copy_qword((f32 *)0x70000000, GameGbl.cam.posi);
    sceVu0FVECTOR delta;
    sceVu0FVECTOR square;
    ee_sub_xyzw(delta, camcheck, (f32 *)0x70000000);
    ee_mul_xyzw(square, delta, delta);
    if (_sqrt(square[0] + square[1] + square[2]) > 50.0f) {
        abInitCameraEffect();
    }
    ee_copy_qword(camcheck, (f32 *)0x70000000);
    if (!GameGbl.pause_flag) {
        ee_add_xyzw(taki_offset, taki_offset, taki_scroll);
        for (s32 i = 0; i < 2; i++) {
            if (taki_offset[i] < 0.0f) taki_offset[i] += 1.0f;
        }
    }
}
