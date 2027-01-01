#include "ab_jigen_a.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_util.h"

#include "abe/ab_particle_model.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/main.h"
    void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
    void func_00243508(f32 *, f32 *, f32 *);

    OBJWORK *abSetTsumujiA(OBJWORK *);

    struct JigenTsumuji {
        u8 unk[0x60];
        sceVu0FMATRIX matrix;

        void RotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
            sceVu0FMATRIX rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_y(rot, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }

        void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
            sceVu0FMATRIX rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_x(rot, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }
    };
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

// The static initialiser at 0x002840B8 stores these bounds at 0x0064F7F0 and 0x0064F7E0.
static sceVu0FVECTOR vMin;
static sceVu0FVECTOR vMax;

struct CJigenModel {
    sceVu0FVECTOR m_point_top;
    sceVu0FVECTOR m_point[4][12];
    sceVu0IVECTOR m_color[2][5];
    unsigned long m_tex0;
    s16 m_texid;

    struct REGS {
        sceVu0IVECTOR xyzf2;
    };

    struct REGSb {
        struct STQ {
            f32 s, t, q, w;

            void Set(f32 x, f32 y, f32 z) {
                s = x;
                t = y;
                q = z;
            }
        } stq;
        sceVu0IVECTOR rgba;
        sceVu0IVECTOR xyzf2;
    };

    struct FacePoint {
        sceVu0FVECTOR v;
        FacePoint() {}
        void Sub(FacePoint &base) { ee_sub_assign_xyzw(v, base.v); }
    };

    bool Back(REGS *a, REGS *b, REGS *c) {
        FacePoint vf[3];
        ee_itof4_vf2(vf[0].v, a->xyzf2);
        ee_itof4_vf2(vf[1].v, b->xyzf2);
        ee_itof4_vf2(vf[2].v, c->xyzf2);
        ee_sub_xyzw(vf[1].v, vf[1].v, vf[0].v);
        f32 *origin = vf[0].v;
        vf[2].Sub(vf[0]);
        vf[1].v[2] = vf[2].v[2] = 0.0f;
        vf[1].v[3] = vf[2].v[3] = 1.0f;
        func_00243508(origin, vf[1].v, vf[2].v);
        return vf[0].v[2] < 0.0f;
    }

    void EndPrimitive(CGifPacket *pp, s32 nreg, long prim) {
        pp->m_giftag1->dword[0] &= ~0x8000UL;
        pp->m_giftag1 = pp->m_giftag0;
        s32 nloop = (pp->m_end - pp->m_giftag0 - 1) / nreg;
        pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(nloop, 1, 1, prim, SCE_GIF_PACKED, nreg);
        pp->m_giftag0->dword[1] = 4;
        pp->m_giftag0 = pp->m_end++;
    }

    f32 *Point(s32 j, s32 i) {
        sceVu0FVECTOR *row = (sceVu0FVECTOR *)((u8 *)this + j * sizeof(m_point[0]));
        return ((sceVu0FVECTOR *)(i * sizeof(sceVu0FVECTOR) + (u32)row))[1];
    }

    bool MakePacketA(CGifPacket *pp, sceVu0FMATRIX mat) {
        s32 i, j, flg;
        REGS *regs = (REGS *)pp->m_end;
        REGS *top = regs;
        REGS *prev;
        *(REGS **)0x70003E80 = top;
        f32 *mask_q = (f32 *)0x70003C80;
        s32 dprev;
        abVu0RotTransPers(regs->xyzf2, mat, m_point_top, 0);
        *mask_q++ = 16.0f / regs->xyzf2[3];
        ((CGifPacket::CData *)regs)->word[3] = 0;
        regs++;
        for (i = 0; i < 12; i++, regs++) {
            abVu0RotTransPers(regs->xyzf2, mat, Point(0, i), 0);
            *mask_q++ = 16.0f / regs->xyzf2[3];
            if (i > 0)
                ((CGifPacket::CData *)regs)->word[3] = Back(top, regs - 1, regs);
            else
                ((CGifPacket::CData *)regs)->word[3] = 0;
        }
        ee_copy_qword(regs, top + 1);
        *mask_q = mask_q[-12];
        mask_q++;
        ((CGifPacket::CData *)regs)->word[3] = Back(top, regs - 1, regs);
        regs++;
        pp->m_end = (CGifPacket::CData *)regs;
        prev = top + 1;
        EndPrimitive(pp, 1, 0x205);
        regs = (REGS *)pp->m_end;
        top = regs + 1;
        dprev = 1;
        for (j = 1; j < 4; j++) {
            if (j == 3) {
                pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
                pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
                regs = (REGS *)pp->m_end;
                top = regs + 1;
            }
            flg = 0;
            for (i = 0; i < 12; i++) {
                if (i > 0) flg = Back(regs - 2, regs - 1, prev);
                ee_copy_qword(regs, prev);
                ((CGifPacket::CData *)regs)->word[3] = flg;
                prev += dprev;
                regs++;
                abVu0RotTransPers(regs->xyzf2, mat, Point(j, i), 0);
                *mask_q++ = 16.0f / regs->xyzf2[3];
                ((CGifPacket::CData *)regs)->word[3] = flg;
                regs++;
            }
            flg = Back(regs - 2, regs - 1, prev);
            ee_copy_qword(regs, prev);
            ((CGifPacket::CData *)regs)->word[3] = flg;
            regs++;
            ee_copy_qword(regs, top);
            *mask_q = mask_q[-12];
            mask_q++;
            ((CGifPacket::CData *)regs)->word[3] = flg;
            regs++;
            prev = top;
            dprev = 2;
            pp->m_end = (CGifPacket::CData *)regs;
            EndPrimitive(pp, 1, 0x204);
            regs = (REGS *)pp->m_end;
            top = regs + 1;
        }
        return true;
    }

    bool MakePacketB(s32 id, CGifPacket *pp, f32 add_t, f32 add_s, f32 rot, f32 start) {
        s32 i, j;
        f32 ss, sss, tt;
        sceVu0IVECTOR *ci0 = m_color[id];
        FENV env;
        Get(&env, m_texid);
        REGSb *regs = (REGSb *)pp->m_end;
        REGS *regs2 = *(REGS **)0x70003E80;
        f32 *mask_q = (f32 *)0x70003C80;
        f32 *mask_q2 = mask_q + 1;
        f32 count = start;
        ss = tt = count;
        ee_copy_qword(regs->xyzf2, regs2);
        ee_copy_qword(regs->rgba, *ci0);
        f32 qTop = *mask_q;
        regs->stq.Set(qTop * ss * env.w, qTop * tt * env.h, qTop);
        regs++;
        regs2++;
        ci0++;
        mask_q++;
        ss += add_s;
        for (i = 0; i < 13; i++) {
            ee_copy_qword(regs->xyzf2, regs2);
            regs->xyzf2[3] = (regs2->xyzf2[3] ^ id) << 15;
            ee_copy_qword(regs->rgba, *ci0);
            f32 qRing = *mask_q;
            regs->stq.Set(qRing * ss * env.w, qRing * tt * env.h, qRing);
            regs++;
            regs2++;
            mask_q++;
            tt += add_t;
        }
        pp->m_end = (CGifPacket::CData *)regs;
        pp->Terminate(0x412, 3, 0x25D);
        regs = (REGSb *)pp->m_end;
        regs2++;
        for (j = 1; j < 4; j++) {
            if (j == 3) regs2 += 2;
            sss = ss + add_s;
            tt = count;
            for (i = 0; i < 13; i++) {
                ee_copy_qword(regs->xyzf2, regs2);
                regs->xyzf2[3] = (regs2->xyzf2[3] ^ id) << 15;
                ee_copy_qword(regs->rgba, *ci0);
                f32 qPrev = *mask_q2;
                regs->stq.Set(qPrev * ss * env.w, qPrev * tt * env.h, qPrev);
                regs++;
                regs2++;
                mask_q2++;
                ee_copy_qword(regs->xyzf2, regs2);
                regs->xyzf2[3] = (regs2->xyzf2[3] ^ id) << 15;
                ee_copy_qword(regs->rgba, ci0[1]);
                f32 qNext = *mask_q;
                regs->stq.Set(qNext * sss * env.w, qNext * tt * env.h, qNext);
                regs++;
                regs2++;
                mask_q++;
                tt += add_t;
            }
            pp->m_end = (CGifPacket::CData *)regs;
            pp->Terminate(0x412, 3, 0x25C);
            regs = (REGSb *)pp->m_end;
            regs2++;
            ci0++;
            ss += add_s;
            count += rot;
        }
        return true;
    }

    void Init() {
        f32 r[4] = {0.2f, 0.6f, 1.0f, 2.0f};
        f32 z[5] = {-1.8f, -0.6f, 0.0f, -0.1f, -0.75f};
        m_texid = 4;
        m_tex0 = texinfo[CTexManager::m_instance.Index(4)].tex0;
        m_color[0][0][0] = 0;
        m_color[0][0][1] = 0;
        m_color[0][0][2] = 0;
        m_color[0][0][3] = 127;
        m_color[0][1][0] = 0;
        m_color[0][1][1] = 0;
        m_color[0][1][2] = 0;
        m_color[0][1][3] = 127;
        m_color[0][2][0] = 32;
        m_color[0][2][1] = 32;
        m_color[0][2][2] = 32;
        m_color[0][2][3] = 127;
        m_color[0][3][0] = 96;
        m_color[0][3][1] = 96;
        m_color[0][3][2] = 96;
        m_color[0][3][3] = 127;
        m_color[0][4][0] = 64;
        m_color[0][4][1] = 64;
        m_color[0][4][2] = 64;
        m_color[0][4][3] = 0;
        m_color[1][0][0] = 0;
        m_color[1][0][1] = 0;
        m_color[1][0][2] = 0;
        m_color[1][0][3] = 0;
        m_color[1][1][0] = 0;
        m_color[1][1][1] = 0;
        m_color[1][1][2] = 0;
        m_color[1][1][3] = 127;
        m_color[1][2][0] = 0;
        m_color[1][2][1] = 32;
        m_color[1][2][2] = 64;
        m_color[1][2][3] = 127;
        m_color[1][3][0] = 64;
        m_color[1][3][1] = 128;
        m_color[1][3][2] = 128;
        m_color[1][3][3] = 127;
        m_color[1][4][0] = 0;
        m_color[1][4][1] = 64;
        m_color[1][4][2] = 128;
        m_color[1][4][3] = 0;

        m_point_top[0] = 0.0f;
        m_point_top[1] = 0.0f;
        m_point_top[2] = -3.0f;
        m_point_top[3] = 1.0f;
        sceVu0FVECTOR (*points)[12] = m_point;
        for (s32 j = 0; j < 4; j++) {
            f32 a = M_PIf;
            sceVu0FVECTOR *p = points[j];
            for (s32 i = 0; i < 12; i++, p++) {
                f32 x = _cos(a) * r[j];
                f32 y = _sin(a) * r[j];
                f32 depth = z[j];
                (*p)[0] = x;
                (*p)[1] = y;
                (*p)[2] = depth;
                (*p)[3] = 1.0f;
                a -= M_TWOPIf / 12;
            }
        }
    }
};

extern CJigenModel *jigenModel;

struct JigenRenderer {
    static void RotateY(f32 angle, sceVu0FMATRIX dst, sceVu0FMATRIX src) {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *rows = rot;
        f32 sn = _sin(angle);
        f32 neg = -sn;
        f32 cs = _cos(angle);
        ee_rotation_y(rows, cs, neg, sn);
        ee_mul_matrix(dst, rot, src);
    }

    struct Tex {
        unsigned long : 34;
        unsigned long TCC : 1;
        unsigned long TFX : 2;
        unsigned long : 18;
        unsigned long CSM : 1;
        unsigned long CSA : 5;
        unsigned long CLD : 3;
    };

    void BeginMask(CGifPacket *pp) {
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    }

    void ResetPacket(CGifPacket *pp, s32 flip) {
        pp->m_buf = (CGifPacket::CData *)(0x70000180 + flip * 0x1780);
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    }
    bool PointVisible(sceVu0FMATRIX mat) {
        abVu0RotTransPers((s32 *)0x70000040, (*(sceVu0FMATRIX *)0x70000080), (f32 *)0x70000000, 0);
        s32 *v = (s32 *)0x70000040;
        bool inside = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
        return inside;
    }

    s32 TestCorners(sceVu0FMATRIX projected) {
        f32 *hi = vMax, *lo = vMin;
        ee_copy_qword((void *)0x70000000, hi);
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 8;
        ((f32 *)0x70000000)[0] = lo[0];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 7;
        ((f32 *)0x70000000)[1] = lo[1];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 6;
        ((f32 *)0x70000000)[0] = hi[0];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 5;
        ((f32 *)0x70000000)[2] = lo[2];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 4;
        ((f32 *)0x70000000)[1] = hi[1];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 3;
        ((f32 *)0x70000000)[0] = lo[0];
        if (PointVisible(projected) && ((s32 *)0x70000040)[3] > 0) return 2;
        // Retail writes the last Y bound into X.
        ((f32 *)0x70000000)[0] = lo[1];
        if (PointVisible(projected)) {
            bool positive = ((s32 *)0x70000040)[3] > 0;
            if (positive) return 1;
        }
        return 0;
    }
};

extern "C" {
    void abJigenDraw(OBJWORK *objw, JIGEN_WORK *jgnw) {
        if (objw->reg5 <= 0) return;
        f32 *dir = (f32 *)0x70000000;
        ee_copy_qword((void *)0x70000000, objw->spd);
        objw->rot[1] = _atan2(dir[0], _sqrt(dir[1] * dir[1] + dir[2] * dir[2]));
        objw->rot[0] = -_atan2(dir[1], dir[2]);
        sceVu0FVECTOR off;
        off[0] = 0.0f;
        off[1] = 0.0f;
        off[2] = 1.0f;
        off[3] = 0.0f;
        ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, off);
        f32 scale;
        if (objw->reg5 < objw->reg4) {
            scale = ((f32)objw->reg5 / objw->reg4) * 25.0f;
            (*(sceVu0FMATRIX *)0x70000080)[0][0] = scale;
            (*(sceVu0FMATRIX *)0x70000080)[1][1] = scale;
            (*(sceVu0FMATRIX *)0x70000080)[2][2] = scale;
        } else {
            scale = 25.0f;
            (*(sceVu0FMATRIX *)0x70000080)[2][2] = scale;
            (*(sceVu0FMATRIX *)0x70000080)[1][1] = scale;
            (*(sceVu0FMATRIX *)0x70000080)[0][0] = scale;
        }

        JigenRenderer::RotateY(objw->rot[1], *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080);
        f32 rx = objw->rot[0];
        {
            sceVu0FMATRIX rot;
            sceVu0FVECTOR *rows = rot;
            sceVu0FVECTOR *dst = *(sceVu0FMATRIX *)0x70000080;
            sceVu0FVECTOR *src = *(sceVu0FMATRIX *)0x70000080;
            f32 sn = _sin(rx);
            f32 cs = _cos(rx);
            ee_rotation_x(rows, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, objw->posi);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
        JigenRenderer r;
        jgnw->m_clip = r.TestCorners(*(sceVu0FMATRIX *)0x70000080);
        if (!jgnw->m_clip) return;
        s32 flip = 0;
        ((CGifPacket *)0x70003ED0)->m_buf = (CGifPacket::CData *)0x70003080;
        unsigned long data = jigenModel->m_tex0;
        JigenRenderer::Tex *tex = (JigenRenderer::Tex *)&data;
        r.BeginMask((CGifPacket *)0x70003ED0);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ALPHA_2, 0x48);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ZBUF_2, 0x0A00008C);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEST_2, 0x72001);
        ((CGifPacket *)0x70003ED0)->Add(1, 0x808080);
        ((CGifPacket *)0x70003ED0)->Terminate(SCE_GIF_PACKED_AD, 1, 0);
        if (jigenModel->MakePacketA(((CGifPacket *)0x70003ED0), *(sceVu0FMATRIX *)0x70000080)) {
            ((CGifPacket *)0x70003ED0)->SendFromSPAD();
            flip ^= 1;
        }

        r.ResetPacket(((CGifPacket *)0x70003ED0), flip);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ALPHA_2, 0x44);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEST_2, 0x53001);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEXFLUSH, 0);
        tex->TCC = 0;
        tex->TFX = 0;
        tex->CSM = 0;
        tex->CSA = 1;
        tex->CLD = 1;
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEX0_2, data);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEX1_2, 0x60);
        {
            IENV env;
            s32 id = CTexManager::m_instance.Index(jigenModel->m_texid);
            TEXINFO *info = &texinfo[id];
            struct TEX0 {
                unsigned long : 26;
                unsigned long TW : 4;
                unsigned long TH : 4;
                unsigned long : 30;
            };
            TEX0 *texture = (TEX0 *)&info->tex0;
            env.tw = 1 << texture->TW;
            env.th = 1 << texture->TH;
            env.x = info->px;
            env.y = info->py;
            env.w = Pw(id);
            env.h = Ph(id);
            ((CGifPacket *)0x70003ED0)->Add(SCE_GS_CLAMP_2, SCE_GS_SET_CLAMP(3, 3, env.w - 1, env.x, env.h - 1, env.y));
        }
        ((CGifPacket *)0x70003ED0)->Terminate(SCE_GIF_PACKED_AD, 1, 0);
        if (jigenModel->MakePacketB(0, ((CGifPacket *)0x70003ED0), 2.0f / 12, 0.25f, 0.0f, jgnw->m_count)) {
            sceDmaSync(DmaChGIF, 0, 0);
            ((CGifPacket *)0x70003ED0)->SendFromSPAD();
            flip ^= 1;
        }

        r.ResetPacket(((CGifPacket *)0x70003ED0), flip);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ALPHA_2, 0x48);
        tex->TCC = 1;
        tex->TFX = 0;
        ((CGifPacket *)0x70003ED0)->Terminate(SCE_GIF_PACKED_AD, 1, 0);
        if (jigenModel->MakePacketB(0, ((CGifPacket *)0x70003ED0), 1.0f / 12, 0.45f, 0.0f, jgnw->m_count)) {
            sceDmaSync(DmaChGIF, 0, 0);
            ((CGifPacket *)0x70003ED0)->SendFromSPAD();
            flip ^= 1;
        }

        r.ResetPacket(((CGifPacket *)0x70003ED0), flip);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_ALPHA_2, 0x48);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEST_2, 0x53001);
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEXFLUSH, 0);
        tex->TCC = 1;
        tex->TFX = 0;
        ((CGifPacket *)0x70003ED0)->Add(SCE_GS_TEX0_2, data);
        ((CGifPacket *)0x70003ED0)->Terminate(SCE_GIF_PACKED_AD, 1, 0);
        if (jigenModel->MakePacketB(1, ((CGifPacket *)0x70003ED0), 2.0f / 12, 0.25f, 0.0f, jgnw->m_count)) {
            sceDmaSync(DmaChGIF, 0, 0);
            ((CGifPacket *)0x70003ED0)->SendFromSPAD();
            flip ^= 1;
        }

        r.ResetPacket(((CGifPacket *)0x70003ED0), flip);
        SetDrawEnv(((CGifPacket *)0x70003ED0));
        sceDmaSync(DmaChGIF, 0, 0);
        ((CGifPacket *)0x70003ED0)->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

extern "C" {
    static void ObjInit(OBJWORK *objw, JIGEN_WORK *w) {
        w->m_prev_scale = 0;
        w->bun0 = 1;
        w->m_count = 1.0f;
        w->m_particle = NULL;
    }

    static void ObjMain(OBJWORK *objw, JIGEN_WORK *w) {
        w->m_count -= 0.01f;
        if (w->m_count <= 0.0f)
            w->m_count += 1.0f;
        s32 scale = objw->reg5;
        s32 target = objw->reg4;
        s32 prev = w->m_prev_scale;
        if (!w->m_particle && prev <= 0 && scale > 0) {
            w->m_particle = abSetTsumujiA(objw);
        } else if (w->m_particle && prev >= target && scale < target) {
            if (w->m_particle)
                w->m_particle->bun0 = 2;
            w->m_particle = NULL;
        }
        w->m_prev_scale = scale;
        if (w->m_particle) {
            JigenTsumuji *work = (JigenTsumuji *)w->m_particle->work;
            ((f32 *)0x70000000)[0] = 0.0f;
            ((f32 *)0x70000000)[1] = 0.0f;
            ((f32 *)0x70000000)[2] = -0.3f;
            ((f32 *)0x70000000)[3] = 1.0f;
            sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x700000C0;
            ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
            ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000);
            mat[0][0] = 75.0f;
            (*(sceVu0FMATRIX *)0x700000C0)[1][1] = 75.0f;
            (*(sceVu0FMATRIX *)0x700000C0)[2][2] = 50.0f;
            work->RotateY(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->rot[1]);
            work->RotateX(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->rot[0]);
            ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, objw->posi);
            ee_copy_matrix(work->matrix, (void *)0x700000C0);
        }
    }

    static void ObjDelete(OBJWORK *objw, JIGEN_WORK *w) {}

    extern void (*__abJigenAnimeTbl[])(OBJWORK *, JIGEN_WORK *);

    void abJigenAnime(OBJWORK *objw, JIGEN_WORK *jgnw) {
        __abJigenAnimeTbl[jgnw->bun0](objw, jgnw);
    }

    void func_00283D90(JIGEN_WORK *jgnw) {
        if (jgnw->m_particle) {
            jgnw->m_particle->bun0 = 2;
        }
    }
}

struct CHoshiModel {
    u128 m_header;
    sceVu0FVECTOR m_point[8];
    void Init() {
        m_point[0][0] = 0.0f;
        m_point[0][1] = 0.0f;
        m_point[0][2] = 0.0f;
        m_point[0][3] = 1.0f;
        f32 a = -M_PIf;
        sceVu0FVECTOR *start = m_point + 1;
        sceVu0FVECTOR *p = start;
        s32 i;
        for (i = 0; i < 6; i++, p++) {
            f32 x = _cos(a);
            f32 y = _sin(a);
            (*p)[0] = x;
            (*p)[1] = y;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 6;
        }
        ee_copy_qword(m_point[i + 1], *start);
    }
};

CJigenModel *jigenModel = NULL;
CJigenModel *jigenModelData = NULL;
static CHoshiModel *hoshiModel;
static CHoshiModel *hoshiModelData;

extern "C" void abInitJigen(s8 *buffer) {
    jigenModel = jigenModelData = (CJigenModel *)getBuff(1, sizeof(CJigenModel), NULL, NULL);
    jigenModel->Init();
    hoshiModel = hoshiModelData = (CHoshiModel *)getBuff(1, sizeof(CHoshiModel), NULL, NULL);
    hoshiModel->Init();
}

// The SN constructor table calls this entry before the first draw.
extern "C" void _GLOBAL_$I$abJigenDraw() {
    vMax[0] = -1.0f;
    vMax[1] = -1.0f;
    vMax[2] = -2.0f;
    vMax[3] = 1.0f;
    vMin[0] = 1.0f;
    vMin[1] = 1.0f;
    vMin[2] = 0.0f;
    vMin[3] = 1.0f;
}

extern "C" void func_00284108(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002841A8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

// The tail jump at 0x002841B0 targets 0x00304B78. The demo gives three vector arguments.
extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);
extern "C" void func_002841B0(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
