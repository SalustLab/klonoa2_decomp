extern "C" {
#include "sdk/ee_vu0.h"
}
#include "okanoyo/randmt.h"

// Retail 0x2DB760 uses the same recurrence as randmt.cc with a separate
// vector conversion pass. The three tables begin at +0x10, +0x3F0 and +0x7D0.
struct RandomTable {
    s32 index;
    u32 seed;
    u32 mtr[248] __attribute__((aligned(16)));
    u32 mt[248];
    f32 values[248];
};

extern "C" {
void func_002DB760(RandomTable *state);

void func_002DB928(RandomTable *state, u32 s) {
    state->seed = s;
    for (s32 i = 0; i < N; i++) {
        s = 69069 * s + 1;
        u32 v = s & 0xffff0000;
        s = 69069 * s + 1;
        state->mt[i] = v | (s & 0xffff0000) >> 16;
    }
    func_002DB760(state);
}

u32 func_002DB980(RandomTable *state) {
    if (state->index >= N) {
        func_002DB760(state);
    }
    return state->mtr[state->index++];
}

f32 func_002DB9D0(RandomTable *state) {
    if (state->index >= N) state->index = 0;
    return state->values[state->index++];
}

f32 func_002DBA00(RandomTable *state, f32 max) {
    sceVu0FVECTOR result;
    if (state->index >= N) state->index = 0;
    result[0] = state->values[state->index++];
    sceVu0ScaleVector(result, result, max * (1.0f / 8589934592.0f));
    return result[0];
}
}
