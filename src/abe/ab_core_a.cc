#include "ab_util.h"
#include "abe/ab_packet.h"

extern "C" {
#include "nakano/k_math.h"
}

class CDomeModel {
    u128 m_header;
    CFVector m_point[8][16];
    // The four colour components are stored as integers at 0x0024DEF0..0x0024DF00.
    struct CColor {
        s32 r, g, b, a;

        void Set(s32 red, s32 green, s32 blue, s32 alpha) {
            r = red;
            g = green;
            b = blue;
            a = alpha;
        }
    } m_color[8][16];
    u64 m_tex0;
    s16 m_texid;
    f32 m_size;

public:
    void Init(s32 id);
};

class CObjCoreA {
protected:
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_count;
    s16 m_alpha;
    static CDomeModel *modelData;

public:
    static void Initialize();
    void Init();
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
};

CDomeModel *CObjCoreA::modelData;

void CObjCoreA::Initialize() {
    modelData = (CDomeModel *)getBuff(1, sizeof(CDomeModel), NULL, NULL);
    modelData->Init(12);
}

void CObjCoreA::Init() {
    m_dzoom = 20.0f;
    m_count = 10.0f;
    m_alpha = 128;
    m_zoom = 0.0f;
}

void CObjCoreA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjCoreA::OnMain(OBJWORK *objw) {
    m_zoom += m_dzoom;
    if (m_dzoom > 2.0f) {
        m_dzoom -= 1.0f;
    }
    m_count -= 0.1f;
    if (--m_alpha == 0 && objw != NULL) {
        objw->bun0 = 2;
    }
}

void CObjCoreA::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

void CDomeModel::Init(s32 id) {
    f32 scale = 1.0f;
    f32 delta = 0.01f;

    m_texid = id;
    m_tex0 = texinfo[CTexManager::m_instance.Index(id)].tex0;

    f32 angle = 0.0f;
    f32 radius;
    s32 i, j;

    for (i = 0; i < 8; i++) {
        delta *= 1.4f;
        scale += delta;
        radius = _sin(angle) * scale;
        f32 z = -_cos(angle);
        f32 rot = -M_PIf;
        for (j = 0; j < 16; j++) {
            m_point[i][j].Set(_cos(rot) * radius, _sin(rot) * radius, z, 1.0f);
            rot += M_TWOPIf / 16;
        }
        angle += M_PI_2f / 7;
    }
    m_size = 1.0f / radius;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 16; j++) {
            s32 c = i < 2 ? 0 : 128;
            m_color[i][j].Set(c, c, c, 128 - (i + 1) * 16);
        }
    }
}
