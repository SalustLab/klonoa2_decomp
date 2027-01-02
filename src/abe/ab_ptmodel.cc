#include "abe/ab_ptmodel.h"
#include "abe/ab_packet.h"
#include <ee_vu0.h>
#include <ee_qword.h>

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

struct PtRegs {
    union {
        sceVu0FVECTOR stq;
        struct { f32 s, t, q, w; } uv;
    };
    sceVu0IVECTOR rgba;
    union {
        sceVu0IVECTOR xyz;
        struct { s32 x, y, z, w; } xyzw;
    };

    PtRegs operator=(const PtRegs &src) {
        ee_copy_qword(stq, src.stq);
        ee_copy_qword(rgba, src.rgba);
        ee_copy_qword(xyz, src.xyz);
        return *this;
    }
};

static inline void SetPacked(s32 x, s32 y, s32 z) {
    s32 *words = (s32 *)0x70000040;
    words[0] = x;
    words[1] = y;
    words[2] = z;
}

static inline void SetPacked(s32 s, s32 t) {
    s32 *words = (s32 *)0x70000040;
    words[0] = s;
    words[1] = t;
}

// VU and DMA operate on whole quadwords in the scratchpad.
template <typename T>
static inline T *Qword(T *p) {
    return (T *)(((u32)p >> 4) << 4);
}

// The two scratchpad slots at 0x70000180 are 64 bytes apart.
struct CPacketStrip::CUnpacked {
    sceVu0FVECTOR pos, norm;
    union {
        sceVu0FVECTOR stq;
        struct { f32 s, t, q, w; } tex;
    };
    sceVu0IVECTOR rgba;

    void Unpack(CPacked *p) {
        SetPacked(p->m_x, p->m_y, p->m_z);
        ee_spad_itof4(pos, (s32 *)0x70000040);
        ee_scale_xyzw(pos, pos, 16.0f);
        pos[3] = 1.0f;
        SetPacked(p->m_nx, p->m_ny, p->m_nz);
        ee_spad_itof12(Qword(norm), (s32 *)0x70000040);
        norm[3] = 1.0f;
        SetPacked(p->m_s, p->m_t);
        ee_spad_itof12(Qword(stq), (s32 *)0x70000040);
        tex.q = 1.0f;
        s32 r = p->m_r;
        s32 g = p->m_g;
        s32 b = p->m_b;
        s32 a = p->m_a;
        SETVEC(rgba, r, g, b, a);
    }

    // Keep three XY tests in bits 0..2 and three depth tests in bits 8..10.
    // Suppress the triangle unless every depth and at least one XY test pass.
    static void Clip(PtRegs *&regs, s32 &flg) {
        flg = (flg << 1) & 0x707;
        s32 *xyz = regs->xyz;
        s32 valid = (((regs->xyzw.x | xyz[1] | (xyz[2] >> 4)) >> 16) == 0);
        flg |= valid << 8;
        flg |= (regs->xyzw.x > 0x6800 && regs->xyzw.x < 0x9800 &&
                xyz[1] > 0x7500 && xyz[1] < 0x8B00);
        regs->xyzw.w = ((flg >> 8) != 7 || !(flg & 7)) << 15;
        ++regs;
    }

    void Pack(PtRegs *&regs, sceVu0FMATRIX lsm, s32 &flg) {
        ee_emit_rgba(regs->rgba, Qword(rgba));
        abVu0RotTransPers(regs->xyz, lsm, pos, 0);
        regs->uv.q = 16.0f / regs->xyzw.w;
        regs->uv.s = tex.s * regs->uv.q;
        regs->uv.t = tex.t * regs->uv.q;
        Clip(regs, flg);
    }

    void PackOffset(PtRegs *&regs, sceVu0FMATRIX lsm, f32 *offset, s32 &flg) {
        ee_emit_rgba(regs->rgba, Qword(rgba));
        abVu0RotTransPers(regs->xyz, lsm, pos, 0);
        ee_add_xyzw((f32 *)0x70000000, stq, offset);
        regs->uv.q = 16.0f / regs->xyzw.w;
        regs->uv.s = ((f32 *)0x70000000)[0] * regs->uv.q;
        regs->uv.t = ((f32 *)0x70000000)[1] * regs->uv.q;
        Clip(regs, flg);
    }

    void PackRegion(PtRegs *&regs, sceVu0FMATRIX lsm, s32 &flg) {
        ee_emit_rgba(regs->rgba, Qword(rgba));
        abVu0RotTransPers(regs->xyz, lsm, pos, 0);
        ee_sub_xyzw(stq, stq, (f32 *)0x70000160);
        stq[0] /= ((f32 *)0x70000170)[0];
        stq[1] /= ((f32 *)0x70000170)[1];
        ee_mul_xyzw(stq, stq, (f32 *)0x70000150);
        ee_add_xyzw(stq, (f32 *)0x70000140, stq);
        regs->uv.q = 16.0f / regs->xyzw.w;
        regs->uv.s = tex.s * regs->uv.q;
        regs->uv.t = tex.t * regs->uv.q;
        Clip(regs, flg);
    }

    // The normal occupies scratchpad vector 0 until the optional UV addition replaces it.
    void PackLit(PtRegs *regs, sceVu0FMATRIX lsm, sceVu0FMATRIX lvm, f32 *offset, s32 alpha) {
        ee_copy_qword(regs->rgba, Qword(rgba));
        ee_apply_matrix((f32 *)0x70000000, lvm, norm);
        f32 z = ((f32 *)0x70000000)[2];
        if (z < -0.4f) {
            regs->rgba[3] = (s32)((f32)regs->rgba[3] * (-0.4f - z)) * alpha >> 7;
        } else {
            regs->rgba[3] = 0;
        }
        s32 *xyz = regs->xyz;
        abVu0RotTransPers(xyz, lsm, pos, 0);
        if (offset) {
            ee_add_xyzw((f32 *)0x70000000, stq, offset);
        }
        regs->uv.q = 16.0f / regs->xyzw.w;
        regs->uv.s = ((f32 *)0x70000000)[0] * regs->uv.q;
        regs->uv.t = ((f32 *)0x70000000)[1] * regs->uv.q;
        s32 valid = (((regs->xyzw.x | xyz[1] | (xyz[2] >> 4)) >> 16) == 0);
        regs->xyzw.w = valid << 8;
        regs->xyzw.w |= (regs->xyzw.x > 0x6800 && regs->xyzw.x < 0x9800 &&
                         xyz[1] > 0x7500 && xyz[1] < 0x8B00);
    }

    static void Project(PtRegs *&r, sceVu0FMATRIX lsm, sceVu0FVECTOR point) {
        s32 *xyz = r->xyz;
        abVu0RotTransPers(xyz, lsm, point, 0);
        s32 mask = (r->xyz[0] | xyz[1] | (xyz[2] >> 4)) >> 16;
        s32 clipped = (mask != 0);
        r->xyz[3] = clipped << 15;
        ++r;
    }

    void DrawNormal(PtRegs *&r, sceVu0FMATRIX lsm) {
        SETVEC(r->rgba, 0, 255, 0, 128);
        Project(r, lsm, pos);

        SETVEC(r->rgba, 0, 255, 0, 128);
        f32 *tip = (f32 *)0x70000000;
        ee_scale_xyzw(tip, norm, 10.0f);
        ee_add_xyzw(tip, tip, pos);
        tip[3] = 1.0f;
        Project(r, lsm, tip);
    }
};

s32 CPacketStrip::DrawNormal(CGifPacket *pp, sceVu0FMATRIX lsm) {
    s32 flip = 0;
    CPacked *p = &m_top;
    PtRegs *regs = (PtRegs *)pp->m_end;

    for (s32 i = 0; i < m_vertex_num; i++, p++, flip ^= 1) {
        CUnpacked *v = &((CUnpacked *)0x70000180)[flip];
        v->Unpack(p);
        v->DrawNormal(regs, lsm);
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x209);
    return 0;
}

// The demo declares these five model wrappers as int. Retail callers at
// 0x26C148, 0x26C508 and 0x2D3EB8 ignore v0. It retains a loop temporary
// or the packet cursor, so leave the return unspecified as in the demo.
s32 CBasicModel::DrawNormal(CGifPacket *pp, sceVu0FMATRIX lsm) {
    CPacketStrip *strip = Strip(0);
    for (s32 i = 0; i < StripNum(); i++) {
        strip->DrawNormal(pp, lsm);
        strip = strip->Next();
    }
}

extern "C" s32 func_002AB420(CPacketStrip *const strip, CGifPacket *pp, sceVu0FMATRIX lsm, bool tex_flg) {
    s32 flip = 0;
    s32 flg = 0;
    CPacketStrip::CPacked *p = strip->Vertex();
    PtRegs *regs = (PtRegs *)pp->m_end;
    for (s32 i = 0; i < strip->Count(); i++, p++, flip ^= 1) {
        CPacketStrip::CUnpacked *v = &((CPacketStrip::CUnpacked *)0x70000180)[flip];
        v->Unpack(p);
        v->Pack(regs, lsm, flg);
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x24C | ((long)tex_flg << 4));
    return 0;
}

extern "C" s32 func_002AB7B0(CBasicModel *model, CGifPacket *pp, sceVu0FMATRIX mat) {
    CPacketStrip *strip = model->Strip(0);
    for (s32 i = 0; i < model->StripNum(); i++) {
        func_002AB420(strip, pp, mat, model->TextureFlag());
        strip = strip->Next();
    }
}

extern "C" s32 func_002AB850(CPacketStrip *const strip, CGifPacket *pp, sceVu0FMATRIX lsm, f32 *offset) {
    s32 flip = 0;
    s32 flg = 0;
    CPacketStrip::CPacked *p = strip->Vertex();
    PtRegs *regs = (PtRegs *)pp->m_end;
    for (s32 i = 0; i < strip->Count(); i++, p++, flip ^= 1) {
        CPacketStrip::CUnpacked *v = &((CPacketStrip::CUnpacked *)0x70000180)[flip];
        v->Unpack(p);
        v->PackOffset(regs, lsm, offset, flg);
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x25C);
    return 0;
}

extern "C" s32 func_002ABBD8(CBasicModel *model, CGifPacket *pp, sceVu0FMATRIX mat, f32 *offset) {
    CPacketStrip *strip = model->Strip(0);
    for (s32 i = 0; i < model->StripNum(); i++) {
        func_002AB850(strip, pp, mat, offset);
        strip = strip->Next();
    }
}

extern "C" s32 func_002ABC80(CPacketStrip *const strip, PtRegs *&regs, CGifPacket *pp, sceVu0FMATRIX lsm,
                             sceVu0FMATRIX lvm, f32 *offset, s32 alpha, bool tex_flg) {
    s32 flip = 0;
    s32 flg = 0;
    CPacketStrip::CPacked *p = strip->Vertex();
    for (s32 i = 0; i < strip->Count(); i++, p++, flip ^= 1) {
        // A cache entry is a backward distance in vertices. Recompute ADC for this strip.
        if (p->m_cache) {
            PtRegs *out = regs;
            *out = *(out - p->m_cache);
            out->xyzw.w &= 0x7FFF;
        } else {
            CPacketStrip::CUnpacked *v = &((CPacketStrip::CUnpacked *)0x70000180)[flip];
            v->Unpack(p);
            v->PackLit(regs, lsm, lvm, offset, alpha);
        }
        flg <<= 1;
        flg &= 0x707;
        flg |= regs->xyzw.w & 0x101;
        regs->xyzw.w |= ((flg >> 8) != 7 || !(flg & 7)) << 15;
        ++regs;
    }
    return 0;
}

extern "C" s32 func_002AC068(CBasicModel *model, CGifPacket *pp, sceVu0FMATRIX lsm,
                             sceVu0FMATRIX lvm, f32 *offset, s32 alpha) {
    CPacketStrip *strip = model->Strip(0);
    PtRegs *regs = (PtRegs *)pp->m_end;
    for (s32 i = 0; i < model->StripNum(); i++) {
        func_002ABC80(strip, regs, pp, lsm, lvm, offset, alpha, model->TextureFlag());
        strip = strip->Next();
    }
    pp->Terminate(regs, 0x412, 3, 0x24C | ((long)model->TextureFlag() << 4));
}

s32 CPacketStrip::MakePacket(CGifPacket *pp, sceVu0FMATRIX lsm, f32 *vf0, f32 *vf1) {
    s32 flip = 0;
    s32 flg = 0;
    CPacketStrip::CPacked *p = &m_top;
    PtRegs *regs = (PtRegs *)pp->m_end;
    for (s32 i = 0; i < m_vertex_num; i++, p++, flip ^= 1) {
        CPacketStrip::CUnpacked *v = &((CPacketStrip::CUnpacked *)0x70000180)[flip];
        v->Unpack(p);
        v->PackRegion(regs, lsm, flg);
    }
    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x412, 3, 0x25C);
    return 0;
}

static inline void SetXY(f32 *dst, f32 x, f32 y) {
    dst[0] = x;
    dst[1] = y;
}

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

extern "C" s32 CBasicModel_MakePacket(CBasicModel *model, CGifPacket *pp, sceVu0FMATRIX mat,
                                        f32 *vf0, f32 *vf1) {
    f32 *const origin = (f32 *)0x70000140;
    f32 *const extent = (f32 *)0x70000150;
    f32 *const region = (f32 *)0x70000160;
    f32 *const size = (f32 *)0x70000170;
    FENV env;

    Get(&env, model->TexId());
    SetXY(region, env.x, env.y);
    SetXY(size, env.w, env.h);
    ee_mul_xyzw(origin, size, vf0);
    ee_add_xyzw(origin, region, origin);
    ee_mul_xyzw(extent, size, vf1);
    ee_add_xyzw(extent, region, extent);
    ee_sub_xyzw(extent, extent, origin);

    CPacketStrip *strip = model->Strip(0);
    for (s32 i = 0; i < model->StripNum(); i++) {
        strip->MakePacket(pp, mat, vf0, vf1);
        strip = strip->Next();
    }
}

static inline unsigned long RegionRepeat(s32 index) {
    IENV env;
    Get(&env, index);
    return SCE_GS_SET_CLAMP(3, 3, env.w - 1, env.x, env.h - 1, env.y);
}

void CBasicModel::Init(s32 texid, unsigned long gs_alpha, unsigned long gs_test) {
    struct TEX0 {
        unsigned long : 34;
        unsigned long TCC : 1;
        unsigned long TFX : 2;
        unsigned long : 18;
        unsigned long CSM : 1;
        unsigned long CSA : 5;
        unsigned long CLD : 3;
    };
    TEX0 *tex;

    m_texid = texid;
    tex = (TEX0 *)&m_gs_tex0;
    *tex = *(TEX0 *)&texinfo[CTexManager::m_instance.Index(texid)].tex0;
    m_gs_test = gs_test;
    m_gs_alpha = gs_alpha;
    tex->TCC = 1;
    tex->TFX = 0;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
}

void CBasicModel::MakeDrawEnv(CGifPacket *pp) {
    pp->Add(SCE_GS_ALPHA_2, m_gs_alpha);
    pp->Add(SCE_GS_TEST_2, m_gs_test);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_gs_tex0);
    pp->Add(SCE_GS_CLAMP_2, RegionRepeat(m_texid));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002ACBE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
