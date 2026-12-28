#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    SFXOBJ *sfx_item;
    s32 rt_max;
    s32 counter;
    s32 f_get;
    s32 me_item;
    s32 rt_spd;
    s32 pad18;
    f32 hit_range;
    f32 fall_g;
    f32 item_scale;
    f32 roty;
    f32 roty_def;
    sceVu0FVECTOR scale;
} htItemData;

typedef struct {
    u8 pad00[0x3C];
    s32 f_momet;
    u8 pad40[0x18];
    s32 f_1up_coin;
} HT_GBL_BOSS;

#define ITEM(objw) ((htItemData *)(objw)->work)

extern HT_GBL_BOSS *ht_g_boss;
extern void htDrawModelScale(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, sceVu0FVECTOR scale, s32 cnd);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern s32 htHitCheckKlonoaMe2(sceVu0FVECTOR pos, f32 range);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void abSetItemptclA(sceVu0FVECTOR pos, f32 rot, s32 type, s32 count);

void htSetItem(void) {
    OBJWORK *objw;
    OBJWORK *klo;
    s32 mcn;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL) {
        return;
    }

    klo = GameGbl.klonoa;
    objw->stat0 = 7;
    objw->stat1 = 20;
    objw->bun0 = 1;
    ITEM(objw)->sfx_item = GetSfxObjectData(656);
    SetObjClipFlag(ITEM(objw)->sfx_item, 0);
    SetActIp(ITEM(objw)->sfx_item, 1);
    SetRouteNo(&objw->rtw, 0);
    ITEM(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    mcn = GetMichinori(&klo->rtw);
    mcn += ITEM(objw)->rt_max / 2;
    if (mcn > ITEM(objw)->rt_max) {
        mcn -= ITEM(objw)->rt_max;
    }
    SetMichinori(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] -= 20.0f;
    ITEM(objw)->fall_g = 0.5f;
    ITEM(objw)->counter = 600;
    ITEM(objw)->f_get = 0;
    ITEM(objw)->me_item = 1;
    ITEM(objw)->hit_range = 40.0f;
    ITEM(objw)->scale[0] = 1.0f;
    ITEM(objw)->scale[1] = 1.0f;
    ITEM(objw)->scale[2] = 1.0f;
}

void htSetItemHeart2(sceVu0FVECTOR pos) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL) {
        return;
    }

    objw->stat0 = 7;
    objw->stat1 = 20;
    objw->bun0 = 4;
    ITEM(objw)->sfx_item = GetSfxObjectData(656);
    SetObjClipFlag(ITEM(objw)->sfx_item, 0);
    SetActIp(ITEM(objw)->sfx_item, 1);
    ITEM(objw)->fall_g = 0.5f;
    ITEM(objw)->counter = 600;
    ITEM(objw)->f_get = 0;
    ITEM(objw)->me_item = 1;
    ITEM(objw)->hit_range = 80.0f;
    ITEM(objw)->scale[0] = 2.0f;
    ITEM(objw)->scale[1] = 2.0f;
    ITEM(objw)->scale[2] = 2.0f;
    sceVu0CopyVector(objw->posi, pos);
}

void htSetItemHeart3(sceVu0FVECTOR pos) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL) {
        return;
    }

    objw->stat0 = 7;
    objw->stat1 = 20;
    objw->bun0 = 4;
    ITEM(objw)->sfx_item = GetSfxObjectData(656);
    SetObjClipFlag(ITEM(objw)->sfx_item, 0);
    SetActIp(ITEM(objw)->sfx_item, 1);
    ITEM(objw)->fall_g = 0.5f;
    ITEM(objw)->counter = 600;
    ITEM(objw)->f_get = 0;
    ITEM(objw)->me_item = 1;
    ITEM(objw)->hit_range = 80.0f;
    ITEM(objw)->scale[0] = 1.0f;
    ITEM(objw)->scale[1] = 1.0f;
    ITEM(objw)->scale[2] = 1.0f;
    sceVu0CopyVector(objw->posi, pos);
}

static void htSetItemCoin(sceVu0FVECTOR pos) {
    OBJWORK *objw;

    if (ht_g_boss == NULL || ht_g_boss->f_momet == 1) {
        return;
    }
    objw = htGetObjworkMem(0x100);
    if (objw == NULL) {
        return;
    }

    objw->stat0 = 7;
    objw->stat1 = 20;
    objw->bun0 = 4;
    ITEM(objw)->sfx_item = GetSfxObjectData(658);
    SetObjClipFlag(ITEM(objw)->sfx_item, 0);
    SetActIp(ITEM(objw)->sfx_item, 1);
    SetRouteNo(&objw->rtw, 0);
    ITEM(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] -= 20.0f;
    ITEM(objw)->fall_g = 0.5f;
    ITEM(objw)->counter = 900;
    ITEM(objw)->f_get = 0;
    ITEM(objw)->me_item = 2;
    ITEM(objw)->hit_range = 40.0f;
    ITEM(objw)->scale[0] = 1.5f;
    ITEM(objw)->scale[1] = 1.5f;
    ITEM(objw)->scale[2] = 1.5f;
    pos[1] -= 40.0f;
    sceVu0CopyVector(objw->posi, pos);
}

void htSetItemCoinRouteCircle(void) {
    sceVu0FVECTOR pos;
    RT_WRK rtw;
    OBJWORK *klo;
    s32 lives;
    s32 coins;
    s32 mcn;
    s32 len;
    s32 dir;
    s32 offset;
    s32 target;

    if (ht_g_boss->f_1up_coin >= 2) {
        return;
    }
    lives = GameGbl.kloZanki[0];
    if (lives >= 3) {
        return;
    }
    klo = GameGbl.klonoa;
    mcn = GetMichinori(&klo->rtw);
    coins = ht_g_boss->f_1up_coin;
    SetRouteNo(&rtw, klo->rtw.rtn);
    len = GetRouteLength(rtw.rtp) << 12;
    dir = (htGetRand() & 1) ? -1 : 1;
    offset = dir * (len / 8);
    target = mcn + offset;
    if (target > len) {
        target -= len;
    }
    if (target < 0) {
        target += len;
    }
    SetMichinori(&rtw, target);
    MichiPosi(&rtw, pos);
    htSetItemCoin(pos);
    if (coins + 1 < 2 && lives < 2) {
        offset = -offset;
        target = mcn + offset;
        if (target > len) {
            target -= len;
        }
        if (target < 0) {
            target += len;
        }
        SetMichinori(&rtw, target);
        MichiPosi(&rtw, pos);
        htSetItemCoin(pos);
    }
}

void htSetItemCoinRoute23(void) {
    sceVu0FVECTOR pos;
    RT_WRK rtw;
    OBJWORK *klo;
    s32 lives;
    s32 coins;
    s32 mcn;
    s32 len;
    s32 offset;
    s32 target;

    if (ht_g_boss->f_1up_coin >= 2) {
        return;
    }
    lives = GameGbl.kloZanki[0];
    if (lives >= 3) {
        return;
    }
    klo = GameGbl.klonoa;
    mcn = GetMichinori(&klo->rtw);
    mcn = 0;
    coins = ht_g_boss->f_1up_coin;
    SetRouteNo(&rtw, klo->rtw.rtn);
    len = GetRouteLength(rtw.rtp) << 12;
    offset = len / 8;
    target = mcn + offset;
    SetMichinori(&rtw, target);
    MichiPosi(&rtw, pos);
    htSetItemCoin(pos);
    if (coins + 1 < 2 && lives < 2) {
        offset = 2 * (len / 8);
        target = mcn + offset;
        SetMichinori(&rtw, target);
        MichiPosi(&rtw, pos);
        htSetItemCoin(pos);
    }
}

void htSetItemCoinRoute24(f32 dz1, f32 dz2) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR base;
    RT_WRK rtw;
    OBJWORK *klo;
    s32 lives;
    s32 coins;

    if (ht_g_boss->f_1up_coin >= 2) {
        return;
    }
    lives = GameGbl.kloZanki[0];
    if (lives >= 3) {
        return;
    }
    klo = GameGbl.klonoa;
    base[0] = 0.0f;
    base[1] = 0.0f;
    base[2] = klo->posi[2];
    coins = ht_g_boss->f_1up_coin;
    sceVu0CopyVector(pos, base);
    pos[2] += dz1;
    htSetItemCoin(pos);
    if (coins + 1 < 2 && lives < 2) {
        sceVu0CopyVector(pos, base);
        pos[2] += dz1 + dz2;
        htSetItemCoin(pos);
    }
}

static void htDrawItem(OBJWORK *objw) {
    htDrawModelScale(objw, ITEM(objw)->sfx_item, objw->posi, objw->rot, ITEM(objw)->scale, 1);
    abSetShadow(objw->posi, ITEM(objw)->sfx_item);
}

static void htDrawEffItem(OBJWORK *objw) {
}

static void htKlonoaGetCheck(OBJWORK *objw) {
    if (ITEM(objw)->f_get == 1 || GameGbl.kloLife[0] == 0) {
        return;
    }
    switch (ITEM(objw)->me_item) {
        case 1:
            if (htHitCheckKlonoaMe2(objw->posi, 40.0f)) {
                s32 num;

                ITEM(objw)->f_get = 1;
                num = GameGbl.kloLife[0];
                num++;
                if (num > 3) {
                    num = 3;
                }
                GameGbl.kloLife[0] = num;
                objw->bun0 = 7;
                htSoundSEKeyOn(0x4B04B01CA00301L, objw->posi, 0, NULL);
            }
            break;
        case 2:
            if (htHitCheckKlonoaMe2(objw->posi, 40.0f)) {
                s32 num;

                ITEM(objw)->f_get = 1;
                num = GameGbl.kloZanki[0];
                num++;
                if (num > 99) {
                    num = 99;
                }
                GameGbl.kloZanki[0] = num;
                objw->bun0 = 7;
                ht_g_boss->f_1up_coin++;
                htSoundSEKeyOn(0x4B04B01CA00306L, objw->posi, 0, NULL);
            }
            break;
    }
}

static void htItemInit(OBJWORK *objw) {
    objw->draw = htDrawItem;
    objw->dreff = htDrawEffItem;
    objw->bun0++;
}

static void htItemMainInit(OBJWORK *objw) {
    s32 dir = (htGetRand() & 1) ? -1 : 1;

    ITEM(objw)->rt_spd = dir * 8192;
    objw->freg0 = objw->posi[1];
    objw->spd[1] = -5.0f;
    objw->bun0++;
}

static void htItemMain(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->rot[1] = htRotateRot(objw->rot[1], 0.03141592f);
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += ITEM(objw)->fall_g;
    if (objw->posi[1] > objw->freg0) {
        objw->posi[1] = objw->freg0;
        objw->spd[1] = -5.0f;
    }
    MichiMove(&objw->rtw, ITEM(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (--ITEM(objw)->counter == -1) {
        objw->bun0 = 11;
    }
}

static void htItemStayInit(OBJWORK *objw) {
    objw->draw = htDrawItem;
    objw->dreff = htDrawEffItem;
    objw->bun0++;
}

static void htItemStayMainInit(OBJWORK *objw) {
    objw->freg0 = objw->posi[1];
    objw->bun0++;
}

static void htItemStayMain(OBJWORK *objw) {
    sceVu0FVECTOR pos; // Inferred from htItemMain and the retail 0x30-byte frame.

    objw->rot[1] = htRotateRot(objw->rot[1], 0.03141592f);
    if (--ITEM(objw)->counter == -1) {
        objw->bun0 = 11;
    }
}

static void htItemGetInit(OBJWORK *objw) {
    abSetItemptclA(objw->posi, 0.0f, 9, 30);
    ITEM(objw)->roty_def = M_PIf / 16.0f;
    ITEM(objw)->roty = ITEM(objw)->roty_def;
    objw->reg0 = 60;
    objw->freg0 = 80.0f;
    objw->bun0++;
}

static void htItemGetWait(OBJWORK *objw) {
    objw->rot[1] = htRotateRot(objw->rot[1], ITEM(objw)->roty);
    ITEM(objw)->roty -= ITEM(objw)->roty_def / objw->freg0;
    if (ITEM(objw)->roty < 0.0f) {
        ITEM(objw)->roty = 0.0f;
    }
    if (objw->reg0-- == 0) {
        ITEM(objw)->roty_def = -M_PIf / 16.0f;
        ITEM(objw)->roty = ITEM(objw)->roty_def;
        objw->reg0 = 30;
        objw->freg0 = 80.0f;
        objw->bun0++;
    }
}

static void htItemGetWait2(OBJWORK *objw) {
    ITEM(objw)->scale[0] += 1.0f / 64.0f;
    ITEM(objw)->scale[1] += 1.0f / 64.0f;
    ITEM(objw)->scale[2] -= 1.0f / 64.0f;
    objw->rot[1] = htRotateRot(objw->rot[1], ITEM(objw)->roty);
    ITEM(objw)->roty -= ITEM(objw)->roty_def / objw->freg0;
    if (ITEM(objw)->roty > 0.0f) {
        ITEM(objw)->roty = 0.0f;
    }
    if (objw->reg0-- == 0) {
        objw->bun0 = 13;
    }
}

static void htItemDelInit(OBJWORK *objw) {
    objw->reg0 = 120;
    objw->bun0++;
}

static void htItemDelWait(OBJWORK *objw) {
    if (objw->reg0 & 1) {
        objw->draw = htDrawItem;
        objw->dreff = htDrawEffItem;
    } else {
        objw->draw = NULL;
        objw->dreff = NULL;
    }
    if (objw->reg0-- == 0) {
        objw->bun0 = 13;
    }
}

static void htItemDel(OBJWORK *objw) {
    EraseSfxObject(ITEM(objw)->sfx_item);
    htDeleteObjwork(objw);
}

static void htItemNull(OBJWORK *objw) {
}

void (*ObjItemTbl[])(OBJWORK *) = {
    htItemNull,
    htItemInit,
    htItemMainInit,
    htItemMain,
    htItemStayInit,
    htItemStayMainInit,
    htItemStayMain,
    htItemGetInit,
    htItemGetWait,
    htItemGetWait2,
    htItemDel,
    htItemDelInit,
    htItemDelWait,
    htItemDel,
};

void htItem(OBJWORK *objw) {
    htKlonoaGetCheck(objw);
    ObjItemTbl[objw->bun0](objw);
}

void htDeleteItem(OBJWORK *objw) {
    htItemDel(objw);
}

void htHeartMoveForStage24(f32 rev_z) {
    OBJWORK *objw;
    s32 next = 0;

    while ((objw = OkGetOBJWORKD(7, 20, next, &next)) != NULL) {
        if (ITEM(objw)->me_item == 1 && (u32)((u16)objw->bun0 - 3) < 4) {
            objw->posi[2] -= rev_z;
        }
    }
}
