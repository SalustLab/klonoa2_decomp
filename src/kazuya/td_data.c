#include "kazuya/td_job.h"
#include "kazuya/cvar.h"
#include "kazuya/mcard.h"
#include "hoshino/h_sound.h"
#include <eekernel.h>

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

typedef struct {
    COMMONDATA common;
    TD_GAMEDATA buf[4];
} USERDATA;

typedef struct {
    u64 sum;
    s32 last;
    s32 unk0C;
    USERDATA buf[4];
} SAVEDATA;

extern struct {
    char names[4][256];
    void *data[4];
    s32 sizes[4];
} D_350320;

extern s32 userdata_no;
extern s32 gamedata_no;
extern SAVEDATA *savedata;
extern COMMONDATA cmndat;
extern TD_GAMEDATA gamdat;
extern MCARD_STAT mc_status;
extern s32 fromwmap_flag;
extern s32 notmake_flag;
extern s16 disp_locate_X;
extern s16 disp_locate_Y;
extern s32 mcard_check_kl2(MCARD_STAT *stat);
extern u64 calc_sum(void);
extern void kzTD_Init_Fade(s32 mode);
void kzTD_Init_UserData(USERDATA *usd);

void kzTD_Init_CommonData(COMMONDATA *cmd) {
    s16 name[10];
    s32 i;

    memset(name, 0, sizeof(name));
    name[0] = 4;
    cmd->exist = 0;
    cmd->last = 0;
    for (i = 0; i < 10; i++) {
        cmd->name[i] = name[i];
    }
    cmd->pad = 0;
    cmd->sound = 1;
    cmd->disploc_X = 0;
    cmd->disploc_Y = 0;
}

void kzTD_Init_GameData(TD_GAMEDATA *gmd) {
    s32 i;

    gmd->exist = 0;
    gmd->remain = 3;
    gmd->diverge = 0;
    gmd->clear = 0;
    gmd->cov_yume = 0;
    for (i = 0; i < 6; i++) {
        gmd->genju_time[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        gmd->ex_time[i] = 0;
    }
    for (i = 0; i < 18; i++) {
        gmd->stg_yume[i] = 0;
        gmd->stg_mmd[i] = 0;
        gmd->ok_data[i] = 0;
    }
    for (i = 0; i < POINT_NUM; i++) {
        gmd->pnt_kind[i] = -1;
    }
    gmd->pnt_kind[POINT_STG_01] = 0;
    gmd->point = POINT_STG_01;
    gmd->clear_string = 301;
    hr_pflag_memcClear(&gmd->hr_data);
}

void kzTD_Init_PadType(void) {
    s32 jump = 0x50;
    s32 attack = 0xA0;

    GameGbl.k_jump_button = jump;
    GameGbl.k_atck_button = attack;
}

void kzTD_Reflect_PadType(void) {
    s32 jump, attack;

    if (!cmndat.pad) {
        jump = 0x50;
        attack = 0xA0;
    } else {
        jump = 0xA0;
        attack = 0x50;
    }
    GameGbl.k_jump_button = jump;
    GameGbl.k_atck_button = attack;
}

void kzTD_Reflect_UserData(void) {
    kzTD_Reflect_PadType();
    hSndSetStereo(cmndat.sound);
    disp_locate_X = cmndat.disploc_X;
    disp_locate_Y = cmndat.disploc_Y;
    hr_pflag_memcLoad(&gamdat.hr_data);
    FlushCache(WRITEBACK_DCACHE);
}

void kzTD_Init_SaveData(void *data) {
    SAVEDATA *svd = data;
    s32 i;

    svd->last = 0;
    for (i = 0; i < 4; i++) {
        kzTD_Init_UserData(&svd->buf[i]);
    }
    strcpy(D_350320.names[0], "icon.sys");
    strcpy(D_350320.names[1], "icon1.ico");
    strcpy(D_350320.names[2], "icon2.ico");
    strcpy(D_350320.names[3], "icon3.ico");
    D_350320.sizes[0] = 0x3C4;
    D_350320.sizes[1] = 0x1F0B0;
    D_350320.sizes[2] = 0x1F0B0;
    D_350320.sizes[3] = 0x199F0;
    FlushCache(WRITEBACK_DCACHE);
}

void kzTD_Init_SystemData(void) {
    clear_event_no = -1;
    route_anime_no = -1;
    wmap_start_act_flag = 0;
    mmd_complete_stage = -1;
}

void kzTD_Init_UserData(USERDATA *usd) {
    s32 i;

    kzTD_Init_CommonData(&usd->common);
    for (i = 0; i < 4; i++) {
        kzTD_Init_GameData(&usd->buf[i]);
    }
    FlushCache(WRITEBACK_DCACHE);
}

void kzTD_Load_UserData(void) {
    u8 *src, *dst;
    u32 i;

    FlushCache(WRITEBACK_DCACHE);
    src = (u8 *)&savedata->buf[userdata_no].common;
    dst = (u8 *)&cmndat;
    for (i = 0; i < sizeof(cmndat); i++, src++, dst++) {
        *dst = *src;
    }
    src = (u8 *)&savedata->buf[userdata_no].buf[gamedata_no];
    dst = (u8 *)&gamdat;
    for (i = 0; i < sizeof(gamdat); i++, src++, dst++) {
        *dst = *src;
    }
    kzTD_Init_SystemData();
    FlushCache(WRITEBACK_DCACHE);
    cmndat.exist = 1;
    gamdat.exist = 1;
    FlushCache(WRITEBACK_DCACHE);
    kzTD_Reflect_UserData();
}

void kzTD_Save_UserData(void) {
    u8 *src, *dst;
    u32 i;

    savedata->last = userdata_no;
    cmndat.last = gamedata_no;
    cmndat.disploc_X = disp_locate_X;
    cmndat.disploc_Y = disp_locate_Y;
    hr_pflag_memcSave(&gamdat.hr_data);
    FlushCache(WRITEBACK_DCACHE);
    src = (u8 *)&cmndat;
    dst = (u8 *)&savedata->buf[userdata_no].common;
    for (i = 0; i < sizeof(cmndat); i++, src++, dst++) {
        *dst = *src;
    }
    src = (u8 *)&gamdat;
    dst = (u8 *)&savedata->buf[userdata_no].buf[gamedata_no];
    for (i = 0; i < sizeof(gamdat); i++, src++, dst++) {
        *dst = *src;
    }
    FlushCache(WRITEBACK_DCACHE);
    savedata->sum = calc_sum();
    FlushCache(WRITEBACK_DCACHE);
}

s32 func_0017D298(void) {
    s32 i, j;
    s32 match;

    for (i = 0; i < 4; i++) {
        COMMONDATA *cmd = &savedata->buf[i].common;
        if (cmd->exist) {
            j = -1;
            match = 1;
            do {
                j++;
                if (cmd->name[j] != cmndat.name[j]) {
                    match = 0;
                }
            } while (cmd->name[j]);
            if (match) {
                return i;
            }
        }
    }
    return -1;
}

s32 func_0017D320(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        USERDATA *usd = &savedata->buf[i];
        if (!usd->common.exist) {
            return i;
        }
    }
    return -1;
}

s32 kzTD_Check_Unload(s32 job) {
    s32 result = 0;

    if (!fromwmap_flag && !notmake_flag && job >= 0 &&
        mcard_check_kl2(&mc_status) == 1 && mc_status.status == -11) {
        result = 1;
        td_jobcnt_next0 = job;
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
    return result;
}
