#include "okanoyo/okmain.h"

typedef struct { // 0xD0
    ZAKO_BORN zgene;
    sceVu0FVECTOR fpos;
    sceVu0FVECTOR fang;
    sceVu0FVECTOR fofs;
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR tang;
    sceVu0FVECTOR tofs;
    sceVu0FVECTOR pdiv;
    sceVu0FVECTOR adiv;
    sceVu0FVECTOR fdir;
    sceVu0FVECTOR tdir;
    f32 retdiv;
    s32 mode;
    s16 index;
    s16 pad;
    s32 set;
    s32 time0;
    s32 time1;
    s32 time2;
    s32 time3;
} MISC_CAM01;

typedef struct {
    u8 unk00[0xA8];
    MISC_CAM01 *misc_cam01;
    u8 unkAC[0x34];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkDistOutCheckXZ(OBJWORK *objw, s64 dis);
extern s32 OkDistOutCheckY(OBJWORK *objw, s64 dis);
extern OBJWORK *OkGetOBJWORKIDS(s16 stat0, s16 index, s32 start, s32 *next);
extern s16 OkMiscPoseCheck(s32 start, s32 nbake, OBJWORK *objw);
extern void OkPoseMisc(OBJWORK *objw, s16 bakeid);
extern void CamCCDCorePos(f32 *spd, f32 *base, f32 *dir, f32 *ofs);
extern void CamCCDCoreAng1(f32 *spd, f32 *dir);

// M_Cam01
void func_001D7408(OBJWORK *objw) {
    MISC_CAM01 *tbl = &tekidata.misc_cam01[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    s32 i = 0;
    OBJWORK *oya;
    f32 dz;

    objw->reg4 = (s32)OkGetOBJWORKIDS(3, tbl->index, i, &i);
    if (!objw->reg4) {
        if (OkDistOutCheckXZ(objw, zakow->xzdis) >= 0) {
            OkDistOutCheckY(objw, zakow->ydis);
        }
        return;
    }
    objw->reg5 = 0;
    if ((objw->reg2 = OkMiscPoseCheck(tbl->zgene.bake, tbl->zgene.nbake, objw)) != -1) {
        OkPoseMisc(objw, objw->reg2);
        // The reload after OkPoseMisc at 0x001D74B8 uses a 0x80 stride instead of 0xD0.
        tbl = (MISC_CAM01 *)((u8 *)tekidata.misc_cam01 + objw->option * 0x80);
        objw->reg6 = 0;
    }

    if (((OBJWORK *)objw->reg4)->reg5 == 2) {
        objw->bun0 = 4;
    }
    if (((OBJWORK *)objw->reg4)->reg5 == 1) {
        objw->bun0 = 2;
    }

    oya = (OBJWORK *)objw->reg4;
    switch (objw->bun0) {
        case 0:
            objw->bun0 = 1;
            objw->reg2 = 0;
            okCwork.preflag = 0;
            // fall through
        case 1:
            objw->reg6 = 0;
            break;
        case 2:
            okCwork.time0 = tbl->time0;
            okCwork.time1 = tbl->time1;
            okCwork.time2 = tbl->time2;
            okCwork.time3 = tbl->time3;
            okCwork.camSetFlag = tbl->set;
            if (tbl->retdiv != 0.0f) {
                okCwork.retdiv = tbl->retdiv;
            } else {
                okCwork.retdiv = 16.0f;
            }
            if (tbl->set & 0x100) {
                COPYVECTOR(okCwork.fpos, tbl->fpos);
            }
            if (tbl->set & 0x200) {
                COPYVECTOR(okCwork.fang, tbl->fang);
            }
            if (tbl->set & 0x800) {
                COPYVECTOR(okCwork.tpos, tbl->tpos);
            }
            if (tbl->set & 0x1000) {
                COPYVECTOR(okCwork.tang, tbl->tang);
            }
            if (tbl->set & 0x4000) {
                COPYVECTOR(okCwork.posdiv, tbl->pdiv);
            }
            if (tbl->set & 0x8000) {
                COPYVECTOR(okCwork.angdiv, tbl->adiv);
            }
            if (tbl->set & 0x400) {
                COPYVECTOR(okCwork.fofs, tbl->fofs);
            }
            if (tbl->set & 0x2000) {
                COPYVECTOR(okCwork.tofs, tbl->tofs);
            }
            if (tbl->set & 0x10000) {
                COPYVECTOR(okCwork.fdir, tbl->fdir);
            } else {
                SETVECTOR(okCwork.fdir, 0.0f, 0.0f, 0.0f, 0.0f);
            }
            if (tbl->set & 0x20000) {
                COPYVECTOR(okCwork.tdir, tbl->tdir);
            } else {
                SETVECTOR(okCwork.tdir, 0.0f, 0.0f, 0.0f, 0.0f);
            }

            okCwork.ftz = okCwork.fofs[2];
            if (tbl->mode == 17 && (tbl->set & 0x10400)) {
                CamCCDCorePos(oya->spd, oya->posi, okCwork.fdir, okCwork.fofs);
                COPYVECTOR(okCwork.fpos, okCwork.getpos);
                CamCCDCoreAng1(oya->spd, okCwork.fdir);
                COPYVECTOR(okCwork.fang, okCwork.getang);
                okCwork.camSetFlag |= 0x300;
            }

            NORMRAD(okCwork.fang[0]);
            NORMRAD(okCwork.fang[1]);
            NORMRAD(okCwork.fang[2]);
            if (okCwork.camSetFlag & 0x100) {
                okCwork.fpspd[0] = (okCwork.fpos[0] - GameGbl.cam.posi[0]) / tbl->time1;
                okCwork.fpspd[1] = (okCwork.fpos[1] - GameGbl.cam.posi[1]) / tbl->time1;
                okCwork.fpspd[2] = (okCwork.fpos[2] - GameGbl.cam.posi[2]) / tbl->time1;
            }
            if (okCwork.camSetFlag & 0x200) {
                okCwork.faspd[0] = (okCwork.fang[0] - GameGbl.cam.ang[0]) / tbl->time1;
                okCwork.faspd[1] = (okCwork.fang[1] - GameGbl.cam.ang[1]) / tbl->time1;
                okCwork.faspd[2] = (okCwork.fang[2] - GameGbl.cam.ang[2]) / tbl->time1;
            }
            okCwork.time = tbl->time0;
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
                case 17:
                    okCwork.camJobMode = 17;
                    break;
                case 18:
                    okCwork.camJobMode = 18;
                    break;
            }
            objw->reg5 = 1;
            okCwork.trgptr = (OBJWORK *)&objw->reg5;
            objw->bun0 = 3;
            // fall through
        case 3:
            if (objw->reg6 == tbl->time2) {
                okCwork.ospd[0] = (okCwork.tofs[0] - okCwork.fofs[0]) / tbl->time3;
                okCwork.ospd[1] = (okCwork.tofs[1] - okCwork.fofs[1]) / tbl->time3;
                dz = fabs(okCwork.tofs[2]);
                okCwork.ospd[2] = (dz - okCwork.fofs[2]) / tbl->time3;
                okCwork.dspd[0] = (okCwork.tdir[0] - okCwork.fdir[0]) / tbl->time3;
                okCwork.dspd[1] = (okCwork.tdir[1] - okCwork.fdir[1]) / tbl->time3;
                okCwork.dspd[2] = (okCwork.tdir[2] - okCwork.fdir[2]) / tbl->time3;
                okCwork.time += tbl->time2;
            }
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
