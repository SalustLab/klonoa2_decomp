/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_LIBVU0_H
#define KL2_SDK_LIBVU0_H

#include <eetypes.h>

/*
 * Four 32-bit lanes, 16-byte aligned. include/gbl.h places GAME_WORK.wsm at 0x470, after a field that
 * ends at 0x468, and cam six matrices later at 0x5f0. nkVu0ClipScreen (GameGbl.wsm, and an
 * sceVu0IVECTOR on its stack) and hSePan (GameGbl.cam) are EXACT with these definitions.
 */
typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FMATRIX[4][4] __attribute__((aligned(16)));
typedef int sceVu0IVECTOR[4] __attribute__((aligned(16)));

/*
 * Functions whose arguments include a float. Without a prototype a float argument is promoted to
 * double; retail's bodies read single floats from $f12 (and ViewScreenMatrix from $f12-$f19 and the
 * stack), and none of them sets $v0 before returning: sceVu0DivVector 0x00304CB0, DivVectorXYZ
 * 0x00304CD0, ScaleVector 0x00304D60, RotMatrixZ 0x00304EC0, RotMatrixX 0x00304F68, RotMatrixY
 * 0x00305010, ViewScreenMatrix 0x00305308 (called by CamCalMatrix at 0x0018AE24), ScaleVectorXYZ
 * 0x00305690. The pointer parameters follow the callers in src/.
 */
void sceVu0DivVector(sceVu0FVECTOR a0, sceVu0FVECTOR a1, float a2);
void sceVu0DivVectorXYZ(sceVu0FVECTOR a0, sceVu0FVECTOR a1, float a2);
void sceVu0ScaleVector(sceVu0FVECTOR a0, sceVu0FVECTOR a1, float a2);
void sceVu0ScaleVectorXYZ(sceVu0FVECTOR a0, sceVu0FVECTOR a1, float a2);
void sceVu0RotMatrixX(sceVu0FMATRIX a0, sceVu0FMATRIX a1, float a2);
void sceVu0RotMatrixY(sceVu0FMATRIX a0, sceVu0FMATRIX a1, float a2);
void sceVu0RotMatrixZ(sceVu0FMATRIX a0, sceVu0FMATRIX a1, float a2);
void sceVu0ViewScreenMatrix(sceVu0FMATRIX a0, float a1, float a2, float a3, float a4, float a5, float a6,
                            float a7, float a8, float a9);

/* kzTD_Move_Plate_Crd converts the center and corners (0x00185F90, 0x001860A4) and
 * converts back at 0x001860D0. The callees at 0x00304E10 and 0x00304DE0 read a1 and
 * write a0. UnitMatrix (0x0018603C -> 0x00304E20) stores four quadwords to a0.
 * AddVector (0x001860C4 -> 0x00304D18) adds a1 and a2 into a0. All four leave v0 alone. */
void sceVu0ITOF0Vector(sceVu0FVECTOR a0, sceVu0IVECTOR a1);
void sceVu0FTOI4Vector(sceVu0IVECTOR a0, sceVu0FVECTOR a1);
void sceVu0UnitMatrix(sceVu0FMATRIX a0);
void sceVu0AddVector(sceVu0FVECTOR a0, sceVu0FVECTOR a1, sceVu0FVECTOR a2);

/* GimMichiBunki (0x002205F0, 0x00220600) transforms two vectors in place. Retail 0x00304B00
 * reads four quadwords from a1 and one from a2, writes one to a0 and leaves v0 untouched. */
void sceVu0ApplyMatrix(sceVu0FVECTOR a0, sceVu0FMATRIX a1, sceVu0FVECTOR a2);

/* kzOMD_Main passes the blend factor in f12 at 0x001784AC and 0x001784C0.
 * 0x00305660 loads vectors from a1 and a2, reads f12, stores to a0 and leaves v0 alone. */
void sceVu0InterVectorXYZ(sceVu0FVECTOR a0, sceVu0FVECTOR a1, sceVu0FVECTOR a2, float a3);

/* htCalcColBM passes 0.0f and 1.0f at 0x00157F1C..28. Retail 0x00305108 reads f12 and f13,
 * clamps the vector at a1 and writes the result to a0 without setting v0. */
void sceVu0ClampVector(sceVu0FVECTOR a0, sceVu0FVECTOR a1, float a2, float a3);

/* Returns a float: retail's sceVu0InnerProduct (0x00304B98) ends with mtc1 $v0, $f0. */
float sceVu0InnerProduct(sceVu0FVECTOR a0, sceVu0FVECTOR a1);

#endif
