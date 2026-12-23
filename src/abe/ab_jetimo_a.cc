#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticleJetimoA : public CObject {
    u8 unk[0x2E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleJetimoA>::CopyToSPAD(void *, CObjwork<CParticleJetimoA> *);
