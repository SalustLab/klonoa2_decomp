#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/main.h"
#include "nakano/objfunc.h"
}

extern "C" void func_00273A70(f32 *pos);
extern "C" void func_00276020(OBJWORK *objw);
extern "C" void func_00276030(void *data);

class CObjHanabitamaA {
    u8 unk[0x10];
    sceVu0FVECTOR m_trail[16];
    s16 m_head;
    u16 m_count;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
    sceVu0IVECTOR m_color;
    f32 m_gravity;

public:
    void Init(f32 *pos, f32 *speed, s32 *color);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);

    static bool Create(OBJWORK *&objw, CObjHanabitamaA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHanabitamaA *)getmem(sizeof(CObjHanabitamaA));
        objw->stat0 = 6;
        objw->stat1 = 23;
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

void CObjHanabitamaA::Init(f32 *pos, f32 *speed, s32 *color) {
    ee_copy_qword(m_pos, pos);
    ee_copy_qword(m_speed, speed);
    m_gravity = 0.5f;
    ee_copy_qword(m_color, color);
    m_head = 0;
    m_count = 16;
    sceVu0FVECTOR *trail = m_trail;
    for (s32 i = 16; i; i--) {
        ee_copy_qword(*trail, m_pos);
        trail++;
    }
    CSound::On(0x0012C06402A09B02L, pos, 0);
}

void CObjHanabitamaA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjHanabitamaA::OnMain(OBJWORK *objw) {
    ee_add_xyzw(m_pos, m_pos, m_speed);
    m_speed[1] += m_gravity;
    f32 scale = m_speed[1] * 0.5f;
    f32 x = abFRand() * scale;
    f32 y = abFRand() * scale;
    f32 z = abFRand() * scale;
    ((f32 *)SPR_MEM)[0] = x;
    ((f32 *)SPR_MEM)[1] = y;
    ((f32 *)SPR_MEM)[2] = z;
    ((f32 *)SPR_MEM)[3] = 0.0f;
    ee_add_xyzw((f32 *)SPR_MEM, m_pos, (f32 *)SPR_MEM);
    s32 mask = m_count - 1;
    m_head = (m_head + mask) & mask;
    ee_copy_qword(m_trail[m_head], (f32 *)SPR_MEM);
    if (m_speed[1] > 0.0f && objw) {
        objw->bun0 = 2;
    }
    if (--m_color[3] < 2) {
        objw->dreff = NULL;
    }
}

void CObjHanabitamaA::OnDelete(OBJWORK *objw) {
    func_00273A70(m_pos);
    func_00276030(this);
    abEraseObjwork(objw);
}

extern "C" void func_00275ED0(f32 *pos) {
    OBJWORK *objw;
    CObjHanabitamaA *work;
    if (!CObjHanabitamaA::Create(objw, work, pos)) {
        return;
    }
    objw->drmiref = objw->dreff = func_00276020;
    sceVu0IVECTOR color;
    sceVu0FVECTOR speed;
    // 0x00275F5C..0x00275FBC still advances the seed twice before using a fixed colour.
    abRand();
    s32 channel = (u16)(abRand() % 3U);
    (void)channel;
    color[0] = 255;
    color[1] = 128;
    color[2] = 64;
    color[3] = 100;
    speed[0] = 0.0f;
    speed[1] = -50.0f;
    speed[2] = 0.0f;
    speed[3] = 0.0f;
    work->Init(pos, speed, color);
}

extern "C" void func_00276000(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_00276008(sceVu0IVECTOR *&a, sceVu0IVECTOR *&b) {
    sceVu0IVECTOR *tmp = a;
    a = b;
    b = tmp;
}

extern "C" void func_00276030(void *data) {
    freemem(data);
}

extern "C" void func_00276038(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002760D8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002760F8(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00276100(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00276108(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
