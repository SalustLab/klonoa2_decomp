#ifndef AB_PARTICLE_MODEL_H
#define AB_PARTICLE_MODEL_H

#include "abe/ab_packet.h"

extern "C" {
#include "nakano/k_math.h"
}

struct CLightningModel {
    struct CParam {
        sceVu0FVECTOR m_posi[2];
        sceVu0FVECTOR m_puru[17];
        // 0x002A71D8 reads the first word as an optional point stream.
        union {
            f32 m_width[3];
            sceVu0FVECTOR *m_points;
        };
        f32 m_rotx;
        f32 m_scale;
        s8 m_begin;
        s8 m_end;
    };

    u128 m_header;
    sceVu0FVECTOR m_point[17];
    unsigned long m_tex0;
    s16 m_texid;

    void Init(s32 texid) {
        m_texid = texid;
        m_tex0 = texinfo[CTexManager::m_instance.Index(texid)].tex0;
        f32 a = -M_PIf;
        sceVu0FVECTOR *p = m_point;
        for (s32 i = 0; i < 17; i++, p++) {
            f32 c = _cos(a);
            f32 s = _sin(a);
            (*p)[0] = c;
            (*p)[1] = s;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_PIf / 16;
        }
    }
};

class CSonicModel {
public:
    u128 m_header;
    sceVu0FVECTOR m_point[24];
    sceVu0IVECTOR m_color[24];
    unsigned long m_tex0;
    s16 m_texid;

    void Init(s32 texid) {
        m_texid = texid;
        m_tex0 = texinfo[CTexManager::m_instance.Index(texid)].tex0;
        f32 a = -M_PIf;
        sceVu0FVECTOR *p = m_point;
        for (s32 i = 0; i < 24; i++, p++) {
            f32 c = _cos(a);
            f32 s = _sin(a);
            (*p)[0] = c;
            (*p)[1] = 0.0f;
            (*p)[2] = s;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 24;
        }
    }
};

#endif
