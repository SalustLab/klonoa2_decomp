#include <ee_vu0.h>
#include <ee_qword.h>
#include "abe/ab_fixedmodel.h"
#include "abe/ab_drawenv.h"

extern "C" {
#include "nakano/main.h"
#include "nakano/objfunc.h"
}

class CObjPt0706_0Model : public CObjFixedModel {
public:
    CFVector m_scroll[2];
    CBasicModel::CHeader *Header() { return m_header; }

    static const f32 V_INIT = 0.85f;
    static const f32 SPEED = V_INIT / 300.0f;

    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

void CObjFixedModel::Init(CBasicModel::CHeader *header) {
    sceVu0IVECTOR min, max;
    sceVu0FVECTOR low, high;

    m_header = header;
    min[0] = header->m_minx;
    min[1] = header->m_miny;
    min[2] = header->m_minz;
    ee_itof4_vf2(low, min);
    ee_scale_xyzw(low, low, 16.0f);
    low[3] = 1.0f;
    max[0] = header->m_maxx;
    max[1] = header->m_maxy;
    max[2] = header->m_maxz;
    ee_itof4_vf2(high, max);
    ee_scale_xyzw(high, high, 16.0f);
    high[3] = 1.0f;
    CClipBox *box = &m_clipbox;
    ee_copy_qword(&box->m_min, low);
    ee_copy_qword(&box->m_max, high);
    box->m_lwm = NULL;
    box->m_level = 1;
    box->m_enable = 1;
}

void CObjFixedModel::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjFixedModel::OnMain(OBJWORK *objw) {
}

template <> void Heap::Delete<CObjFixedModel>(CObjFixedModel *ptr);

void CObjFixedModel::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

extern "C" s32 func_002AB7B0(CBasicModel *, CGifPacket *, sceVu0FMATRIX);
// Retail 0x0026C508 passes both scroll vectors to CBasicModel::MakePacket.
extern "C" s32 CBasicModel_MakePacket(CBasicModel *, CGifPacket *, sceVu0FMATRIX, f32 *, f32 *);

struct FixedPacket : CGifPacket {
    FixedPacket() { Init((void *)0x70000280); }
    void Reset() {
        m_buf = (CData *)0x70000280;
        m_end = m_buf + 2;
        m_giftag1 = m_giftag0 = m_buf + 1;
    }
};

void CObjFixedModel::OnDrEff(OBJWORK *objw) {
    FixedPacket storage;
    FixedPacket *pp = &storage;
    CBasicModel *model = m_header->Top();
    for (s32 i = 0; i < m_header->m_group_num; i++) {
        sceDmaSync(DmaChtoSPR, 0, 0);
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0002A80;
        dma[0x10 / 4] = (u32)model;
        // Each group starts with its transfer size in quadwords.
        dma[0x20 / 4] = *(u16 *)model;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        CBasicModel *spad = (CBasicModel *)0x70002A80;
        spad->MakeDrawEnv(pp);
        func_002AB7B0(spad, pp, GameGbl.wsm);

        SetDrawEnv(pp);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        pp->Reset();
        model = model->Next();
    }
}

extern "C" void func_0026C3A0(CObjPt0706_0Model *work, CBasicModel::CHeader *header) {
    work->Init(header);
    work->m_scroll[0].u = 0;
    work->m_scroll[0].v = CObjPt0706_0Model::V_INIT;
    work->m_scroll[1].u = 1;
    work->m_scroll[1].v = 1;
}

void CObjPt0706_0Model::OnInit(OBJWORK *objw) {
}

void CObjPt0706_0Model::OnMain(OBJWORK *objw) {
    if (m_scroll[0].v > SPEED) {
        m_scroll[0].v -= SPEED;
        m_scroll[1].v -= SPEED;
    } else if (objw != NULL) {
        objw->bun0 = 2;
    }
}

extern "C" void func_0026C428(CObjPt0706_0Model *work, OBJWORK *objw) {
    FixedPacket storage;
    FixedPacket *pp = &storage;
    CBasicModel *model = work->Header()->Top();
    for (s32 i = 0; i < work->Header()->m_group_num; i++) {
        sceDmaSync(DmaChtoSPR, 0, 0);
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = 0xF0002A80;
        dma[0x10 / 4] = (u32)model;
        // Each group starts with its transfer size in quadwords.
        dma[0x20 / 4] = *(u16 *)model;
        dma[0] = 0x100;
        sceDmaSync(DmaChtoSPR, 0, 0);
        CBasicModel *spad = (CBasicModel *)0x70002A80;
        spad->MakeDrawEnv(pp);
        CBasicModel_MakePacket(spad, pp, GameGbl.wsm, &work->m_scroll[0].u, &work->m_scroll[1].u);

        SetDrawEnv(pp);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
        pp->Reset();
        model = model->Next();
    }
}

extern "C" void func_0026C760(CObjFixedModel *work, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_0026C958(OBJWORK *objw);

template<class T>
struct CObjectManager {
    static void DrEff(OBJWORK *objw);

    template<int type> static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = type;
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

template <> void CObjectManager<CObjFixedModel>::DrEff(OBJWORK *objw);

extern "C" OBJWORK *abSetFixedModel(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjFixedModel *work;
    SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    bool failed = !CObjectManager<CObjFixedModel>::Create<48>(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = CObjectManager<CObjFixedModel>::DrEff;
    objw->drmiref = CObjectManager<CObjFixedModel>::DrEff;
    work->Init(header);
    return objw;
}

extern "C" OBJWORK *func_0026C860(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjPt0706_0Model *work;
    SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    bool failed = !CObjectManager<CObjPt0706_0Model>::Create<49>(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = func_0026C958;
    objw->drmiref = func_0026C958;
    func_0026C3A0(work, header);
    return objw;
}

extern "C" void func_0026C950(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_0026C958(OBJWORK *objw) {
    func_0026C428((CObjPt0706_0Model *)objw->work, objw);
}

template <> void CObjectManager<CObjFixedModel>::DrEff(OBJWORK *objw) {
    ((CObjFixedModel *)objw->work)->OnDrEff(objw);
}

template <> void Heap::Delete<CObjFixedModel>(CObjFixedModel *ptr) {
    freemem(ptr);
}

extern "C" void func_0026C980(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0026CA20(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
