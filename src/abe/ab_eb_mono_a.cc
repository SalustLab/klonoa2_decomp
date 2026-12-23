#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticleEbMonoA : public CObject {
    u8 unk[0x7E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleEbMonoA>::CopyToSPAD(void *, CObjwork<CParticleEbMonoA> *);
template CParticleEbMonoA *CObjwork<CParticleEbMonoA>::Next(CParticleEbMonoA *);
