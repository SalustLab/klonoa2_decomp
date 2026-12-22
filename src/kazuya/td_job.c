#include "kazuya/td_job.h"
#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "hoshino/h_sound.h"
#include "hoshino/h_game.h"
#include "hoshino/h_gamehall.h"
#include "hoshino/h_gamesnd.h"
#include "harada/hr_pall.h"
#include "nakano/objklo0.h"
#include "nakano/sinit.h"
#include "nakano/gscreen.h"
#include "taka/tk_effect.h"
#include "take/motsys.h"
#include "take/effsub.h"

// The title check reads type, status and ent at +8, +16 and +20.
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

// The option selectors read signed bytes at cmndat + 0x16 and + 0x17.
typedef struct {
    s8 exist;
    s8 last;
    s16 name[10];
    s8 pad;
    s8 sound;
    s16 disploc_X;
    s16 disploc_Y;
} COMMONDATA;

// World map object fields used by Start and Main (actions +0x0C..+0x18,
// SFX object +0x20, rotation +0x28, current route +0x30).
typedef struct {
    s32 outline;
    s32 obj_no;
    s32 chr_no;
    s32 act_basic;
    s32 act_move;
    s32 act_decide;
    s32 act_clear;
    OBJWORK *objw;
    SFXOBJ *pObj;
    f32 *pos;
    f32 *rot;
    f32 *scale;
    s32 route_no;
} OBJ_WMP_INFO;

typedef struct {
    sceVu0FVECTOR campos;
    sceVu0FVECTOR camrot;
    f32 camps;
    s16 buf[2][2];
    s16 cam_move;
    s16 wait;
} RTANM_INFO;

extern s32 kzCheckGameClear();
extern OBJ_WMP_INFO *kzOWM_Get_Info(s32 obj_no);
extern void kzOWM_Set_ActIp(s32 obj_no, s32 act);
extern void kzOWM_Start_Move(s32 obj_no, s32 route, s32 spd);
extern void kzOWM_Set_Rot(s32 obj_no, sceVu0FVECTOR rot);
extern void kzOMD_Setup(s32 obj_no);
extern void kzWM_Change_Job();
extern void kzWM_Step_Job(s32 add);
extern void kzWM_Init_RouteAnime();
extern RTANM_INFO *kzWM_Get_RtAnmInfo(s32 no);
extern POINT_INFO *kzWM_Get_PointInfo(s32 point);
extern s32 kzWM_Move_Point_To_Point();
extern s32 kz_Exec_Point_Event(s32 *area_end_flag, s32 *area_end_arg);
extern u32 kzGetVisionSave();
extern u32 kzGetVisionTitle(s32 mode);
extern void kzTD_Set_PlateDisp(s32 sel_no, s32 idx_plate, u8 disp);
extern void kzTD_Set_StatusPlateDisp();
extern void TkRemoveEffect(s32 id);
extern void func_0017B178();
extern void func_0017B300();
extern void func_0017B370();
extern void func_00188CB0();
extern s32 func_0018A828();
extern void func_0018A900();
extern s32 fromwmap_flag;

extern MCARD_STAT mc_status;
extern u8 D_34C680[]; // Second argument to mcard_read_kl2 at 0x0017FE04.
extern COMMONDATA cmndat;
extern s32 mcard_check_kl2(MCARD_STAT *stat);
extern s32 mcard_read_kl2(MCARD_STAT *stat, void *data);
extern s32 kzTD_Check_Unload(s32 job);
extern void kzTD_Reflect_PadType();
extern void kzReturnTitle(s32 mode);
extern void kzSetColorSystem(s32 mode);
extern void nkGoPlayDemo();
extern void kzTD_Set_GsEnv_Std();
extern s32 kzTD_Set_Fade(s32 mode);
extern void kzTD_Set_FadeColor(s32 no);
extern void kzTD_Draw_Cloud(s32 mode);
extern void kzTD_Draw_PressStart(s32 mode);
extern void kzTD_Draw_MiniLogo(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 alpha);
extern void kzTD_Draw_Ground(u32 sz, s32 grnd_no);
extern void kzTD_Init_SelViewer(s32 sel_no, s32 idx_page, s32 idx_plate);
extern void kzTD_Draw_SelViewer(s32 sel_no);
extern void kzTD_Init_Selector(s32 sel_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Selector(s32 sel_no);
extern void kzTD_Close_Selector(s32 sel_no, s32 mode);
extern s8 kzTD_Get_IdxPlate(s32 sel_no);
extern u8 kzTD_Get_SelFlag(s32 sel_no);
extern void kzTD_CsrMove_Up(s32 sel_no);
extern void kzTD_CsrMove_Down(s32 sel_no);
extern void kzTD_CsrMoveRing_Left(s32 sel_no);
extern void kzTD_CsrMoveRing_Right(s32 sel_no);
extern void kzTD_Init_Window(s32 win_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Window(s32 win_no);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern void kzCHR_Draw_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font_no, s16 code);

extern KZCOLOR GCOL_STD;
extern KZCOLOR FCOL_STD;
extern DVECTOR FULLSCR;

s32 first_enter = 1;
s32 ttlppt_cancel_flag = 0;
s32 playdemo_no = 0;
s32 tmp_colsys_mode = 1;
s32 colsys_str_no = 69;
// kzSetDispMaskOn stores at 0x003FAF2C, between colsys_str_no and disp_locate_X.
// The declaration in disp.c is tentative.
s32 disp_mask_flag = 0;
s16 disp_locate_X = 0;
s16 disp_locate_Y = 0;
s32 offset_X = 0x800;
s32 offset_Y = 0x800;

// Retain the header's zero-initialised global. Its retail location is unknown.
s32 after_puppet_dst;

DVECTOR STRBASE_1ST_COLSYSEXPL = { 110, 136 };
DVECTOR GIMBASE_1ST_TESTNUMBER = { 296, 282 };
DVECTOR GIMBASE_1ST_TESTSQUARE = { 272, 272 };
DVECTOR GIMSIZE_1ST_TESTSQUARE = { 96, 64 };
DVECTOR GIMBASE_1ST_LOGO = { 136, 176 };
DVECTOR GIMBASE_TTL_LOGO = { 28, 32 };
DVECTOR GIMBASE_OPT_MARK = { 416, 222 };
DVECTOR GIMBASE_OPT_MINILOGO = { 400, 344 };
DVECTOR STRBASE_OPT_SCREXPLAIN = { 48, 52 };
DVECTOR STRBASE_OPT_CURRENT = { 252, 176 };
DVECTOR STRBASE_OPT_PAD = { 252, 255 };
DVECTOR STRBASE_OPT_SOUND = { 424, 255 };
DVECTOR GIMBASE_PAD_MINILOGO = { 400, 344 };
DVECTOR GIMBASE_PAD_CONTROLER = { 327, 173 };
DVECTOR STRBASE_PAD_TYPE = { 259, 155 };
DVECTOR STRBASE_PAD_RU = { 519, 173 };
DVECTOR STRBASE_PAD_RD = { 519, 302 };
DVECTOR STRBASE_PAD_RL = { 256, 242 };
DVECTOR STRBASE_PAD_RR = { 519, 242 };
DVECTOR STRBASE_PAD_ACTION = { 256, 320 };
DVECTOR GIMBASE_SND_MINILOGO = { 400, 344 };
DVECTOR GIMBASE_SND_MONO = { 348, 203 };
DVECTOR GIMBASE_SND_STEREO = { 304, 208 };
DVECTOR GIMBASE_SND_5P1CH = { 274, 196 };
DVECTOR STRBASE_SND_MODE = { 252, 165 };
DVECTOR STRBASE_SND_CAUTION = { 252, 322 };
DVECTOR GIMBASE_ADJ_BUTTON_E = { 130, 100 };
DVECTOR GIMBASE_ADJ_BUTTON_F = { 130, 100 };
DVECTOR GIMBASE_ADJ_BUTTON_G = { 130, 100 };
DVECTOR GIMBASE_ADJ_BUTTON_I = { 130, 100 };
DVECTOR GIMBASE_ADJ_BUTTON_S = { 130, 100 };
DVECTOR GIMBASE_ADJ_SQUARE = { 16, 16 };
DVECTOR GIMSIZE_ADJ_SQUARE = { 608, 416 };
DVECTOR STRBASE_ADJ_SCREXPLAIN = { 130, 71 };
DVECTOR GIMBASE_WMS_MINILOGO = { 136, 384 };
DVECTOR GIMBASE_WMM_MINILOGO = { 296, 304 };
DVECTOR GIMBASE_WMP_MENU = { 260, 190 };
DVECTOR STRBASE_WMP_PLACE = { 52, 394 };
DVECTOR GIMBASE_WMP_VSEL_L = { 72, 384 };
DVECTOR GIMBASE_WMP_VSEL_R = { 160, 384 };
DVECTOR GIMBASE_GAM_PSPLACE = { 192, 90 };
DVECTOR GIMBASE_GAM_PAUSE = { 234, 130 };
DVECTOR GIMBASE_GAM_VISION_S = { 64, 144 };
DVECTOR GIMBASE_GAM_START = { 320, 144 };
DVECTOR GIMBASE_GAM_STGNAME = { 140, 224 };
DVECTOR GIMBASE_GAM_STGINTRO = { 140, 296 };
DVECTOR GIMBASE_GAM_VISION_C = { 64, 144 };
DVECTOR GIMBASE_GAM_CLEAR = { 320, 144 };
DVECTOR GIMBASE_GAM_VISION_O = { 64, 90 };
DVECTOR GIMBASE_GAM_OVER = { 320, 90 };
DVECTOR GIMBASE_GAM_GOODNIGHT = { 128, 183 };

KZCOLOR FCOL_1ST_TESTSQUARE = { 255, 255, 255, 128 };
KZCOLOR GCOL_1ST_TESTSQUARE = { 0, 0, 0, 128 };
KZCOLOR GCOL_ADJ_SQUARE = { 255, 0, 0, 128 };
KZCOLOR GCOL_ADJ_TRIANG = { 255, 0, 0, 128 };

void kzTD_Step_Job(s32 add) {
    td_jobcnt += add;
}

void kzTD_Back_Job(s32 sub) {
    td_jobcnt -= sub;
}

void kzTD_Change_Job() {
    if (td_jobcnt_next0 >= 0) {
        if (td_jobcnt_next0 < 179) {
            td_jobcnt = td_jobcnt_current = td_jobcnt_next0;
            td_jobcnt_next0 = td_jobcnt_next1;
            td_jobcnt_next1 = -1;
        }
    }
}

void kzTD_Call_Job() {
    if (td_jobcnt_sub >= 0) {
        if (td_jobcnt_sub < 179) {
            td_jobcnt_ret = td_jobcnt_current;
            td_jobcnt = td_jobcnt_sub;
            td_jobcnt_sub = -1;
        }
    }
}

void kzTD_Return_Job() {
    if (td_jobcnt_ret >= 0) {
        if (td_jobcnt_ret < 179) {
            td_jobcnt = td_jobcnt_ret;
            td_jobcnt_ret = -1;
        }
    }
}

void kzTD_Draw_Common_Ttl() {
    kzTD_Draw_Ground(0xFFFF, 1);
    kzTD_Draw_Ground(0xFFFF, 2);
    kzTD_Draw_MiniLogo(&GIMBASE_OPT_MINILOGO, 0xFFFF, &GCOL_STD, 128);
}

void kzTD_Init_All() {
    kzTD_Init_SelViewer(11, 0, 0);
    kzTD_Init_SelViewer(12, 0, 0);
    kzTD_Init_SelViewer(13, 0, 1);
    kzTD_Init_SelViewer(14, 0, 0);
    kzTD_Init_SelViewer(15, 0, 0);
    kzTD_Init_SelViewer(16, 0, 0);
    kzTD_Init_SelViewer(17, 0, 0);
    kzTD_Init_SelViewer(18, 0, 0);
    kzTD_Set_FadeColor(0);
    td_jobcnt = td_jobcnt_current = 0;
    td_jobcnt_next0 = td_jobcnt_next1 = td_jobcnt_sub = td_jobcnt_ret = -1;
    vision_count = 0;
    status_return = 0;
    pause_return = 0;
    pause_interval = 0;
    cloud_flag = 0;
}

void kzTD_Job_1st_ColSys() {
    td_jobcnt_next0 = 11;
    kzTD_Change_Job();
}

void kzTD_Job_1st_TestNTSC() {
    static s32 cnt = 0;
    s16 code[10] = { 53, 54, 55, 56, 57, 58, 59, 60, 61, 62 };

    kzTD_Draw_Cloud(2);
    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_TTL_LOGO, 0xFFFF, &GCOL_STD, 111);
    if (td_jobcnt == 8) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        cnt = 360;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 9 && --cnt <= 0) {
        td_jobcnt_next0 = 5;
        kzTD_Step_Job(1);
    }
    kz_Set_TileF4(&GIMBASE_1ST_TESTSQUARE, 0xFFFF, &GIMSIZE_1ST_TESTSQUARE, &GCOL_1ST_TESTSQUARE);
    kzCHR_Draw_Direct(&GIMBASE_1ST_TESTNUMBER, 0xFFFF, &FCOL_1ST_TESTSQUARE, 5, code[cnt / 60]);
    if (td_jobcnt == 10 && kzTD_Set_Fade(1) == 1) {
        kzSetColorSystem(1);
        colsys_str_no = 69;
        kzTD_Change_Job();
    }
}

void kzTD_Job_1st_Logo() {
    static s32 count = 0;

    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_1ST_LOGO, 0xFFFF, &GCOL_STD, 118);
    if (td_jobcnt == 11) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        count = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 12 && ++count > 120) {
        hGameAreaEnd(0x1E01);
        td_jobcnt_next0 = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 13 && kzTD_Set_Fade(1) == 1) {
        kzReturnTitle(1);
        kzTD_Change_Job();
    }
}

void kzTD_Job_Pup_Title() {
    static s32 count = 0;

    if (td_jobcnt == 14 && !hr_pt_check()) {
        count = 0;
        hGameAreaEnd(0x1E02);
        td_jobcnt_next0 = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 15) {
        if (ttlppt_cancel_flag) {
            kzReturnTitle(3);
        } else {
            kzReturnTitle(2);
        }
        kzTD_Change_Job();
    }
}

void kzTD_Job_Ttl_Wait() {
    static u32 vision = 0x100;
    static s32 count = 0;

    kzTD_Draw_Cloud(2);
    kzTD_Draw_PressStart(0);
    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_TTL_LOGO, 0xFFFF, &GCOL_STD, 111);
    if (td_jobcnt == 16) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        count = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 17) {
        if (++count > 600) {
            if (playdemo_no == 0) {
                vision = 0x100;
            } else {
                vision = 0x501;
            }
            hGameAreaEnd(-1);
            playdemo_no ^= 1;
            td_jobcnt_next0 = 0;
            kzTD_Step_Job(1);
        }
        if (pPAD_TRG_START(kpd0)) {
            td_jobcnt_next0 = 19;
            kzTD_Step_Job(1);
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        }
    }
    if (td_jobcnt == 18) {
        if (count > 600) {
            if (kzTD_Set_Fade(1) == 1) {
                nkGoPlayDemo();
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Ttl_Menu() {
    static u32 vision = 0x100;
    static s32 count = 0;
    static s32 mc_flag = 0;
    s32 sel_no = 2;
    s32 status;
    s32 ret;

    kzTD_Draw_Cloud(2);
    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_TTL_LOGO, 0xFFFF, &GCOL_STD, 111);
    if (td_jobcnt == 19) {
        count = 0;
        mc_flag = 0;
        if (mcard_check_kl2(&mc_status) != 0) {
            kzTD_Step_Job(1);
        }
        return;
    }
    if (td_jobcnt == 20) {
        ret = mcard_check_kl2(&mc_status);
        if (ret == 0) {
            return;
        }
        if (ret != 1 || mc_status.status == -11 || mc_status.type != 2 ||
            mc_status.status == -2 || mc_status.ent <= 0) {
            kzTD_Step_Job(2);
        } else {
            kzTD_Step_Job(1);
        }
    }
    if (td_jobcnt == 21) {
        ret = mcard_read_kl2(&mc_status, D_34C680);
        if (ret == 0) {
            return;
        }
        if (ret == 1) {
            mc_flag = 1;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 22) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Init_Selector(sel_no, 0, mc_flag);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (td_jobcnt == 23) {
        if (++count > 600) {
            if (playdemo_no == 0) {
                vision = 0x100;
            } else {
                vision = 0x500;
            }
            hGameAreaEnd(-1);
            playdemo_no ^= 1;
            td_jobcnt_next0 = 0;
            kzTD_Step_Job(1);
        }
        if (status == 3) {
            if (pPAD_TRG_CROSS(kpd0) || pPAD_TRG_START(kpd0)) {
                if (kzTD_Get_IdxPlate(sel_no) == 0) {
                    td_jobcnt_next0 = 31;
                } else {
                    td_jobcnt_next0 = 47;
                }
                kzTD_Close_Selector(sel_no, 1);
                kzTD_Step_Job(1);
            } else if (pPAD_TRG_LEFT(kpd0)) {
                count = 0;
                kzTD_CsrMoveRing_Left(sel_no);
            } else if (pPAD_TRG_RIGHT(kpd0)) {
                count = 0;
                kzTD_CsrMoveRing_Right(sel_no);
            }
        }
    }
    if (td_jobcnt == 24) {
        if (count > 600) {
            if (kzTD_Set_Fade(1) == 1) {
                nkGoPlayDemo();
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else if (status == 2 && kzTD_Set_Fade(1) == 1) {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Opt_Top() {
    s32 sel_no = 7;
    s32 status;
    s32 str_no0;
    s32 str_no1;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Set_GsEnv_Std();
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 27);
    str_no0 = cmndat.pad ? 189 : 188;
    switch (cmndat.sound) {
        case 0:
            str_no1 = 190;
            break;
        case 1:
            str_no1 = 191;
            break;
        case 2:
        default:
            str_no1 = 339;
            break;
    }
    kzGIM_Draw(&GIMBASE_OPT_MARK, 0xFFFF, &GCOL_STD, 131);
    kzSTR_Draw(&STRBASE_OPT_PAD, 0xFFFF, &FCOL_STD, str_no0);
    kzSTR_Draw(&STRBASE_OPT_SOUND, 0xFFFF, &FCOL_STD, str_no1);
    kzSTR_Draw(&STRBASE_OPT_CURRENT, 0xFFFF, &FCOL_STD, 30);

    if (td_jobcnt == 102) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Init_Selector(sel_no, -1, -1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            switch (kzTD_Get_IdxPlate(sel_no)) {
                case 0:
                    td_jobcnt_sub = 105;
                    break;
                case 1:
                    td_jobcnt_sub = 108;
                    break;
                case 2:
                    td_jobcnt_sub = 111;
                    break;
                default:
                    td_jobcnt_sub = -1;
                    break;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (td_jobcnt == 104 && status == 2) {
        switch (td_jobcnt_sub) {
            case -1:
                if (kzTD_Set_Fade(1) == 1) {
                    kzTD_Init_Selector(sel_no, 0, 0);
                    kzTD_Change_Job();
                }
                break;
            case 111:
                if (kzTD_Set_Fade(1) == 1) {
                    kzTD_Init_Window(32, 0, 0);
                    kzTD_Call_Job();
                }
                break;
            default:
                kzTD_Call_Job();
                break;
        }
    }
}

void kzTD_Job_Opt_Pad() {
    s32 sel_no = 8;
    s32 status;
    s32 str_no0;
    s32 str_no1;
    s32 str_no2;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 27);
    if (td_jobcnt == 105) {
        kzTD_Init_Selector(sel_no, 0, cmndat.pad);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            cmndat.pad = kzTD_Get_IdxPlate(sel_no);
            kzTD_Reflect_PadType();
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (kzTD_Get_IdxPlate(sel_no) == 0) {
        str_no0 = 9;
        str_no1 = 29;
        str_no2 = 28;
    } else {
        str_no0 = 10;
        str_no1 = 28;
        str_no2 = 29;
    }
    kzGIM_Draw(&GIMBASE_PAD_CONTROLER, 0xFFFF, &GCOL_STD, 103);
    kzSTR_Draw(&STRBASE_PAD_TYPE, 0xFFFF, &FCOL_STD, str_no0);
    kzSTR_Draw(&STRBASE_PAD_RU, 0xFFFF, &FCOL_STD, str_no1);
    kzSTR_Draw(&STRBASE_PAD_RD, 0xFFFF, &FCOL_STD, str_no1);
    kzSTR_Draw(&STRBASE_PAD_RL, 0xFFFF, &FCOL_STD, str_no2);
    kzSTR_Draw(&STRBASE_PAD_RR, 0xFFFF, &FCOL_STD, str_no2);
    kzSTR_Draw(&STRBASE_PAD_ACTION, 0xFFFF, &FCOL_STD, 267);
    if (td_jobcnt == 107 && status == 2) {
        kzTD_Return_Job();
    }
}

void kzTD_Job_Opt_Sound() {
    static s32 last_mode;
    s32 sel_no = 9;
    s32 status;
    s32 mode;
    s32 str_no;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(1);
    kzTD_Draw_Common_Ttl();
    kzTD_Draw_SelViewer(11);
    kzTD_Set_GsEnv_Std();
    kzSTR_Draw(&STRBASE_OPT_SCREXPLAIN, 0xFFFF, &FCOL_STD, 27);
    if (td_jobcnt == 108) {
        last_mode = cmndat.sound;
        kzTD_Init_Selector(sel_no, 0, last_mode);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    mode = kzTD_Get_IdxPlate(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            cmndat.sound = mode;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (last_mode != mode) {
        last_mode = mode;
        hSndSetStereo(mode);
    }
    switch (mode) {
        case 0:
            kzGIM_Draw(&GIMBASE_SND_MONO, 0xFFFF, &GCOL_STD, 104);
            str_no = 185;
            break;
        case 1:
            kzGIM_Draw(&GIMBASE_SND_STEREO, 0xFFFF, &GCOL_STD, 105);
            str_no = 186;
            break;
        case 2:
        default:
            kzGIM_Draw(&GIMBASE_SND_5P1CH, 0xFFFF, &GCOL_STD, 106);
            kzSTR_Draw(&STRBASE_SND_CAUTION, 0xFFFF, &FCOL_STD, 338);
            str_no = 187;
            break;
    }
    kzSTR_Draw(&STRBASE_SND_MODE, 0xFFFF, &FCOL_STD, str_no);
    if (td_jobcnt == 110 && status == 2) {
        hSndSetStereo(cmndat.sound);
        kzTD_Return_Job();
    }
}

void kzTD_Job_Opt_Adjust() {
    DVECTOR *button;
    sceVu0IVECTOR *crd;
    sceVu0IVECTOR crd0, crd1, crd2, crd3, crd4, crd5;
    sceVu0IVECTOR crd6, crd7, crd8, crd9, crdA, crdB;
    sceVu0IVECTOR *crd_array[12] = {
        &crd0, &crd1, &crd2, &crd3, &crd4, &crd5,
        &crd6, &crd7, &crd8, &crd9, &crdA, &crdB
    };
    static s32 tmp_X;
    static s32 tmp_Y;
    s32 i;

    if (kzTD_Check_Unload(31)) {
        return;
    }
    kzTD_Draw_Cloud(2);
    kzTD_Draw_SelViewer(12);
    kzTD_Draw_Window(32);
    kzTD_Set_GsEnv_Std();
    switch (SysGbl.Language) {
        case 1:
            button = &GIMBASE_ADJ_BUTTON_E;
            break;
        case 2:
            button = &GIMBASE_ADJ_BUTTON_F;
            break;
        case 4:
            button = &GIMBASE_ADJ_BUTTON_G;
            break;
        case 5:
            button = &GIMBASE_ADJ_BUTTON_I;
            break;
        case 3:
        default:
            button = &GIMBASE_ADJ_BUTTON_S;
            break;
    }
    kzGIM_Draw(button, 0xFFFF, &GCOL_STD, 100);
    kz_Set_Box(&GIMBASE_ADJ_SQUARE, 0xFFFF, &GIMSIZE_ADJ_SQUARE, 2, &GCOL_ADJ_SQUARE);
    crd0[0] = crdB[0] = 320;
    crd2[0] = crd4[0] = crd5[0] = crd9[0] = 304;
    crd1[0] = crd6[0] = crd8[0] = crdA[0] = 336;
    crd3[0] = 288;
    crd7[0] = 352;
    crd0[1] = 192;
    crd1[1] = crd2[1] = crd4[1] = crd6[1] = 208;
    crd3[1] = crd7[1] = 224;
    crd5[1] = crd8[1] = crd9[1] = crdA[1] = 240;
    crdB[1] = 256;
    for (i = 0; i < 12; i++) {
        crd = crd_array[i];
        (*crd)[0] <<= 4;
        (*crd)[1] <<= 3;
    }
    crd1[0] += 8;
    crd1[1] += 4;
    crd2[0] -= 8;
    crd2[1] += 4;
    kz_Set_PolyF3(&crd0, &crd1, &crd2, &GCOL_ADJ_TRIANG);
    kz_Set_PolyF3(&crd3, &crd4, &crd5, &GCOL_ADJ_TRIANG);
    kz_Set_PolyF3(&crd6, &crd7, &crd8, &GCOL_ADJ_TRIANG);
    kz_Set_PolyF3(&crd9, &crdA, &crdB, &GCOL_ADJ_TRIANG);

    if (td_jobcnt == 111) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        tmp_X = disp_locate_X;
        tmp_Y = disp_locate_Y;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 112) {
        if (pPAD_TRG_CROSS(kpd0)) {
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            disp_locate_X = tmp_X;
            disp_locate_Y = tmp_Y;
            hSeKeyOn(0xC80C85CA00400, NULL, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_SQUARE(kpd0)) {
            disp_locate_X = 0;
            disp_locate_Y = 0;
            hSeKeyOn(0x4B04B05CA00402, NULL, 0);
        } else {
            if (pPAD_REP_UP(kpd0)) {
                disp_locate_Y -= 2;
                if (disp_locate_Y < -40) {
                    disp_locate_Y = -40;
                }
            }
            if (pPAD_REP_DOWN(kpd0)) {
                disp_locate_Y += 2;
                if (disp_locate_Y > 40) {
                    disp_locate_Y = 40;
                }
            }
            if (pPAD_REP_LEFT(kpd0)) {
                disp_locate_X -= 2;
                if (disp_locate_X < -40) {
                    disp_locate_X = -40;
                }
            }
            if (pPAD_REP_RIGHT(kpd0)) {
                disp_locate_X += 2;
                if (disp_locate_X > 40) {
                    disp_locate_X = 40;
                }
            }
        }
    }
    if (td_jobcnt == 113 && kzTD_Set_Fade(1) == 1) {
        kzTD_Return_Job();
    }
}

void kzTD_Job_Wmp_Enter() {
    static u32 vision = 0x100;

    switch (gamdat.point) {
        case POINT_WARP1:
            gamdat.point = POINT_WARP2;
            // fall through
        case POINT_STG_16:
        case POINT_STG_17:
        case POINT_BOSS_6:
            vision = 0x2205;
            break;
        case POINT_WARP2:
            gamdat.point = POINT_WARP1;
            // fall through
        default:
            if (kzCheckGameClear()) {
                vision = 0x2206;
            } else if (gamdat.clear & 0x400000) {
                vision = 0x2204;
            } else if (gamdat.clear & 0x200000) {
                vision = 0x2203;
            } else {
                vision = 0x2202;
            }
            break;
    }
    hGameAreaEnd(vision);
    nkChangeArea(vision, 0, 0, 0.0f);
    td_jobcnt_next0 = 0;
    kzTD_Change_Job();
}

void kzTD_Job_Wmp_Start() {
    static s32 count = 0;
    static s32 act_back = 0;
    static f32 end_count = 0.0f;
    s32 obj_no = 0;
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);

    if (td_jobcnt == 115) {
        act_back = 0;
        end_count = 0.0f;
        GameGbl.flag &= 0xFFFFFFFE;
        GameGbl.flag &= 0xFFFFFFFD;
        nkGameDisp(0);
        kzWM_Init_RouteAnime();
        wm_jobcnt_next0 = 1;
        kzWM_Change_Job();
        if (wmap_start_act_flag || route_anime_no != -1) {
            kzTD_Step_Job(1);
        } else {
            td_jobcnt_next0 = 119;
            kzTD_Change_Job();
        }
        return;
    }
    if (td_jobcnt == 116) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        if (wmap_start_act_flag) {
            kzOWM_Set_ActIp(obj_no, info->act_clear);
            end_count = GetActEndCnt(info->pObj) - 16.0f;
            act_back = 1;
            count = 0;
            hSeKeyOn(0xC80C80CA20101, NULL, 0);
        }
        if (mmd_complete_stage >= 0) {
            kzOMD_Setup(mmd_complete_stage);
            mmd_complete_stage = -1;
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 117) {
        if (wmap_start_act_flag) {
            if (act_back && GetActCnt(info->pObj) >= end_count) {
                act_back = 0;
                kzOWM_Set_ActIp(obj_no, info->act_basic);
            }
            if (count++ < 100) {
                return;
            }
        }
        wmap_start_act_flag = 0;
        if (route_anime_no != -1) {
            kzWM_Step_Job(2);
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 118) {
        if (route_anime_no == -1) {
            td_jobcnt_next0 = 119;
        } else {
            if (wm_jobcnt != 6) {
                return;
            }
            td_jobcnt_next0 = 127;
        }
        kzTD_Change_Job();
    }
}

void kzTD_Job_Wmp_Main() {
    static s32 sel_flag = 0;
    static s32 sel_no = 0;
    static s32 sel_menu = 19;
    static u32 vision = 0x100;
    static s32 area_end_flag = 0;
    static s32 area_end_arg;
    static s32 wait_count = 0;
    static s32 idle_count = 0;
    static s32 turn_count = 0;
    static f32 end_count = 0.0f;
    static s32 act_back = 0;
    static f32 SrotY;
    s32 obj_no = 0;
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);
    POINT_INFO *point = kzWM_Get_PointInfo(gamdat.point);
    s32 route_no;
    s32 status;
    s32 idx;
    sceVu0FVECTOR rot;
    f32 coef;

    if (td_jobcnt == 119) {
        sel_flag = 0;
        area_end_flag = 0;
        wait_count = 0;
        idle_count = 0;
        nkGameDisp(1);
        kzTD_Step_Job(1);
    }
    if (sel_flag == 0) {
        kzTD_Draw_SelViewer(16);
    } else if (sel_flag == 1) {
        kzTD_Draw_SelViewer(11);
    }
    kzTD_Draw_Ground(0xFFFF, 8);
    kzTD_Set_GsEnv_Std();
    if (td_jobcnt != 122) {
        kzSTR_Draw(&STRBASE_WMP_PLACE, 0xFFFF, &FCOL_STD, kz_Get_PlaceStrNo());
        func_00188CB0();
    }

    if (td_jobcnt == 120) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        if (gamdat.point == POINT_WARP1 || gamdat.point == POINT_WARP2) {
            gamdat.point = (s8)point->neighbor_point[0];
            kzOWM_Start_Move(obj_no, (s8)point->neighbor_route[0], 0x4000);
            kzOWM_Set_ActIp(obj_no, info->act_move);
            SetKlWorldIp(info->pObj);
            kzTD_Step_Job(2);
        } else {
            kzTD_Step_Job(1);
        }
    }
    if (td_jobcnt == 121) {
        sel_flag = 0;
        route_no = kzWM_Move_Point_To_Point();
        if (route_no >= 0) {
            idle_count = 0;
            kzOWM_Start_Move(obj_no, route_no, 0x4000);
            kzOWM_Set_ActIp(obj_no, info->act_move);
            SetKlWorldIp(info->pObj);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_CROSS(kpd0)) {
            idle_count = 0;
            sel_no = kz_Exec_Point_Event(&area_end_flag, &area_end_arg);
            if (sel_no >= 0) {
                kzTD_Init_Selector(sel_no, 0, 0);
            } else {
                wait_count = 60;
            }
        } else if (pPAD_TRG_START(kpd0)) {
            idle_count = 0;
            kzTD_Init_Selector(sel_menu, 0, 0);
            kzTD_Step_Job(3);
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        } else if (pPAD_TRG_R1(kpd0)) {
            idle_count = 0;
            point_vision = 0x2201;
            status_return = GameGbl.vision;
            area_end_flag = 1;
            area_end_arg = point_vision;
            wait_count = 15;
            kzTD_Step_Job(5);
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        } else if (++idle_count > 180) {
            if (info->rot[1] > 0.5f || info->rot[1] < -0.5f) {
                kzOWM_Set_ActIp(obj_no, info->act_clear);
                end_count = GetActEndCnt(info->pObj) - 16.0f;
                act_back = 1;
                turn_count = 0;
                idle_count = 0;
                SrotY = info->rot[1];
                kzTD_Step_Job(4);
            }
        }
    }
    if (td_jobcnt == 122) {
        sel_flag = 0;
        if (info->route_no == -1) {
            if (gamdat.point == POINT_WARP1 || gamdat.point == POINT_WARP2) {
                kz_Exec_Point_Event(&area_end_flag, &area_end_arg);
                wait_count = 40;
            } else {
                route_no = kzWM_Move_Point_To_Point();
                if (route_no >= 0) {
                    kzOWM_Start_Move(obj_no, route_no, 0x4000);
                } else {
                    kzOWM_Set_ActIp(obj_no, info->act_basic);
                    kzTD_Back_Job(1);
                }
            }
        }
    }
    if (td_jobcnt == 123) {
        sel_flag = 1;
        status = kzTD_Draw_Selector(sel_no);
        if (status == 3) {
            if (pPAD_TRG_CROSS(kpd0)) {
                idx = kzTD_Get_IdxPlate(sel_no);
                clear_event_no = point->clr_ev[idx];
                point_vision = point->vision[idx];
                area_end_flag = 1;
                area_end_arg = -1;
                wait_count = 60;
                kzTD_Close_Selector(sel_no, 1);
            } else if (pPAD_TRG_TRIANG(kpd0)) {
                kzTD_Close_Selector(sel_no, 0);
            } else if (pPAD_REP_UP(kpd0)) {
                kzTD_CsrMove_Up(sel_no);
            } else if (pPAD_REP_DOWN(kpd0)) {
                kzTD_CsrMove_Down(sel_no);
            }
        }
        if (status == 2) {
            if (kzTD_Get_SelFlag(sel_no)) {
                rot[0] = 0.0f;
                rot[1] = 0.0f;
                rot[2] = 0.0f;
                rot[3] = 1.0f;
                kzOWM_Set_Rot(obj_no, rot);
                kzOWM_Set_ActIp(obj_no, info->act_decide);
                td_jobcnt_next0 = 0;
                kzTD_Step_Job(3);
                hSeKeyOn(0xC80C80CA20204, NULL, 0);
            } else {
                kzTD_Back_Job(2);
            }
        }
    }
    if (td_jobcnt == 124) {
        sel_flag = 2;
        kzTD_Draw_Ground(0xFFFF, 9);
        kzTD_Draw_MiniLogo(&GIMBASE_WMM_MINILOGO, 0xFFFF, &GCOL_STD, 32);
        status = kzTD_Draw_Selector(sel_menu);
        if (status == 3) {
            if (pPAD_TRG_CROSS(kpd0)) {
                switch (kzTD_Get_IdxPlate(sel_menu)) {
                    case 0:
                        break;
                    case 1:
                        clear_event_no = -1;
                        vision = kzGetVisionSave();
                        area_end_flag = 1;
                        area_end_arg = -1;
                        td_jobcnt_next0 = 0;
                        break;
                    case 2:
                        td_jobcnt_next0 = 102;
                        td_jobcnt_next1 = 115;
                        break;
                    default:
                        vision = kzGetVisionTitle(3);
                        area_end_flag = 1;
                        area_end_arg = -1;
                        td_jobcnt_next0 = 0;
                        break;
                }
                kzTD_Close_Selector(sel_menu, 1);
            } else if (pPAD_TRG_TRIANG(kpd0) || pPAD_TRG_START(kpd0)) {
                kzTD_Close_Selector(sel_menu, 0);
            } else if (pPAD_REP_UP(kpd0)) {
                kzTD_CsrMove_Up(sel_menu);
            } else if (pPAD_REP_DOWN(kpd0)) {
                kzTD_CsrMove_Down(sel_menu);
            }
        }
        if (status == 2) {
            if (kzTD_Get_IdxPlate(sel_menu) != 0 && kzTD_Get_SelFlag(sel_menu)) {
                kzTD_Step_Job(2);
            } else {
                kzTD_Back_Job(3);
            }
        }
    }
    if (td_jobcnt == 125) {
        if (act_back && GetActCnt(info->pObj) >= end_count) {
            act_back = 0;
            kzOWM_Set_ActIp(obj_no, info->act_basic);
        }
        turn_count++;
        if (turn_count >= 10 && turn_count <= 60) {
            coef = kz_Get_Coef_Intpl(turn_count, 10, 60);
            info->rot[1] = (1.0f - coef) * SrotY;
        }
        if (turn_count > 100) {
            kzTD_Back_Job(4);
        }
    }
    if (td_jobcnt == 126) {
        if (wait_count > 0) {
            wait_count--;
            return;
        }
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(area_end_arg);
        }
        if (kzTD_Set_Fade(1) == 1) {
            switch (sel_flag) {
                case 0:
                case 1:
                    nkChangeArea(point_vision, 0, 0, 0.0f);
                    break;
                case 2:
                default:
                    if (td_jobcnt_next0 == 0) {
                        nkChangeArea(vision, 0, 0, 0.0f);
                    } else {
                        GameGbl.flag |= 1;
                        fromwmap_flag = 1;
                        nkGameDisp(0);
                        kzWM_Step_Job(1);
                    }
                    break;
            }
            sel_flag = 0;
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Wmp_RouteAnime() {
    static s32 count;
    static s32 point_show;
    static RTANM_INFO *rtainfo;

    if (td_jobcnt == 127) {
        count = 0;
        point_show = func_0018A828();
        rtainfo = kzWM_Get_RtAnmInfo(route_anime_no);
        wm_jobcnt_next0 = 7;
        kzWM_Change_Job();
        kzTD_Step_Job(1);
        return;
    }
    if (td_jobcnt == 128) {
        if (kzTD_Set_Fade(-1) != 0 || count++ < 40) {
            return;
        }
        count = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 129) {
        if (point_show) {
            if (count++ < rtainfo->wait) {
                return;
            }
            count = 0;
            kzTD_Step_Job(1);
        } else {
            if (count++ < rtainfo->wait) {
                return;
            }
            count = 0;
            func_0018A900();
            if (route_anime_no == -1) {
                kzTD_Step_Job(1);
            }
        }
    }
    if (td_jobcnt == 130) {
        if (count++ < 60) {
            return;
        }
        count = 0;
        kzWM_Step_Job(1);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 131 && wm_jobcnt == 11) {
        route_anime_no = -1;
        wm_jobcnt_next0 = 2;
        td_jobcnt_next0 = 119;
        kzWM_Change_Job();
        kzTD_Change_Job();
    }
}

void kzTD_Job_Wmp_Status() {
    static s32 area_end_flag = 0;
    static s32 area_end_arg;
    static s32 wait_count = 0;
    static u32 vision = 0x100;
    static u32 vision_array[19] = {
        0x100, 0x200, 0x400, 0x500, 0x600, 0x700, 0x800, 0x908, 0x1200, 0x1300,
        0xA00, 0xB00, 0xC00, 0xD00, 0xE00, 0xF02, 0x1000, 0x1100, 0x2300
    };
    static s32 point_array[19] = {
        1, 2, 3, 4, 5, 6, 6, 7, 21, 22, 8, 9, 2, 1, 10, 11, 12, 13, 20
    };
    s32 sel_no = 18;
    s32 sel_flag = kzCheckGameClear();
    s32 status = 0;
    s32 idx;

    if (td_jobcnt == 132) {
        area_end_flag = 0;
        wait_count = 0;
        if (sel_flag) {
            kzTD_Init_Selector(sel_no, 0, 0);
        }
        kzTD_Set_PlateDisp(13, 0, sel_flag);
        kzTD_Set_StatusPlateDisp();
        wm_jobcnt_next0 = 12;
        kzWM_Change_Job();
        kzTD_Step_Job(1);
        return;
    }
    kzTD_Draw_Cloud(3);
    kzTD_Draw_SelViewer(13);
    kzTD_Draw_Ground(0xFFFF, 7);
    if (sel_flag) {
        kzTD_Set_GsEnv_Std();
        kzGIM_Draw(&GIMBASE_WMP_VSEL_L, 0xFFFF, &GCOL_STD, 86);
        kzGIM_Draw(&GIMBASE_WMP_VSEL_R, 0xFFFF, &GCOL_STD, 87);
    } else {
        kzTD_Draw_MiniLogo(&GIMBASE_WMS_MINILOGO, 0xFFFF, &GCOL_STD, 48);
        kzTD_Draw_SelViewer(sel_no);
    }
    if (td_jobcnt == 133) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
    }
    if (sel_flag) {
        status = kzTD_Draw_Selector(sel_no);
        if (status == 3) {
            if (pPAD_TRG_CROSS(kpd0)) {
                idx = kzTD_Get_IdxPlate(sel_no);
                vision = vision_array[idx];
                gamdat.point = point_array[idx];
                switch (gamdat.point) {
                    case POINT_MOMMET:
                        func_0017B178();
                        break;
                    case POINT_STG_EX1:
                        func_0017B300();
                        break;
                    case POINT_STG_EX2:
                        func_0017B370();
                        break;
                    default:
                        wmap_start_act_flag = 1;
                        break;
                }
                area_end_flag = 1;
                area_end_arg = -1;
                td_jobcnt_next0 = 0;
                kzTD_Close_Selector(sel_no, 1);
                kzTD_Step_Job(1);
            } else if (pPAD_TRG_TRIANG(kpd0)) {
                vision = status_return;
                area_end_flag = 1;
                area_end_arg = vision;
                td_jobcnt_next0 = 0;
                kzTD_Close_Selector(sel_no, 0);
                kzTD_Step_Job(1);
            } else if (pPAD_REP_UP(kpd0)) {
                kzTD_CsrMove_Up(sel_no);
            } else if (pPAD_REP_DOWN(kpd0)) {
                kzTD_CsrMove_Down(sel_no);
            } else if (pPAD_TRG_LEFT(kpd0)) {
                kzTD_CsrMoveRing_Left(sel_no);
            } else if (pPAD_TRG_RIGHT(kpd0)) {
                kzTD_CsrMoveRing_Right(sel_no);
            }
        }
    } else if (td_jobcnt == 134 && pPAD_TRG_TRIANG(kpd0)) {
        vision = status_return;
        area_end_flag = 1;
        area_end_arg = vision;
        wait_count = 40;
        td_jobcnt_next0 = 0;
        kzTD_Step_Job(1);
        hSeKeyOn(0xC80C85CA00400, NULL, 0);
    }
    if (td_jobcnt == 135) {
        if (sel_flag) {
            if (status == 2) {
                if (area_end_flag) {
                    area_end_flag = 0;
                    hGameAreaEnd(area_end_arg);
                }
                if (kzTD_Set_Fade(1) == 1) {
                    nkChangeArea(vision, 0, 0, 0.0f);
                    kzTD_Change_Job();
                }
            }
        } else {
            if (wait_count > 0) {
                wait_count--;
                return;
            }
            if (area_end_flag) {
                area_end_flag = 0;
                hGameAreaEnd(area_end_arg);
            }
            if (kzTD_Set_Fade(1) == 1) {
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        }
    }
}

void kzTD_Job_Gam_Pause() {
    s32 sel_no = 23;
    s32 status;
    KZCOLOR col = { 255, 255, 255, 16 };
    DVECTOR origin;
    static u32 vision;
    static s32 area_end_flag = 0;
    static s32 area_end_arg;

    kzTD_Set_GsEnv_Std();
    kz_Set_Alpha(2, 2, 0, 0, 1, 128);
    origin.vx = 0;
    origin.vy = kz_colsys_mode == 1 ? -32 : 0;
    kz_Set_TileF4(&origin, 0xFFFF, &FULLSCR, &col);
    kz_Set_Alpha(2, 0, 1, 0, 1, 128);
    kzGIM_Draw(&GIMBASE_GAM_PSPLACE, 0xFFFF, &GCOL_STD, 88);
    kzGIM_Draw(&GIMBASE_GAM_PAUSE, 0xFFFF, &GCOL_STD, 77);
    if (td_jobcnt == 136) {
        area_end_flag = 0;
        GameGbl.pause_flag2 = 1;
        kzTD_Init_Selector(sel_no, 0, 0);
        kzTD_Set_PlateDisp(sel_no, 2, gamdat.clear & 1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            switch (kzTD_Get_IdxPlate(sel_no)) {
                case 0:
                    vision = 0;
                    td_jobcnt_next0 = pause_return;
                    break;
                case 1:
                    vision = kz_Get_RetryVision();
                    area_end_flag = 1;
                    area_end_arg = -1;
                    td_jobcnt_next0 = 0;
                    break;
                case 2:
                default:
                    clear_event_no = -1;
                    vision = 0x2200;
                    area_end_flag = 1;
                    area_end_arg = -1;
                    td_jobcnt_next0 = 0;
                    break;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0) || pPAD_TRG_START(kpd0)) {
            vision = 0;
            td_jobcnt_next0 = pause_return;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (td_jobcnt == 138 && status == 2) {
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(area_end_arg);
        }
        if (vision == 0) {
            GameGbl.pause_flag2 = 0;
            pause_interval = 30;
            kzTD_Change_Job();
        } else if (vision == 0x2200) {
            if (kzTD_Set_Fade(1) == 1) {
                hBgmStop();
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else if (kzTD_Set_Fade(1) == 1) {
            hBgmStop();
            nkChangeArea(vision, 0, 0, 0.0f);
            GameGbl.vision = vision;
            Init_ReTry();
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Gam_VisionStart() {
    KZCOLOR col = { 128, 128, 128, 128 };

    vision_count++;
    if (vision_count < 60) {
        col.a = kz_Get_Coef_Intpl(vision_count, 0, 60) * 128.0f;
    } else if (vision_count < 150) {
        col.a = 128;
    } else if (vision_count < 240) {
        col.a = (1.0f - kz_Get_Coef_Intpl(vision_count, 150, 240)) * 128.0f;
    } else {
        td_jobcnt_next0 = 0;
        kzTD_Change_Job();
        return;
    }
    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_GAM_STGNAME, 0xFFFF, &col, 79);
    if (kz_Get_StageMode() == STG_MODE_GAME) {
        kzGIM_Draw(&GIMBASE_GAM_STGINTRO, 0xFFFF, &col, 80);
    }
}

// The store at 0x00182208 and the load at 0x001822AC locate the last .sbss word.
static s32 kzTD_Job_Gam_VisionOver_area_end_arg;

void kzTD_Job_Gam_VisionOver() {
    s32 sel_no = 25;
    s32 status;
    static s32 area_end_flag = 0;
    static s32 bgm_change = 0;

    if (td_jobcnt == 140) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        area_end_flag = 0;
        bgm_change = 0;
        TkAddEffect(36);
        kzTD_Init_Selector(sel_no, 0, 0);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            if (kzTD_Get_IdxPlate(sel_no) == 0) {
                area_end_flag = 1;
                kzTD_Job_Gam_VisionOver_area_end_arg = -1;
                td_jobcnt_next0 = 0;
            } else {
                clear_event_no = -1;
                bgm_change = 1;
                td_jobcnt_next0 = 143;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_LEFT(kpd0)) {
            kzTD_CsrMoveRing_Left(sel_no);
        } else if (pPAD_TRG_RIGHT(kpd0)) {
            kzTD_CsrMoveRing_Right(sel_no);
        }
    }
    if (td_jobcnt == 142 && status == 2) {
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Gam_VisionOver_area_end_arg);
        }
        if (bgm_change) {
            bgm_change = 0;
            hBgmChangeID(1, 0);
        }
        if (kzTD_Set_Fade(1) == 1) {
            if (td_jobcnt_next0 == 0) {
                nkChangeArea(retry_vision, 0, 0, 0.0f);
            } else {
                TkRemoveEffect(36);
            }
            kzWM_Step_Job(1);
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Gam_GoodNight() {
    static s32 count = 0;

    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_GAM_GOODNIGHT, 0xFFFF, &GCOL_STD, 85);
    if (td_jobcnt == 143) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        count = 0;
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 144) {
        if (++count >= 450 || pPAD_TRG_START(kpd0)) {
            hGameAreaEnd(-1);
            td_jobcnt_next0 = 0;
            kzTD_Step_Job(1);
        }
    }
    if (td_jobcnt == 145 && kzTD_Set_Fade(1) == 1) {
        kzReturnTitle(3);
        kzTD_Change_Job();
    }
}
