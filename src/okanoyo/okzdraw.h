#ifndef OKZDRAW_H
#define OKZDRAW_H

#include "okanoyo.h"

extern SFXOBJ *OkGetSfx(tOBJECT2 *ptr);
extern void OkScaleSet(OBJWORK *objw, sceVu0FVECTOR scale);
extern void OkhObjScaleUp(tOBJECT2 *hOp, f32 target, f32 div);
extern void OkTObjScaleffXZ(SFXOBJ *sfx, f32 rad, f32 mult);
extern void OkhobjScaleSet(OBJWORK *objw, f32 scale);
extern void OkModelSetBlnT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralFT(OBJWORK *objw);
extern void OkDrawGeneralMirFT(OBJWORK *objw);
extern void OkModelSetNT(OBJWORK *objw, s32 p_id, tOBJECT2 **hOp);
extern void OkDrawGeneralN2T(OBJWORK *objw);
extern void OkZSubstDraw(OBJWORK *objw);

#endif
