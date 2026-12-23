#include "common.h"
#include "sfx.h"

class CParticlePoolA {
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

template <class T>
class CObjwork {
    struct iterator {
        T *m_ptr;

        iterator(T *p) : m_ptr(p) {}
        iterator(const iterator &x) : m_ptr(x.m_ptr) {}
        iterator operator++(int) {
            iterator old = *this;
            m_ptr++;
            return old;
        }
        iterator operator-(s32 n) { return iterator(m_ptr - n); }
        bool operator!=(const iterator &x) { return m_ptr != x.m_ptr; }
        T *operator->() { return m_ptr; }
        operator T *() { return m_ptr; }
    };

    T *m_begin;
    T *m_end;
    s32 m_capacity;
    iterator m_free;

public:
    T *Begin() { return Next(iterator(m_begin) - 1); }
    T *Next(T *top);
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

template <class T>
T *CObjwork<T>::Next(T *top) {
    for (iterator p = top + 1; p != m_free; p++) {
        if (p->IsReserved()) {
            return p;
        }
    }
    return NULL;
}
