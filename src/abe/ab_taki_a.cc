#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

class CParticleTakiA : public CObject {
    u8 unk[0x19E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleTakiA>::CopyToSPAD(void *, CObjwork<CParticleTakiA> *);
