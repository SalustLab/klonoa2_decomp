#ifndef KL2_RUNTIME_CAST_INFO_H
#define KL2_RUNTIME_CAST_INFO_H

#include "taka/tk_rtti.h"

/* Each of the class, single-base and user tables at 0x3F5290, 0x3F52A8
 * and 0x3F52C0 has a third entry for dcast. See the adjustment and call
 * at 0x31DC68..0x31DC74. The old EE ABI puts the vptr after the name. */
class CastInfo {
    const char *name;

public:
    virtual ~CastInfo();
    virtual void *dcast(const TypeInfo &target, int access, void *ptr, const TypeInfo *sub, void *object) const;
};

#endif
