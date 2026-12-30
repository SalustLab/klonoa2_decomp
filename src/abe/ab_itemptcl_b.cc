#include "common.h"
#include "abe/ab_object.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/main.h"
#include "nakano/k_math.h"
extern sceVu0FMATRIX camrev;
void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
void func_0026CA70(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32, unsigned long, unsigned long);
void func_0027F158(void *);
void func_0027F160(void *);
s32 *abGetColor(s32 color);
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

// CObjItemptclB::Initialize stores this 0x60-byte allocation at 0x0027DA28.
struct ItemSprite {
    CGifPacket::CData *m_regs;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }

    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_texel[2];
    u64 m_tex0;
    s16 m_texid;

    void Init(s32 id) {
        CTexManager *manager = &CTexManager::m_instance;
        m_texid = id;
        m_tex0 = texinfo[manager->Index(id)].tex0;
        FENV env;
        Get(&env, id);
        f32 w = env.w;
        f32 h = env.h;
        {
            f32 x = env.x + 0.0f;
            f32 y = env.y + 0.0f;
            m_texel[0][0] = x;
            m_texel[0][1] = y;
            m_texel[0][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + h;
            m_texel[1][0] = x;
            m_texel[1][1] = y;
            m_texel[1][2] = 1.0f;
        }
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = 0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
    }
};

class CObjItemptclB;
class CObjItemptclC;
extern "C" void func_0027EE08(CObjItemptclC *, OBJWORK *);
extern "C" void func_0027E148(CObjItemptclB *, OBJWORK *);
extern "C" void func_0027E010(CObjItemptclB *, OBJWORK *);

class CObjItemptclB {
protected:
    friend void func_0027E010(CObjItemptclB *, OBJWORK *);
    friend void func_0027E148(CObjItemptclB *, OBJWORK *);
    friend void func_0027EE08(CObjItemptclC *, OBJWORK *);
    static ItemSprite *modelData;
    static const s32 D_ALPHA = 6;
    static const s32 LOOP = 16;
    static const f32 ROT = 0.1f;
    static const f32 SCALE = 3.0f;

    CIVector m_color __attribute__((aligned(16)));
    CIVector m_color2[LOOP];
    f32 m_rot;
    f32 m_drot;
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_roty;
    f32 m_rotz;
    f32 m_scale[LOOP];

    void SetScale(sceVu0FMATRIX matrix, s32 i) {
        matrix[0][0] = matrix[1][1] = matrix[2][2] = m_scale[i];
    }

    void InitSub(f32 dzoom);

public:
    static void Initialize();
    void Init(s32 color);
    void Init(s32 color, f32 dzoom);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

class CObjItemptclC {
protected:
    friend void func_0027EE08(CObjItemptclC *, OBJWORK *);
    static const s32 N_CIRCLE = 2;
    CObjItemptclB m_itemptclB[N_CIRCLE];

public:
    void Init(s32 color);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

ItemSprite *CObjItemptclB::modelData = NULL;

void CObjItemptclB::Initialize() {
    modelData = (ItemSprite *)getBuff(1, sizeof(ItemSprite), NULL, NULL);
    modelData->Init(17);
}

void CObjItemptclB::InitSub(f32 dzoom) {
    m_rot = -M_PIf;
    m_drot = ROT;
    m_zoom = 0.0f;
    m_dzoom = dzoom;
    m_roty = -M_PIf + abFRand() * M_TWOPIf;
    m_rotz = -M_PIf + abFRand() * M_TWOPIf;
    for (s32 i = 0; i < LOOP; i++) {
        m_scale[i] = (abFRand() * 10.0f + 1.0f) * SCALE;
    }
}

void CObjItemptclB::Init(s32 color) {
    InitSub(1.5f);
    ee_copy_qword(&m_color, abGetColor(color));
    m_color.a = 255;
    CIVector *work = m_color2;
    for (s32 i = 0; i < LOOP; i++) {
        ee_copy_qword(work++, &m_color);
    }
}

void CObjItemptclB::Init(s32 color, f32 dzoom) {
    InitSub(dzoom);
    ee_copy_qword(&m_color, abGetColor(color));
    m_color.a = 255;
    sceVu0IVECTOR col[5];
    col[0][0] = 255;
    col[0][1] = 0;
    col[0][2] = 0;
    col[0][3] = 128;
    col[1][0] = 255;
    col[1][1] = 255;
    col[1][2] = 0;
    col[1][3] = 128;
    col[2][0] = 0;
    col[2][1] = 255;
    col[2][2] = 0;
    col[2][3] = 128;
    col[3][0] = 0;
    col[3][1] = 0;
    col[3][2] = 255;
    col[3][3] = 128;
    col[4][0] = 255;
    col[4][1] = 0;
    col[4][2] = 0;
    col[4][3] = 128;
    CIVector *work = m_color2;
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; work++, j++) {
            work->r = col[i][0] + (col[i + 1][0] - col[i][0]) * j / 4;
            work->g = col[i][1] + (col[i + 1][1] - col[i][1]) * j / 4;
            work->b = col[i][2] + (col[i + 1][2] - col[i][2]) * j / 4;
        }
    }
}

void CObjItemptclB::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjItemptclB::OnMain(OBJWORK *objw) {
    m_color.a -= D_ALPHA;
    if (m_color.a < D_ALPHA && objw != NULL) {
        objw->bun0 = 2;
    }
    m_rot += ROT;
    m_zoom += m_dzoom;
    m_dzoom *= 0.98f;
    m_drot *= 0.99f;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    } else if (m_rot < -M_PIf) {
        m_rot += M_TWOPIf;
    }
}

extern "C" void func_0027DFE8(CObjItemptclB *work, OBJWORK *objw) {
    func_0027F160(work);
    abEraseObjwork(objw);
}

extern "C" void func_0027E010(CObjItemptclB *work, OBJWORK *objw) {
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = 0xF00009E0;
    dma[0x10 / 4] = (u32)CObjItemptclB::modelData;
    dma[0x20 / 4] = sizeof(ItemSprite) / 16;
    dma[0] = 0x100;
    sceDmaSync(DmaChtoSPR, 0, 0);
    dma[0x80 / 4] = 0xF0000A40;
    dma[0x10 / 4] = (u32)work;
    dma[0x20 / 4] = sizeof(CObjItemptclB) / 16;
    dma[0] = 0x100;
    func_0027E148((CObjItemptclB *)0x70000A40, objw);

    s32 alpha = work->m_color.a;
    ((s32 *)0x70000040)[0] = 255;
    ((s32 *)0x70000040)[1] = 255;
    ((s32 *)0x70000040)[2] = 255;
    ((s32 *)0x70000040)[3] = alpha;
    s32 r = work->m_color.r;
    s32 g = work->m_color.g;
    s32 b = work->m_color.b;
    ((s32 *)0x70000050)[0] = r;
    ((s32 *)0x70000050)[1] = g;
    ((s32 *)0x70000050)[2] = b;
    ((s32 *)0x70000050)[3] = 0;
    func_0026CA70(objw->posi, work->m_zoom * 0.5f, (s32 *)0x70000040, (s32 *)0x70000050,
                  -30.0f, 0x48, 0x73001);
}

extern "C" void func_0027E148(CObjItemptclB *work, OBJWORK *objw) {
    CGifPacket packet;
    packet.Init((void *)0x70000200);
    CGifPacket *pp = &packet;
    pp->Add(SCE_GS_ALPHA_2, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    pp->Add(SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF(140, 10, 1));
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    pp->Add(SCE_GS_TEXFLUSH, 0);
    ItemSprite *data = CObjItemptclB::modelData;
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(data->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(data->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    ee_copy_matrix((void *)0x70000180, GameGbl.wsm);
    ee_copy_matrix((void *)0x700001C0, camrev);
    sceDmaSync(DmaChtoSPR, 0, 0);
    ((ItemSprite *)0x700009E0)->m_regs = pp->m_end;
    CGifPacket::CData *last = pp->m_end;
    f32 angle = work->m_rot;
    s32 count = 0;
    for (s32 i = 0; i < CObjItemptclB::LOOP; i++) {
        ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
        {
            sceVu0FMATRIX rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_z(rot, cs, -sn, sn);
            ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, rot, *(sceVu0FMATRIX *)0x70000080);
        }
        {
            sceVu0FMATRIX rot;
            f32 a = work->m_roty;
            f32 sn = _sin(a);
            f32 cs = _cos(a);
            ee_rotation_y(rot, cs, -sn, sn);
            ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, rot, *(sceVu0FMATRIX *)0x70000080);
        }
        {
            sceVu0FMATRIX rot;
            f32 a = work->m_rotz;
            f32 sn = _sin(a);
            f32 cs = _cos(a);
            ee_rotation_z(rot, cs, -sn, sn);
            ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, rot, *(sceVu0FMATRIX *)0x70000080);
        }
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, objw->posi);
        f32 w = 1.0f;
        ((f32 *)0x70000000)[0] = work->m_zoom;
        ((f32 *)0x70000000)[1] = 0.0f;
        ((f32 *)0x70000000)[2] = 0.0f;
        ((f32 *)0x70000000)[3] = w;
        ee_apply_matrix((f32 *)0x70000020, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
        ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
        work->SetScale(*(sceVu0FMATRIX *)0x700000C0, i);
        sceVu0FVECTOR *scale = (sceVu0FVECTOR *)0x700000C0;
        ee_mul_matrix(scale, *(sceVu0FMATRIX *)0x700001C0, scale);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000100, scale, (f32 *)0x70000020);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000100, *(sceVu0FMATRIX *)0x70000180, *(sceVu0FMATRIX *)0x70000100);

        ((s32 *)0x70000040)[3] = work->m_color.a;
        s32 *color = (s32 *)0x70000040;
        // Retail adds the indexed byte offset before skipping the first qword
        // for both m_color2 (0x0027EA54) and m_point (0x0027EAEC).
        s32 *src = (s32 *)(i * sizeof(CIVector) + (u32)work + sizeof(work->m_color));
        for (s32 j = 0; j < 3; j++, color++) {
            *color = *src + (work->m_color.a >> 1);
            if (*color > 255) {
                *color = 255;
            }
            src++;
        }

        ItemSprite *model = (ItemSprite *)0x700009E0;
        s32 *rgba = (s32 *)0x70000040;
        s32 valid = 0, visible = 0;
        for (s32 vertex = 0; vertex < 2; vertex++) {
            CGifPacket::CData *r = model->m_regs;
            ee_copy_qword(&r[0], model->m_texel[vertex]);
            ee_copy_qword(&r[1], rgba);
            abVu0RotTransPers((s32 *)r[2].word, *(sceVu0FMATRIX *)0x70000100,
                              (f32 *)(vertex * sizeof(sceVu0FVECTOR) + (u32)model + sizeof(u128)), 0);
            model->m_regs[2].word[3] = 0;
            s32 *v = (s32 *)model->m_regs[2].word;
            valid |= model->Valid(v) << 1;
            visible |= model->Visible(v) << 1;
            model->m_regs[2].word[3] = (valid != 3 || !visible) << 15;
            valid >>= 1;
            visible >>= 1;
            last = model->m_regs += 3;
        }
        count++;
        angle += M_PI_8f;
        if (angle > M_PIf) {
            angle -= M_TWOPIf;
        }
    }
    if (count) {
        pp->m_end = last;
        pp->Terminate(0x412, 3, 0x256);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

void CObjItemptclC::Init(s32 color) {
    CObjItemptclB *p = m_itemptclB;
    f32 dzoom = 3.0f;
    do {
        p->Init(color, dzoom);
        dzoom += 1.5f;
    } while ((s32)++p < (s32)&m_itemptclB[N_CIRCLE]);
}

void CObjItemptclC::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjItemptclC::OnMain(OBJWORK *objw) {
    // Retail allocates 0x2E0 bytes at 0x0027F0A4, two 0x170-byte rings.
    CObjItemptclB *p = m_itemptclB;
    do {
        p->OnMain(objw);
    } while ((s32)++p < (s32)&m_itemptclB[N_CIRCLE]);
}

extern "C" void func_0027EDE0(CObjItemptclC *work, OBJWORK *objw) {
    func_0027F158(work);
    abEraseObjwork(objw);
}

extern "C" void func_0027EE08(CObjItemptclC *work, OBJWORK *objw) {
    volatile u32 *modelDma = D9_CHCR;
    modelDma[0x80 / 4] = 0xF00009E0;
    modelDma[0x10 / 4] = (u32)CObjItemptclB::modelData;
    modelDma[0x20 / 4] = sizeof(ItemSprite) / 16;
    modelDma[0] = 0x100;
    sceDmaSync(DmaChtoSPR, 0, 0);

    for (s32 i = 0; i < CObjItemptclC::N_CIRCLE; i++) {
        u32 qwc = sizeof(CObjItemptclB) / 16;
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0000A40;
        dma[0x10 / 4] = (u32)&work->m_itemptclB[i];
        dma[0x20 / 4] = qwc;
        dma[0] = 0x100;
        func_0027E148((CObjItemptclB *)0x70000A40, objw);
    }

    CObjItemptclB *ring = work->m_itemptclB;
    s32 alpha = ring->m_color.a;
    if (alpha > 255) {
        alpha = 255;
    }
    ((s32 *)0x70000040)[0] = 255;
    ((s32 *)0x70000040)[1] = 255;
    ((s32 *)0x70000040)[2] = 255;
    ((s32 *)0x70000040)[3] = alpha;
    s32 r = ring->m_color.r;
    s32 g = ring->m_color.g;
    s32 b = ring->m_color.b;
    ((s32 *)0x70000050)[0] = r;
    ((s32 *)0x70000050)[1] = g;
    ((s32 *)0x70000050)[2] = b;
    ((s32 *)0x70000050)[3] = 0;
    func_0026CA70(objw->posi, ring->m_zoom * 0.8f, (s32 *)0x70000040, (s32 *)0x70000050,
                  -30.0f, 0x48, 0x73001);
}

extern "C" {
void func_0027F138(OBJWORK *);
void func_0027F148(OBJWORK *);
}

template <class T, int id>
struct ItemCreator {
    static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = id;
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

extern "C" void abSetItemptclB(f32 *pos, s32 color) {
    OBJWORK *objw;
    CObjItemptclB *work;
    if (ItemCreator<CObjItemptclB, 34>::Create(objw, work, pos)) {
        objw->dreff = func_0027F148;
        objw->drmiref = func_0027F148;
        work->Init(color);
    }
}

extern "C" void abSetItemptclC(f32 *pos, s32 color) {
    OBJWORK *objw;
    CObjItemptclC *work;
    if (ItemCreator<CObjItemptclC, 35>::Create(objw, work, pos)) {
        objw->dreff = func_0027F138;
        objw->drmiref = func_0027F138;
        work->Init(color);
    }
}

extern "C" void func_0027F130(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_0027F138(OBJWORK *objw) {
    func_0027EE08((CObjItemptclC *)objw->work, objw);
}

extern "C" void func_0027F148(OBJWORK *objw) {
    func_0027E010((CObjItemptclB *)objw->work, objw);
}

extern "C" void func_0027F158(void *p) {
    freemem(p);
}

extern "C" void func_0027F160(void *p) {
    freemem(p);
}

extern "C" void func_0027F168(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0027F208(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0027F228(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
