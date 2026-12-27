#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"

typedef struct {
    sceVu0FVECTOR beam_pos;
    sceVu0FVECTOR beam_vec;
    sceVu0IVECTOR col;
    sceVu0IVECTOR target;
    f32 beam_len;
    f32 beam_wid;
    u8 unk48[8];
    s32 time;
} htKingAttackData;

#define KING(objw) ((htKingAttackData *)(objw)->work)

extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern void abDrawLaserA3(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color,
                          f32 wid, f32 len, s32 flare, f32 priority);
extern s32 htHitCheckPntLineRetVec(sceVu0FVECTOR pnt, sceVu0FVECTOR pos, sceVu0FVECTOR vec,
                                   f32 len, f32 wid, sceVu0FVECTOR rvec);
extern void htHitCheckBeamBit(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 wid);

void htSetKingAttackBeam(sceVu0FVECTOR pos, sceVu0FVECTOR tar, f32 len, f32 wid) {
    sceVu0IVECTOR colors[] = {
        {128, 32, 32, 128}, {32, 128, 32, 128}, {32, 32, 128, 128}, {128, 128, 32, 128},
        {32, 128, 128, 128}, {128, 32, 128, 128}, {128, 128, 128, 128}, {128, 32, 32, 128}
    };
    sceVu0IVECTOR col;
    sceVu0IVECTOR target;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR org;
    OBJWORK *objw;
    s32 i, index;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL) {
        return;
    }
    objw->stat0 = 7;
    objw->stat1 = 42;
    objw->bun0 = 1;
    sceVu0SubVector(vec, tar, pos);
    vec[1] = 0.0f;
    sceVu0Normalize(vec, vec);
    sceVu0CopyVector(KING(objw)->beam_vec, vec);
    org[0] = vec[0] * 150.0f + pos[0];
    org[1] = vec[1] * 150.0f + pos[1] - 60.0f;
    org[2] = vec[2] * 150.0f + pos[2];
    sceVu0CopyVector(KING(objw)->beam_pos, org);
    KING(objw)->beam_len = len;
    KING(objw)->beam_wid = wid;
    KING(objw)->beam_len = 500.0f;
    KING(objw)->beam_wid = 15.0f;
    KING(objw)->time = (htGetRand() & 255) + 400;
    index = htGetRand() & 7;
    COPYVECTOR(target, colors[index]);
    SETVECTOR(col, 0, 0, 0, 0);
    for (i = 0; i < 4; i++) {
        KING(objw)->col[i] = col[i];
        KING(objw)->target[i] = target[i];
    }
}

void htDrawKingAttackBeam(OBJWORK *objw) {
}

void htDrawEffKingAttackBeam(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR col;
    // The retail frame leaves 0x40 bytes after col before the saved s0.
    // A matrix is inferred from the rotation in the adjacent beam setup.
    sceVu0FMATRIX mat;
    s32 i;

    sceVu0CopyVector(pos, KING(objw)->beam_pos);
    sceVu0CopyVector(vec, KING(objw)->beam_vec);
    for (i = 0; i < 4; i++) {
        col[i] = KING(objw)->col[i];
    }
    abDrawLaserA3(pos, vec, col, KING(objw)->beam_wid, KING(objw)->beam_len, 1, 0.0f);
}

void htSetKingAttackBeam3(sceVu0FVECTOR pos, sceVu0FVECTOR tar, f32 len, f32 wid) {
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;
    f32 ang;

    htSetKingAttackBeam(pos, tar, 400.0f, 20.0f);
    ang = (htGetRand() & 15) * M_TWOPIf / 16.0f;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, ang);
    htRotTrans(vec, mat, tar);
    htSetKingAttackBeam(pos, vec, 400.0f, 20.0f);
    ang = (htGetRand() & 15) * M_TWOPIf / 16.0f;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, ang);
    htRotTrans(vec, mat, tar);
    htSetKingAttackBeam(pos, vec, 400.0f, 20.0f);
}

s32 htFadeColor(OBJWORK *objw) {
    sceVu0IVECTOR col;
    sceVu0IVECTOR target;
    s32 i, diff, step;
    s32 remaining;

    for (i = 0; i < 4; i++) {
        col[i] = KING(objw)->col[i];
        target[i] = KING(objw)->target[i];
    }
    remaining = 4;
    for (i = 0; i < 4; i++) {
        diff = target[i] - col[i];
        if (diff != 0) {
            step = 1;
            if (diff < 0) {
                step = -1;
            }
            col[i] += step;
        } else {
            remaining--;
        }
    }
    for (i = 0; i < 4; i++) {
        KING(objw)->col[i] = col[i];
    }
    return remaining == 0;
}

void htKingAttackInit(OBJWORK *objw) {
    objw->dreff = htDrawEffKingAttackBeam;
    objw->bun0++;
}

void htKingAttackMainInit(OBJWORK *objw) {
    objw->bun0++;
}

void htKingAttackMain(OBJWORK *objw) {
    s32 i;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR rvec;
    OBJWORK *klo;

    if (--KING(objw)->time == -1) {
        for (i = 0; i < 4; i++) {
            KING(objw)->target[i] = 0;
        }
        objw->bun0 = 4;
    }
    if (htFadeColor(objw)) {
        klo = GameGbl.klonoa;
        pos[0] = klo->posi[0];
        pos[1] = klo->posi[1] - 32.0f;
        pos[2] = klo->posi[2];
        if (htHitCheckPntLineRetVec(pos, KING(objw)->beam_pos, KING(objw)->beam_vec,
                                    KING(objw)->beam_len, KING(objw)->beam_wid, rvec) == 1) {
            GetMichiVec(&klo->rtw, vec);
            sceVu0Normalize(vec, vec);
            if (sceVu0InnerProduct(vec, rvec) < 0.0f) {
                klo->hitram |= 2;
            } else {
                klo->hitram |= 1;
            }
        }
        htHitCheckBeamBit(objw, KING(objw)->beam_pos, KING(objw)->beam_vec,
                          KING(objw)->beam_len, KING(objw)->beam_wid);
    }
}

void htKingAttackMainEnd(OBJWORK *objw) {
    if (htFadeColor(objw)) {
        objw->bun0 = 5;
    }
}

void htKingAttackDelInit(OBJWORK *objw) {
    objw->bun0++;
}

void htKingAttackDel(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

void htKingAttackNull(OBJWORK *objw) {
}

void htKingAttack(OBJWORK *objw) {
    static void (*sub[])(OBJWORK *) = {
        htKingAttackNull, htKingAttackInit, htKingAttackMainInit, htKingAttackMain,
        htKingAttackMainEnd, htKingAttackDelInit, htKingAttackDel
    };

    sub[objw->bun0](objw);
}

s32 htDeleteHtKingAttack(void) {
    OBJWORK *objw;
    s32 next = 0;

    while ((objw = OkGetOBJWORKD(7, 42, next, &next)) != NULL) {
        objw->bun0 = 4;
    }
    return 0;
}
