#ifndef OKGBS_H
#define OKGBS_H

#include "common.h"
#include "harada.h"

// The platform draw callback passes the record itself as VPOINFO at 0x001C8A60.
typedef struct {
    VPOINFO vpo;
    sceVu0FMATRIX hpo_mat;
    sceVu0FVECTOR scale;
    s32 tblidx;
    s32 time;
    u32 *hpo;
    ROUTE *rtp;
    s32 type;
    f32 ph_dist;
    s32 pad0;
    s32 pad1;
} GIMWORK;

extern GIMWORK *GetGimWork(void);

#endif
