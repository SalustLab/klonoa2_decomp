#include "ht_boss02.h"
#include "ht_bcommon.h"
#include "hoshino/h_sound.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void OkBalloonDieM(void);
extern void OkSetZBorn(OBJWORK *objw);
extern void OkSetZStatus(OBJWORK *objw, s32 status);

#define BOSS02(objw) ((htBoss02Data *)(objw)->work)

static void htDrawBoss02(OBJWORK *objw) {
    SetSfxVariationClut(BOSS02(objw)->sfx_boss, 0, 1, BOSS02(objw)->weak_clut);
    htDrawModel2(objw, BOSS02(objw)->sfx_boss, objw->posi, objw->rot, 1.0f, 4);
}

static void htDrawBoss02Dummy(OBJWORK *objw) {
    htDrawModel2(objw, BOSS02(objw)->sfx_boss, objw->posi, objw->rot, 1.0f, 4);
}

static void htDrawEffBoss02Shadow(OBJWORK *objw) {
    abSetShadow(objw->posi, BOSS02(objw)->sfx_boss);
}

static void htDrawEffBoss02Armor(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    s32 i, j, index;
    f32 scale;
    s32 count = 16;

    for (i = 0; i < 10; i++) {
        SETVEC(c0, BOSS02(objw)->atcol[i][0], BOSS02(objw)->atcol[i][1],
               BOSS02(objw)->atcol[i][2], BOSS02(objw)->atcol[i][3]);
        SETVEC(c1, 0, 0, 0, 0);
        scale = 60.0f;
        index = BOSS02(objw)->atpos_st[i];
        for (j = 0; j < count; j += 4) {
            abDrawFlaer(BOSS02(objw)->atpos[i][index], scale, c0, c1, -30.0f);
            scale -= 14.0f;
            index--;
            if (index < 0)
                index += count;
        }
    }
    abSetShadow(objw->posi, BOSS02(objw)->sfx_armor);
}

static void htDrawEffBoss02(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;

    SETVEC(c0, 255, 255, 255, 128);
    SETVEC(c1, 32, 32, 128, 0);
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, objw->freg0, c0, c1, -50.0f);
}

static void htBoss02CalcColPosSet(OBJWORK *objw) {
    s32 i, j, k;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR colors[8] = {
        {128, 0, 0, 128},
        {0, 128, 0, 128},
        {0, 0, 128, 128},
        {128, 128, 0, 128},
        {0, 128, 128, 128},
        {128, 0, 128, 128},
        {128, 128, 128, 128},
        {128, 0, 0, 128}
    };
    s32 count = 16;
    s32 bone = 18;

    for (i = 0; i < 10; i++, bone += 2) {
        BOSS02(objw)->atpos_st[i] = 0;
        for (j = 0; j < count; j++) {
            GetObjMatrixTrans(BOSS02(objw)->sfx_boss_armor, bone, pos);
            sceVu0CopyVector(BOSS02(objw)->atpos[i][j], pos);
        }
        BOSS02(objw)->atcol[i][0] = 0;
        BOSS02(objw)->atcol[i][1] = 0;
        BOSS02(objw)->atcol[i][2] = 0;
        BOSS02(objw)->atcol[i][3] = 0;
        k = htGetRand() & 7;
        BOSS02(objw)->attar[i][0] = colors[k][0];
        BOSS02(objw)->attar[i][1] = colors[k][1];
        BOSS02(objw)->attar[i][2] = colors[k][2];
        BOSS02(objw)->attar[i][3] = colors[k][3];
    }
}

static void htBoss02CalcColPos(OBJWORK *objw) {
    s32 i, j, index;
    sceVu0FVECTOR pos;
    s32 count = 16;
    s32 bone = 18;

    for (i = 0; i < 10; i++, bone += 2) {
        index = BOSS02(objw)->atpos_st[i] + 1;
        if (index >= count)
            index = 0;
        BOSS02(objw)->atpos_st[i] = index;
        GetObjMatrixTrans(BOSS02(objw)->sfx_boss_armor, bone, pos);
        sceVu0CopyVector(BOSS02(objw)->atpos[i][index], pos);
        for (j = 0; j < 4; j++) {
            if (BOSS02(objw)->atcol[i][j] < BOSS02(objw)->attar[i][j])
                BOSS02(objw)->atcol[i][j] += 2;
            else if (BOSS02(objw)->atcol[i][j] > BOSS02(objw)->attar[i][j])
                BOSS02(objw)->atcol[i][j] -= 2;
        }
    }
}

static void htBoss02DrawBossArmor(OBJWORK *objw) {
    htDrawModel2(objw, BOSS02(objw)->sfx_boss_armor, objw->posi, objw->rot, 1.0f, 1);
}

static void htBoss02DrawArmor(OBJWORK *objw) {
    SFXOBJ *boss;
    SFXOBJ *armor;
    sceVu0FVECTOR pos, rot;
    // The demo has two matrix locals here. Retail reserves 0xA0 bytes before the saves.
    sceVu0FMATRIX m0, m1;
    f32 scale;

    if (BOSS02(objw)->b2_bunri == 2) {
        htBoss02DrawBossArmor(objw);
        return;
    }

    scale = 1.0f;
    boss = BOSS02(objw)->sfx_boss;
    armor = BOSS02(objw)->sfx_armor;
    if (BOSS02(objw)->b2_bunri == 0) {
        sceVu0CopyVector(rot, objw->rot);
        sceVu0CopyVector(pos, objw->posi);
    } else if (BOSS02(objw)->b2_bunri == 1) {
        sceVu0CopyVector(rot, BOSS02(objw)->b2_rot);
        sceVu0CopyVector(pos, BOSS02(objw)->b2_pos);
        scale = 0.88f;
    } else if (BOSS02(objw)->b2_bunri == 3) {
        armor = BOSS02(objw)->sfx_armor_no;
        sceVu0CopyVector(rot, objw->rot);
        sceVu0CopyVector(pos, objw->posi);
        BOSS02(objw)->b2_pos[0] = objw->posi[0];
        BOSS02(objw)->b2_pos[1] = objw->posi[1];
        BOSS02(objw)->b2_pos[2] = objw->posi[2];
    } else if (BOSS02(objw)->b2_bunri == 4) {
        armor = BOSS02(objw)->sfx_armor_no;
        sceVu0CopyVector(rot, BOSS02(objw)->b2_rot);
        sceVu0CopyVector(pos, BOSS02(objw)->b2_pos);
    }

    htDrawModel2(objw, boss, pos, rot, scale, 4);
    htDrawModel2(objw, armor, objw->posi, objw->rot, 1.0f, 1);
}

static void htDelBunsinSub(OBJWORK *objw) {
    EraseSfxObject(BOSS02(objw)->sfx_boss);
    htDeleteObjwork(objw);
}

void htDelBunsin(OBJWORK *objw) {
    if (BOSS02(objw)->flg_bunsin != 0) {
        if (BOSS02(objw)->bunsin[0] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[0]);
        if (BOSS02(objw)->bunsin[1] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[1]);
        if (BOSS02(objw)->bunsin[2] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[2]);

        BOSS02(objw)->flg_bunsin = 0;
        BOSS02(objw)->bunsin[0] = NULL;
        BOSS02(objw)->bunsin[1] = NULL;
        BOSS02(objw)->bunsin[2] = NULL;
    }
}

static s32 htHitCheckKlonoa(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    OBJWORK *klo = GameGbl.klonoa;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    pos[0] = objw->posi[0];
    pos[1] = 0.0f;
    pos[2] = objw->posi[2];
    sceVu0Normalize(vec, pos);
    vec[0] *= offset;
    vec[2] *= offset;
    x = klo->posi[0] - (objw->posi[0] + vec[0]);
    y = klo->posi[1] - (objw->posi[1] - height);
    z = klo->posi[2] - (objw->posi[2] + vec[2]);
    if (x * x + y * y + z * z < range * range) {
        htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
        return 1;
    }
    return 0;
}

static s32 htHitCheck2Klonoa(OBJWORK *objw, f32 range) {
    OBJWORK *klo = GameGbl.klonoa;
    f32 x, z;

    x = klo->posi[0] - objw->posi[0];
    z = klo->posi[2] - objw->posi[2];
    if (x * x + z * z > range * range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - 130.0f)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1])
        return 0;

    htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
    return 1;
}

static s32 htHitCheck3Klonoa(OBJWORK *objw, s32 range, f32 height) {
    OBJWORK *klo;
    s32 mcn, dist;
    GAME_WORK *game = &GameGbl;

    mcn = GetMichinori(&objw->rtw);
    klo = game->klonoa;
    dist = mcn - GetMichinori(&klo->rtw);
    if (dist < 0)
        dist += BOSS02(objw)->rt_leng;
    if (dist > range && dist < BOSS02(objw)->rt_leng - range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - height * 0.5f)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1] + height * 0.5f)
        return 0;

    htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
    return 1;
}

static s32 htHitCheck4Klonoa(OBJWORK *objw, s32 range, f32 height, f32 offset) {
    OBJWORK *klo;
    s32 mcn, dist;
    GAME_WORK *game = &GameGbl;

    mcn = GetMichinori(&objw->rtw);
    klo = game->klonoa;
    dist = mcn - GetMichinori(&klo->rtw);
    if (dist < 0)
        dist += BOSS02(objw)->rt_leng;
    if (dist > range && dist < BOSS02(objw)->rt_leng - range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - height * 0.5f + offset)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1] + height * 0.5f + offset)
        return 0;
    return 1;
}

static void htHitCheckBossAndBunsin(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;
    sceVu0FVECTOR pos, bpos, vec;

    if (BOSS02(objw)->flg_bunsin != 0) {
        pos[0] = objw->posi[0];
        pos[1] = objw->posi[1];
        pos[2] = objw->posi[2];
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            if (bun != NULL) {
                bpos[0] = bun->posi[0];
                bpos[1] = bun->posi[1];
                bpos[2] = bun->posi[2];
                vec[0] = pos[0] - bpos[0];
                vec[1] = pos[1] - bpos[1];
                vec[2] = pos[2] - bpos[2];
                if ((f32)sqrt(sceVu0InnerProduct(vec, vec)) < 80.0) {
                    bun->bun0 = 8;
                    bun->bun1 = 0;
                    BOSS02(objw)->bunsin[i] = NULL;
                    BOSS02(objw)->flg_bunsin--;
                    htSoundSEKeyOn(0x4B04B000A0DB05, bun->posi, 0, NULL);
                }
            }
        }
    }
}

static s32 htHitCheck(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z < range * range) {
                InitObjWork(obj);
                return 1;
            }
        }
    }
    return 0;
}

static s32 htHitCheckReflect(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z < range * range) {
                ((ZAKO_WORK *)obj->work)->flag2 |= 2;
                obj->spd[0] = BOSS02(objw)->teki_vec[0] * 5.0f;
                obj->spd[1] = BOSS02(objw)->teki_vec[1] * 5.0f;
                obj->spd[2] = BOSS02(objw)->teki_vec[2] * 5.0f;
                abSetEbWaveA(obj->posi, 1.0f);
                htSoundSEKeyOn(0x1401406A00601, obj->posi, 0, NULL);
                return 1;
            }
        }
    }
    return 0;
}

static s32 htHitCheckRolling2(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec, tmp;
    OBJWORK *klo;
    s32 dist;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z > range * range)
                continue;

            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(pos, tmp);
            tmp[0] = obj->spd[0];
            tmp[1] = 0.0f;
            tmp[2] = obj->spd[2];
            sceVu0Normalize(vec, tmp);
            if (pos[0] * vec[0] + pos[2] * vec[2] > 0.8f) {
                dist = GetMichinori(&objw->rtw);
                klo = GameGbl.klonoa;
                dist -= GetMichinori(&klo->rtw);
                if (dist < 0)
                    dist += BOSS02(objw)->rt_leng;
                if (dist >= BOSS02(objw)->rt_leng / 4 && dist <= BOSS02(objw)->rt_leng * 3 / 4) {
                    InitObjWork(obj);
                    return 1;
                }
            }

            ((ZAKO_WORK *)obj->work)->flag2 |= 2;
            // Retail uses the X component for all three axes.
            obj->spd[0] = BOSS02(objw)->teki_vec[0] * 8.0f;
            obj->spd[1] = BOSS02(objw)->teki_vec[0] * 8.0f;
            obj->spd[2] = BOSS02(objw)->teki_vec[0] * 8.0f;
            htSoundSEKeyOn(0x1401406A00601, objw->posi, 0, NULL);
        }
    }
    return 0;
}

void htCheckNearMyu(OBJWORK *objw, f32 range) {
    s32 index = 0;
    OBJWORK *myu;
    f32 x, y, z;

    while ((myu = OkGetOBJWORKD(3, 0x800, index, &index)) != NULL) {
        x = myu->posi[0] - objw->posi[0];
        y = myu->posi[1] - objw->posi[1];
        z = myu->posi[2] - objw->posi[2];
        if (x * x + y * y + z * z < range * range)
            OkSetZStatus(myu, 2);
    }
}

static void htBoss02SetRollingRotInit(OBJWORK *objw) {
    f32 rot;
    f32 step;

    {
        s32 mcn = GetMichinori(&objw->rtw);
        htBoss02Data *boss = BOSS02(objw);

        objw->rot[1] = 2.0f * M_PIf - (2.0f * M_PIf) * mcn / boss->rt_leng;
    }
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;

    rot = objw->rot[2];
    if (rot < 0.0f)
        rot += 2.0f * M_PIf;
    step = (M_PI_2f - rot) / 16.0f;
    if (step < 0.0f)
        step = -step;
    objw->rot[2] += step;
    if (objw->rot[2] < -M_PIf)
        objw->rot[2] += 2.0f * M_PIf;
    else if (objw->rot[2] > M_PIf)
        objw->rot[2] -= 2.0f * M_PIf;
}

static void htBoss02SetRollingRot(OBJWORK *objw, f32 step) {
    if (BOSS02(objw)->walk_spd > 0)
        objw->rot[0] -= step;
    else
        objw->rot[0] += step;
    if (objw->rot[0] < -M_PIf)
        objw->rot[0] += 2.0f * M_PIf;
    else if (objw->rot[0] > M_PIf)
        objw->rot[0] -= 2.0f * M_PIf;

    {
        s32 mcn = GetMichinori(&objw->rtw);
        htBoss02Data *boss = BOSS02(objw);

        objw->rot[1] = 2.0f * M_PIf - (2.0f * M_PIf) * mcn / boss->rt_leng;
    }
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;
    objw->rot[2] = M_PI_2f;
}

static s32 htCheckHitFlag(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;

    // Retail leaves the return value undefined for other objects.
    if (objw->stat1 == 1) {
        if (BOSS02(objw)->hit_flg == 2) {
            BOSS02(objw)->hit_flg = 0;
            BOSS02(objw)->walk_spd = 0;
            objw->bun0 = 22;
            if (BOSS02(objw)->flg_bunsin != 0) {
                for (i = 0; i < 3; i++) {
                    bun = BOSS02(objw)->bunsin[i];
                    if (bun != NULL) {
                        BOSS02(bun)->walk_spd = 0;
                        bun->bun0 = 10;
                    }
                }
            }
            return 1;
        }
        return 0;
    }
}

static void htBoss02BunsinControl(s32 mode, OBJWORK *objw) {
    if (mode == 0) {
        if (objw != NULL)
            BOSS02(objw)->fall_g = 0.07f;
    } else if (mode == 1) {
        if (objw != NULL)
            BOSS02(objw)->fall_g = 0.07f * 3.0f;
    } else if (mode == 2) {
        objw->bun1 = 23;
    }
}

static f32 htRevisedPosition(OBJWORK *objw, f32 offset) {
    sceVu0FVECTOR pos, vec, dir;

    MichiPosi(&objw->rtw, pos);
    vec[0] = pos[0];
    vec[1] = 0.0f;
    vec[2] = pos[2];
    sceVu0Normalize(dir, vec);
    dir[0] *= offset;
    dir[2] *= offset;
    objw->posi[0] = pos[0] - dir[0];
    objw->posi[2] = pos[2] - dir[2];
    return pos[1];
}

static void htBoss02Inhole(OBJWORK *objw, f32 speed) {
    s32 index = 0;
    sceVu0FVECTOR dir, vec;
    OBJWORK *obj;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            vec[0] = objw->posi[0] - obj->posi[0];
            vec[1] = objw->posi[1] - obj->posi[1];
            vec[2] = objw->posi[2] - obj->posi[2];
            sceVu0Normalize(dir, vec);
            obj->posi[0] += speed * dir[0];
            obj->posi[1] += speed * dir[1];
            obj->posi[2] += speed * dir[2];
        }
    }
}

static void htBoss02CheckBoss(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htHitCheck(objw, 50.0f, 30.0f, 0.0f)) {
        objw->bun0 = 14;
        if (BOSS02(objw)->flg_bunsin != 0) {
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[0]);
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[1]);
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[2]);
        }
    }

    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 30.0f;
    if (htHitCheckBalloonCmnC(pos, 40.0f))
        OkBalloonDieM();
}

static void htBoss02CheckBunsinHitFlag(OBJWORK *objw) {
    if (BOSS02(objw)->hit_flg == 2) {
        BOSS02(objw)->fall_g = 0.07f;
        if (BOSS02(objw)->flg_bunsin != 0) {
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[0]);
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[1]);
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[2]);
        }
        return;
    }
}

static void htBoss02BunsinHitCheck(OBJWORK *objw) {
    OBJWORK *boss;

    if (htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f)) {
        boss = BOSS02(objw)->bunsin[0];
        BOSS02(boss)->hit_flg = 2;
        BOSS02(boss)->heart_chk++;
    }
}

static void htDelBoss02(OBJWORK *objw) {
    EraseSfxObject(BOSS02(objw)->sfx_boss);
    EraseSfxObject(BOSS02(objw)->sfx_boss_armor);
    EraseSfxObject(BOSS02(objw)->sfx_armor);
    EraseSfxObject(BOSS02(objw)->sfx_armor_no);
    EraseSfxObject(BOSS02(objw)->sfx_anchor);
    EraseSfxObject(BOSS02(objw)->sfx_chain);
    htDeleteObjwork(objw);
}

static void htBoss02InitWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss02Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun1 = 0;
    objw->draw = htDrawBoss02;
    objw->reg0 = 0;
    BOSS02(objw)->flg_bunsin = 0;
    BOSS02(objw)->bunsin[0] = NULL;
    BOSS02(objw)->bunsin[1] = NULL;
    BOSS02(objw)->bunsin[2] = NULL;
    BOSS02(objw)->hit_flg = 0;
    objw->spd[1] = 0.0f;
    BOSS02(objw)->n_rolling = 0;
    objw->reg0 = 200;
    BOSS02(objw)->mot_num = 9;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    objw->posi[0] = 0.0f;
    objw->posi[1] = 0.0f;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height = -pos[1];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->cam_set = 0;
    objw->bun0++;
}

static void htBoss02RocketStop(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss02SetDummyEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0++;
        BOSS02(objw)->mot_num = 2;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02MainInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun0++;
    objw->bun1 = 1;
    objw->spd[1] = 0.0f;
    BOSS02(objw)->jump_v0 = 4.5f;
    BOSS02(objw)->now_height = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
    BOSS02(objw)->mot_num = 2;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->fl_jigen[0] = 1;
    BOSS02(objw)->fl_jigen[1] = 1;
    BOSS02(objw)->fl_jigen[2] = 0;
    BOSS02(objw)->fl_jigen[3] = 0;
}

static void htBoss02BurstHit(OBJWORK *objw) {
    s32 speed;

    htBoss02SetRollingRotInit(objw);
    speed = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, speed);
    speed = abs(speed);
    BOSS02(objw)->walk_total += speed;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    if (BOSS02(objw)->hit_damage >= BOSS02(objw)->hit_2nd) {
        objw->freg7 += 3.0f;
        if (objw->posi[1] > -50.0f)
            objw->bun0++;
    } else if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun0++;
        BOSS02(objw)->now_height = 0.0f;
    }
    objw->posi[1] = htRevisedPosition(objw, objw->freg7) - 30.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 5, BOSS02(objw)->cam_pre_klo_spd);
}

void htBoss02ComeonArmor(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS02(objw)->walk_spd);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    if (BOSS02(objw)->now_height > 0.0f) {
        BOSS02(objw)->now_height = 0.0f;
        objw->spd[1] = 0.0f;
        objw->reg0 = 5;
        objw->bun0++;
    }
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 120.0f + BOSS02(objw)->now_height;
}

void htBoss02ComeonArmorEnd(OBJWORK *objw) {
    objw->bun0++;
    BOSS02(objw)->b2_bunri = 2;
    BOSS02(objw)->mot_num = 24;
    SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
}

void htBoss02ComeonArmorEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0++;
        BOSS02(objw)->mot_num++;
        SetActIp(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOn(0xFFFFFFFF84A0DB06, objw->posi, 0, NULL);
    }
}

void htBoss02ComeonArmorEnd3(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0 = 43;
        objw->freg7 = 0.0f;
        BOSS02(objw)->cam_set = 11;
    }
}

void htBoss02Main2Select(OBJWORK *objw) {
    s32 dist, index;
    OBJWORK *klo;

    if (BOSS02(objw)->num_bound == 0) {
        dist = GetMichinori(&objw->rtw);
        klo = GameGbl.klonoa;
        dist -= GetMichinori(&klo->rtw);
        if (dist < 0)
            dist += BOSS02(objw)->rt_leng;
        if (dist > BOSS02(objw)->rt_leng / 2)
            dist -= BOSS02(objw)->rt_leng;
        dist = abs(dist);
        index = dist / (BOSS02(objw)->rt_leng / 8);
        if (htGetRand() % 10 < BOSS02(objw)->wave_prob[index]) {
            objw->bun0 = 53;
            BOSS02(objw)->num_bound = 1;
        } else {
            objw->bun0 = 37;
        }
    } else {
        objw->bun0 = 37;
    }
}

static void htBoss02BurstHit2(OBJWORK *objw) {
    s32 speed;
    sceVu0FVECTOR pos;
    f32 y;

    htBoss02SetRollingRotInit(objw);
    speed = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, speed);
    speed = abs(speed);
    BOSS02(objw)->walk_total += speed;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    MichiPosi(&objw->rtw, pos);
    if (BOSS02(objw)->now_height > 0.0f)
        objw->bun0++;
    y = htRevisedPosition(objw, 80.0f);
    objw->freg0 += objw->freg1;
    objw->posi[1] = y + BOSS02(objw)->now_height - objw->freg0;
    BOSS02(objw)->b2_pos[0] = pos[0];
    BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
    BOSS02(objw)->b2_pos[2] = pos[2];
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 19, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02StandUp3(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor))
        objw->bun0 = 36;
    // Retail checks twice, at 0x0013E914 and 0x0013E948.
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    htHitCheck2Klonoa(objw, 80.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02ButtobiSub(OBJWORK *objw, sceVu0FVECTOR pos) {
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    BOSS02(objw)->tpos[1] = pos[1] - 90.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->tpos[0] += objw->spd[0];
    BOSS02(objw)->tpos[2] += objw->spd[2];
}

static void htBoss02ReturnInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->spd[1] = 10.0f;
    BOSS02(objw)->walk_spd = 0;
    BOSS02(objw)->now_height = 500.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = 0.0f;
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS02(objw)->b2_bunri = 3;
    objw->bun0++;
    objw->bun1 = 36;
    BOSS02(objw)->cam_set = 18;
}

static void htBoss02ExplosionBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss02Explosion2(OBJWORK *objw) {
    if (objw->reg0 == 120)
        hSndFadeOutAll(120);
    if (objw->freg0 > 50.0f)
        objw->freg0 -= 1.5f;
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss02ControlSpd(OBJWORK *objw) {
    OBJWORK *bun;
    s32 i;

    if (BOSS02(objw)->flg_bunsin != 0) {
        if (htGetRand() % 100 > 25)
            BOSS02(objw)->walk_spd = 4096;
        else
            BOSS02(objw)->walk_spd = -4096;
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            BOSS02(bun)->walk_spd = BOSS02(objw)->walk_spd;
        }
    }
}

static f32 htBoss02SubJumpSub(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS02(objw)->walk_spd);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
    return BOSS02(objw)->now_height;
}

static void htBoss02SubJumpSet(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->spd[1] = BOSS02(objw)->jump_v0;
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        htBoss02ControlSpd(objw);
        htSoundSEKeyOn(0xC80C802A0DB07, objw->posi, 0, NULL);
    }
}

static void htBoss02SubJumpEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        if (objw->stat1 == 1)
            objw->bun0 = 12;
        else
            objw->bun0 = 5;
    }
    htCheckHitFlag(objw);
}

static void htBoss02SubClownBunsinNext(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;

    for (i = 0; i < 3; i++) {
        bun = BOSS02(objw)->bunsin[i];
        bun->bun1++;
    }
}

static void htBoss02SubClownBoss(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htCheckActEnd(BOSS02(objw)->sfx_boss) && objw->reg0-- == 0) {
        objw->bun1++;
        MichiPosi(&objw->rtw, pos);
        objw->posi[1] = pos[1];
        htBoss02SubClownBunsinNext(objw);
        objw->reg0 = objw->reg1;
    }
}

static void htBoss02SubClownBossEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss) && objw->reg0-- == 0) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubClownEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun1++;
    BOSS02(objw)->mot_num++;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1];
}

static void htBoss02SubClownWait(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1])
        return;
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
}

static void htBoss02SubShuffleSet(OBJWORK *objw) {
    objw->bun1++;
    objw->spd[1] = 4.5f;
    objw->freg0 = 1.0f;
    BOSS02(objw)->now_height = 0.0f;
}

static void htBoss02SubShuffleEnd(OBJWORK *objw) {
    objw->bun1++;
    BOSS02(objw)->mot_num = 11;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02SubShuffleEnd3(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += BOSS02(objw)->tar_pos[0];
    objw->posi[2] += BOSS02(objw)->tar_pos[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun1++;
        BOSS02(objw)->now_height = 0.0f;
        objw->spd[1] = 0.0f;
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->posi[2] = pos[2];
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubShuffleEnd4(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        if (objw->stat1 == 1)
            objw->bun0 = 12;
        else
            objw->bun0 = 5;
    }

    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
}

static void htBoss02SubReturnJump(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (objw->spd[1] < 0.0f)
        objw->bun1++;
}

static void htBoss02SubReturnFall(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (objw->posi[1] > -200.0f) {
        objw->bun1++;
        objw->posi[0] = 0.0f;
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->posi[2] = 0.0f;
        BOSS02(objw)->b2_bunri = 2;
        BOSS02(objw)->mot_num = 24;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubReturnRand(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOn(0xFFFFFFFF84A0DB06, objw->posi, 0, NULL);
    }
}

static void htBoss02SubReturnEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubReturnEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0 = 43;
        BOSS02(objw)->cam_set = 24;
    }
}

static void htBoss02SubJump2Set0(OBJWORK *objw) {
    objw->spd[1] = BOSS02(objw)->jump_v0;
    objw->bun1++;
    htSoundSEKeyOn(0xFFFFFFFF85A0DB08, objw->posi, 0, &BOSS02(objw)->se_jump_atk);
}

static void htBoss02SubJump2Set1(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubJump2Set10(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor))
        objw->bun0 = 36;
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubRolling0(OBJWORK *objw) {
    if (BOSS02(objw)->walk_total > 0) {
        objw->bun1++;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling1(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_armor)) {
        objw->bun1++;
        objw->reg0 = 200;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling2(OBJWORK *objw) {
    sceVu0FVECTOR dir, pos;
    OBJWORK *hole;

    pos[0] = objw->posi[0];
    pos[1] = 0.0f;
    pos[2] = objw->posi[2];
    sceVu0Normalize(dir, pos);
    hole = BOSS02(objw)->jigen_hole;
    hole->posi[0] = objw->posi[0] + dir[0] * 200.0f;
    hole->posi[1] = objw->posi[1];
    hole->posi[2] = objw->posi[2] + dir[2] * 200.0f;
    if (objw->reg0-- == 0) {
        OkSetZBorn(hole);
        objw->bun1++;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling3(OBJWORK *objw) {
    OBJWORK *hole;

    if (htCheckActEnd(BOSS02(objw)->sfx_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_sub = 1;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
        hole = BOSS02(objw)->jigen_hole;
        hole->posi[0] = BOSS02(objw)->jigen_pos[0];
        hole->posi[1] = BOSS02(objw)->jigen_pos[1];
        hole->posi[2] = BOSS02(objw)->jigen_pos[2];
    }
}

static void htBoss02SubClown2End(OBJWORK *objw) {
    objw->bun1++;
    BOSS02(objw)->mot_num++;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02BunsinBurst(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += BOSS02(objw)->fall_g;
    if (htCheckActEnd(BOSS02(objw)->sfx_boss))
        htDelBunsinSub(objw);
}

static void htBoss02BunsinShuffleInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 29;
    objw->reg0 = 0;
    BOSS02(objw)->mot_num = 31;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02BunsinShuffleWait(OBJWORK *objw) {
    if (objw->reg0 != 0)
        objw->bun0++;
}
