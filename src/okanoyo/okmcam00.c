#include "okanoyo/okmain.h"

typedef struct {
    s16 ba_stat;
    s16 ba_option;
    s16 ba_def;
    s16 ba_herootno;
    s16 ba_myrootno;
    s16 ba_gimmno;
    s32 ba_heroot;
    s32 ba_myroot;
    s32 pad1;
    s32 pad2;
    s32 pad3;
} BAKE_PARA;

typedef struct {
    ZAKO_BORN zgene;
    sceVu0FVECTOR fpos;
    sceVu0FVECTOR fang;
    sceVu0FVECTOR pdiv;
    sceVu0FVECTOR adiv;
    sceVu0FVECTOR ofs;
    s32 mode;
    s16 index;
    s16 pad;
    s32 set;
    s32 unk6C;
    f32 retdiv;
    f32 pcodiv;
    u8 unk78[8];
} MISC_CAM00;

typedef struct {
    u8 unk00[0x60];
    BAKE_PARA *bake;
    u8 unk64[0x40];
    MISC_CAM00 *misc_cam00;
    u8 unkA8[0x38];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern OBJWORK *OkGetOBJWORKIDS(s16 stat0, s16 index, s32 start, s32 *next);

s16 OkMiscPoseCheck(s32 start, s32 nbake, OBJWORK *objw) {
    s16 id = -1;
    s32 i;
    BAKE_PARA *bake;

    start = (s8)start;
    nbake = (s8)nbake;
    if (start < 0) {
        return id;
    }
    bake = &tekidata.bake[start];
    for (i = start; i < start + nbake; i++, bake++) {
        if (objw->reg6 >= bake->ba_heroot) {
            id = i;
        }
    }
    return id;
}

void OkPoseMisc(OBJWORK *objw, s16 bakeid) {
    BAKE_PARA *bake;

    if (bakeid < 0 || objw->stat0 != 3) {
        return;
    }
    bake = &tekidata.bake[bakeid];
    objw->stat0 = 3;
    objw->stat1 = bake->ba_stat;
    objw->option = bake->ba_option;
    if (bake->ba_myroot == 1) {
        objw->bun0 = 2;
    }
    if (bake->ba_myroot == 2) {
        objw->bun0 = 1;
    }
}

// M_Cam00
void func_001D70B8(OBJWORK *objw) {
    MISC_CAM00 *tbl = &tekidata.misc_cam00[objw->option];
    s32 i = 0;

    objw->reg4 = (s32)OkGetOBJWORKIDS(3, tbl->index, i, &i);
    if (!objw->reg4) {
        return;
    }
    objw->reg5 = 0;
    if ((objw->reg2 = OkMiscPoseCheck(tbl->zgene.bake, tbl->zgene.nbake, objw)) != -1) {
        OkPoseMisc(objw, objw->reg2);
        tbl = &tekidata.misc_cam00[objw->option];
        objw->reg6 = 0;
    }

    if (((OBJWORK *)objw->reg4)->reg5 == 2) {
        objw->bun0 = 4;
    }
    if (((OBJWORK *)objw->reg4)->reg5 == 1) {
        objw->bun0 = 2;
    }
    if (objw->bun0 > 2 && okCwork.trgptr != (OBJWORK *)&objw->reg5) {
        objw->bun0 = 4;
    }

    switch (objw->bun0) {
        case 0:
            objw->bun0 = 1;
            objw->reg2 = 0;
            // fall through
        case 1:
            objw->reg6 = 0;
            break;
        case 2:
            if (tbl->set & 2) {
                COPYVECTOR(okCwork.fpos, tbl->fpos);
            }
            if (tbl->set & 1) {
                COPYVECTOR(okCwork.fang, tbl->fang);
            }
            if (tbl->set & 8) {
                COPYVECTOR(okCwork.posdiv, tbl->pdiv);
            }
            if (tbl->set & 4) {
                COPYVECTOR(okCwork.angdiv, tbl->adiv);
            }
            if (tbl->set & 16) {
                COPYVECTOR(okCwork.ofs, tbl->ofs);
            }
            if (tbl->retdiv != 0.0f) {
                okCwork.retdiv = tbl->retdiv;
            } else {
                okCwork.retdiv = 16.0f;
            }
            if (tbl->pcodiv != 0.0f) {
                okCwork.pcodiv = tbl->pcodiv;
            } else {
                okCwork.pcodiv = 0.0f;
            }
            switch (tbl->mode) {
                case 2:
                    okCwork.camJobMode = 2;
                    break;
                case 5:
                    okCwork.camJobMode = 1;
                    break;
                case 6:
                    okCwork.camJobMode = 3;
                    break;
            }
            okCwork.camSetFlag = tbl->set;
            objw->reg5 = 1;
            okCwork.trgptr = (OBJWORK *)&objw->reg5;
            objw->bun0 = 3;
            break;
        case 3:
            break;
        case 4:
            objw->reg5 = 2;
            objw->bun0 = 0;
            break;
    }
    if (objw->bun0 == 3) {
        objw->reg6++;
    }
}
