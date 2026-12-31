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
void func_002DB760(RandomTable *state) {
    u32 mag01[] = { 0, MATRIX_A };
    s32 i;
    u32 u;

    for (i = 0; i < N - M; i++) {
        u = state->mt[i] & UPPER_MASK | state->mt[i + 1] & LOWER_MASK;
        state->mt[i] = state->mt[i + M] ^ u >> 1 ^ mag01[u & 1];
    }

    state->mt[N] = state->mt[0];

    for (; i < N; i++) {
        u = state->mt[i] & UPPER_MASK | state->mt[i + 1] & LOWER_MASK;
        state->mt[i] = state->mt[i + (M - N)] ^ u >> 1 ^ mag01[u & 1];
    }

    for (i = 0; i < N; i++) {
        u = state->mt[i];
        u ^= TEMPERING_SHIFT_U(u);
        u ^= TEMPERING_SHIFT_S(u) & TEMPERING_MASK_B;
        u ^= TEMPERING_SHIFT_T(u) & TEMPERING_MASK_C;
        u ^= TEMPERING_SHIFT_L(u);
        state->mtr[i] = u;
    }

    for (i = 0; i < 248; i += 4) {
        sceVu0IVECTOR v;
        v[0] = state->mtr[i] & 0x7FFFFFFF;
        v[1] = state->mtr[i + 1] & 0x7FFFFFFF;
        v[2] = state->mtr[i + 2] & 0x7FFFFFFF;
        v[3] = state->mtr[i + 3] & 0x7FFFFFFF;
        ee_itof0_words(&state->values[i], v);
    }
    state->index = 0;
}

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

f32 func_002DBA60(RandomTable *state, u32 i1, u32 i2) {
    f64 d1 = (i1 & 0xFFFFFF) / (f64)0xFFFFFF;
    f64 d2 = (i2 & 0xFFFFFF) / (f64)0xFFFFFF;
    return sqrt(log(d1) * -2.0) * sin(d2 * 6.283184);
}

f32 func_002DBB68(RandomTable *state, f32 d1, f32 d2) {
    return ee_sqrt_scalar_a2(logf(d1) * -2.0) * sinf(d2 * 6.283184);
}
}
