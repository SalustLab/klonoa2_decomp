#include "ab_util.h"
#include "abe/ab_random.h"
#include "abe/ab_packet.h"
extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
#include <ee_ftoi0.h>
#include "nakano/k_math.h"
#include "nakano/main.h"
}

u16 rndnum = 13;

struct RandomTable;
extern RandomTable D_3BF2A0;
extern "C" void func_002DB928(RandomTable *, u32);

extern "C" void func_002D8558(s32 seed) {
    rndnum = seed;
    func_002DB928(&D_3BF2A0, SysGbl.irqc);
}

// Demo 0x002B1530 constructs abe_sys::camrev (four rows), then seeds the RNG.
// The retail constructor leaves the row components untouched.
extern sceVu0FMATRIX camrev;

struct CameraMatrix {
    struct Row {
        sceVu0FVECTOR value;
        Row() {}
    };
    Row rows[4];

    static void *operator new(unsigned int, void *address) { return address; }
    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }

    void RotateX(f32 angle) {
        sceVu0FMATRIX mat;
        sceVu0FVECTOR *tmp = mat;
        sceVu0FVECTOR *dst = Get();
        sceVu0FVECTOR *src = Get();
        f32 s = _sin(angle);
        f32 ms = -s;
        f32 c = _cos(angle);
        ee_rotation_x(tmp, c, ms, s);
        ee_mul_matrix(dst, mat, src);
    }

    void RotateY(f32 angle) {
        sceVu0FMATRIX mat;
        sceVu0FVECTOR *tmp = mat;
        sceVu0FVECTOR *dst = Get();
        sceVu0FVECTOR *src = Get();
        f32 s = _sin(angle);
        f32 ms = -s;
        f32 c = _cos(angle);
        ee_rotation_y(tmp, c, ms, s);
        ee_mul_matrix(dst, mat, src);
    }

    void RotateZ(f32 angle) {
        sceVu0FMATRIX mat;
        sceVu0FVECTOR *tmp = mat;
        sceVu0FVECTOR *dst = Get();
        sceVu0FVECTOR *src = Get();
        f32 s = _sin(angle);
        f32 ms = -s;
        f32 c = _cos(angle);
        ee_rotation_z_pairs(tmp, c, ms, s);
        ee_mul_matrix(dst, mat, src);
    }
};

struct GridPoint {
    sceVu0IVECTOR value;
    GridPoint() {}
    operator s32 *() { return value; }
};

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

// Both strips divide by nreg even when it is 1 (0x2D964C and 0x2D97EC).
static inline void EndGridStrip(CGifPacket *pp, s32 nreg, unsigned long regs, long prim) {
    pp->m_giftag1->dword[0] &= ~0x8000UL;
    pp->m_giftag1 = pp->m_giftag0;
    s32 nloop = (pp->m_end - pp->m_giftag0 - 1) / nreg;
    pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(nloop, 1, 1, prim, SCE_GIF_PACKED, nreg);
    pp->m_giftag0->dword[1] = regs;
    pp->m_giftag0 = pp->m_end++;
}

struct GridAngle {
    f32 x, y, z, w;
};

// The demo's abDrawCameraGrid has a static CFVector rot. Retail checks
// its guard at 0x2D86AC and writes all four lanes at 0x2D8734..0x2D8748.
// Keep the storage name stable across changes to inline header functions.
static GridAngle D_65C2D0;

struct GridPacket : CGifPacket {
    GridPacket(void *buffer) { Init(buffer); }
};

extern "C" u128 func_002D8570(s32 x, s32 y, f32 depth) {
    sceVu0FVECTOR vertex[12];
    SETVEC(vertex[0], 100, 0, 0, 1);
    SETVEC(vertex[1], 86.6025f, 50, 0, 1);
    SETVEC(vertex[2], 50, 86.6025f, 0, 1);
    SETVEC(vertex[3], 0, 100, 0, 1);
    SETVEC(vertex[4], -50, 86.6025f, 0, 1);
    SETVEC(vertex[5], -86.6025f, 50, 0, 1);
    SETVEC(vertex[6], -100, 0, 0, 1);
    SETVEC(vertex[7], -86.6025f, -50, 0, 1);
    SETVEC(vertex[8], -50, -86.6025f, 0, 1);
    SETVEC(vertex[9], 0, -100, 0, 1);
    SETVEC(vertex[10], 50, -86.6025f, 0, 1);
    SETVEC(vertex[11], 86.6025f, -50, 0, 1);
    u32 strip[13] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0};
    // The strip base is saved before the guarded initialization and reused in both passes.
    const u32 *index = strip;

    static s32 initialized = 0;
    if (!initialized) {
        D_65C2D0.x = D_65C2D0.w = D_65C2D0.z = D_65C2D0.y = 0.0f;
        initialized = 1;
    }

    CAM_WORK *camera = &GameGbl.cam;
    f32 *cam_ang = camera->ang;
    sceVu0FVECTOR vf1;
    GridPoint vi0[2][12], vi1;
    CameraMatrix vwm, lwm[2], lsm;

    D_65C2D0.x += 0.03f;
    if (D_65C2D0.x > M_PIf) {
        D_65C2D0.x -= M_TWOPIf;
    }
    D_65C2D0.y += 0.02f;
    if (D_65C2D0.y > M_PIf) {
        D_65C2D0.y -= M_TWOPIf;
    }
    D_65C2D0.z += 0.01f;
    if (D_65C2D0.z > M_PIf) {
        D_65C2D0.z -= M_TWOPIf;
    }

    ee_unit_matrix(lwm[1].Get());
    lwm[1].rows[0].value[0] = lwm[1].rows[1].value[1] = lwm[1].rows[2].value[2] = 0.4f;
    lwm[1].RotateZ(M_PI_2f);
    lwm[1].RotateX(D_65C2D0.x);
    ee_unit_matrix(lwm[0].Get());
    lwm[0].rows[0].value[0] = lwm[0].rows[1].value[1] = lwm[0].rows[2].value[2] = 0.2f;
    lwm[0].RotateX(D_65C2D0.x);
    lwm[0].RotateY(D_65C2D0.y);
    lwm[0].RotateZ(D_65C2D0.z);

    sceVu0FVECTOR pos;
    SETVEC(pos, 0, 0, depth, 1);
    ee_unit_matrix(vwm.Get());
    ee_translate_matrix(vwm.Get(), vwm.Get(), pos);
    vwm.RotateZ(-cam_ang[2]);
    vwm.RotateX(-cam_ang[0]);
    vwm.RotateY(-cam_ang[1]);
    ee_translate_matrix(vwm.Get(), vwm.Get(), camera->posi);
    ee_mul_matrix(lwm[0].Get(), vwm.Get(), lwm[0].Get());
    ee_mul_matrix(lwm[1].Get(), lwm[0].Get(), lwm[1].Get());
    for (s32 j = 0; j < 2; ++j) {
        ee_mul_matrix(lsm.Get(), GameGbl.wsm, lwm[j].Get());
        for (s32 i = 0; i < 12; ++i) {
            abVu0RotTransPers(vi0[j][i], lsm.Get(), vertex[i], 0);
        }
    }
    {
        sceVu0FVECTOR origin;
        SETVEC(origin, 0, 0, 0, 1);
        ee_apply_matrix(vf1, vwm.Get(), origin);
    }
    abVu0RotTransPers(vi1, GameGbl.wsm, vf1, 0);
    if (x >= 0 && y >= 0) {
        ee_ftoi0((s32 *)0x70000040, vf1);
        ee_sub_xyzw((f32 *)0x70000000, camera->posi, vf1);
        ee_ftoi0((s32 *)0x70000040, (f32 *)0x70000000);
    }

    void *buffer[2] = {(void *)0x70000000, (void *)0x70002000};
    GridPacket pack(buffer[0]);
    CGifPacket *pp = &pack;
    CGifPacket::CData *end;
    pp->Add(SCE_GS_ALPHA_2, 0x8000000026UL);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    pp->Add(SCE_GS_RGBAQ, 0x1000FF00);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    for (s32 j = 0; j < 2; ++j) {
        end = pp->m_end;
        ee_copy_qword(end++, vi1.value);
        for (s32 i = 0; i < 13; ++i) {
            index = strip + i;
            ee_copy_vector_qword((f32 *)end++, (f32 *)vi0[j][*index].value);
        }
        pp->m_end = end;
        EndGridStrip(pp, 1, 4, 0x245);
    }

    pp->Add(SCE_GS_RGBAQ, 0x8000FF00UL);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    for (s32 j = 0; j < 2; ++j) {
        end = pp->m_end;
        ee_copy_qword(end++, vi0[j][strip[6]].value);
        for (s32 i = 0; i < 13; ++i) {
            index = strip + i;
            ee_copy_vector_qword((f32 *)end++, (f32 *)vi0[j][*index].value);
        }
        pp->m_end = end;
        EndGridStrip(pp, 1, 4, 0x202);
    }

    sceDmaSync(DmaChGIF, 0, 0);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
    return *(u128 *)vf1;
}

struct RandomTable {
    s32 index;
    u32 seed;
    u32 mtr[248] __attribute__((aligned(16)));
    u32 mt[248];
    f32 values[248];
};

struct CameraRandom : RandomTable {
    CameraRandom() { func_002DB928(this, 0x1105); }
    static void *operator new(unsigned int, void *address) { return address; }
};

extern "C" void abe_sys__camrev__ctor() {
    new (camrev) CameraMatrix;
    new (&D_3BF2A0) CameraRandom;
}

extern "C" void func_002D98D0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002D9970(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D9990(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

OBJWORK *klonoa[2] = {NULL, NULL};
sceGsDrawEnv2 *draw_env = NULL;
s32 game_count = 0;
f32 gravity = 0.0f;
s32 MfifoOn = 0;
