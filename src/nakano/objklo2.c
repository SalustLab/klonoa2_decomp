#include "nakano/objklo2.h"
#include "nakano/k_math.h"
#include "nakano/vu0mac.h"
#include "sdk/ee_vu0.h"
#include "nakano/klmot.h"
#include "nakano/klohit0.h"
#include "nakano/klohit2.h"
#include "nakano/herosub.h"
#include "nakano/objkazd.h"
#include "nakano/main.h"
#include "nakano/gmiss.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "harada/hr_pall.h"
#include "hoshino/h_game.h"
#include "hoshino/h_gamesnd.h"
#include "taka/tk_effect.h"

extern void kzVisionClearOn(void);
extern void kzReturnSave(void);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);
extern void ht_GblBoss04CalledByKlonoa(sceVu0FVECTOR kspd);
extern void abSetBoardEffectA(sceVu0FVECTOR posi, sceVu0FVECTOR normal, s32 material);
extern void func_002FCB60(s32 id);

void DrawKloBhd(OBJWORK *objw) {
    if (hr_pt_check() != 1) {
        nkSetKlonoaShadow(objw);
        DrawSfxKlonoa_BH(objw);
    }
}

static void sbbHero_Todomari_Sub(OBJWORK *objw, HERO_WORK *herow) {
    sceVu0FVECTOR hitposi;
    sceVu0FVECTOR hitmuki;
    s32 pata0 = 0;
    s32 pata1 = 0;
    f32 pus = 0.0f;
    f32 pds = 0.0f;

    if (objw->bun1 == 3 || objw->bun1 == 4) {
        pata0 = 20;
        pata1 = 35;
        pus = 0.8360887f;
        pds = 0.48764083f;
    }

    if (objw->reg0 & 1) {
        objw->bun0 = 15;
    } else {
        objw->bun0 = 20;
    }

    if (herow->lvl & GameGbl.k_jump_button && herow->count < pata1) {
        if (herow->count >= pata0) {
            objw->spd[1] -= pus;
        } else {
            objw->spd[1] -= pds;
        }
        hitmuki[0] = hitmuki[2] = 0.0f;
        hitmuki[1] = -0.9992676f;
        hitposi[0] = objw->posi[0] + objw->muki[0] * 8.75f;
        hitposi[1] = objw->posi[1] - 28.0f;
        hitposi[2] = objw->posi[2] + objw->muki[2] * 8.75f;
        hitposi[0] = objw->posi[0] - objw->muki[0] * 8.75f;
        hitposi[1] = objw->posi[1] - objw->muki[1] * 8.75f;
    } else if (objw->bun0 != 15) {
        objw->bun0 = 2;
    }
}

void sbbHero_Jump_Sub(OBJWORK *objw, HERO_WORK *herow) {
    objw->spd[1] += 0.5110887f;
    if (objw->spd[1] > herow->jumpspd_limit) {
        objw->spd[1] = herow->jumpspd_limit;
    }

    if (objw->bun0 == 20 || objw->bun0 == 21) {
        sbbHero_Todomari_Sub(objw, herow);
    } else if (!(objw->spd[1] < -1.75f)) {
        herow->spflag &= -0x11;
    }
}

void nkKloKsslwt(OBJWORK *objw) {
    s32 obj = -1;
    if (SysGbl.irqc % 3 == 0) {
        switch (GameGbl.vision >> 8) {
            case 5:
                obj = hSeKeyOn(0x1900640ea0a202, objw->posi, 0);
                break;
            case 10:
                obj = hSeKeyOn(0x1900640ea0a201, objw->posi, 0);
                break;
            case 14:
                obj = hSeKeyOn(0x1900640ea0a200, objw->posi, 0);
                break;
            default:
                obj = hSeKeyOn(0x1900640ea0a201, objw->posi, 0);
                break;
            case 1:
                break;
        }
    }

    if (obj != -1) {
        sceVu0FVECTOR vf;
        f32 var_f0, vol;

        ee_square(vf, objw->spd);
        var_f0 = ee_sqrt_xz_f12(vf) * 50.0f;
        vol = 0.6f + (var_f0 - 360.0f) / 220.0f * 0.4f;
        hSeSetObjVol(obj, vol);
    }
}

void KloSlideBehind(OBJWORK *objw) {
    HERO_WORK *herow;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR slant;
    sceVu0FVECTOR kspd;
    f32 dist;
    s32 trg2;
    f32 spd_sc = 0.0f;
    f32 ksslwt_vol = 0.0f;

    herow = objw->work;
    herow->gimm_flag &= -0x1000001;
    if (hr_pt_check() == 1) {
        if (herow->se_id != -1) {
            hSeKeyOff(herow->se_id);
            herow->se_id = -1;
        }
        if (herow->se_id2 != -1) {
            hSeKeyOff(herow->se_id2);
            herow->se_id2 = -1;
        }
        if (herow->se_id4 != -1) {
            hSeKeyOff(herow->se_id4);
            herow->se_id4 = -1;
        }
        if (herow->se_id5 != -1) {
            hSeKeyOff(herow->se_id5);
            herow->se_id5 = -1;
        }
        if (herow->se_id6 != -1) {
            hSeKeyOff(herow->se_id6);
            herow->se_id6 = -1;
        }
        if (herow->se_id7 != -1) {
            hSeKeyOff(herow->se_id7);
            herow->se_id7 = -1;
        }

        return;
    }

    if (herow->se_id6 == -1) {
        if (GameGbl.vision >> 8 != 1) {
            herow->se_id6 = hSeKeyOn(0x4b04b00da1a100, objw->posi, 0);
        }
    } else {
        s32 pitch;
        sceVu0FVECTOR vf;
        ee_square(vf, objw->spd);
        spd_sc = ee_sqrt(vf[0] + vf[2]);
        pitch = spd_sc * 50.0f;
        hSePitch(herow->se_id6, pitch);
    }

    if (herow->se_id7 == -1) {
        switch (GameGbl.vision >> 8) {
            case 1:
                herow->se_id7 = hSeKeyOn(0x4b04b00da08404, objw->posi, 0);
                break;
            case 5:
                herow->se_id7 = hSeKeyOn(0xc80c80da1a103, objw->posi, 0);
                break;
            case 10:
                herow->se_id7 = hSeKeyOn(0xc80c80da1a102, objw->posi, 0);
                break;
            case 14:
                herow->se_id7 = hSeKeyOn(0xc80c80da1a101, objw->posi, 0);
                break;
            default:
                herow->se_id7 = hSeKeyOn(0xc80c80da1a102, objw->posi, 0);
                break;
        }
    } else {
        s32 pitch;
        sceVu0FVECTOR vf;
        ee_square(vf, objw->spd);
        spd_sc = ee_sqrt(vf[0] + vf[2]);
        pitch = (spd_sc * 50.0f - 360.0f) / 220.0f * 400.0f - 200.0f;
        if (pitch > 200) {
            pitch = 200;
        }
        ksslwt_vol = 0.6f + (spd_sc * 50.0f - 360.0f) / 220.0f * 0.4f;
        hSePitch(herow->se_id7, pitch);
        if (GameGbl.vision >> 8 != 1 && (herow->yuka_hit == 0 || !(objw->spd[1] >= 0.0f) || herow->f_phcode == 0xFFFF)) {
            ksslwt_vol = 0.0f;
        }
        hSeSetObjVol(herow->se_id7, ksslwt_vol);
    }

    if (herow->gimm_flag & 0x1000) {
        herow->lvl = herow->ex_lvl;
        herow->trg = herow->ex_trg;
        if (!GameGbl.playdemo_flag) {
            objw->hitram = 0;
        }
    } else {
        herow->lvl = GameGbl.kpd[0].lvl;
        herow->trg = GameGbl.kpd[0].trg;
        if (herow->area_cnt < 2) {
            herow->lvl = 0;
            herow->trg = 0;
        }
    }

    if (GameGbl.wipe.intime > 0 && GameGbl.wipe.outtime > 0) {
        herow->lvl = 0;
        herow->trg = 0;
    }

    if (GameGbl.kloLife[herow->con] <= 0) {
        if (objw->bun0 == 34) {
            Hero_LifeLost_Sub(objw, herow);
        }
        objw->hitram = 0;
        herow->lvl = 0;
        herow->trg = 0;
    }

    if (objw->bun0 == 12) {
        Hero_Dead_Sub(objw, herow);
        if (herow->yarare_bun == 2) {
            objw->spd[0] /= 2.0f;
            objw->spd[1] /= 2.0f;
            objw->spd[2] /= 2.0f;
        }
    }

    if (pPAD_TRG_L1(herow)) {
        herow->b_action = 1;
        herow->b_act_time = 0;
    }
    if (pPAD_TRG_L2(herow)) {
        herow->b_action = 2;
        herow->b_act_time = 0;
    }

    if (GameGbl.vision == 0x1102 && objw->rtw.mcn >> 12 > 0xA800 && GameGbl.kloLife[0] > 0 && !GameGbl.vs_clear_cnt) {
        kzVisionClearOn();
        hGameAreaEnd(-1);
        GameGbl.vs_clear_cnt++;
    }
    if (GameGbl.vs_clear_cnt > 0) {
        if (GameGbl.vs_clear_cnt == 238) {
            nkSetFilterObj(3, 60, 0);
        }
        if (GameGbl.vs_clear_cnt == 298) {
            kzReturnSave();
        }
        GameGbl.vs_clear_cnt++;
    }
    if (GameGbl.vision == 0x504) {
        herow->jumpspd_limit = 27.5f;
    }
    objw->rtw.rtn = GetMichiNo(objw->rtw.rtp);
    if (herow->da_muteki > 0) {
        herow->da_muteki--;
    }
    if (herow->tenmetu > 0) {
        herow->tenmetu--;
    }

    if (objw->hitram & 3) {
        if (herow->da_muteki <= 0) {
            objw->bun0 = 10;
            herow->da_muteki = 60;
            herow->tenmetu = 60;
            herow->count = 0;
            hSeKeyOn(0xc80c80ca20107, objw->posi, 0);
            if (GameGbl.kloLife[herow->con] > 0) {
                GameGbl.kloLife[herow->con]--;
            }
        }
        objw->hitram &= -4;
    }

    if (objw->hitram & 0x300) {
        if (herow->da_muteki <= 0) {
            herow->tenmetu = herow->da_muteki;
            hSeKeyOn(0xc80c80ca20107, objw->posi, 0);
            if (GameGbl.kloLife[herow->con] > 0) {
                GameGbl.kloLife[herow->con] = 0;
            }
        }
        objw->hitram &= -0x301;
    }

    if (objw->hitram & 0xC) {
        if (herow->da_muteki <= 0) {
            herow->tenmetu = 0;
            herow->da_muteki = 30;
            hSeKeyOn(0xc80c80ca20106, objw->posi, 0);
        }
        objw->hitram &= -0xD;
    }

    if (objw->bun0 == 10 && herow->count > 91) {
        objw->bun0 = 11;
    }

    if (herow->gimm_flag & 0x100) {
        if (herow->se_id4 != -1) {
            hSeKeyOff(herow->se_id4);
            herow->se_id4 = -1;
        }
        herow->rakka_flag &= -2;
        if (herow->se_id3 == -1) {
            herow->se_id3 = hSeKeyOn(0x4b04b00da00804, objw->posi, 0);
        }
        herow->gimm_flag &= -0x101;

        switch (rand() % 4) {
            case 0:
                hSeKeyOn(0xc80c80ca20112, objw->posi, 0);
                break;
            case 1:
                hSeKeyOn(0xc80c80ca20113, objw->posi, 0);
                break;
            case 2:
                hSeKeyOn(0xc80c80ca20111, objw->posi, 0);
                break;
            case 3:
                hSeKeyOn(0x4b04b00ca2a002, objw->posi, 0);
                break;
        }
    } else {
        if (objw->spd[1] > 0.0f && herow->se_id3 != -1) {
            hSeKeyOff(herow->se_id3);
            herow->se_id3 = -1;
        }
    }

    if (herow->gimm_flag & 1) {
        objw->bun0 = 2;
        if (herow->gimm_flag & 0x10) {
            objw->freg1 = 0.0f;
            herow->timer = 0;
            herow->gimm_flag &= -0x11;
            herow->gimm_flag |= 0x40;
            if (herow->se_id != -1) {
                hSeKeyOff(herow->se_id);
                herow->se_id = -1;
            }
            if (herow->se_id2 != -1) {
                hSeKeyOff(herow->se_id2);
                herow->se_id2 = -1;
            }
        }
        if (herow->gimm_flag & 0x40 && herow->timer < 10) {
            herow->Scale[0] = herow->Scale[1] = herow->Scale[2] = (10.0f - herow->timer) / 10.0f;
        }
        if (herow->gimm_flag & 0x20) {
            herow->se_id = hSeKeyOn(0x4b04b00da00800, objw->posi, 0);
            hSeKeyOn(0xc80c80ca2010c, objw->posi, 0);
            herow->timer = 0;
            herow->gimm_flag &= -0x21;
            herow->gimm_flag &= -0x41;
            herow->gimm_flag |= 0x80;
        }
        if (herow->gimm_flag & 0x80) {
            if (herow->timer < 16) {
                herow->Scale[0] = herow->Scale[1] = herow->Scale[2] = herow->timer / 16.0f;
            } else {
                herow->gimm_flag &= -0x81;
                herow->Scale[0] = herow->Scale[1] = herow->Scale[2] = 1.0f;
            }
        }

        herow->timer++;
        return;
    }

    if (herow->se_id != -1) {
        hSeKeyOff(herow->se_id);
        herow->se_id = -1;
    }
    if (herow->se_id2 != -1) {
        hSeKeyOff(herow->se_id2);
        herow->se_id2 = -1;
    }

    GetMichiVec(&objw->rtw, objw->muki);
    herow->buki_muki = 0;
    if (herow->lvl & herow->right_move) {
        if (objw->bun0 != 6) {
            herow->buki_muki = 1;
        }
    } else if (herow->lvl & herow->left_move) {
        if (objw->bun0 != 6) {
            herow->buki_muki = 2;
        }
    } else if (pPAD_LVL_DOWN(herow) && objw->bun0 != 6) {
        herow->buki_muki = 3;
    }

    {
        sceVu0FVECTOR vf0;
        sceVu0FVECTOR vf1;

        sceVu0CopyVector(vf0, objw->posi);
        vf0[1] -= 16.0f;
        vf1[0] = 0.0f;
        vf1[1] = 1.0f;
        vf1[2] = 0.0f;
        dist = sbRayCrsJudgzN(slant, vf0, vf1, 32.0f);
        sceVu0CopyVector(herow->slant, slant);
    }

    if (herow->yuka_hit != 0 && objw->spd[1] >= 0.0f && !(herow->gimm_flag & 1) && GameGbl.vision >> 8 != 1) {
        sceVu0FVECTOR efnor;
        u32 efmat;
        f32 wk = spd_sc;
        if (wk > 16.0f) {
            wk = 16.0f;
        }
        sceVu0CopyVector(efnor, slant);
        efnor[0] *= -wk * 0.5f;
        efnor[1] *= -wk * 0.5f;
        efnor[2] *= -wk * 0.5f;
        efnor[3] = 1.0f;

        if (herow->f_phcode == 0xFFFF) {
            if (!(SysGbl.irqc & 3)) {
                abSetBoardEffectA(objw->posi, efnor, 3);
            }
        } else {
            if (GameGbl.vision >> 8 == 5) {
                sceVu0CopyVector(EffectParamObj.waterPos, objw->posi);
                sceVu0CopyVector(EffectParamObj.waterDirec, objw->spd);
                func_002FCB60(22);
                func_002FCB60(23);
            } else {
                switch (GameGbl.vision >> 8) {
                    case 5:
                        efmat = 1;
                        break;
                    case 10:
                        efmat = 0;
                        break;
                    case 14:
                        efmat = 2;
                        break;
                    default:
                        efmat = 0;
                        break;
                }

                if (!(SysGbl.irqc & 3)) {
                    abSetBoardEffectA(objw->posi, efnor, efmat);
                }
            }
        }
    }

    objw->dreff = nkCallBoardFlear;
    ang[1] = -_atan2(objw->muki[0], objw->muki[2]);
    if (ang[1] < -3.141592f) {
        ang[1] += 6.283184f;
    } else if (ang[1] > 3.141592f) {
        ang[1] -= 6.283184f;
    }
    nkDG.hitmap_flag = 0;
    if (herow->lvl & herow->right_move) {
        objw->freg1 -= 0.104719736f;
        if (objw->freg1 < -0.6283184f) {
            objw->freg1 = -0.6283184f;
            if (ksslwt_vol != 0.0f) {
                nkKloKsslwt(objw);
            }
        }
    } else if (herow->lvl & herow->left_move) {
        objw->freg1 += 0.104719736f;
        if (objw->freg1 > 0.6283184f) {
            objw->freg1 = 0.6283184f;
            if (ksslwt_vol != 0.0f) {
                nkKloKsslwt(objw);
            }
        }
    } else if (objw->freg1 > 0.026179934f) {
        objw->freg1 -= 0.026179934f;
    } else if (objw->freg1 < -0.026179934f) {
        objw->freg1 += 0.026179934f;
    } else {
        objw->freg1 = 0.0f;
    }

    {
        f32 wk = ang[1] - objw->rot[1];
        if (wk < -3.141592f) {
            wk += 6.283184f;
        } else if (wk > 3.141592f) {
            wk -= 6.283184f;
        }
        objw->rot[1] += wk / 8.0f;
    }
    if (objw->rot[1] < -3.141592f) {
        objw->rot[1] += 6.283184f;
    } else if (objw->rot[1] > 3.141592f) {
        objw->rot[1] -= 6.283184f;
    }

    if (dist != 65535.0f && objw->spd[1] == 0.0f) {
        sceVu0FVECTOR vf;
        sceVu0FMATRIX tm;
        f32 wf = objw->rot[1] + 3.141592f;
        if (wf < -3.141592f) {
            wf += 6.283184f;
        } else if (wf > 3.141592f) {
            wf -= 6.283184f;
        }
        sceVu0UnitMatrix(tm);
        sceVu0RotMatrixY(tm, tm, wf);
        sceVu0ApplyMatrix(vf, tm, slant);
        ang[2] = _atan2(vf[1], vf[0]) - 1.570796f;
        if (ang[2] < -3.141592f) {
            ang[2] += 6.283184f;
        } else if (ang[2] > 3.141592f) {
            ang[2] -= 6.283184f;
        }
        objw->rot[2] += (ang[2] - objw->rot[2]) / 8.0f;

        wf = vf[0] * vf[0] + vf[1] * vf[1];
        wf = ee_sqrt(wf);
        ang[0] = _atan2(vf[2], wf);
        if (ang[0] < -3.141592f) {
            ang[0] += 6.283184f;
        } else if (ang[0] > 3.141592f) {
            ang[0] -= 6.283184f;
        }
        wf = ang[0] - objw->rot[0];
        if (wf < -3.141592f) {
            wf += 6.283184f;
        } else if (wf > 3.141592f) {
            wf -= 6.283184f;
        }
        objw->rot[0] += wf / 8.0f;
        objw->spd[0] -= _cos(ang[1]) * _sin(ang[2]) * 0.2f;
        objw->spd[2] -= _sin(ang[1]) * _sin(ang[2]) * 0.2f;
        objw->spd[0] += -_sin(ang[1]) * _sin(ang[0]) * 0.2f;
        objw->spd[2] += _cos(ang[1]) * _sin(ang[0]) * 0.2f;
    }
    if (objw->rot[0] < -3.141592f) {
        objw->rot[0] += 6.283184f;
    } else if (objw->rot[0] > 3.141592f) {
        objw->rot[0] -= 6.283184f;
    }
    if (objw->rot[2] < -3.141592f) {
        objw->rot[2] += 6.283184f;
    } else if (objw->rot[2] > 3.141592f) {
        objw->rot[2] -= 6.283184f;
    }

    {
        sceVu0FMATRIX mat;
        f32 angy;
        kspd[0] = 0.0f;
        kspd[1] = 0.0f;
        kspd[2] = 0.32f;
        kspd[3] = 1.0f;
        if (herow->lvl & herow->up_move) {
            kspd[2] += 0.03f;
        } else if (herow->lvl & herow->down_move || objw->bun0 == 10) {
            kspd[2] -= 0.1f;
        }
        ht_GblBoss04CalledByKlonoa(kspd);
        sceVu0UnitMatrix(mat);
        angy = objw->rot[1] + objw->freg1;
        if (angy < -3.141592f) {
            angy += 6.283184f;
        } else if (angy > 3.141592f) {
            angy -= 6.283184f;
        }
        sceVu0RotMatrixY(mat, mat, -angy);
        sceVu0ApplyMatrix(kspd, mat, kspd);
    }

    if (herow->trg & GameGbl.k_jump_button && objw->spd[1] == 0.0f && slant[1] > 0.4f) {
        if (GameGbl.vision >> 8 == 1) {
            hSeKeyOn(0xc80c80ca08405, objw->posi, 0);
            hSeKeyOn(0x4b04b00ca08403, objw->posi, 0);
        } else {
            hSeKeyOn(0x4b04b00ca0a206, objw->posi, 0);
        }
        objw->spd[1] = -9.75f;
        trg2 = 0;
    } else {
        trg2 = herow->trg;
    }

    sbbHero_Jump_Sub(objw, herow);
    if (objw->spd[1] != 0.0f || objw->reg0 & 0x100 || objw->bun0 == 40) {
        if (objw->reg0 & 1) {
            if (objw->bun0 != 10 || !(objw->spd[1] < 0.0f)) {
                if (herow->trg & GameGbl.k_atck_button && !(herow->gimm_flag & 0x10000)) {
                    herow->spflag &= -2;
                    objw->bun0 = 9;
                    herow->mochifuku->reg2 |= 0x40;
                    herow->timer = 0;
                    herow->count = 0;
                    hSeKeyOn(0xc80c80ca20105, objw->posi, 0);
                } else if ((trg2 & GameGbl.k_jump_button || objw->reg0 & 0x20) && !(herow->spflag & 1) && !(objw->reg0 & 8) && !(herow->gimm_flag & 0x8000)) {
                    objw->bun0 = 27;
                    herow->sjump_flag = objw->posi[1];
                    hSeKeyOn(0xc80c80ca20102, objw->posi, 0);
                    objw->reg0 &= -0x125;
                    objw->spd[1] = -1.0f;
                    herow->sjump_yspd = -7.2087765f;
                    herow->timer = 0;
                    herow->count = 0;
                } else if (objw->bun0 == 2) {
                    objw->bun0 = 15;
                    herow->count = 0;
                }
            }
        } else {
            if (objw->bun0 == 15) {
                objw->bun0 = 2;
            }
            if ((objw->bun0 != 10 || !(objw->spd[1] < 0.0f)) && objw->bun0 != 7 && objw->bun0 != 27 && objw->bun0 != 40 && herow->trg & GameGbl.k_atck_button) {
                if (!(herow->gimm_flag & 0x2000)) {
                    SetKazd(objw);
                } else {
                    hSeKeyOn(0xc80c80ca0df0d, objw->posi, 0);
                }
                objw->bun0 = 7;
                herow->timer = 0;
                herow->count = 0;
            }
        }

        if (objw->bun0 == 27) {
            Hero_SJump_Sub(objw, herow);
        }
    } else if (objw->bun0 != 6 && objw->bun0 != 35 && objw->bun0 != 40 && herow->trg & GameGbl.k_atck_button) {
        herow->timer = 0;
        if (!(objw->reg0 & 1)) {
            if (!(herow->gimm_flag & 0x2000)) {
                SetKazd(objw);
            } else {
                hSeKeyOn(0xc80c80ca0df0d, objw->posi, 0);
            }
            objw->bun0 = 6;
            herow->count = 0;
        } else {
            herow->count = 0;
            herow->mochifuku->reg2 |= 0x40;
            hSeKeyOn(0xc80c80ca20105, objw->posi, 0);
            objw->bun0 = 8;
        }
    }

    if ((objw->bun0 == 7 || objw->bun0 == 9) && herow->count > 15) {
        objw->bun0 = 11;
    }
    if ((objw->bun0 == 6 || objw->bun0 == 8) && herow->count > 15) {
        objw->bun0 = 11;
    }

    if (objw->spd[1] > 0.0f) {
        Hero_JumpDown_Sub(objw, herow);
    } else if (objw->spd[1] < 0.0f) {
        TenjoHit(objw, herow);
    }
    if (objw->spd[1] <= 0.0f) {
        herow->rakka_cnt = 0;
    }

    if (!herow->yuka_hit && herow->lvl & GameGbl.k_jump_button && objw->bun0 != 40 && !(herow->spflag2 & 1) && objw->spd[1] > 2.0f && !(objw->reg0 & 1)) {
        if (GameGbl.vision >> 8 != 1) {
            herow->se_id9 = hSeKeyOn(0xc80c80da10004, objw->posi, 0);
        }
        objw->bun0 = 20;
        herow->spflag2 |= 1;
        objw->spd[1] = 1.0483398f;
        herow->count = 0;
    }
    if (herow->se_id9 != -1 && objw->bun0 != 20) {
        hSeKeyOff(herow->se_id9);
        herow->se_id9 = -1;
    }

    if (!herow->yuka_hit_old && herow->yuka_hit) {
        s32 obj = -1;
        switch (GameGbl.vision >> 8) {
            case 5:
                if (herow->f_phcode != 0xFFFF) {
                    obj = hSeKeyOn(0x4b04b00ca0a207, objw->posi, 0);
                }
                break;
            case 10:
                obj = hSeKeyOn(0x4b04b00ca0a208, objw->posi, 0);
                break;
            case 14:
                obj = hSeKeyOn(0x4b04b00ca0a209, objw->posi, 0);
                break;
        }

        if (obj != -1) {
            sceVu0FVECTOR vf;
            f32 var_f12;
            ee_square(vf, objw->spd);
            var_f12 = ee_sqrt_xz_f12(vf) * 50.0f;
            var_f12 = 0.7f + (var_f12 - 360.0f) / 220.0f * 0.3f;
            hSeSetObjVol(obj, var_f12);
        }
    }

    herow->yuka_hit_old = herow->yuka_hit;
    MichiBunki2(&objw->rtw, objw->posi);
    objw->spd[0] += kspd[0];
    objw->spd[2] += kspd[2];
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    sbHeroKabeCheck(objw, herow);
    objw->posi[1] += objw->spd[1];
    if (objw->bun0 == 20 && herow->count < 25) {
        objw->spd[0] /= 1.08f;
        objw->spd[2] /= 1.08f;
    }
    objw->spd[0] /= 1.03f;
    objw->spd[2] /= 1.03f;
    herow->count++;
    herow->dead_cnt++;
    herow->area_cnt++;
    herow->rakka_cnt++;
    herow->jmp_cnt++;
    objw->rtw.mcn = GetMichinori(&objw->rtw);

    {
        sceVu0FVECTOR cpos;
        sceVu0FVECTOR vw;
        MichiPosi(&objw->rtw, cpos);
        if (herow->center_time > 0.0f) {
            sceVu0SubVector(vw, cpos, objw->posi);
            objw->posi[0] += vw[0] / herow->center_time;
            objw->posi[2] += vw[2] / herow->center_time;
            herow->center_time--;
        } else {
            herow->center_time = 0.0f;
        }
    }
}

void _nkSbDrawTTriangle(sceVu0FVECTOR vf0, sceVu0FVECTOR vf1, sceVu0FVECTOR vf2, sceVu0FVECTOR posi, sceVu0FVECTOR rot, sceVu0IVECTOR rgba) {
    sceVu0FMATRIX lmat;
    sceVu0IVECTOR vi0;
    sceVu0IVECTOR vi1;
    sceVu0IVECTOR vi2;
    qword packet_buff[8];
    nkGifPacket pack;
    nkGifPacket *pp = &pack;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, posi);
    sceVu0MulMatrix(lmat, GameGbl.wsm, lmat);
    sceVu0RotTransPers(vi0 ,lmat, vf0, 1);
    sceVu0RotTransPers(vi1, lmat, vf1, 1);
    sceVu0RotTransPers(vi2, lmat, vf2, 1);
    sceVu0ITOF4Vector(vf0, vi0);
    sceVu0ITOF4Vector(vf1, vi1);
    sceVu0ITOF4Vector(vf2, vi2);

    if (!sceVu0ClipScreen3(vf0, vf1, vf2)) {
        pp->size = 0;
        pp->buf = (nkQWdata *)packet_buff;

        pp->buf[pp->size].ul128 = 0;
        pp->buf[pp->size++].ul32[0] = 0x70000000 | 7;
        pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(3, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRI, 1, 0, 0, 1, 0, 0, 1, 0), 0, 2);
        pp->buf[pp->size++].ul64[1] = SCE_GS_RGBAQ | SCE_GS_XYZ2 << 4;

        vi0[2] = 0xFFFF;
        vi1[2] = 0xFFFF;
        vi2[2] = 0xFFFF;

        pp->buf[2].ul32[0] = rgba[0];
        pp->buf[2].ul32[1] = rgba[1];
        pp->buf[2].ul32[2] = rgba[2];
        pp->buf[2].ul32[3] = rgba[3];
        pp->buf[3].ul32[0] = vi0[0];
        pp->buf[3].ul32[1] = vi0[1];
        pp->buf[3].ul32[2] = vi0[2];
        pp->buf[3].ul32[3] = vi0[3];

        pp->buf[4].ul32[0] = rgba[0];
        pp->buf[4].ul32[1] = rgba[1];
        pp->buf[4].ul32[2] = rgba[2];
        pp->buf[4].ul32[3] = rgba[3];
        pp->buf[5].ul32[0] = vi1[0];
        pp->buf[5].ul32[1] = vi1[1];
        pp->buf[5].ul32[2] = vi1[2];
        pp->buf[5].ul32[3] = vi1[3];

        pp->buf[6].ul32[0] = rgba[0];
        pp->buf[6].ul32[1] = rgba[1];
        pp->buf[6].ul32[2] = rgba[2];
        pp->buf[6].ul32[3] = rgba[3];
        pp->buf[7].ul32[0] = vi2[0];
        pp->buf[7].ul32[1] = vi2[1];
        pp->buf[7].ul32[2] = vi2[2];
        pp->buf[7].ul32[3] = vi2[3];

        FlushCache(0);
        sceDmaSend(DmaChGIF, pp->buf);
        sceDmaSync(DmaChGIF, 0, 0);
    }
}