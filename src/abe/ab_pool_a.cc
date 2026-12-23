#include "abe/ab_objwork.h"
#include "sfx.h"

class CParticlePoolA {
    u8 m_data[0x70] __attribute__((aligned(16)));

public:
    class CMonitor {
        u16 m_stat0;
        sceVu0FVECTOR m_posi[2];
        union {
            SFXOBJ *m_sfxobj;
            OBJWORK *m_objw;
        };
        f32 m_power;
        f32 m_offset;
        s16 m_number;
        s16 m_type;

    public:
        bool IsReserved() { return m_stat0 != 0; }
        s32 Type() { return m_type; }
        s32 Number() { return m_number; }
        SFXOBJ *Sfxobj() { return m_sfxobj; }
        OBJWORK *Objw() { return m_objw; }
        void Delete() { m_stat0 = 0; }
    };
};

class CObjPoolA {
    typedef CParticlePoolA::CMonitor CMonitor;
    u8 m_particle[0xC8];
    CObjwork<CMonitor> m_monitor;

public:
    void Detach(SFXOBJ *sfxobj, s32 num);
    void Detach(OBJWORK *objw);
};

void CObjPoolA::Detach(SFXOBJ *sfxobj, s32 num) {
    for (CMonitor *p = m_monitor.Begin(); p; p = m_monitor.Next(p)) {
        if (p->Type() == 0 && p->Sfxobj() == sfxobj && p->Number() == num) {
            p->Delete();
        }
    }
}

void CObjPoolA::Detach(OBJWORK *objw) {
    for (CMonitor *p = m_monitor.Begin(); p; p = m_monitor.Next(p)) {
        if (p->Type() == 1 && p->Objw() == objw) {
            p->Delete();
        }
    }
}

template void CObjwork<CParticlePoolA>::CopyToSPAD(void *, CObjwork<CParticlePoolA> *);
