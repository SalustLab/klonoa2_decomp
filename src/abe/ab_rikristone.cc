#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticleRikriStoneA : public CObject {
    u8 unk[0x6E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleRikriStoneA>::CopyToSPAD(void *, CObjwork<CParticleRikriStoneA> *);
