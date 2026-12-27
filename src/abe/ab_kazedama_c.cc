#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBF8C;
void func_00289FE0(ParticlePool<ParticleSlot<0x40> > *, void *, ParticlePool<ParticleSlot<0x40> > *);
void func_002896B8(CGifPacket *, void *);
ParticleSlot<0x40> *func_0028A0C8(ParticlePool<ParticleSlot<0x40> > *, ParticleSlot<0x40> *);
bool func_00289868(ParticleSlot<0x40> *, void *, void *, CGifPacket *);
}

struct KazedamaCDraw {
    typedef ParticleSlot<0x40> Particle;
    typedef void ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_00289FE0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBF8C; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_0028A0C8(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002896B8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00289868(p, cmd, model, pp);
    }
};

extern "C" s32 func_0028A118(void *work, OBJWORK *objw) {
    ParticleDraw<KazedamaCDraw, 5, 1, 0x700001D4, 0x70000200, 0x5A0, 0x480, 0x41, 2, 0x249> draw;
    return draw.Draw(work, objw);
}
