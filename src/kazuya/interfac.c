#include "interfac.h"

typedef struct {
    s8 exist;
    s8 last;
    s16 name[10];
    s8 pad;
    s8 sound;
    s16 disploc_X;
    s16 disploc_Y;
} COMMONDATA;

// The retail slot starts its eighteen quadwords at +0x80 and HRMEMC at +0x1A0.
typedef struct {
    s16 exist;
    s8 remain;
    u8 diverge;
    s32 genju_time[6];
    s32 ex_time[2];
    u64 clear;
    u8 cov_yume;
    u8 stg_yume[18];
    s8 stg_mmd[18];
    s8 pnt_kind[25];
    s32 point;
    s32 clear_string;
    u128 ok_data[18];
    HRMEMC hr_data;
} TD_GAMEDATA;

extern TD_GAMEDATA gamdat;
extern COMMONDATA cmndat;
extern s32 first_enter, ttllogo_flag, saveornot_flag, aftersave_goto;
extern s32 ttlppt_cancel_flag, mommet_mode, mmh_puppet_scene, retry_vision;
extern s32 mmd_complete_stage, cloud_flag, wm_jobcnt, td_jobcnt, pause_interval;
extern s32 td_jobcnt_next0, vision_count, pause_return;
extern void (*kzWorldMapJobTbl[])();
extern void (*kzTwoDmsnJobTbl[])();
extern s32 kz_Get_StageMode();
extern s32 kz_Get_KazuyaStageNo();
extern s32 kz_Get_RetryVision();
extern s32 kz_Get_Cont_NormalStageNo();
extern s32 kz_Get_Cont_BossStageNo();
extern s32 kz_Get_YumeCompleteStages();
extern s32 kz_Check_Clear_CurrentStage();
extern u128 *OkOkanoData();
extern void nkChangeArea(u32 vision, s32 route, s32 distance, f32 height);
extern void KumoDraw();
extern void kzTD_Draw_BackDecoration();
extern void kzTD_Draw_Cloud_Core();
extern void kz_Set_KL2System_Light(s32 mode);
extern void kzTD_Draw_Fade();
extern void kzSetLocateDisp();
extern void func_00175C48();
extern void kzTD_Draw_PressStart(s32 mode);
extern void kzTD_Change_Job();
extern void TkAddEffect(s32 id);
extern void TkRemoveEffect(s32 id);
extern void kzSetDispMaskOn();
extern void kzSetDispMaskOff();
extern s32 kz_Draw_KlonoaWorks();

s32 kzCheckGenju();
s32 kzCheckLastBoss();
s32 kzCheckGameClearAll();
void kzSaveRemain(s8 remain);
void kzSaveCovYume(u8 value);
void kzSaveStgYume(s32 stage, u8 value);
s32 kzSaveStgDolls(s32 stage, s8 value);
void kzSaveOkData(s32 stage, u128 *data);

s32 klworks_flag = 0;
DL_STATUS dl_status = DL_STATUS_NML_LOAD;
s32 ret_gameread = 0;

void kzLoadCommonGms() {
    u8 *gms = (u8 *)hGetSysDataAddr(7);
    if (gms != NULL) {
        nkLoadGms(gms + ((u32 *)gms)[1]);
        sceGsSyncPath(0, 0);
    }
}

u32 kzGetVisionTitle(s32 mode) {
    u32 vision;

    if (first_enter) {
        vision = 0x1E00;
    } else {
        switch (mode) {
            case 0:
                vision = 0x1E00;
                break;
            case 1:
                vision = 0x1E01;
                break;
            case 2:
                vision = 0x1E02;
                ttllogo_flag = 0;
                break;
            default:
                vision = 0x1E02;
                ttllogo_flag = 1;
                break;
        }
    }
    return vision;
}

void kzReturnTitle(s32 mode) {
    nkChangeArea(kzGetVisionTitle(mode), 0, 0, 0.0f);
}

u32 kzGetVisionSave() {
    s32 mode = kz_Get_StageMode();
    switch (mode) {
        case 0:
            saveornot_flag = 1;
            aftersave_goto = 0;
            break;
        case 1:
            saveornot_flag = 1;
            if (kzCheckGenju()) {
                aftersave_goto = 1;
            } else if (kzCheckLastBoss()) {
                aftersave_goto = 2;
            } else {
                aftersave_goto = 0;
            }
            break;
        case 2:
        case 3:
        default:
            saveornot_flag = 0;
            aftersave_goto = 0;
            break;
    }
    return 0x1F00;
}

void kzReturnSave() {
    s32 stage = kz_Get_Cont_NormalStageNo();
    s32 boss = kz_Get_Cont_BossStageNo();

    nkChangeArea(kzGetVisionSave(), 0, 0, 0.0f);
    mmd_complete_stage = -1;
    if (stage < 0 && (boss < 0 || kzCheckGenju())) {
        return;
    }
    hrStageEnd();
    if (stage != STAGE_EX1 && stage != STAGE_EX2) {
        kzSaveRemain(GameGbl.kloZanki[0]);
    }
    if (stage >= 0) {
        kzSaveCovYume(OkDPcnt());
        kzSaveStgYume(stage, OkDPSTcnt());
        if (!(gamdat.clear & (1UL << 36)) && kz_Get_YumeCompleteStages() >= 18) {
            gamdat.clear |= 1UL << 36;
        }
        if (kzCheckGameClearAll()) {
            gamdat.clear_string = 0x14B;
        }
        if (kzSaveStgDolls(stage, OkEXcnt())) {
            mmd_complete_stage = stage;
        }
        kzSaveOkData(stage, OkOkanoData());
    }
}

u32 kzGetVisionWorldMap() {
    return 0x2200;
}

void kzReturnWorldMap() {
    nkChangeArea(kzGetVisionWorldMap(), 0, 0, 0.0f);
}

void kzSetTPCFlag() {
    ttlppt_cancel_flag = 1;
}

s32 kzCheckSelect() {
    return kz_Get_StageMode() == 3;
}

s32 kzCheckLastBoss() {
    return GameGbl.vision == 0x1B00;
}

s32 kzCheckGenju() {
    return mommet_mode == 1;
}

u32 kzGetVisionGenju() {
    return 0x2301;
}

void kzReturnGenju() {
    if (kzCheckGenju()) {
        nkChangeArea(kzGetVisionGenju(), 0, 0, 0.0f);
    }
}

s32 kzCheckTheater() {
    return mommet_mode == 2;
}

u32 kzGetVisionTheater() {
    return 0x2301;
}

void kzReturnTheater() {
    if (kzCheckTheater()) {
        nkChangeArea(kzGetVisionTheater(), 0, 0, 0.0f);
    }
}

s32 kzGetScene() {
    return mmh_puppet_scene;
}

u32 kzGetVisionMommetTop() {
    return 0x2301;
}

void kzReturnMommetTop() {
    nkChangeArea(kzGetVisionMommetTop(), 0, 0, 0.0f);
}

u32 kzGetVisionVOver() {
    return 0x2000;
}

void kzReturnVOver() {
    retry_vision = kz_Get_RetryVision();
    nkChangeArea(kzGetVisionVOver(), 0, 0, 0.0f);
}

s32 kzCheckSRoll() {
    return kz_Get_KazuyaStageNo() == 0x21;
}

u32 kzGetVisionSRoll() {
    return 0x2100;
}

void kzReturnSRoll() {
    nkChangeArea(kzGetVisionSRoll(), 0, 0, 0.0f);
}

s32 kzLoadRemain() {
    if (GameGbl.playdemo_flag) {
        return 3;
    }
    return gamdat.remain;
}

void kzSaveRemain(s8 remain) {
    gamdat.remain = remain;
}

s32 kzLoadGenjuTime(s32 stage) {
    return gamdat.genju_time[stage];
}

s32 kzSaveGenjuTime(s32 stage, s32 time) {
    s32 updated = 0;
    if (gamdat.genju_time[stage] == 0) {
        gamdat.genju_time[stage] = time;
        updated = 1;
    } else if (time < gamdat.genju_time[stage]) {
        gamdat.genju_time[stage] = time;
        updated = 1;
    }
    return updated;
}

s32 kzLoadExtraTime(s32 stage) {
    return gamdat.ex_time[stage ? 1 : 0];
}

s32 kzSaveExtraTime(s32 stage, s32 time) {
    s32 updated = 0;
    stage = stage != 0;
    if (gamdat.ex_time[stage] == 0) {
        gamdat.ex_time[stage] = time;
        updated = 1;
    } else if (time <= gamdat.ex_time[stage]) {
        gamdat.ex_time[stage] = time;
        updated = 1;
    }
    return updated;
}

s32 kzLoadCovYume() {
    if (GameGbl.playdemo_flag) {
        return 0;
    }
    return gamdat.cov_yume;
}

void kzSaveCovYume(u8 value) {
    gamdat.cov_yume = value;
}

s32 func_001753B8(s32 stage) {
    if (GameGbl.playdemo_flag) {
        return 0;
    }
    return gamdat.stg_yume[stage];
}

void kzSaveStgYume(s32 stage, u8 value) {
    if (gamdat.stg_yume[stage] < value) {
        gamdat.stg_yume[stage] = value;
    }
}

s32 kzLoadStgDolls(s32 stage) {
    return gamdat.stg_mmd[stage];
}

s32 kzSaveStgDolls(s32 stage, s8 value) {
    s32 complete = 0;
    if (gamdat.stg_mmd[stage] < value) {
        complete = value >= 6;
    }
    gamdat.stg_mmd[stage] = value;
    return complete;
}

u128 *kzLoadOkData(s32 stage) {
    return &gamdat.ok_data[stage];
}

void kzSaveOkData(s32 stage, u128 *data) {
    gamdat.ok_data[stage] = *data;
}

s32 kzGetPadType() {
    return cmndat.pad;
}

s32 kzCheckGameClear() {
    return (s32)(gamdat.clear >> 28) & 1;
}

s32 kzCheckGameClearAll() {
    u64 clear = gamdat.clear;
    u64 mask = (1UL << 36) | (1UL << 28);
    return (clear & mask) == mask;
}

void kzGameMainCL() {
    switch (cloud_flag) {
        case 1:
            KumoDraw();
            kzTD_Draw_BackDecoration();
            break;
        case 2:
            KumoDraw();
            break;
        case 3:
            kzTD_Draw_Cloud_Core();
            kzTD_Draw_BackDecoration();
            break;
    }
    cloud_flag = 0;
}

void kzGameMainWM() {
    if (kz_Get_KazuyaStageNo() >= 0) {
        kz_Set_KL2System_Light(0);
    }
    kzWorldMapJobTbl[wm_jobcnt]();
}

void kzGameMainTD() {
    if (pause_interval > 0) {
        pause_interval--;
    }
    kzTwoDmsnJobTbl[td_jobcnt]();
    kzTD_Draw_Fade();
    kzSetLocateDisp();
}

void kzInitNowload() {
    klworks_flag = GameGbl.vision == 0x0105;
    dl_status = DL_STATUS_NML_LOAD;
    ret_gameread = 0;
    if (klworks_flag) {
        func_00175C48();
    }
}

s32 kzCheckNowload() {
    s32 stage = kz_Get_KazuyaStageNo();
    if (stage < 34) {
        if (stage >= 30) {
            return 0;
        }
    }
    return 1;
}

s32 kzDrawNowload() {
    s32 result;
    s32 mask = 0;
    s32 works;

    if (ret_gameread == 0) {
        ret_gameread = hGameReadOK();
    }

    switch (dl_status) {
        case DL_STATUS_NML_LOAD:
        case DL_STATUS_CMN_LOAD:
            result = ret_gameread;
            if (result != 0) {
                if (dl_status == DL_STATUS_NML_LOAD) {
                    ret_gameread = 0;
                }
                dl_status++;
            }
            break;
        case DL_STATUS_NML_TRANS:
        case DL_STATUS_NML_END:
            result = 0;
            dl_status++;
            break;
        case DL_STATUS_CMN_END:
        default:
            result = 1;
            break;
    }

    if (klworks_flag) {
        if (dl_status == DL_STATUS_CMN_LOAD || dl_status == DL_STATUS_CMN_END) {
            works = kz_Draw_KlonoaWorks();
        }
        if (dl_status == DL_STATUS_CMN_END) {
            result = works;
            mask = result;
        }
    } else if (kzCheckNowload()) {
        if (dl_status == DL_STATUS_NML_END) {
            TkAddEffect(28);
        }
        if (dl_status == DL_STATUS_CMN_END) {
            TkRemoveEffect(28);
            mask = 1;
        }
    } else {
        mask = 1;
    }

    if (mask) {
        kzSetDispMaskOn();
    } else {
        kzSetDispMaskOff();
    }
    kzSetLocateDisp();
    return result;
}

void kzDrawPressStartDemo() {
    kzTD_Draw_PressStart(1);
}

void kzVisionStartOn() {
    if ((kz_Get_StageMode() == 0 || kz_Get_StageMode() == 1) && td_jobcnt != 0x8B) {
        if (kz_Check_Clear_CurrentStage()) {
            TkAddEffect(37);
        } else {
            TkAddEffect(26);
        }
        vision_count = 0;
        td_jobcnt_next0 = 0x8B;
        kzTD_Change_Job();
    }
}

void kzVisionClearOn() {
    TkAddEffect(27);
}

void kzGenjuRetrySelectOn() {
    if (kz_Get_StageMode() == 1 && kzCheckGenju()) {
        td_jobcnt_next0 = 0x9C;
        kzTD_Change_Job();
    }
}

void kzPauseOn() {
    if (pause_interval > 0) {
        return;
    }
    switch (td_jobcnt) {
        case 0:
            pause_return = 0;
            break;
        case 0x8B:
            pause_return = 0x8B;
            break;
        default:
            return;
    }
    switch (kz_Get_StageMode()) {
        case 0:
            td_jobcnt_next0 = 0x88;
            break;
        case 1:
            if (kzCheckGenju()) {
                td_jobcnt_next0 = 0x99;
            } else {
                td_jobcnt_next0 = 0x88;
            }
            break;
        default:
            return;
    }
    kzTD_Change_Job();
}
