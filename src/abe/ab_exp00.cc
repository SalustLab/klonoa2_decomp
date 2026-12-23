#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticle : public CObject {
    u8 unk[0x3E];
} __attribute__((aligned(16)));

template CParticle *CObjwork<CParticle>::Next(CParticle *);
template void CObjwork<CParticle>::CopyToSPAD(void *, CObjwork<CParticle> *);
