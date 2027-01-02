#include "abe/ab_fixedmodel.h"
#include "abe/ab_packet.h"
#include "abe/ab_drawenv.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

struct TakiMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    s32 CheckBox();
    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "nakano/main.h"
}

extern sceVu0FVECTOR taki_offset;

class CObjTakiB : public CObjFixedModel {
public:
    sceVu0FVECTOR m_offset;
    s16 m_alpha;

    void Init(CBasicModel::CHeader *header);
    void OnDrEff(OBJWORK *objw);

    static bool Create(OBJWORK *&objw, CObjTakiB *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjTakiB *)getmem(sizeof(CObjTakiB));
        objw->stat0 = 6;
        objw->stat1 = 60;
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

void CObjTakiB::Init(CBasicModel::CHeader *header) {
    CObjFixedModel::Init(header);
    ee_copy_qword(m_offset, taki_offset);
    m_alpha = 128;
}

extern "C" void func_002D30F0(CObjTakiB *work, OBJWORK *objw) {
    ee_copy_qword(work->m_offset, taki_offset);
}

extern "C" s32 func_002AC068(CBasicModel *, CGifPacket *, sceVu0FMATRIX, sceVu0FMATRIX, f32 *, s32);

struct TakiDraw {
    static void RotateZ(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z_pairs(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static void RotateY(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static void RotateX(sceVu0FMATRIX rot, sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static bool Visible(sceVu0FMATRIX mtx) {
        s32 *v = (s32 *)0x70000040;
        abVu0RotTransPers(v, mtx, (f32 *)0x70000000, 0);
        bool inside = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
        return inside;
    }

    template<int projection>
    static s32 Check(CClipBox *bounds) {
        sceVu0FVECTOR a, b;
        ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
        ee_spad_copy_matrix((void *)projection, GameGbl.wsm);
        ee_spad_copy_qword((void *)0x70000010, &bounds->m_min);
        ee_spad_copy_qword((void *)0x70000020, &bounds->m_max);
        ee_apply_matrix(a, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000010);
        ee_apply_matrix(b, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000020);
        f32 *cam = (f32 *)0x70000000;
        ee_spad_copy_qword(cam, GameGbl.cam.posi);
        // As in retail, GCC schedules both X loads before the transforms.
        if (a[0] < cam[0] && cam[0] < b[0] &&
            a[1] < cam[1] && cam[1] < b[1] &&
            a[2] < cam[2] && cam[2] < b[2]) return 1;

        f32 step = 2.0f / (2 * bounds->m_level - 1);
        TakiMatrix scale;
        TakiMatrix test;
        u16 subdivisions = bounds->m_level;
        ee_copy_matrix(test.Get(), (void *)projection);
        ee_unit_matrix(scale.Get());
        f32 t = 1.0f - step;
        s32 i = 0;
        s32 limit = (s16)subdivisions;
        while (i < limit) {
            if (test.CheckBox()) return 1;
            scale.rows[0].v[0] = scale.rows[1].v[1] = scale.rows[2].v[2] = t;
            ee_mul_matrix(test.Get(), *(sceVu0FMATRIX *)projection, scale.Get());
            t -= step;
            ++i;
            limit = bounds->m_level;
        }
        return 0;
    }

    struct Packet : CGifPacket {
        Packet() { Init((void *)0x70001680); }
        void Reset(s32 index) {
            m_buf = (CData *)(0x70000280 + index * 0x1400);
            m_end = m_buf + 2;
            m_giftag1 = m_giftag0 = m_buf + 1;
        }
    };

    static void Copy(CBasicModel *model, s32 index) {
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = (0x70002A80 + index * 0x900) | 0x80000000;
        dma[0x10 / 4] = (u32)model;
        dma[0x20 / 4] = *(u16 *)model;
        dma[0] = 0x100;
    }
};

inline s32 TakiMatrix::CheckBox() {
    f32 *pos = (f32 *)0x70000000;
    f32 *low = (f32 *)0x70000010;
    f32 *high = (f32 *)0x70000020;
    s32 *v = (s32 *)0x70000040;
    ee_copy_next_qword(pos);
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 8;
    pos[0] = high[0];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 7;
    pos[1] = high[1];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 6;
    pos[0] = low[0];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 5;
    pos[2] = high[2];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 4;
    pos[1] = low[1];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 3;
    pos[0] = high[0];
    if (TakiDraw::Visible(Get()) && v[3] > 0) return 2;
    // The last corner really copies max.y to x.
    pos[0] = high[1];
    if (TakiDraw::Visible(Get())) {
        bool positive = v[3] > 0;
        if (positive) return 1;
    }
    return 0;
}

void CObjTakiB::OnDrEff(OBJWORK *objw) {
    s32 flip = 0;
    s32 flip2 = 0;
    CClipBox *bounds = &m_clipbox;
    TakiDraw::Packet pack;
    TakiDraw::Packet *pp = &pack;
    TakiMatrix view;
    bool visible = TakiDraw::Check<0x70000080>(bounds) != 0;
    if (!visible) {
        return;
    }

    ee_unit_matrix(view.Get());
    {
        sceVu0FMATRIX rotation;
        sceVu0FVECTOR *rot = rotation;
        TakiDraw::RotateZ(rot, view.Get(), view.Get(), GameGbl.cam.ang[2]);
        TakiDraw::RotateY(rot, view.Get(), view.Get(), GameGbl.cam.ang[1]);
        TakiDraw::RotateX(rot, view.Get(), view.Get(), GameGbl.cam.ang[0]);
    }

    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    pp->Reset(flip);
    flip ^= 1;

    CBasicModel *model = m_header->Top();
    sceDmaSync(DmaChtoSPR, 0, 0);
    TakiDraw::Copy(model, flip2);
    flip2 ^= 1;
    model = model->Next();
    for (s32 i = 0; i < m_header->m_group_num; i++) {
        sceDmaSync(DmaChtoSPR, 0, 0);
        if (i < m_header->m_group_num - 1) {
            TakiDraw::Copy(model, flip2);
        }
        flip2 ^= 1;
        CBasicModel *spad = (CBasicModel *)(0x70002A80 + flip2 * 0x900);
        spad->MakeDrawEnv(pp);
        func_002AC068(spad, pp, GameGbl.d_wsm, view.Get(), m_offset, m_alpha);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        pp->Reset(flip);
        flip ^= 1;
        model = model->Next();
    }
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_002D4248(OBJWORK *objw);

extern "C" OBJWORK *abSetTakiB(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjTakiB *work;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    pos[3] = 1.0f;
    bool failed = !CObjTakiB::Create(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = func_002D4248;
    objw->drmiref = func_002D4248;
    work->Init(header);
    return objw;
}

extern "C" void func_002D4248(OBJWORK *objw) {
    ((CObjTakiB *)objw->work)->OnDrEff(objw);
}

extern "C" void TakiB_SendFromSPAD(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void TakiB_InitPacket(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D4318(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
