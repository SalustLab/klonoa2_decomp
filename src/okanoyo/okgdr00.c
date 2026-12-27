#include "okanoyo/okgbs.h"
#include "okanoyo/okio.h"
#include "okanoyo/okimain.h"
#include "okanoyo/okmain.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    f32 roty;
    s8 lno;
    s8 unk15;
    s8 type;
    s8 key;
    s16 swid;
    s8 rno;
    s8 muki;
    s16 mcn0;
    s16 mcn1;
} GIMM_DOOR00;

typedef struct {
    u8 unk00[0x98];
    GIMM_DOOR00 *gimm_door00;
    u8 unk9C[0x44];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void OkDrawGeneralTG(OBJWORK *objw);
extern void OkGimInitX(OBJWORK *objw, s32 tekipic);
extern s32 OkgetSwitchFlag2(s32 id);
extern s32 OkgetSwitchFlag(s32 id);
extern s32 OkgetKeyFlag(s32 id);
extern void OkSetKeyUsedID(s32 id);
extern OBJWORK *OkGetKloPtr(void);
extern HERO_WORK *OkGetKloWork(void);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern s32 OkDisappearChk(OBJWORK *objw);

s32 OkGetKeyDoorOpen(void) {
    return OkKeyDoorOpen;
}

void OkSetKeyDoorOpen(s32 id) {
    OkKeyDoorOpen = id;
}

s32 OkGetKeyDoorStat(s32 id) {
    return (okitemKeyusedflag >> id) & 1;
}

// G_Door00
void func_001C9720(OBJWORK *objw) {
    GIMM_DOOR00 *door = &tekidata.gimm_door00[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    GIMWORK *gmw;
    OBJWORK *klo;
    HERO_WORK *klw;
    s32 mcn, rno, open;
    f32 angle;

    if (!objw->bun0) {
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralTG, OkDrawGeneralMirT);
        angle = door->roty != 0.0f ? door->roty / 360.0f * M_TWOPIf : 0.0f;
        NORMRAD(angle);
        SETVECTOR(objw->rot, 0.0f, angle, 0.0f, 1.0f);
        OkGimInitX(objw, zakow->tekipic);
        gmw = (GIMWORK *)objw->gimmick;
        sceVu0UnitMatrix(gmw->hpo_mat);
        sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, angle);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);
        sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
        objw->posi[3] = 1.0f;
        zakow->flag2 = -1;
        objw->bun0 = 1;
        objw->reg0 = door->type;
        objw->reg1 = 0;
        objw->reg2 = 0;
        objw->reg4 = 0;
        open = 0;
        if (door->swid != -1 && OkgetSwitchFlag2(door->swid) == 1) {
            open = 1;
        }
        if (door->key != -1 && OkGetKeyDoorStat(door->key) == 1) {
            open = 1;
        }
        if (open) {
            objw->reg0 = (objw->reg0 + 1) & 1;
            objw->reg1 = 1;
            zakow->motno = 0x80000122;
        } else {
            zakow->motno = 0x80000120;
        }
        OkSetLight(objw, door->lno, door->lno, -1, objw->reg7, objw->posi[1], 1);
    }

    gmw = (GIMWORK *)objw->gimmick;
    if (door->swid != -1 && OkgetSwitchFlag(door->swid) == 1) {
        if (objw->reg1 != 1) {
            OkSeOnReq(objw, 16);
            if (door->type == 1) {
                objw->reg0 = 0;
            }
            objw->reg1 = 1;
            zakow->motno = 0x80000121;
            objw->reg2 = 0;
        } else if (objw->reg2 > 60) {
            if (door->type == 0) {
                objw->reg0 = 1;
            }
        } else {
            objw->reg2++;
        }
    }
    klo = OkGetKloPtr();
    klw = OkGetKloWork();
    mcn = GetMichinori(&klo->rtw) >> 12;
    rno = GetMichiNo(klo->rtw.rtp);
    if (door->key != -1 && OkgetKeyFlag(door->key) == 1 && klw->yuka_hit && !klw->movebox &&
        rno == door->rno && mcn >= door->mcn0 && mcn <= door->mcn1 && klw->buki_muki == door->muki &&
        objw->reg1 != 1 && !objw->reg4) {
        OkSetKeyDoorOpen(door->key);
        objw->reg4 = 1;
    }
    if (door->swid == -1) {
        if (objw->reg2 == 60) {
            okitemKeyID = -1;
            OkSetKeyUsedID(door->key);
            OkSeOnReq(objw, 16);
            if (door->type == 1) {
                objw->reg0 = 0;
            }
            zakow->motno = 0x80000121;
        }
        if (objw->reg2 > 120) {
            if (door->type == 0) {
                objw->reg0 = 1;
            }
            objw->reg1 = 1;
        }
        if (objw->reg4 == 1) {
            objw->reg2++;
        }
    }

    OkZMot(objw, zakow->tekipic);
    OkZSe(objw, zakow->tekipic);
    if (objw->reg0) {
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.0f);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.0f);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.0f);
    } else {
        angle = door->roty != 0.0f ? door->roty / 360.0f * M_TWOPIf : 0.0f;
        sceVu0UnitMatrix(gmw->hpo_mat);
        sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, angle);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);
        sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    }

    zakow->flag2 = OkZakoPoseCheck(door->zgene.bake, door->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        OkKillObj(objw, NULL);
    }
}
