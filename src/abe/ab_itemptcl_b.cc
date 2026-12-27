#include "common.h"
#include "abe/ab_object.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/main.h"
void func_0026CA70(sceVu0FVECTOR, sceVu0IVECTOR, sceVu0FVECTOR, f32, f32, u64, u64);
void func_0027F158(void *);
void func_0027F160(void *);
s32 *abGetColor(s32 color);
}

// CObjItemptclB::Initialize stores this 0x60-byte allocation at 0x0027DA28.
struct ItemSprite {
    CGifPacket::CData *m_regs;
    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_texel[2];
    u64 m_tex0;
    s16 m_texid;
};

class CObjItemptclB;
extern "C" void func_0027E010(CObjItemptclB *, OBJWORK *);

class CObjItemptclB {
protected:
    friend void func_0027E010(CObjItemptclB *, OBJWORK *);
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

    void InitSub(f32 dzoom);

public:
    void Init(s32 color);
    void Init(s32 color, f32 dzoom);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

class CObjItemptclC {
protected:
    static const s32 N_CIRCLE = 2;
    CObjItemptclB m_itemptclB[N_CIRCLE];

public:
    void Init(s32 color);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

ItemSprite *CObjItemptclB::modelData = NULL;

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

extern "C" void func_0027E148(CObjItemptclB *, OBJWORK *);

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
    func_0026CA70(objw->posi, (s32 *)0x70000040, (f32 *)0x70000050, work->m_zoom * 0.5f,
                  -30.0f, 0x48, 0x73001);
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

extern "C" {
void func_0027EE08(CObjItemptclC *, OBJWORK *);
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
