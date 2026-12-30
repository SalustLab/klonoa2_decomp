#ifndef AB_PARTICLE_RESERVE_H
#define AB_PARTICLE_RESERVE_H

#include "abe/ab_worklist.h"

// 0x248200, 0x285508 and 0x2BC898 start at the first storage
// block and leave the current iterator on the successful block.
template <class Particle, class Pool, Particle *(*Search)(Pool *, Particle *)>
struct ParticleReserve {
    typedef ParticleStorage<Particle> Slots;
    WorkList list;
    WorkList::iterator current;

    Particle *Reserve() {
        current = list.begin();
        typename Slots::Cursor start = ((Slots *)(WorkList::Node *)current)->data;
        Particle *top = start;
        Particle *p = NULL;
        bool available = current != list.end();
        if (available) {
            do {
                p = Search((Pool *)(WorkList::Node *)current, top);
                if (p)
                    break;
                current++;
                if (current == list.end())
                    break;
                top = ((Slots *)(WorkList::Node *)current)->data;
            } while (current != list.end());
        }
        return p;
    }
};

#endif
