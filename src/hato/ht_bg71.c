#include "ht_bcommon.h"
#include "harada/hr_mapdr.h"
#include <math.h>

// The neighbouring retail dispatch tables at 0x00337218 and 0x00337228
// select the flare and the VPO backgrounds used by htBG71Scroll.
typedef struct {
    VPOINFO *vpo;
    s32 kind;
    s32 spawned;
    s32 unk0C;
    f32 rot_y;
    f32 speed;
    f32 end_z;
    f32 distance;
    sceVu0FVECTOR scale;
    sceVu0FMATRIX matrix;
} HT_BG71_OBJ;

typedef struct {
    u8 pad00[0xC0];
    sceVu0FVECTOR scroll;
    sceVu0FVECTOR interval;
} HT_BG71_SCROLL;

#define BG(objw) ((HT_BG71_OBJ *)(objw)->work)
#define SCROLL(objw) ((HT_BG71_SCROLL *)(objw)->work)

extern void (*htBoss71BGTbl[])(OBJWORK *);
extern void (*htBG71ObjTbl[])(OBJWORK *);
extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);

static OBJWORK *func_0012EE10(sceVu0FVECTOR pos);
static OBJWORK *htSetBG71ObjBG(sceVu0FVECTOR pos, s32 kind);

void htDrawEffBoss71BG(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;

    c0[0] = 255;
    c0[1] = 0;
    c0[2] = 0;
    c0[3] = 255;
    c1[0] = 255;
    c1[1] = 255;
    c1[2] = 255;
    c1[3] = 0;
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, 10.0f, c0, c1, 0.0f);
}

void htBoss71BGInit(OBJWORK *objw) {
    objw->dreff = htDrawEffBoss71BG;
    objw->bun0++;
}

void htBoss71BGMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->spd[2] = -(klo->spd[2] * 2.0f);
    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] < klo->posi[2] - 500.0f) {
        objw->bun0++;
    }
}

void htBoss71BGEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

void htBoss71BGNull(OBJWORK *objw) {
}

void htBoss71BG(OBJWORK *objw) {
    htBoss71BGTbl[objw->bun0](objw);
}

void htBG71Scroll(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR pos;
    f32 radius;
    f32 angle;

    SCROLL(objw)->scroll[0] += klo->spd[2];
    SCROLL(objw)->scroll[1] += klo->spd[2];
    SCROLL(objw)->scroll[2] += klo->spd[2] * 6.0f;
    if (SCROLL(objw)->scroll[0] > SCROLL(objw)->interval[0]) {
        SCROLL(objw)->scroll[0] -= SCROLL(objw)->interval[0];
        radius = (htGetRand() & 127) * 0.1f + 350.0f;
        angle = (htGetRand() & 127) * (3.141592f / 64.0f) - 3.141592f;
        pos[0] = radius * sinf(angle);
        pos[1] = radius * cosf(angle);
        pos[2] = 10000.0f;
        if (!(htGetRand() & 3)) {
            func_0012EE10(pos);
        }
    }
    if (SCROLL(objw)->scroll[1] > SCROLL(objw)->interval[1]) {
        SCROLL(objw)->scroll[1] -= SCROLL(objw)->interval[1];
        pos[0] = 0.0f;
        pos[1] = 0.0f;
        pos[2] = 10000.0f;
        htSetBG71ObjBG(pos, htGetRand() & 1);
    }
}

static OBJWORK *func_0012EE10(sceVu0FVECTOR pos) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    // Both BG71 allocation failures branch straight to the epilogue. The callers ignore the result.
    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 0x1F;
    objw->bun0 = 1;
    BG(objw)->vpo = hrget_vpoinfo(0);
    BG(objw)->speed = 10.0f;
    BG(objw)->end_z = -1000.0f;
    objw->reg7 = 1;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    return objw;
}

static OBJWORK *htSetBG71ObjBG(sceVu0FVECTOR pos, s32 kind) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 0x1F;
    objw->bun0 = 3;
    sceVu0CopyVector(objw->posi, pos);
    BG(objw)->distance = 0.0f;
    switch (kind) {
        case 0:
            BG(objw)->vpo = hrget_vpoinfo(6);
            BG(objw)->kind = kind;
            BG(objw)->speed = 2.0f;
            BG(objw)->end_z = -200.0f;
            SETVEC(BG(objw)->scale, 1.0f, 1.0f, 1.0f, 1.0f);
            break;
        case 1:
            BG(objw)->vpo = hrget_vpoinfo(7);
            BG(objw)->kind = kind;
            BG(objw)->speed = 5.0f;
            BG(objw)->end_z = -200.0f;
            SETVEC(BG(objw)->scale, 1.5f, 1.5f, 1.5f, 1.5f);
            break;
        case 2:
        case 6:
            BG(objw)->vpo = hrget_vpoinfo(5);
            BG(objw)->kind = kind;
            BG(objw)->speed = 6.0f;
            BG(objw)->end_z = -2000.0f;
            BG(objw)->spawned = 0;
            SETVEC(BG(objw)->scale, 3.0f, 3.0f, 3.0f, 3.0f);
            break;
        case 3:
            BG(objw)->vpo = hrget_vpoinfo(6);
            BG(objw)->kind = kind;
            BG(objw)->speed = 3.0f;
            BG(objw)->end_z = -200.0f;
            SETVEC(BG(objw)->scale, 1.0f, 1.0f, 1.0f, 1.0f);
            break;
        case 4:
            BG(objw)->vpo = hrget_vpoinfo(7);
            BG(objw)->kind = kind;
            BG(objw)->end_z = -200.0f;
            SETVEC(BG(objw)->scale, 1.5f, 1.5f, 1.5f, 1.5f);
            break;
        case 5:
            BG(objw)->vpo = hrget_vpoinfo(5);
            BG(objw)->kind = kind;
            BG(objw)->speed = 3.0f;
            BG(objw)->end_z = -2000.0f;
            SETVEC(BG(objw)->scale, 3.0f, 3.0f, 3.0f, 3.0f);
            break;
    }
    return objw;
}

OBJWORK *htSetBG27ObjBG(sceVu0FVECTOR pos) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw == NULL) {
        return NULL;
    }
    objw->stat0 = 7;
    objw->stat1 = 0x1F;
    objw->bun0 = 5;
    BG(objw)->vpo = hrget_vpoinfo(0);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    return objw;
}

static void htDrawVpoObj(OBJWORK *objw) {
    // htDrawVpoBit uses the two lighting matrices at sp+0x40 and sp+0x80. Their types here are inferred.
    sceVu0FMATRIX m, nlm, lcm;

    sceVu0MulMatrix(m, GameGbl.wsm, BG(objw)->matrix);
    hrDrawVpoi(m, BG(objw)->vpo, 0);
}

void htBG71ObjInit(OBJWORK *objw) {
    objw->draw = htDrawVpoObj;
    BG(objw)->scale[0] = 1.0f;
    BG(objw)->scale[1] = 1.0f;
    BG(objw)->scale[2] = 1.0f;
    BG(objw)->scale[3] = 1.0f;
    objw->bun0++;
}

void htBG71ObjMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->spd[2] = -(klo->spd[2] * BG(objw)->speed);
    objw->posi[2] += objw->spd[2];
    if (objw->reg7 == 0) {
        objw->rot[0] = htRotateRot(objw->rot[0], 0.03141592f);
        objw->rot[1] = htRotateRot(objw->rot[1], 0.06283184f);
    }
    if (objw->posi[2] < klo->posi[2] + BG(objw)->end_z) {
        objw->bun0 = 7;
    }
    sceVu0UnitMatrix(BG(objw)->matrix);
    sceVu0RotMatrixZ(BG(objw)->matrix, BG(objw)->matrix, objw->rot[2]);
    sceVu0RotMatrixX(BG(objw)->matrix, BG(objw)->matrix, objw->rot[0]);
    sceVu0RotMatrixY(BG(objw)->matrix, BG(objw)->matrix, objw->rot[1]);
    sceVu0TransMatrix(BG(objw)->matrix, BG(objw)->matrix, objw->posi);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[0], BG(objw)->matrix[0], BG(objw)->scale[0]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[1], BG(objw)->matrix[1], BG(objw)->scale[1]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[2], BG(objw)->matrix[2], BG(objw)->scale[2]);
}

void htBG71ObjMain2(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR pos;

    objw->spd[2] = -(klo->spd[2] * BG(objw)->speed);
    objw->posi[2] += objw->spd[2];
    BG(objw)->distance -= objw->spd[2];
    if (objw->posi[2] < klo->posi[2] + BG(objw)->end_z) {
        objw->bun0 = 7;
    }
    if (BG(objw)->kind == 6 && !BG(objw)->spawned && BG(objw)->distance > 3840.0f) {
        sceVu0CopyVector(pos, objw->posi);
        pos[2] += 3840.0f;
        if (pos[2] < 20000.0f) {
            htSetBG71ObjBG(pos, 2);
            pos[2] += 3840.0f;
            htSetBG71ObjBG(pos, 6);
        } else {
            htSetBG71ObjBG(pos, 6);
        }
        BG(objw)->spawned = 1;
    }
    sceVu0UnitMatrix(BG(objw)->matrix);
    sceVu0RotMatrixZ(BG(objw)->matrix, BG(objw)->matrix, objw->rot[2]);
    sceVu0RotMatrixX(BG(objw)->matrix, BG(objw)->matrix, objw->rot[0]);
    sceVu0RotMatrixY(BG(objw)->matrix, BG(objw)->matrix, objw->rot[1]);
    sceVu0TransMatrix(BG(objw)->matrix, BG(objw)->matrix, objw->posi);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[0], BG(objw)->matrix[0], BG(objw)->scale[0]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[1], BG(objw)->matrix[1], BG(objw)->scale[1]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[2], BG(objw)->matrix[2], BG(objw)->scale[2]);
}

void htBG71ObjInit2(OBJWORK *objw) {
    objw->draw = htDrawVpoObj;
    objw->bun0++;
    htBG71ObjMain2(objw);
}

void htBG71ObjInit5(OBJWORK *objw) {
    objw->draw = htDrawVpoObj;
    BG(objw)->scale[0] = 1.0f;
    BG(objw)->scale[1] = 1.0f;
    BG(objw)->scale[2] = 1.0f;
    BG(objw)->scale[3] = 1.0f;
    objw->bun0++;
}

void htBG71ObjMain5(OBJWORK *objw) {
    objw->rot[1] = htRotateRot(objw->rot[1], BG(objw)->rot_y);
    sceVu0UnitMatrix(BG(objw)->matrix);
    sceVu0RotMatrixZ(BG(objw)->matrix, BG(objw)->matrix, objw->rot[2]);
    sceVu0RotMatrixX(BG(objw)->matrix, BG(objw)->matrix, objw->rot[0]);
    sceVu0RotMatrixY(BG(objw)->matrix, BG(objw)->matrix, objw->rot[1]);
    sceVu0TransMatrix(BG(objw)->matrix, BG(objw)->matrix, objw->posi);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[0], BG(objw)->matrix[0], BG(objw)->scale[0]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[1], BG(objw)->matrix[1], BG(objw)->scale[1]);
    sceVu0ScaleVectorXYZ(BG(objw)->matrix[2], BG(objw)->matrix[2], BG(objw)->scale[2]);
}

void htBG71ObjEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

void htBG71ObjNull(OBJWORK *objw) {
}

void htBG71Obj(OBJWORK *objw) {
    htBG71ObjTbl[objw->bun0](objw);
}

void htBG27SetRotY(OBJWORK *objw, s32 angle, s32 frames) {
    if (!angle) {
        BG(objw)->rot_y = 0.0f;
    } else {
        BG(objw)->rot_y = (f32)angle / (f32)frames * -6.283184f;
    }
}

void htBG27SetRotYDef(OBJWORK *objw) {
    objw->rot[1] = 0.0f;
}

void htBG27ObjBGStartSet(s32 opt, s32 opt2) {
    sceVu0FVECTOR pos;
    s32 kind;

    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    htSetBG71ObjBG(pos, opt);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    if (opt2) {
        htSetBG71ObjBG(pos, 6);
    } else {
        htSetBG71ObjBG(pos, opt);
    }
    htSetBG71ObjBG(pos, kind);
}

void htBG27ObjBGStartSet2(s32 opt) {
    sceVu0FVECTOR pos;
    s32 kind;

    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    htSetBG71ObjBG(pos, opt);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);

    kind = htGetRand() & 1;
    pos[2] += 3840.0f;
    htSetBG71ObjBG(pos, opt);
    htSetBG71ObjBG(pos, kind);
}
