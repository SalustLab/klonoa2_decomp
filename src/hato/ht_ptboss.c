#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/init.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    u8 pad00[4];
    OBJWORK *pt;
    s32 unk08;
    s32 f_game_boss;
    sceVu0FVECTOR pup_pos;
    sceVu0FVECTOR pup_rot;
    s32 restart_bun;
    s32 restart_damage;
    s32 f_meter;
    s32 f_momet;
    s32 saved;
    s32 f_boss_ed;
    s32 rno;
    s32 mcn;
    s32 f_pup_eff;
    s32 unk54;
    s32 unk58;
    s32 bun1;
    f32 ypos;
    u8 pad64[0x1c];
    s32 unk80;
} HT_GBL_BOSS;

typedef struct {
    u32 unk00;
    SFXOBJ *sfx[3];
    u8 pad10[0x10];
    f32 weight;
    f32 angle;
} HT_PT_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjPtBossTbl[])(OBJWORK *);
extern void htDrawModelPt(OBJWORK *objw, SFXOBJ *sfx, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 scale, s32 condition);
extern void htDrawModelPt2(OBJWORK *objw, SFXOBJ *sfx, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 scale, s32 condition);
extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);

#define PT(objw) ((HT_PT_BOSS *)(objw)->work)

void htDrawPtBoss23(OBJWORK *objw) {
    htDrawModelPt2(objw, PT(objw)->sfx[0], objw->posi, objw->rot, 1.0f, 1);
    SetSfxVariationClut(PT(objw)->sfx[1], 0, 1, PT(objw)->weight);
    htDrawModelPt2(objw, PT(objw)->sfx[1], objw->posi, objw->rot, 1.0f, 1);
    htDrawModelPt2(objw, PT(objw)->sfx[2], objw->posi, objw->rot, 1.0f, 1);
}

void htDrawEffPtBoss23(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;

    c0[0] = 255;
    c0[1] = 255;
    c0[2] = 255;
    c0[3] = 128;
    c1[0] = 32;
    c1[1] = 32;
    c1[2] = 128;
    c1[3] = 0;
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, 100.0f, c0, c1, -50.0f);
}

void htSetPtBoss23(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    objw->stat0 = 7;
    objw->stat1 = 0x20;
    objw->bun0 = 2;
    PT(objw)->sfx[0] = GetSfxObjectData(0x3A6);
    SetObjClipFlag(PT(objw)->sfx[0], 0);
    SetActIp(PT(objw)->sfx[0], 1);
    PT(objw)->sfx[1] = GetSfxObjectData(0x3A7);
    SetObjClipFlag(PT(objw)->sfx[1], 0);
    SetActIp(PT(objw)->sfx[1], 1);
    PT(objw)->sfx[2] = GetSfxObjectData(0x387);
    SetObjClipFlag(PT(objw)->sfx[2], 0);
    SetActIp(PT(objw)->sfx[2], 1);
    SetActIp(PT(objw)->sfx[0], 2);
    SetActIp(PT(objw)->sfx[2], 2);
    objw->draw = htDrawPtBoss23;
    objw->dreff = htDrawEffPtBoss23;
    sceVu0CopyVector(objw->posi, pos);
    sceVu0CopyVector(objw->rot, rot);
}

void htDrawPtBoss08(OBJWORK *objw) {
    htDrawModelPt(objw, PT(objw)->sfx[0], objw->posi, objw->rot, 1.9250001f, 1);
}

void htSetPtBoss08(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    objw->stat0 = 7;
    objw->stat1 = 0x20;
    objw->bun0 = 1;
    PT(objw)->sfx[0] = GetSfxObjectData(0x391);
    SetObjClipFlag(PT(objw)->sfx[0], 0);
    SetActIp(PT(objw)->sfx[0], 1);
    SetActIp(PT(objw)->sfx[0], 5);
    objw->draw = htDrawPtBoss08;
    sceVu0CopyVector(objw->posi, pos);
    sceVu0CopyVector(objw->rot, rot);
}

void htDrawPtBoss24(OBJWORK *objw) {
    htDrawModelPt2(objw, PT(objw)->sfx[0], objw->posi, objw->rot, objw->freg0, 1);
}

void htSetPtBoss24(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    objw->stat0 = 7;
    objw->stat1 = 0x20;
    objw->bun0 = 3;
    PT(objw)->sfx[0] = GetSfxObjectData(0x392);
    SetObjClipFlag(PT(objw)->sfx[0], 0);
    SetActIp(PT(objw)->sfx[0], 1);
    objw->freg0 = 0.0f;
    objw->draw = htDrawPtBoss24;
    sceVu0CopyVector(objw->posi, pos);
    sceVu0CopyVector(objw->rot, rot);
}

void htDrawPtBoss21(OBJWORK *objw) {
    htDrawModelPt2(objw, PT(objw)->sfx[0], objw->posi, objw->rot, 1.0f, 1);
}

void htSetPtBoss21(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    objw->stat0 = 7;
    objw->stat1 = 0x20;
    objw->bun0 = 4;
    PT(objw)->sfx[0] = GetSfxObjectData(0x35C);
    SetObjClipFlag(PT(objw)->sfx[0], 0);
    SetActIp(PT(objw)->sfx[0], 2);
    sceVu0CopyVector(objw->posi, pos);
    sceVu0CopyVector(objw->rot, rot);
}

OBJWORK *htSetPtBoss(s32 id, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    OBJWORK *objw;

    if (!ht_g_boss) {
        return NULL;
    }
    objw = htGetObjworkMem(0x100);
    if (!objw) {
        return NULL;
    }
    ht_g_boss->f_game_boss = 0;
    ht_g_boss->f_pup_eff = 0;
    switch (id) {
        /* Separate cases preserve the jump table at 0x003EB410. */
        case 71:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 72:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 73:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 74:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 80:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 81:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 82:
            htSetPtBoss08(objw, pos, rot);
            break;
        case 27:
            ht_g_boss->f_pup_eff |= 2;
            goto boss21;
        case 136:
            ht_g_boss->f_pup_eff |= 4;
            goto boss21;
        case 28:
            ht_g_boss->f_pup_eff |= 1;
            /* fall through */
        case 135:
        boss21:
            htSetPtBoss21(objw, pos, rot);
            sceVu0CopyVector(ht_g_boss->pup_pos, objw->posi);
            sceVu0CopyVector(ht_g_boss->pup_rot, objw->rot);
            ht_g_boss->f_game_boss = 1;
            break;
        case 60:
            htSetPtBoss23(objw, pos, rot);
            break;
        case 86:
            htSetPtBoss24(objw, pos, rot);
            break;
        default:
            objw = NULL;
            break;
    }
    ht_g_boss->pt = objw;
    return objw;
}

void htLocatePtBoss(s32 id, sceVu0FVECTOR pos, sceVu0FVECTOR rot) {
    OBJWORK *objw = ht_g_boss->pt;

    if (!objw) {
        return;
    }
    sceVu0CopyVector(ht_g_boss->pup_pos, pos);
    sceVu0CopyVector(ht_g_boss->pup_rot, rot);
    if (!ht_g_boss->f_game_boss) {
        sceVu0CopyVector(objw->posi, pos);
        sceVu0CopyVector(objw->rot, rot);
    }
}

void htDeletePtBoss(s32 id) {
    OBJWORK *objw = ht_g_boss->pt;
    s32 i;

    if (objw) {
        if (ht_g_boss->f_game_boss == 1) {
            ht_g_boss->f_game_boss = 0;
            return;
        }
        for (i = 0; i < 3; i++) {
            if (PT(objw)->sfx[i]) {
                EraseSfxObject(PT(objw)->sfx[i]);
            }
        }
        htDeleteObjwork(objw);
    }
}

void htPtBoss08(OBJWORK *objw) {
}

void htPtBoss23(OBJWORK *objw) {
    PT(objw)->angle = htRotateRot(PT(objw)->angle, 0.0785398f);
    PT(objw)->weight = (sinf(PT(objw)->angle) + 1.0f) * 0.5f;
}

void htPtBoss24(OBJWORK *objw) {
    objw->freg0 += 1.0f / 64.0f;
    if (objw->freg0 > 1.0f) {
        objw->freg0 = 1.0f;
    }
}

void htPtBoss21(OBJWORK *objw) {
}

void htPtBossNull(OBJWORK *objw) {
}

void htPtBoss(OBJWORK *objw) {
    ObjPtBossTbl[objw->bun0](objw);
}

void hrRestartBossSave(OBJWORK *objw, s32 damage) {
    OBJWORK *klo;
    s32 mcn;

    if (ht_g_boss->restart_bun != objw->bun0) {
        klo = GameGbl.klonoa;
        if (!ht_g_boss->saved) {
            ht_g_boss->saved = 1;
            ht_g_boss->rno = klo->rtw.rtn;
            mcn = GetMichinori(&klo->rtw) >> 12;
            ht_g_boss->mcn = mcn;
            ht_g_boss->ypos = klo->posi[1];
            ht_g_boss->bun1 = klo->bun1;
        }
        OkSaveforReStart(ht_g_boss->rno, ht_g_boss->mcn, ht_g_boss->ypos, ht_g_boss->bun1, 0);
        ht_g_boss->restart_bun = objw->bun0;
        ht_g_boss->restart_damage = damage;
    }
}

void htRestartBossLoad(OBJWORK *objw, s32 *damage) {
    if (ht_g_boss->restart_bun) {
        objw->bun0 = ht_g_boss->restart_bun;
        *damage = ht_g_boss->restart_damage;
    }
}

void htRetryBossSet(void) {
    if (ht_g_boss) {
        ht_g_boss->f_meter = 0;
        ht_g_boss->unk08 = 0;
        ht_g_boss->unk80 = 0;
        ht_g_boss->restart_bun = 0;
        ht_g_boss->saved = 0;
        ht_g_boss->f_boss_ed = 0;
        ht_g_boss->unk54 = 0;
        ht_g_boss->unk58 = 0;
    }
}
