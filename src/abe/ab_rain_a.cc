#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticleRainA : public CObject {
    u8 unk[0x1E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleRainA>::CopyToSPAD(void *, CObjwork<CParticleRainA> *);
