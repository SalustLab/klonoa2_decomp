extern "C" {
#include <libvu0.h>
}
#include "abe/ab_particle_model.h"
#include <ee_vu0.h>
#include <ee_vu0_blend.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
void func_00243508(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);
void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);
}

struct LightningVertex {
    sceVu0FVECTOR v;
    f32 *Data() { return v; }
};

// The Elvil command passes the address of the first matrix. The packet
// builder uses the transform at +0x40 and the midpoint at +0xD0.
struct LightningModelWork {
    sceVu0FMATRIX vsm, lvm;
    LightningVertex posi[2];
    sceVu0FVECTOR direction;
    LightningVertex side[2];
    sceVu0FVECTOR center;
};

struct LightningRotation {
    sceVu0FMATRIX matrix;

    void RotateX(f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(matrix, cs, -sn, sn);
    }
};

struct LightningBasis {
    sceVu0FMATRIX basis;
    void Set(sceVu0FVECTOR x, sceVu0FVECTOR y, sceVu0FVECTOR z) {
        ee_unit_matrix(basis);
        ee_copy_basis_rows(basis, x, y, z);
        basis[2][3] = 0.0f;
        basis[1][3] = 0.0f;
        basis[0][3] = 0.0f;
    }
    void Align(sceVu0FVECTOR direction) {
        sceVu0FVECTOR right, up, normal;
        ee_normalize_vf2(right, direction);
        up[0] = 0.0f;
        up[1] = 0.9999f;
        up[2] = 0.001f;
        func_00243508(normal, right, up);
        ee_normalize_vf2(normal, normal);
        func_00243508(up, right, normal);
        Set(right, up, normal);
    }
};

extern "C" bool func_002A7048(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                               sceVu0IVECTOR, sceVu0FMATRIX);

extern "C" s32 func_002A6C10(CLightningModel *model, CGifPacket *pp, CLightningModel::CParam *param,
                             sceVu0IVECTOR color, sceVu0FMATRIX vsm, sceVu0FMATRIX wvm) {
    LightningModelWork *work = (LightningModelWork *)vsm;
    f32 *direction = work->direction;
    ee_sub_xyzw(direction, param->m_posi[1], param->m_posi[0]);
    ee_blend_xyz(work->center, param->m_posi[1], param->m_posi[0], 0.5f, 0.5f);
    f32 (*matrix)[4] = work->lvm;
    ee_unit_matrix(matrix);
    sceVu0FVECTOR sq;
    ee_mul_xyzw(sq, direction, direction);
    work->lvm[0][0] = _sqrt(sq[0] + sq[1] + sq[2]) * 0.5f;
    work->lvm[1][1] = param->m_scale;
    LightningRotation rot;
    rot.RotateX(param->m_rotx);
    sceVu0FVECTOR *rotated = work->lvm;
    ee_mul_matrix(rotated, rot.matrix, matrix);

    LightningBasis orient;
    orient.Align(direction);
    sceVu0FVECTOR *oriented = work->lvm;
    ee_mul_matrix(oriented, orient.basis, rotated);
    sceVu0FVECTOR *world = work->lvm;
    ee_translate_matrix(world, oriented, work->center);
    ee_mul_matrix(matrix, wvm, world);
    return func_002A7048(model, pp, param, color, vsm);
}

static inline f32 LightningLength(f32 *v) {
    sceVu0FVECTOR sq;
    ee_mul_xyzw(sq, v, v);
    return _sqrt(sq[0] + sq[1] + sq[2]);
}

static inline f32 LightningDistance(f32 *a, f32 *b) {
    sceVu0FVECTOR delta;
    ee_sub_xyzw(delta, a, b);
    return LightningLength(delta);
}

extern "C" void func_002D9AD0(sceVu0IVECTOR, sceVu0FVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

struct LightningEnv {
    f32 x, y, w, h, tw, th;
};

static inline void Get(LightningEnv *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    struct TEX0 {
        unsigned long : 26;
        unsigned long TW : 4;
        unsigned long TH : 4;
        unsigned long : 30;
    };
    TEX0 *tex = (TEX0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

struct LightningRegs {
    f32 s, t, q, pad;
    CGifPacket::CData color;
    sceVu0IVECTOR xyz;

    bool Visible() {
        return xyz[0] > 0x6800 && xyz[0] < 0x9800 && xyz[1] > 0x7500 && xyz[1] < 0x8B00;
    }
};

static inline f32 *LightningScratch() { return (f32 *)0x70000000; }

extern "C" bool func_002A7048(CLightningModel *model, CGifPacket *pp, CLightningModel::CParam *param,
                               sceVu0IVECTOR color, sceVu0FMATRIX vsm) {
    LightningModelWork *work = (LightningModelWork *)vsm;
    s32 flg_z = 0, flg_xy = 0;
    s32 flip0 = 0, flip1 = 1;
    s32 i, j;
    s32 begin, end;
    f32 s, t = 0.0f;
    f32 len, width, dw;
    LightningEnv env;
    LightningRegs *regs;
    sceVu0FVECTOR *custom, *point;
    Get(&env, model->m_texid);
    regs = (LightningRegs *)pp->m_end;
    begin = 8 - param->m_begin;
    end = 9 + param->m_end;
    custom = param->m_points;
    if (!custom) {
        point = &model->m_point[begin];
    } else {
        point = custom;
    }
    width = param->m_width[1];
    dw = (width - param->m_width[2]) / (end - begin - 1);
    ee_apply_matrix(work->posi[flip0].Data(), work->lvm, *point++);
    ee_apply_matrix(work->posi[flip1].Data(), work->lvm, *point++);
    len = LightningDistance(work->posi[flip1].Data(), work->posi[flip0].Data());
    ee_sub_xyzw(work->side[0].v, work->posi[flip1].Data(), work->posi[flip0].Data());
    func_00243508(work->side[0].v, work->side[0].v, work->posi[flip0].Data());
    ee_normalize_vf2(work->side[0].v, work->side[0].v);
    ee_scale_xyzw(work->side[0].v, work->side[0].v, width);
    ee_negate_xyzw(work->side[1].Data(), work->side[0].v);
    s = 0.0f;

    for (j = 0; j < 2; regs++, j++, s = env.w) {
        ee_copy_qword(&regs->color, color);
        regs->color.word[3] = 0;
        ee_scale_xyzw(work->direction, param->m_puru[begin], len);
        ee_add_xyzw(work->direction, work->direction, work->posi[flip0].Data());
        ee_add_xyzw(work->direction, work->direction, work->side[j].Data());
        s32 *xyz = regs->xyz;
        func_002D9AD0(xyz, LightningScratch(), GameGbl.vsm, work->direction);
        f32 q = 1.0f / (LightningScratch())[3];
        regs->q = q;
        regs->s = s * q;
        regs->t = t * q;
        if (((xyz[0] | xyz[1] | (xyz[2] >> 4)) >> 16) == 0) flg_z |= 4;
        if (regs->Visible()) flg_xy |= 4;
        flg_z >>= 1;
        flg_xy >>= 1;
    }
    width -= dw;
    t = 0.0f;
    for (i = begin + 1; i < end; i++) {
        s = 0.0f;

        for (j = 0; j < 2; regs++, j++, s = env.w) {
            ee_copy_qword(&regs->color, color);
            ee_scale_xyzw(work->direction, param->m_puru[i], len);
            ee_add_xyzw(work->direction, work->direction, work->posi[flip1].Data());
            ee_add_xyzw(work->direction, work->direction, work->side[j].Data());
            s32 *xyz = regs->xyz;
            func_002D9AD0(xyz, LightningScratch(), GameGbl.vsm, work->direction);
            f32 q = 1.0f / (LightningScratch())[3];
            regs->q = q;
            regs->s = s * q;
            regs->t = t * q;
            if (((xyz[0] | xyz[1] | (xyz[2] >> 4)) >> 16) == 0) flg_z |= 4;
            if (regs->Visible()) flg_xy |= 4;
            xyz[3] = (!(flg_z == 7 && flg_xy)) << 15;
            flg_z >>= 1;
            flg_xy >>= 1;
        }
        flip0 ^= 1;
        flip1 ^= 1;
        ee_apply_matrix(work->posi[flip1].Data(), work->lvm, *point);
        ee_sub_xyzw(work->direction, work->posi[flip1].Data(), work->posi[flip0].Data());
        width -= dw;
        len = LightningLength(work->direction);
        ee_sub_xyzw(LightningScratch(), work->posi[flip1].Data(), work->posi[flip0].Data());
        f32 dot = sceVu0InnerProduct(LightningScratch(), work->posi[flip1].Data());
        f32 angle = dot / (LightningLength(LightningScratch()) * LightningLength(work->posi[flip1].Data()));
        if (angle < -0.8f) angle = (-1.0f - angle) * (-1.0f / (1.0f - 0.8f));
        else if (angle > 0.8f) angle = (1.0f - angle) * (1.0f / (1.0f - 0.8f));
        else angle = 1.0f;
        func_00243508(LightningScratch(), LightningScratch(), work->posi[flip1].Data());
        ee_normalize_vf2(LightningScratch(), LightningScratch());
        ee_scale_xyzw(work->side[0].v, LightningScratch(), width * angle);
        ee_negate_xyzw(work->side[1].Data(), work->side[0].v);
        ++point;
        t += env.h * 0.3f;
    }
    regs[-2].color.word[3] = regs[-1].color.word[3] = 0;
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x25C);
    return true;
}

// The two lightning packet builders call the shared copy at 0x00243508.
extern "C" void func_002A7A88(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
