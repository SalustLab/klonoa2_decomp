extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
}

#include "abe/ab_packet.h"

struct FENV {
    f32 x, y, w, h, tw, th;
};

static inline void Get(FENV *env, s32 index) {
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

struct CBillBoard {
    u128 m_primitive;
    sceVu0FVECTOR m_point[4];
    sceVu0FVECTOR m_texel[4];
    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;

    void Init(s32 id) {
        CTexManager *manager = &CTexManager::m_instance;
        m_texid = id;
        m_tex0 = texinfo[manager->Index(id)].tex0;
        FENV env;
        Get(&env, id);
        m_texel[0][0] = env.x + 0.0f;
        m_texel[0][1] = env.y + 0.0f;
        m_texel[0][2] = 1;
        m_texel[1][0] = env.x + env.w;
        m_texel[1][1] = env.y + 0.0f;
        m_texel[1][2] = 1;
        m_texel[2][0] = env.x + 0.0f;
        m_texel[2][1] = env.y + env.h;
        m_texel[2][2] = 1;
        m_texel[3][0] = env.x + env.w;
        m_texel[3][1] = env.y + env.h;
        m_texel[3][2] = 1;
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = -0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
        m_point[2][0] = -0.5f;
        m_point[2][1] = 0.5f;
        m_point[2][2] = 0;
        m_point[2][3] = 1;
        m_point[3][0] = 0.5f;
        m_point[3][1] = 0.5f;
        m_point[3][2] = 0;
        m_point[3][3] = 1;
    }
};

struct CReflection : CBillBoard {
    struct CParam {
        sceVu0FVECTOR m_plane;
        sceVu0FVECTOR m_point[4];
        void Init(CReflection &model, sceVu0FMATRIX &lwm);
        void SetPlane();
    };

    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;
    FENV m_fenv;
};

extern "C" void func_00243508(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

inline void CReflection::CParam::SetPlane() {
    f32 *result = m_plane;
    f32 *v0 = m_point[0];
    f32 *v1 = m_point[1];
    f32 *v2 = m_point[2];
    sceVu0FVECTOR temp;
    ee_sub_xyzw(result, v1, v0);
    ee_sub_xyzw(temp, v2, v0);
    func_00243508(result, result, temp);
    ee_normalize_vf2(result, result);
    m_plane[3] = -sceVu0InnerProduct(m_point[0], m_plane);
}

void CReflection::CParam::Init(CReflection &model, sceVu0FMATRIX &lwm) {
    sceVu0FVECTOR *dst = m_point;
    sceVu0FVECTOR *src = model.m_point;
    for (s32 i = 3; i >= 0; src++, dst++, i--) {
        ee_apply_matrix(*dst, lwm, *src);
    }
    SetPlane();
}

extern "C" void func_002AEF70(CReflection::CParam *param, CReflection &model, sceVu0FVECTOR *vtx) {
    sceVu0FVECTOR *dst = param->m_point;
    for (s32 i = 3; i >= 0; vtx++, dst++, i--) {
        ee_copy_qword(*dst, *vtx);
    }
    param->SetPlane();
}

extern "C" void func_002AF048(CReflection *model, s32 id_base, s32 id_reflect) {
    model->CBillBoard::Init(id_base);
    model->m_texid = id_reflect;
    model->m_tex0 = texinfo[CTexManager::m_instance.Index(id_reflect)].tex0;
    Get(&model->m_fenv, id_reflect);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002AF9F0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002AF9F8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
