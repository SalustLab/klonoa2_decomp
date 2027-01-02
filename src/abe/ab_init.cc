#include "ab_init.h"
#include "ab_tex.h"
#include "abe/ab_worklist.h"
#include "abe/ab_effecttable.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_ripple_draw.h"

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern s32 MfifoOn;
extern "C" void OkTexAllocInit2(s16 tbp);
extern "C" s32 hGetDataAddr(s32 i);

struct Pack {
    s32 count;
    s32 offsets[1];
};

static inline Pack *FileAt(Pack *pack, s32 index) {
    s32 offset = pack->offsets[index];
    return offset ? (Pack *)((u8 *)pack + offset) : NULL;
}

extern "C" {
    void abGimInit() {
        OkTexAllocInit2(0);
        for (s32 i = 0; i < 672; ++i) {
            CTexManager::Instance()->SetIndex(i, 0);
        }
        Pack *pack = (Pack *)hGetDataAddr(4);
        if (pack) {
            for (s32 i = 0; i < pack->count; i++) {
                Pack *file = FileAt(pack, i);
                CTexManager::m_instance.Load(FileAt(file, 1), FileAt(file, 0));
            }
        }
    }

    void abStageInitA() {
        MfifoOn = 0;
        abGimInit();
    }

    void abStageInitB() {
    }
}

struct AreaModel {
    u8 unk00[0x10];
    sceVu0FVECTOR point[4];
    sceVu0FVECTOR uv[4];
    unsigned long tex0;
    u8 unk98[8];
    s16 texid;
};

struct AreaUV {
    f32 x, y, w, h, tw, th;

    void Init(s32 id) {
        TEXINFO *info = &texinfo[id];
        unsigned long tex = *(volatile unsigned long *)&info->tex0;
        tw = 1 << ((tex >> 26) & 15);
        th = 1 << ((tex >> 30) & 15);
        x = info->px / tw;
        y = info->py / th;
        w = Pw(id) / tw;
        h = Ph(id) / th;
    }
};

extern CSonicModel *D_3FBF48;
class CObjHamonB { public: static CObjHamonB *m_instance; };
struct CObjPoolA { static CObjPoolA *m_instance; };
class CFhmObj;
class CXsiManager {
public:
    CFhmObj *m_data;
    static CXsiManager *Instance();
};
extern "C" void abEffectLoad(void *);

struct AbSys { static void Initialize(); };
struct CGateManager {
    ParticleStorage<ParticleSlot<0x40> > gates;
    sceVu0FVECTOR previous;
    s32 first;
    void Initialize();
};

extern "C" CGateManager D_3BC7A0;
extern "C" void func_002552B0(ParticleStorage<ParticleSlot<0x40> > *, s32);

class CSwitchManager {
public:
    static CSwitchManager m_instance;
    void Initialize();
};
extern "C" void func_0024D328();
// The trial build names the buffer argument. All eight retail calls pass NULL.
extern "C" void abInitLensFlaer(s8 *);
extern "C" void abInitJigen(s8 *);
extern "C" void abInitSmokeA(s8 *);
struct CParticleSmokeB { static void Initialize(); };
struct CObjCoreA { static void Initialize(); };
extern "C" void func_0025E448();
struct CParticleExp01 { static void Initialize(); };
extern "C" void abInitHahenA(s8 *);
extern "C" void abInitShougrdA(s8 *);
extern "C" void abInitHamonA(s8 *);
extern "C" void abInitKazedamaA(s8 *);
extern "C" void abInitKazedamaB(s8 *);
extern "C" void func_002896B0();
extern "C" void func_00289B28();
extern "C" void func_00272520();
struct CObjHanabiA { static void Initialize(); };
struct CParticleEbMonoA { static void Initialize(); };
struct CParticleTsumujiA { static void Initialize(); };
struct CParticleKiryuA { static void Initialize(); };
struct CObjKiryuA { static void Initialize(); };
struct CParticleBosshitA { static void Initialize(); };
struct CObjBosshitA { static void Initialize(); };
struct CParticleSwitchA { static void Initialize(); };
struct CObjFlaer { static void Initialize(); };
struct CParticleItemptclA { static void Initialize(); };
struct CObjItemptclA { static void Initialize(); };
struct CObjItemptclB { static void Initialize(); };
struct CObjBubbleB { static void Initialize(); };
struct CParticleElvilA { static void Initialize(); };
struct CParticleElvilC { static void Initialize(); };
struct CParticleElvilD { static void Initialize(); };
struct CParticleShibukiA { static void Initialize(); };
struct CObjShibukiAManager { static void Initialize(); };
struct CObjShibukiBManager { static void Initialize(); };
struct CParticleShibukiC { static void Initialize(); };
struct CObjShibukiC { static void Initialize(); };
struct CObjHoushiA { static void Initialize(); };
struct CParticleRainA { static void Initialize(); };
struct CObjRainA { static void Initialize(); };
struct CParticleLightningA { static void Initialize(s32); };
struct CObjLightningA { static void Initialize(); };
struct CParticleBubbleA { static void Initialize(); };
struct CObjBubbleAManager { static void Initialize(); };
struct CParticleRikriStoneA { static void Initialize(); };
struct CObjRikriStoneA { static void Initialize(); };
struct CParticleAuraA { static void Initialize(); };
extern "C" void func_0023BC60();
extern "C" void func_0023DD70();
extern "C" void func_0029F730();
struct CObjOuguA { static void Initialize(); };
extern "C" void func_00247320();
struct CParticleBuppyStoneA { static void Initialize(); };
struct CParticlePoolA { static void Initialize(); };
struct CParticleShizukuA { static void Initialize(); };
struct CObjShizukuA { static void Initialize(); };
struct CObjShabonA { static void Initialize(); };
struct CObjAnime { static void Initialize(); };
extern "C" void abPtEffectManagerInitialize();
extern "C" void abInitializeShadow();
extern "C" void func_0028E708(s32);
extern "C" void func_002CAAE8();

extern "C" void abAreaInit() {
    AbSys::Initialize();
    D_3BC7A0.Initialize();
    D_003BC690.Initialize();
    CXsiManager::Instance()->m_data = NULL;
    CSwitchManager::m_instance.Initialize();
    func_0024D328();
    abInitLensFlaer(NULL);
    abInitJigen(NULL);
    abInitSmokeA(NULL);
    CParticleSmokeB::Initialize();
    CObjCoreA::Initialize();
    CObjSonicA::Initialize();
    func_0025E448();
    CParticleExp01::Initialize();
    abInitHahenA(NULL);
    abInitShougrdA(NULL);
    abInitHamonA(NULL);
    abInitKazedamaA(NULL);
    abInitKazedamaB(NULL);
    func_002896B0();
    func_00289B28();
    func_00272520();
    CObjHanabiA::Initialize();
    CObjEbWaveA::Initialize();
    CParticleEbMonoA::Initialize();
    CParticleTsumujiA::Initialize();
    CParticleKiryuA::Initialize();
    CObjKiryuA::Initialize();
    CParticleBosshitA::Initialize();
    CObjBosshitA::Initialize();
    CParticleSwitchA::Initialize();
    CObjFlaer::Initialize();
    CParticleItemptclA::Initialize();
    CObjItemptclA::Initialize();
    CObjItemptclB::Initialize();
    CObjBubbleB::Initialize();
    CParticleElvilA::Initialize();
    CParticleElvilC::Initialize();
    CParticleElvilD::Initialize();
    CParticleShibukiA::Initialize();
    CObjShibukiAManager::Initialize();
    CObjShibukiBManager::Initialize();
    CParticleShibukiC::Initialize();
    CObjShibukiC::Initialize();

    D_3FBF48 = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    D_3FBF48->Init(18);

    CObjHoushiA::Initialize();
    CParticleRainA::Initialize();
    CObjRainA::Initialize();
    CParticleLightningA::Initialize(GameGbl.vision == 0x1500 ? 69 : 18);
    CObjLightningA::Initialize();
    CParticleBubbleA::Initialize();
    CObjBubbleAManager::Initialize();
    CParticleRikriStoneA::Initialize();
    CObjRikriStoneA::Initialize();
    CParticleAuraA::Initialize();
    func_0023BC60();
    func_0023DD70();
    func_0029F730();
    CObjOuguA::Initialize();
    func_00247320();
    CParticleBuppyStoneA::Initialize();
    CParticlePoolA::Initialize();
    CObjPoolA::m_instance = NULL;
    CParticleShizukuA::Initialize();
    CObjShizukuA::Initialize();
    CObjHamonB::m_instance = NULL;

    AreaModel *model = (AreaModel *)getBuff(1, sizeof(AreaModel) * 3, NULL, NULL);
    D_3FBF1C = model;
    model->texid = 58;
    s32 id = CTexManager::m_instance.Index(58);
    // Retail loads TEX0 once for the model and again for the texture dimensions.
    model->tex0 = *(volatile unsigned long *)&texinfo[id].tex0;
    AreaUV uv;
    uv.Init(id);
    f32 w = uv.w;
    f32 h = uv.h;
    {
        f32 x = uv.x + 0.0f;
        f32 y = uv.y + 0.0f;
        model->uv[0][0] = x;
        model->uv[0][1] = y;
        model->uv[0][2] = 1.0f;
    }
    {
        f32 x = uv.x + w;
        f32 y = uv.y + 0.0f;
        model->uv[1][0] = x;
        model->uv[1][1] = y;
        model->uv[1][2] = 1.0f;
    }
    {
        f32 x = uv.x + 0.0f;
        f32 y = uv.y + h;
        model->uv[2][0] = x;
        model->uv[2][1] = y;
        model->uv[2][2] = 1.0f;
    }
    {
        f32 x = uv.x + w;
        f32 y = uv.y + h;
        model->uv[3][0] = x;
        model->uv[3][1] = y;
        model->uv[3][2] = 1.0f;
    }
    model->point[0][0] = -0.5f;
    model->point[0][1] = -0.5f;
    model->point[0][2] = 0.0f;
    model->point[0][3] = 1.0f;
    model->point[1][0] = 0.5f;
    model->point[1][1] = -0.5f;
    model->point[1][2] = 0.0f;
    model->point[1][3] = 1.0f;
    model->point[2][0] = -0.5f;
    model->point[2][1] = 0.5f;
    model->point[2][2] = 0.0f;
    model->point[2][3] = 1.0f;
    model->point[3][0] = 0.5f;
    model->point[3][1] = 0.5f;
    model->point[3][2] = 0.0f;
    model->point[3][3] = 1.0f;

    CObjShabonA::Initialize();
    CObjAnime::Initialize();
    abPtEffectManagerInitialize();
    abInitializeShadow();
    func_0028E708(68);
    func_002CAAE8();
    void *data = (void *)hGetDataAddr(4);
    if (data) {
        abEffectLoad(data);
    }
}

extern "C" {
    typedef ParticleSlot<0x30> InitSlot;

    void func_00279210(ParticleStorage<InitSlot> *pool, s32 n) {
        pool->Reset(n);
    }

    InitSlot *func_002792B8(ParticleStorage<InitSlot> *pool, InitSlot *top) {
        ParticleStorage<InitSlot>::Cursor p;
        p = top;
        for (; p != pool->free && p->IsReserved(); p++) {
        }
        InitSlot *addr = p;
        if (!(p != pool->free)) {
            if (!(pool->free != pool->End())) {
                return NULL;
            }
            pool->Extend();
        }
        *(u16 *)addr = 1;
        return addr;
    }

    InitSlot *func_00279348(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_00279398(ParticleStorage<InitSlot> *pool, s32 n) {
        pool->Reset(n);
    }

    InitSlot *func_00279440(ParticleStorage<InitSlot> *pool, InitSlot *top) {
        ParticleStorage<InitSlot>::Cursor p;
        p = top;
        for (; p != pool->free && p->IsReserved(); p++) {
        }
        InitSlot *addr = p;
        if (!(p != pool->free)) {
            if (!(pool->free != pool->End())) {
                return NULL;
            }
            pool->Extend();
        }
        *(u16 *)addr = 1;
        return addr;
    }

    void func_002794D0(ParticlePool<InitSlot> *pool, void *addr, ParticlePool<InitSlot> *dst) {
        pool->CopyToSPAD(addr, dst);
    }

    InitSlot *func_002795D0(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_0027ABB0(void *ptr) {
        freemem(ptr);
    }

    void func_0027ABB8(void *ptr) {
        freemem(ptr);
    }

    void func_0027ABC0(WorkList *list) {
        ClearWork<func_002551C8, func_002551D0>(list);
    }
}
extern "C" s32 func_00279620(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_0027AC98(ParticleStorage<ParticleSlot<0x40> > *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ParticleSlot<0x40> *func_0027AD38(ParticleStorage<ParticleSlot<0x40> > *pool, ParticleSlot<0x40> *top) {
    ParticleStorage<ParticleSlot<0x40> >::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ParticleSlot<0x40> *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

void CGateManager::Initialize() {
    first = 1;
    previous[0] = 0.0f;
    previous[1] = 0.0f;
    previous[2] = 0.0f;
    previous[3] = 1.0f;
    func_002552B0(&D_3BC7A0.gates, 64);
}

extern "C" u8 D_3FC658;
extern "C" void *func_0027AE00() {
    return &D_3FC658;
}

extern "C" void func_0027AE20(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0027AEC0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0027AEE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0027AEE8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
