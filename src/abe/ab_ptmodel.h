#ifndef AB_PTMODEL_H
#define AB_PTMODEL_H

#include "types.h"

class CGifPacket;

class CPacketStrip {
public:
    struct CPacked {
        u8 m_cache;
        u8 m_id;
        s16 m_x, m_y, m_z;
        s16 m_nx, m_ny, m_nz;
        s16 m_s, m_t;
        u8 m_r, m_g, m_b, m_a;
    };

protected:
    s16 m_vertex_num;
    CPacked m_top;

public:
    struct CUnpacked;
    CPacked *Vertex() { return &m_top; }
    CPacketStrip *Next() { return (CPacketStrip *)(&m_top + m_vertex_num); }
    s32 Count() { return m_vertex_num; }

    s32 MakePacket(CGifPacket *pp, f32 (*lsm)[4], f32 *vf0, f32 *vf1);
    s32 DrawNormal(CGifPacket *pp, f32 (*lsm)[4]);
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

    CPacketStrip *Strip() { return &m_top; }

    CPacketStrip *Strip(s32 n) {
        CPacketStrip *strip = Strip();
        for (s32 i = 0; i < n; i++) {
            strip = strip->Next();
        }
        return strip;
    }

    s32 StripNum() { return m_strip_num; }
    s32 TexId() { return m_texid; }
    bool TextureFlag() { return (m_id & 0x80) == 0; }

    s32 DrawNormal(CGifPacket *pp, f32 (*lsm)[4]);
    void Init(s32 texid, unsigned long gs_alpha, unsigned long gs_test);
    void MakeDrawEnv(CGifPacket *pp);
    CBasicModel *Next() { return (CBasicModel *)((u128 *)this + m_size); }
    s32 Id() { return m_id & 0x7F; }
};

#endif
