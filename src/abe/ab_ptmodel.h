#ifndef AB_PTMODEL_H
#define AB_PTMODEL_H

#include "types.h"

class CGifPacket;

class CPacketStrip {
protected:
    struct CPacked {
        u8 m_cache;
        u8 m_id;
        s16 m_x, m_y, m_z;
        s16 m_nx, m_ny, m_nz;
        s16 m_s, m_t;
        u8 m_r, m_g, m_b, m_a;
    };

    s16 m_vertex_num;
    CPacked m_top;
};

class CBasicModel {
protected:
    u16 m_size;
    u8 m_id;
    s8 m_texid;
    unsigned long m_gs_alpha;
    unsigned long m_gs_test;
    unsigned long m_gs_tex0;
    s16 m_strip_num;
    CPacketStrip m_top;

public:
    struct CHeader {
        u32 m_type;
        u16 m_group_num;
        s16 m_minx, m_miny, m_minz;
        s16 m_maxx, m_maxy, m_maxz;

        CBasicModel *Top() { return (CBasicModel *)((u128 *)this + 2); }
    };

    void Init(s32 texid, unsigned long gs_alpha, unsigned long gs_test);
    void MakeDrawEnv(CGifPacket *pp);
    CBasicModel *Next() { return (CBasicModel *)((u128 *)this + m_size); }
    s32 Id() { return m_id & 0x7F; }
};

#endif
