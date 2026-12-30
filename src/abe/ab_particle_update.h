#ifndef AB_PARTICLE_UPDATE_H
#define AB_PARTICLE_UPDATE_H

#include "abe/ab_worklist.h"

// The update passes at 0x242418 and 0x248820 clear the count at
// +0x28, traverse pools from +0x18 and pass the command at +0x30.
// The draw traits select the same particle type and Next implementation.
template <class Draw, class Command>
struct ParticleUpdate {
    typedef typename Draw::Particle Particle;
    typedef typename Draw::Pool Pool;
    typedef ParticleStorage<Particle> Slots;
    typedef typename Slots::Cursor Cursor;
    friend Cursor operator-(const Cursor &it, s32 n) { return it.ptr - n; }

    WorkList list;
    WorkList::iterator current;
    s32 count;
    Command cmd __attribute__((aligned(16)));

    Particle *Begin() {
        count = 0;
        current = list.begin();
        return Next(Cursor(((Slots *)(WorkList::Node *)current)->data) - 1);
    }

    Particle *Next(Particle *top) {
        Particle *p = NULL;
        while (current != list.end()) {
            p = Draw::Next((Pool *)(WorkList::Node *)current, top);
            if (p) {
                break;
            }
            current++;
            top = Cursor(((Slots *)(WorkList::Node *)current)->data) - 1;
        }
        return p;
    }
};

#endif
