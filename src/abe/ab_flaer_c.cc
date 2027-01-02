#include "abe/ab_flaer_a.h"

extern "C" {
#include "nakano/k_math.h"

extern s32 game_count;
void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);
void func_0026E080(OBJWORK *);

void func_0026DEB8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}

void func_0026DEC0(CObjFlaerA *work, OBJWORK *objw) {
    // The retail update always uses 120 frames, regardless of the setter's cycle.
    f32 wave = _sin((f32)(game_count % 120) / 120.0f * M_TWOPIf - M_PIf);
    wave = (wave + 1.0f) * 0.5f;
    work->scale = work->shrink + (work->grow - work->shrink) * wave;
}

OBJWORK *abSetFlaerC(sceVu0FVECTOR pos, f32 low, f32 high, s32 cycle, sceVu0IVECTOR inner, sceVu0IVECTOR outer) {
    OBJWORK *objw;
    CObjFlaerA *work;
    if (!CObjFlaerA::Create<64>(objw, work, pos)) return NULL;
    objw->dreff = func_0026E080;
    objw->drmiref = func_0026E080;
    func_0026D820(work, 0.0f, 0.0f, low, high, -10.0f, inner, outer, 0, 0, 1);
    return objw;
}

void func_0026E080(OBJWORK *objw) {
    func_0026DA78((CObjFlaerA *)objw->work, objw);
}
}
