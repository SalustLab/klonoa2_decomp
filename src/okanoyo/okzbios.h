#ifndef OK_ZBIOS_H
#define OK_ZBIOS_H

#include "okanoyo.h"

extern HITTBL2 okdefhittbl2[59];
extern HITTBL2 okdefhittbl2G[36];
extern HITTBL2 okdefhittbl2I[22];
extern HITTBL2 okdefhittbl2I2[22];
extern HITTBL2 okkldmhitN;
extern HITTBL2 okkldmhitB;
extern HITTBL2 okkzathitN;
extern HITTBL2 okkzathitB;
extern HITTBL2 *okkldmhit;
extern HITTBL2 *okkzathit;
extern HITTBL2 *okitgthit;

extern OBJWORK *OkGetOBJWORKD(s16 stat0, s16 stat1, s32 index, s32 *next);

// Return types: retail leaves each result in $f0 (OkGetDistanceXYZ 0x001DE030, NoriHitCheck4X
// 0x001DF628, OkZakoDefScale 0x001DF920, OkBallonDefScale 0x001DFED0)
extern f32 OkGetDistanceXYZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern f32 NoriHitCheck4X(sceVu0FVECTOR posi, OBJWORK *teki);
extern f32 OkZakoDefScale(s16 tekipic);
extern f32 OkBallonDefScale(s16 tekipic);

#endif
