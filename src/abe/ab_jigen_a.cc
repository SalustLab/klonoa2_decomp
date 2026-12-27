#include "ab_jigen_a.h"

extern "C" {
    void abJigenDraw(OBJWORK *objw, JIGEN_WORK *jgnw) {
        // TODO
    }

    extern void (*__abJigenAnimeTbl[])(OBJWORK *, JIGEN_WORK *);

    void abJigenAnime(OBJWORK *objw, JIGEN_WORK *jgnw) {
        __abJigenAnimeTbl[jgnw->bun0](objw, jgnw);
    }

    void func_00283D90(JIGEN_WORK *jgnw) {
        if (jgnw->m_particle) {
            jgnw->m_particle->bun0 = 2;
        }
    }
}
