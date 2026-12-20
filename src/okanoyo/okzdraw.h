#ifndef OKZDRAW_H
#define OKZDRAW_H

#include "okanoyo.h"

extern SFXOBJ *OkGetSfx(tOBJECT2 *ptr);
extern void OkScaleSet(OBJWORK *objw, sceVu0FVECTOR scale);
extern void OkModelSetNT(OBJWORK *objw, s32 p_id, tOBJECT2 **hOp);
extern void OkDrawGeneralN2T(OBJWORK *objw);
extern void OkZSubstDraw(OBJWORK *objw);

#endif
