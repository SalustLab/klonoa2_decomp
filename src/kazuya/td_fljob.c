#include "kazuya/td_job.h"
#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "hoshino/h_game.h"
#include "hoshino/h_str.h"
#include "nakano/sinit.h"
#include <eekernel.h>

typedef struct {
    s32 port;
    s32 slot;
    s32 type;
    s32 free;
    s32 status;
    s32 ent;
    s32 size;
    char *path;
} MCARD_STAT;

typedef struct {
    s8 exist;
    s8 last;
    s16 name[10];
    s8 pad;
    s8 sound;
    s16 disploc_X;
    s16 disploc_Y;
} COMMONDATA;

// The file selector steps by 0x720 per user, then by 0x1C0 from +0x20 per slot.
typedef struct {
    COMMONDATA common;
    struct {
        GAMEDATA data;
    } __attribute__((aligned(16))) buf[4];
} USERDATA;

typedef struct {
    u64 sum;
    s32 last;
    s32 unk0C;
    USERDATA buf[4];
} SAVEDATA;

typedef struct {
    s8 select;
    s8 win_no;
    s8 idx_page;
    s8 idx_plate;
    s16 nextY;
    s16 nextN;
    s16 nextU;
} FILMES_INFO;

extern s32 tmp_usd_no;
extern s32 tmp_gmd_no;
extern s32 userdata_no;
extern s32 gamedata_no;
extern SAVEDATA *savedata;
extern s16 disp_locate_X;
extern s16 disp_locate_Y;
extern DVECTOR STRBASE_OPT_SCREXPLAIN;
extern KZCOLOR FCOL_STD;
extern MCARD_STAT mc_status;
extern u8 D_34C680[];
extern void mcard_init_kl2(MCARD_STAT *stat);
extern s32 mcard_check_kl2(MCARD_STAT *stat);
extern s32 mcard_read_kl2(MCARD_STAT *stat, void *data);
extern s32 mcard_write_kl2(MCARD_STAT *stat, void *data, s32 size);
extern s32 mcard_format_kl2(MCARD_STAT *stat);
extern s32 mcard_create_kl2(MCARD_STAT *stat);
extern void kzReturnWorldMap();
extern POINT_INFO *kzWM_Get_PointInfo(s32 point);
extern void kzTD_Init_SaveData(SAVEDATA *svd);
extern void kzTD_Load_UserData();
extern void kzTD_Save_UserData();
extern s32 func_0017D298();
extern s32 func_0017D320();
extern s32 kzTD_Check_Unload(s32 job);
extern void kzTD_Step_Job(s32 add);
extern void kzTD_Draw_Common_Ttl();
extern void kzTD_Init_Fade(s32 mode);
extern void kzTD_Set_GsEnv_Std();
extern s32 kzTD_Set_Fade(s32 mode);
extern void kzTD_Draw_Cloud(s32 mode);
extern void kzTD_Draw_SelViewer(s32 sel_no);
extern void kzTD_Init_Selector(s32 sel_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Selector(s32 sel_no);
extern void kzTD_Close_Selector(s32 sel_no, s32 mode);
extern s8 kzTD_Get_IdxPlate(s32 sel_no);
extern u8 kzTD_Get_SelFlag(s32 sel_no);
extern void kzTD_CsrMove_Up(s32 sel_no);
extern void kzTD_CsrMove_Down(s32 sel_no);
extern void kzTD_Init_Window(s32 win_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Window(s32 win_no);
extern void kzTD_Set_PlateStr(s32 sel_no, s32 plate, s16 *str);
extern s16 *kzSTR_Get_StringPtr(s32 str_no);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzSTR_Draw_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str);
extern void kzTD_Draw_UnderLine(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzTD_Draw_UnderLine_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str);
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern void kzNUM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 figure, u32 num);

DVECTOR STRBASE_FIL_NAME = { 259, 152 };
DVECTOR STRBASE_FIL_DATA = { 265, 196 };
DVECTOR STRBASE_FIL_STAGE = { 351, 196 };
DVECTOR GIMBASE_FIL_REMAIN = { 516, 186 };
DVECTOR NUMBASE_FIL_REMAIN = { 552, 194 };
DVECTOR GIMBASE_FIL_BOOK = { 322, 186 };
DVECTOR GIMBASE_FIL_RING = { 350, 186 };
DVECTOR GIMBASE_FIL_DATCSR = { 254, 182 };
DVECTOR GIMSIZE_FIL_DATCSR = { 340, 40 };
DVECTOR GIMBASE_1ST_TRIALMES = { 64, 176 };
KZCOLOR FCOL_FIL_LASTDAT = { 100, 25, 0, 128 };
KZCOLOR GCOL_FIL_DATCSR0 = { 0, 190, 216, 128 };
KZCOLOR GCOL_FIL_DATCSR1 = { 20, 110, 220, 128 };
s32 datcsr_offset = 0;
s32 fromwmap_flag = 0;
s32 notmake_flag = 0;
s32 makenew_flag = 0;

FILMES_INFO filmes_array[] = {
    { 1, 20, 0, 1, 11, 1, -1 },
    { 1, 21, 0, 1, 11, 1, 1 },
    { 1, 22, 0, 1, 11, 1, 1 },
    { 1, 26, 0, 1, 11, 1, 1 },
    { 0, 0, 0, 0, 27, 27, -1 },
    { 0, 1, 0, 0, 27, 27, 31 },
    { 0, 3, 0, 0, 27, 27, 31 },
    { 0, 10, 0, 0, 27, 27, 31 },
    { 0, 6, 0, 0, 31, 31, 31 },
    { 0, 7, 0, 0, 27, 27, 31 },
    { 0, 11, 0, 0, 45, 45, -1 },
    { 0, 12, 0, 0, 27, 27, 31 },
    { 1, 2, 0, 1, 36, 27, 31 },
    { 0, 27, 0, 0, 27, 27, 31 },
    { 0, 0, 0, 0, 19, 19, -1 },
    { 0, 1, 0, 0, 19, 19, 47 },
    { 0, 3, 0, 0, 19, 19, 47 },
    { 0, 23, 0, 0, 19, 19, 47 },
    { 0, 24, 0, 0, 19, 19, 47 },
    { 0, 27, 0, 0, 19, 19, 47 },
    { 1, 2, 0, 1, 62, 53, 57 },
    { 1, 9, 0, 1, 90, 53, 57 },
    { 0, 0, 0, 0, 53, 53, -1 },
    { 0, 1, 0, 0, 53, 53, 57 },
    { 0, 3, 0, 0, 53, 53, 57 },
    { 0, 10, 0, 0, 53, 53, 57 },
    { 0, 13, 0, 0, 53, 53, 57 },
    { 0, 6, 0, 0, 57, 57, 57 },
    { 0, 7, 0, 0, 53, 53, 57 },
    { 0, 11, 0, 0, 71, 71, -1 },
    { 0, 12, 0, 0, 53, 53, 57 },
    { 0, 27, 0, 0, 53, 53, 57 },
};

s32 kzTD_Job_1st_MCCheck_first = 1;
static s32 kzTD_Job_Mak_Exit_count = 0;
static s32 kzTD_Job_Sav_Exit_count = 0;
static s32 kzTD_Job_Fil_MakeSel_bgm_off_flag = 0;
static s32 kzTD_Job_Fil_LoadFileSel_bgm_off_flag = 0;
static s32 kzTD_Job_Fil_LoadDataSel_area_end_flag = 0;
static s32 kzTD_Job_Fil_LoadDataSel_area_end_arg;
s32 filmes_no = 0;

void kzTD_Set_PlateStr_FN(s32 sel_no) {
    s32 i;

    for (i = 0; i < 4; i++) {
        COMMONDATA *cmd = &savedata->buf[i].common;

        if (cmd->exist) {
            kzTD_Set_PlateStr(sel_no, i, cmd->name);
        } else {
            kzTD_Set_PlateStr(sel_no, i, kzSTR_Get_StringPtr(184));
        }
    }
}

void kzTD_Draw_Common_Fil(s32 usd_no) {
    DVECTOR pos0;
    DVECTOR pos1;
    DVECTOR pos2;
    DVECTOR pos3;
    DVECTOR pos4;
    DVECTOR pos5;
    s32 i;
    s32 offset;
    s32 array_data[4] = { 332, 333, 334, 335 };
    USERDATA *usd = &savedata->buf[usd_no];
    COMMONDATA *cmd = &savedata->buf[usd_no].common;

    if (cmd->exist) {
        kzSTR_Draw_Direct(&STRBASE_FIL_NAME, 0xFFFF, &FCOL_STD, cmd->name);
        kzTD_Draw_UnderLine_Direct(&STRBASE_FIL_NAME, 0xFFFF, &FCOL_STD, cmd->name);
        for (i = 0; i < 4; i++) {
            GAMEDATA *gmd = &usd->buf[i].data;
            KZCOLOR *col = cmd->last != i ? &FCOL_STD : &FCOL_FIL_LASTDAT;
            s32 flag = 0;

            if (gmd->clear & 0x10000000) {
                flag++;
            }
            if (gmd->clear & 0x1000000000ULL) {
                flag++;
            }
            offset = i * 40;
            pos0.vx = STRBASE_FIL_DATA.vx;
            pos0.vy = STRBASE_FIL_DATA.vy + offset;
            pos1.vx = STRBASE_FIL_STAGE.vx;
            pos1.vy = STRBASE_FIL_STAGE.vy + offset;
            pos2.vx = GIMBASE_FIL_REMAIN.vx;
            pos2.vy = GIMBASE_FIL_REMAIN.vy + offset;
            pos3.vx = NUMBASE_FIL_REMAIN.vx;
            pos3.vy = NUMBASE_FIL_REMAIN.vy + offset;
            pos4.vx = GIMBASE_FIL_BOOK.vx;
            pos4.vy = GIMBASE_FIL_BOOK.vy + offset;
            pos5.vx = GIMBASE_FIL_RING.vx;
            pos5.vy = GIMBASE_FIL_RING.vy + offset;
            kzSTR_Draw(&pos0, 0xFFFF, col, array_data[i]);
            if (gmd->exist) {
                kzSTR_Draw(&pos1, 0xFFFF, col, gmd->clear_string);
                kzGIM_Draw(&pos2, 0xFFFF, col, 110);
                kzNUM_Draw(&pos3, 0xFFFF, col, 1, 2, gmd->remain);
                if (flag > 0) {
                    kzGIM_Draw(&pos4, 0xFFFF, col, 138);
                }
                if (flag > 1) {
                    kzGIM_Draw(&pos5, 0xFFFF, col, 139);
                }
            }
        }
    } else {
        kzSTR_Draw(&STRBASE_FIL_NAME, 0xFFFF, &FCOL_STD, 184);
        kzTD_Draw_UnderLine(&STRBASE_FIL_NAME, 0xFFFF, &FCOL_STD, 184);
        for (i = 0; i < 4; i++) {
            offset = i * 40;
            pos0.vx = STRBASE_FIL_DATA.vx;
            pos0.vy = STRBASE_FIL_DATA.vy + offset;
            kzSTR_Draw(&pos0, 0xFFFF, &FCOL_STD, array_data[i]);
        }
    }
}

void kzTD_Job_1st_MCCheck() {
    if (td_jobcnt == 1) {
        if (kzTD_Job_1st_MCCheck_first) {
            mcard_init_kl2(&mc_status);
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 2) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                td_jobcnt_next0 = 5;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status == -11) {
                    if (kzTD_Job_1st_MCCheck_first) {
                        td_jobcnt_next0 = 5;
                    } else {
                        filmes_no = 0;
                        td_jobcnt_next0 = 25;
                    }
                    kzTD_Step_Job(2);
                } else if (mc_status.type != 2) {
                    filmes_no = 1;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.status == -2) {
                    td_jobcnt_next0 = 5;
                    kzTD_Step_Job(2);
                } else if (mc_status.ent <= 0) {
                    if (mc_status.free < 370) {
                        filmes_no = 2;
                        td_jobcnt_next0 = 25;
                    } else {
                        td_jobcnt_next0 = 5;
                    }
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 3) {
        s32 ret = mcard_read_kl2(&mc_status, D_34C680);

        if (ret == 0) {
            return;
        } else if (ret == -10) {
            filmes_no = 3;
            td_jobcnt_next0 = 25;
        } else if (ret != 1) {
            td_jobcnt_next0 = 5;
        } else {
            FlushCache(0);
            td_jobcnt_next0 = 5;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 4) {
        kzTD_Job_1st_MCCheck_first = 0;
        kzTD_Change_Job();
    }
}

void kzTD_Job_Fil_Message() {
    FILMES_INFO *info = &filmes_array[filmes_no];
    s32 win_no = info->win_no;
    s32 status;

    if (kzTD_Check_Unload(info->nextU) == 0) {
        if (td_jobcnt == 25) {
            kzTD_Init_Fade(1);
            kzTD_Init_Window(win_no, info->idx_page, info->idx_plate);
            kzTD_Step_Job(1);
        }
        status = kzTD_Draw_Window(win_no);
        if (status == 16) {
            return;
        } else if (status == 0) {
            td_jobcnt_next0 = info->nextY;
        } else {
            td_jobcnt_next0 = info->nextN;
        }
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mak_NotMake() {
    s32 status;

    if (td_jobcnt == 27) {
        kzTD_Init_Fade(1);
        kzTD_Init_Window(5, 0, 1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Window(5);
    if (status == 16) {
        return;
    } else if (status == 0) {
        notmake_flag = 1;
        kzTD_Init_SaveData(savedata);
        td_jobcnt_next0 = 96;
    } else {
        td_jobcnt_next0 = 31;
    }
    kzTD_Init_Fade(-1);
    kzTD_Change_Job();
}

void kzTD_Job_Mak_MakeNew() {
    s32 status;

    if (kzTD_Check_Unload(31) == 0) {
        if (td_jobcnt == 29) {
            kzTD_Init_Fade(1);
            kzTD_Init_Window(8, 0, 1);
            kzTD_Step_Job(1);
        }
        status = kzTD_Draw_Window(8);
        if (status == 16) {
            return;
        } else if (status == 0) {
            makenew_flag = 1;
            td_jobcnt_next0 = 73;
        } else {
            td_jobcnt_next0 = 27;
        }
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mak_MCCheck() {
    if (td_jobcnt == 31) {
        fromwmap_flag = 0;
        notmake_flag = 0;
        makenew_flag = 0;
        disp_locate_X = 0;
        disp_locate_Y = 0;
        userdata_no = 0;
        gamedata_no = 0;
        tmp_usd_no = userdata_no;
        tmp_gmd_no = gamedata_no;
        kzTD_Init_SaveData(savedata);
        hBgmChangeID(0, 0);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 32) {
        if (mcard_check_kl2(&mc_status) != 0) {
            kzTD_Step_Job(1);
        }
        return;
    }
    if (td_jobcnt == 33) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 6;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status == -11) {
                    filmes_no = 4;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.type != 2) {
                    filmes_no = 5;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.status == -2) {
                    filmes_no = 12;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.ent <= 0) {
                    if (mc_status.free < 370) {
                        filmes_no = 7;
                        td_jobcnt_next0 = 25;
                    } else {
                        td_jobcnt_next0 = 29;
                    }
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 34) {
        s32 ret = mcard_read_kl2(&mc_status, D_34C680);

        if (ret == 0) {
            return;
        } else if (ret == -10) {
            filmes_no = 13;
            td_jobcnt_next0 = 25;
        } else if (ret != 1) {
            filmes_no = 6;
            td_jobcnt_next0 = 25;
        } else {
            FlushCache(0);
            td_jobcnt_next0 = 73;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 35) {
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mak_MCFormat() {
    if (td_jobcnt == 36) {
        kzTD_Init_Window(18, 0, 0);
        kzTD_Step_Job(1);
    }
    kzTD_Draw_Window(18);
    if (td_jobcnt == 37) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 6;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status != -2) {
                    td_jobcnt_next0 = 31;
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Init_Fade(1);
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 38) {
        switch (mcard_format_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 9;
                td_jobcnt_next0 = 25;
                break;
            case 1:
                filmes_no = 8;
                td_jobcnt_next0 = 25;
                break;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 39) {
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mak_MCWrite() {
    s32 win_no = 15;

    if (td_jobcnt == 40) {
        if (notmake_flag == 1) {
            td_jobcnt_next0 = 45;
            kzTD_Change_Job();
            return;
        }
        kzTD_Save_UserData();
        kzTD_Init_Window(win_no, 0, 0);
        kzTD_Step_Job(1);
    }
    kzTD_Draw_Window(win_no);
    if (td_jobcnt == 41) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 6;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(3);
                break;
            case 1:
                if (mc_status.status != 0) {
                    td_jobcnt_next0 = 31;
                    kzTD_Step_Job(3);
                } else if (makenew_flag) {
                    kzTD_Init_Fade(1);
                    kzTD_Step_Job(1);
                } else {
                    kzTD_Step_Job(2);
                }
                break;
        }
    }
    if (td_jobcnt == 42) {
        switch (mcard_create_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 11;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                kzTD_Step_Job(1);
                break;
        }
    }
    if (td_jobcnt == 43) {
        switch (mcard_write_kl2(&mc_status, D_34C680, 0x1CA0)) {
            case 0:
                return;
            default:
                filmes_no = 11;
                td_jobcnt_next0 = 25;
                break;
            case 1:
                filmes_no = 10;
                td_jobcnt_next0 = 25;
                break;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 44) {
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mak_Exit() {
    POINT_INFO *point = kzWM_Get_PointInfo(POINT_STG_01);

    if (td_jobcnt == 45) {
        kzTD_Job_Mak_Exit_count = 0;
        hGameAreaEnd(-1);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 46) {
        if (kzTD_Job_Mak_Exit_count++ < 64) {
            return;
        }
        clear_event_no = point->clr_ev[0];
        nkChangeArea(0x105, 0, 0, 0.0f);
        td_jobcnt_next0 = 0;
        kzTD_Change_Job();
    }
}

void kzTD_Job_Lod_MCCheck() {
    s32 last;

    if (td_jobcnt == 47) {
        fromwmap_flag = 0;
        notmake_flag = 0;
        userdata_no = 0;
        gamedata_no = 0;
        tmp_usd_no = userdata_no;
        tmp_gmd_no = gamedata_no;
        kzTD_Init_SaveData(savedata);
        hBgmChangeID(0, 0);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 48) {
        if (mcard_check_kl2(&mc_status) != 0) {
            kzTD_Step_Job(1);
        }
        return;
    }
    if (td_jobcnt == 49) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 16;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status == -11) {
                    filmes_no = 14;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.type != 2) {
                    filmes_no = 15;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.status == -2) {
                    filmes_no = 17;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.ent <= 0) {
                    filmes_no = 18;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 50) {
        s32 ret = mcard_read_kl2(&mc_status, D_34C680);

        if (ret == 0) {
            return;
        } else if (ret == -10) {
            filmes_no = 19;
            td_jobcnt_next0 = 25;
        } else if (ret != 1) {
            filmes_no = 16;
            td_jobcnt_next0 = 25;
        } else {
            FlushCache(0);
            last = savedata->last;

            if (last < 1 || last > 3) {
                last = 0;
            }
            tmp_usd_no = last;
            td_jobcnt_next0 = 80;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 51) {
        kzTD_Change_Job();
    }
}

void kzTD_Job_Lod_Exit() {
    POINT_INFO *point = kzWM_Get_PointInfo(POINT_STG_01);

    if ((s32)(gamdat.clear & 1)) {
        nkChangeArea(0x2200, 0, 0, 0.0f);
        td_jobcnt_next0 = 0;
    } else {
        clear_event_no = point->clr_ev[0];
        nkChangeArea(0x105, 0, 0, 0.0f);
        td_jobcnt_next0 = 0;
    }
    kzTD_Change_Job();
}

void kzTD_Job_Sav_NotSave() {
    s32 status;

    if (td_jobcnt == 53) {
        kzTD_Init_Fade(1);
        kzTD_Init_Window(4, 0, 1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Window(4);
    if (status == 16) {
        return;
    } else if (status == 0) {
        td_jobcnt_next0 = 71;
    } else {
        td_jobcnt_next0 = 57;
    }
    kzTD_Init_Fade(-1);
    kzTD_Change_Job();
}

void kzTD_Job_Sav_MakeNew() {
    s32 status;

    if (kzTD_Check_Unload(57) == 0) {
        if (td_jobcnt == 55) {
            kzTD_Init_Fade(1);
            kzTD_Init_Window(8, 0, 1);
            kzTD_Step_Job(1);
        }
        status = kzTD_Draw_Window(8);
        if (status == 16) {
            return;
        } else if (status == 0) {
            makenew_flag = 1;
            userdata_no = 0;
            gamedata_no = 0;
            tmp_usd_no = userdata_no;
            tmp_gmd_no = gamedata_no;
            td_jobcnt_next0 = 90;
        } else {
            td_jobcnt_next0 = 53;
        }
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Sav_MCCheck() {
    if (td_jobcnt == 57) {
        fromwmap_flag = 0;
        notmake_flag = 0;
        makenew_flag = 0;
        tmp_usd_no = userdata_no;
        tmp_gmd_no = gamedata_no;
        kzTD_Init_SaveData(savedata);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 58) {
        if (mcard_check_kl2(&mc_status) != 0) {
            kzTD_Step_Job(1);
        }
        return;
    }
    if (td_jobcnt == 59) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 24;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status == -11) {
                    filmes_no = 22;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.type != 2) {
                    filmes_no = 23;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.status == -2) {
                    filmes_no = 20;
                    td_jobcnt_next0 = 25;
                    kzTD_Step_Job(2);
                } else if (mc_status.ent <= 0) {
                    if (mc_status.free < 370) {
                        filmes_no = 25;
                        td_jobcnt_next0 = 25;
                    } else {
                        td_jobcnt_next0 = 55;
                    }
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 60) {
        s32 ret = mcard_read_kl2(&mc_status, D_34C680);

        if (ret == 0) {
            return;
        } else if (ret == -10) {
            filmes_no = 31;
            td_jobcnt_next0 = 25;
        } else if (ret != 1) {
            filmes_no = 24;
            td_jobcnt_next0 = 25;
        } else {
            FlushCache(0);
            tmp_usd_no = func_0017D298();
            if (tmp_usd_no < 0) {
                tmp_usd_no = func_0017D320();
                if (tmp_usd_no < 0) {
                    filmes_no = 26;
                    td_jobcnt_next0 = 25;
                } else {
                    userdata_no = tmp_usd_no;
                    gamedata_no = 0;
                    tmp_gmd_no = gamedata_no;
                    filmes_no = 21;
                    td_jobcnt_next0 = 25;
                }
            } else {
                userdata_no = tmp_usd_no;
                gamedata_no = tmp_gmd_no;
                td_jobcnt_next0 = 90;
            }
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 61) {
        kzTD_Change_Job();
    }
}

void kzTD_Job_Sav_MCFormat() {
    if (td_jobcnt == 62) {
        kzTD_Init_Window(18, 0, 0);
        kzTD_Step_Job(1);
    }
    kzTD_Draw_Window(18);
    if (td_jobcnt == 63) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 24;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                if (mc_status.status != -2) {
                    td_jobcnt_next0 = 57;
                    kzTD_Step_Job(2);
                } else {
                    kzTD_Init_Fade(1);
                    kzTD_Step_Job(1);
                }
                break;
        }
    }
    if (td_jobcnt == 64) {
        switch (mcard_format_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 28;
                td_jobcnt_next0 = 25;
                break;
            case 1:
                filmes_no = 27;
                td_jobcnt_next0 = 25;
                break;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 65) {
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Sav_MCWrite() {
    s32 win_no = 15;

    if (td_jobcnt == 66) {
        kzTD_Save_UserData();
        kzTD_Init_Window(win_no, 0, 0);
        kzTD_Step_Job(1);
    }
    kzTD_Draw_Window(win_no);
    if (td_jobcnt == 67) {
        switch (mcard_check_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 24;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(3);
                break;
            case 1:
                if (mc_status.status != 0) {
                    td_jobcnt_next0 = 57;
                    kzTD_Step_Job(3);
                } else if (makenew_flag) {
                    kzTD_Init_Fade(1);
                    kzTD_Step_Job(1);
                } else {
                    kzTD_Step_Job(2);
                }
                break;
        }
    }
    if (td_jobcnt == 68) {
        switch (mcard_create_kl2(&mc_status)) {
            case 0:
                return;
            default:
                filmes_no = 30;
                td_jobcnt_next0 = 25;
                kzTD_Step_Job(2);
                break;
            case 1:
                kzTD_Step_Job(1);
                break;
        }
    }
    if (td_jobcnt == 69) {
        switch (mcard_write_kl2(&mc_status, D_34C680, 0x1CA0)) {
            case 0:
                return;
            default:
                filmes_no = 30;
                td_jobcnt_next0 = 25;
                break;
            case 1:
                filmes_no = 29;
                td_jobcnt_next0 = 25;
                break;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 70) {
        kzTD_Init_Fade(-1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Sav_Exit() {
    if (td_jobcnt == 71) {
        kzTD_Job_Sav_Exit_count = 0;
        hGameAreaEnd(-1);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 72) {
        if (kzTD_Job_Sav_Exit_count++ < 64) {
            return;
        }
        switch (aftersave_goto) {
            case 0:
                kzReturnWorldMap();
                break;
            case 1:
                nkChangeArea(0x2301, 0, 0, 0.0f);
                break;
            case 2: // Ending
            default:
                nkChangeArea(0x2701, 0, 0, 0.0f);
                break;
        }
        td_jobcnt_next0 = 0;
        kzTD_Change_Job();
    }
}

void kzTD_Job_Fil_MakeSel() {
    s32 sel_no = 3;
    s32 status;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(tmp_usd_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 23);
    if (td_jobcnt == 73) {
        kzTD_Job_Fil_MakeSel_bgm_off_flag = 0;
        kzTD_Init_Selector(sel_no, 0, tmp_usd_no);
        kzTD_Set_PlateStr_FN(sel_no);
        hBgmChangeID(1, 0);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 74) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            USERDATA *usd = &savedata->buf[tmp_usd_no];

            if (usd->common.exist) {
                td_jobcnt_next0 = 77;
            } else {
                userdata_no = tmp_usd_no;
                gamedata_no = 0;
                td_jobcnt_next0 = 96;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            kzTD_Job_Fil_MakeSel_bgm_off_flag = 1;
            td_jobcnt_next0 = 19;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
        tmp_usd_no = kzTD_Get_IdxPlate(sel_no);
    }
    if (td_jobcnt == 76 && status == 2) {
        if (kzTD_Job_Fil_MakeSel_bgm_off_flag) {
            kzTD_Job_Fil_MakeSel_bgm_off_flag = 0;
            hBgmChangeID(0, 0);
        }
        if (td_jobcnt_next0 == 77) {
            kzTD_Change_Job();
        } else if (kzTD_Set_Fade(1) == 1) {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Fil_MakeConf() {
    s32 sel_no = 4;
    s32 status;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(tmp_usd_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 49);
    if (td_jobcnt == 77) {
        kzTD_Init_Selector(sel_no, 0, 1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            if (kzTD_Get_IdxPlate(sel_no) == 0) {
                userdata_no = tmp_usd_no;
                gamedata_no = 0;
                td_jobcnt_next0 = 96;
            } else {
                td_jobcnt_next0 = 73;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (td_jobcnt == 79 && status == 2) {
        if (td_jobcnt_next0 == 73) {
            kzTD_Change_Job();
        } else if (kzTD_Set_Fade(1) == 1) {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Fil_LoadFileSel() {
    s32 sel_no = 5;
    s32 status;

    if (kzTD_Check_Unload(47)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(tmp_usd_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 24);
    if (td_jobcnt == 80) {
        kzTD_Job_Fil_LoadFileSel_bgm_off_flag = 0;
        kzTD_Init_Selector(sel_no, 0, tmp_usd_no);
        kzTD_Set_PlateStr_FN(sel_no);
        hBgmChangeID(1, 0);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 81) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        COMMONDATA *cmd = &savedata->buf[tmp_usd_no].common;

        if (pPAD_TRG_CROSS(kpd0) && cmd->exist) {
            td_jobcnt_next0 = 84;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            kzTD_Job_Fil_LoadFileSel_bgm_off_flag = 1;
            td_jobcnt_next0 = 19;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
        tmp_usd_no = kzTD_Get_IdxPlate(sel_no);
    }
    if (td_jobcnt == 83 && status == 2) {
        if (kzTD_Job_Fil_LoadFileSel_bgm_off_flag) {
            kzTD_Job_Fil_LoadFileSel_bgm_off_flag = 0;
            hBgmChangeID(0, 0);
        }
        if (td_jobcnt_next0 == 19) {
            if (kzTD_Set_Fade(1) == 1) {
                kzTD_Change_Job();
            }
        } else {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Fil_LoadDataSel() {
    s32 sel_no = 6;
    s32 status;
    DVECTOR pos;

    if (kzTD_Check_Unload(47)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(tmp_usd_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 26);
    if (td_jobcnt == 84) {
        s32 last;

        kzTD_Job_Fil_LoadDataSel_area_end_flag = 0;
        last = savedata->buf[tmp_usd_no].common.last;
        if (last < 1 || last > 3) {
            last = 0;
        }
        kzTD_Init_Selector(sel_no, 0, last);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        GAMEDATA *gmd = &savedata->buf[tmp_usd_no].buf[kzTD_Get_IdxPlate(sel_no)].data;

        if (pPAD_TRG_CROSS(kpd0) && gmd->exist) {
            userdata_no = tmp_usd_no;
            gamedata_no = kzTD_Get_IdxPlate(sel_no);
            kzTD_Load_UserData();
            kzTD_Job_Fil_LoadDataSel_area_end_flag = 1;
            kzTD_Job_Fil_LoadDataSel_area_end_arg = -1;
            td_jobcnt_next0 = 52;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            td_jobcnt_next0 = 80;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (kzTD_Get_SelFlag(sel_no)) {
        datcsr_offset = kzTD_Get_IdxPlate(sel_no) * 40;
        pos.vx = GIMBASE_FIL_DATCSR.vx;
        pos.vy = GIMBASE_FIL_DATCSR.vy + datcsr_offset;
        kz_Set_Box_VGrad(&pos, 0xFFFF, &GIMSIZE_FIL_DATCSR, 2, &GCOL_FIL_DATCSR0, &GCOL_FIL_DATCSR1);
    }
    if (td_jobcnt == 86 && status == 2) {
        if (kzTD_Job_Fil_LoadDataSel_area_end_flag) {
            kzTD_Job_Fil_LoadDataSel_area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Fil_LoadDataSel_area_end_arg);
        }
        if (td_jobcnt_next0 == 52) {
            if (kzTD_Set_Fade(1) == 1) {
                kzTD_Change_Job();
            }
        } else {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Fil_SaveOrNot() {
    s32 status;

    if (td_jobcnt == 87) {
        kzTD_Init_Fade(1);
        kzTD_Init_Window(30, 0, 0);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Window(30);
    if (td_jobcnt == 88 && status != 16) {
        if (status == 0) {
            td_jobcnt_next0 = 57;
        } else {
            td_jobcnt_next0 = 71;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 89) {
        kzTD_Change_Job();
        kzTD_Init_Fade(-1);
    }
}

void kzTD_Job_Fil_SaveDataSel() {
    s32 sel_no = 6;
    s32 status;
    DVECTOR pos;

    if (kzTD_Check_Unload(57)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(userdata_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 25);
    if (td_jobcnt == 90) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Init_Selector(sel_no, 0, tmp_gmd_no);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            s32 exist = savedata->buf[userdata_no].buf[tmp_gmd_no].data.exist;

            if (makenew_flag || !exist) {
                gamedata_no = tmp_gmd_no;
                td_jobcnt_next0 = 66;
            } else {
                td_jobcnt_next0 = 93;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            if (saveornot_flag) {
                td_jobcnt_next0 = 87;
            } else {
                td_jobcnt_next0 = 71;
            }
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
        tmp_gmd_no = kzTD_Get_IdxPlate(sel_no);
    }
    if (kzTD_Get_SelFlag(sel_no)) {
        datcsr_offset = kzTD_Get_IdxPlate(sel_no) * 40;
        pos.vx = GIMBASE_FIL_DATCSR.vx;
        pos.vy = GIMBASE_FIL_DATCSR.vy + datcsr_offset;
        kz_Set_Box_VGrad(&pos, 0xFFFF, &GIMSIZE_FIL_DATCSR, 2, &GCOL_FIL_DATCSR0, &GCOL_FIL_DATCSR1);
    }
    if (td_jobcnt == 92 && status == 2) {
        if (td_jobcnt_next0 == 93) {
            kzTD_Change_Job();
        } else if (kzTD_Set_Fade(1) == 1) {
            kzTD_Draw_Cloud(0);
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Fil_SaveConf() {
    s32 sel_no = 4;
    s32 status;
    DVECTOR pos;

    if (kzTD_Check_Unload(57)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Common_Fil(userdata_no);
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 68);
    if (td_jobcnt == 93) {
        kzTD_Init_Selector(sel_no, 0, 1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            if (kzTD_Get_IdxPlate(sel_no) == 0) {
                gamedata_no = tmp_gmd_no;
                td_jobcnt_next0 = 66;
            } else {
                td_jobcnt_next0 = 90;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    pos.vx = GIMBASE_FIL_DATCSR.vx;
    pos.vy = GIMBASE_FIL_DATCSR.vy + datcsr_offset;
    kz_Set_Box_VGrad(&pos, 0xFFFF, &GIMSIZE_FIL_DATCSR, 2, &GCOL_FIL_DATCSR0, &GCOL_FIL_DATCSR1);
    if (td_jobcnt == 95 && status == 2) {
        if (td_jobcnt_next0 == 90) {
            kzTD_Change_Job();
        } else if (kzTD_Set_Fade(1) == 1) {
            kzTD_Change_Job();
        }
    }
}
