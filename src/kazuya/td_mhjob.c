#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "kazuya/td_job.h"
#include "hoshino/h_game.h"
#include "hoshino/h_gamehall.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/objklo0.h"
#include "nakano/sinit.h"

extern void kzReturnWorldMap();
extern void kzReturnSave();
extern s32 kzCheckGameClear();
extern void kzTD_Step_Job(s32 add);
extern void kzTD_Back_Job(s32 sub);
extern void kzTD_Set_GsEnv_Std();
extern s32 kzTD_Set_Fade(s32 mode);
extern void kzTD_Draw_SelViewer(s32 sel_no);
extern void kzTD_Draw_Ground(u32 sz, s32 grnd_no);
extern void kzTD_Init_Selector(s32 sel_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Selector(s32 sel_no);
extern void kzTD_Close_Selector(s32 sel_no, s32 mode);
extern void kzTD_Set_MomTopPlateDisp();
extern s8 kzTD_Get_IdxPlate(s32 sel_no);
extern u8 kzTD_Get_SelFlag(s32 sel_no);
extern void kzTD_CsrMove_Up(s32 sel_no);
extern void kzTD_CsrMove_Down(s32 sel_no);
extern void kzTD_CsrMoveRing_Left(s32 sel_no);
extern void kzTD_CsrMoveRing_Right(s32 sel_no);
extern s32 kzTD_Get_PuppetID(s32 sel_no, s32 idx);
extern void kzTD_Init_Window(s32 win_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Window(s32 win_no);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern void kzNUM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 figure, u32 num);
extern void func_0017C8C0(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font);
extern void func_00188FE0();

extern DVECTOR GIMBASE_GAM_PSPLACE;
extern DVECTOR GIMBASE_GAM_PAUSE;
extern DVECTOR ORIGIN;
extern DVECTOR FULLSCR;
extern KZCOLOR GCOL_STD;
extern KZCOLOR FCOL_STD;

typedef struct {
    s32 gms_no;
    s32 gim_no;
} GALLERY_INFO;

GALLERY_INFO GalleryInfo_00 = { 0, 141 };
GALLERY_INFO GalleryInfo_01 = { 1, 142 };
GALLERY_INFO GalleryInfo_02 = { 2, 143 };
GALLERY_INFO GalleryInfo_03 = { 3, 144 };
GALLERY_INFO GalleryInfo_04 = { 4, 145 };
GALLERY_INFO GalleryInfo_05 = { 5, 146 };
GALLERY_INFO GalleryInfo_06 = { 6, 147 };
GALLERY_INFO GalleryInfo_07 = { 7, 148 };
GALLERY_INFO GalleryInfo_08 = { 8, 149 };
GALLERY_INFO GalleryInfo_09 = { 9, 150 };
GALLERY_INFO GalleryInfo_10 = { 10, 151 };
GALLERY_INFO GalleryInfo_11 = { 11, 152 };
GALLERY_INFO GalleryInfo_12 = { 12, 153 };
GALLERY_INFO GalleryInfo_13 = { 13, 154 };
GALLERY_INFO GalleryInfo_14 = { 14, 155 };
GALLERY_INFO GalleryInfo_15 = { 15, 156 };
GALLERY_INFO GalleryInfo_16 = { 16, 157 };
GALLERY_INFO GalleryInfo_17 = { 17, 158 };
GALLERY_INFO GalleryInfo_18 = { 18, 159 };
GALLERY_INFO *Galleries[] = {
    &GalleryInfo_00, &GalleryInfo_01, &GalleryInfo_02, &GalleryInfo_03, &GalleryInfo_04,
    &GalleryInfo_05, &GalleryInfo_06, &GalleryInfo_07, &GalleryInfo_08, &GalleryInfo_09,
    &GalleryInfo_10, &GalleryInfo_11, &GalleryInfo_12, &GalleryInfo_13, &GalleryInfo_14,
    &GalleryInfo_15, &GalleryInfo_16, &GalleryInfo_17, &GalleryInfo_18
};

s32 mommet_mode = 0;
s32 puppet_group_no = 0;
s32 ch_req = 0;
s32 ch_arg = 0;
s32 ch_ret = -1;
DVECTOR STRBASE_MOM_MESSAGE = { 70, 47 };
DVECTOR STRBASE_MOM_PUPPETTOP = { 50, 30 };
DVECTOR STRBASE_MOM_GENJUTIME = { 62, 54 };
DVECTOR NUMBASE_MOM_GENJUTIME = { 144, 75 };
DVECTOR GIMBASE_MOM_PLAYREW = { 352, 288 };
DVECTOR GIMBASE_MOM_PLAYSTP = { 424, 288 };
DVECTOR GIMBASE_MOM_PLAYFWD = { 496, 288 };
DVECTOR GIMBASE_MOM_PLAYBGM = { 400, 140 };
DVECTOR NUMBASE_MOM_PLAYBGM = { 447, 140 };
DVECTOR STRBASE_MOM_BGMNAME = { 290, 191 };
DVECTOR NUMBASE_MOM_GALNMRT = { 553, 377 };
DVECTOR GIMBASE_MOM_GALSLASH = { 571, 376 };
DVECTOR NUMBASE_MOM_GALDNMNT = { 581, 377 };
KZCOLOR GCOL_MOM_PLYNML = { 108, 33, 53, 128 };
KZCOLOR GCOL_MOM_PLYPRS = { 13, 108, 0, 128 };
KZCOLOR GCOL_MOM_GALBACK = { 0, 0, 0, 128 };

void kzTD_Job_Mom_Enter() {
    hGameAreaEnd(0x2301);
    nkChangeArea(0x2301, 0, 0, 0.0f);
    td_jobcnt_next0 = 0;
    kzTD_Change_Job();
}

static s32 kzTD_Job_Mom_Top_area_end_flag = 0;
static s32 kzTD_Job_Mom_Top_area_end_arg;
static s32 kzTD_Job_Mom_Top_bgm_change = 0;

void kzTD_Job_Mom_Top() {
    s32 sel_no = 26;
    s32 status;
    s32 str_no;

    kzTD_Draw_SelViewer(14);
    kzTD_Set_GsEnv_Std();
    kzTD_Draw_Ground(0xFFFF, 11);
    if (td_jobcnt == 147) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Job_Mom_Top_area_end_flag = 0;
        kzTD_Job_Mom_Top_bgm_change = 0;
        kzTD_Init_Selector(sel_no, -1, -1);
        kzTD_Set_MomTopPlateDisp();
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            switch (kzTD_Get_IdxPlate(sel_no)) {
                case 0:
                    td_jobcnt_next0 = 150;
                    break;
                case 1:
                    td_jobcnt_next0 = 169;
                    kzTD_Job_Mom_Top_bgm_change = 1;
                    break;
                case 2:
                default:
                    td_jobcnt_next0 = 165;
                    break;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            kzTD_Job_Mom_Top_area_end_flag = 1;
            kzTD_Job_Mom_Top_area_end_arg = -1;
            td_jobcnt_next0 = 0;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }

    if (kzTD_Get_SelFlag(sel_no)) {
        switch (kzTD_Get_IdxPlate(sel_no)) {
            case 0:
                str_no = 198;
                break;
            case 1:
                str_no = gamdat.clear & (1ULL << 36) ? 201 : 200;
                break;
            case 2:
            default:
                str_no = 199;
                break;
        }
        kzSTR_Draw(&STRBASE_MOM_MESSAGE, 0xFFFF, &FCOL_STD, str_no);
    }

    if (td_jobcnt == 149 && status == 2) {
        if (kzTD_Job_Mom_Top_area_end_flag) {
            kzTD_Job_Mom_Top_area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Mom_Top_area_end_arg);
        }
        if (kzTD_Job_Mom_Top_bgm_change) {
            kzTD_Job_Mom_Top_bgm_change = 0;
            hBgmChangeID(1, 0);
        }
        switch (td_jobcnt_next0) {
            case 0:
                if (kzTD_Set_Fade(1) == 1) {
                    kzReturnWorldMap();
                    kzTD_Change_Job();
                }
                break;
            case 165:
            case 169:
                if (kzTD_Set_Fade(1) == 1) {
                    kzTD_Change_Job();
                }
                break;
            default:
                kzTD_Change_Job();
                break;
        }
    }
}

static s32 kzTD_Job_Mom_Genju_area_end_arg;

void kzTD_Job_Mom_Genju() {
    s32 sel_no = 27;
    s32 status;
    static u32 vision = 0x100;
    static s32 area_end_flag = 0;

    kzTD_Draw_SelViewer(11);
    if (kz_Check_GenjuTotalTime()) {
        kzTD_Draw_Ground(0xFFFF, 12);
        kzTD_Set_GsEnv_Std();
        kzSTR_Draw(&STRBASE_MOM_GENJUTIME, 0xFFFF, &FCOL_STD, 273);
        func_0017C8C0(&NUMBASE_MOM_GENJUTIME, 0xFFFF, &FCOL_STD, 0);
    }
    if (td_jobcnt == 150) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        area_end_flag = 0;
        kzTD_Init_Selector(sel_no, -1, -1);
        func_00188FE0();
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            switch (kzTD_Get_IdxPlate(sel_no)) {
                case 0:
                    vision = 0x1500;
                    break;
                case 1:
                    vision = 0x1601;
                    break;
                case 2:
                    vision = 0x1700;
                    break;
                case 3:
                    vision = 0x1800;
                    break;
                case 4:
                    vision = 0x1A00;
                    break;
                case 5:
                default:
                    vision = 0x1B00;
                    break;
            }
            area_end_flag = 1;
            kzTD_Job_Mom_Genju_area_end_arg = -1;
            mommet_mode = 1;
            td_jobcnt_next0 = 0;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            td_jobcnt_next0 = 147;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }

    if (td_jobcnt == 152 && status == 2) {
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Mom_Genju_area_end_arg);
        }
        if (td_jobcnt_next0 == 0) {
            if (kzTD_Set_Fade(1) == 1) {
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else {
            kzTD_Change_Job();
        }
    }
}

static u32 kzTD_Job_Mom_Pause_vision;
static s32 kzTD_Job_Mom_Pause_area_end_arg;

void kzTD_Job_Mom_Pause() {
    s32 sel_no = 24;
    s32 status;
    KZCOLOR col = { 255, 255, 255, 16 };
    static s32 area_end_flag = 0;

    kzTD_Set_GsEnv_Std();
    kz_Set_Alpha(2, 2, 0, 0, 1, 128);
    kz_Set_TileF4(&ORIGIN, 0xFFFF, &FULLSCR, &col);
    kz_Set_Alpha(2, 0, 1, 0, 1, 128);
    kzGIM_Draw(&GIMBASE_GAM_PSPLACE, 0xFFFF, &GCOL_STD, 88);
    kzGIM_Draw(&GIMBASE_GAM_PAUSE, 0xFFFF, &GCOL_STD, 77);
    if (td_jobcnt == 153) {
        area_end_flag = 0;
        GameGbl.pause_flag2 = 1;
        kzTD_Init_Selector(sel_no, 0, 0);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            switch (kzTD_Get_IdxPlate(sel_no)) {
                case 0:
                    kzTD_Job_Mom_Pause_vision = 0;
                    td_jobcnt_next0 = pause_return;
                    break;
                case 1:
                    kzTD_Job_Mom_Pause_vision = kz_Get_RetryVision();
                    area_end_flag = 1;
                    kzTD_Job_Mom_Pause_area_end_arg = -1;
                    td_jobcnt_next0 = 0;
                    break;
                case 2:
                default:
                    kzTD_Job_Mom_Pause_vision = 0x2301;
                    area_end_flag = 1;
                    kzTD_Job_Mom_Pause_area_end_arg = -1;
                    td_jobcnt_next0 = 0;
                    break;
            }
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0) || pPAD_TRG_START(kpd0)) {
            kzTD_Job_Mom_Pause_vision = 0;
            td_jobcnt_next0 = pause_return;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (td_jobcnt == 155 && status == 2) {
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Mom_Pause_area_end_arg);
        }
        if (kzTD_Job_Mom_Pause_vision == 0) {
            GameGbl.pause_flag2 = 0;
            pause_interval = 30;
            kzTD_Change_Job();
        } else if (kzTD_Job_Mom_Pause_vision == 0x2301) {
            if (kzTD_Set_Fade(1) == 1) {
                hBgmStop();
                nkChangeArea(kzTD_Job_Mom_Pause_vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else if (kzTD_Set_Fade(1) == 1) {
            hBgmStop();
            nkChangeArea(kzTD_Job_Mom_Pause_vision, 0, 0, 0.0f);
            GameGbl.vision = kzTD_Job_Mom_Pause_vision;
            Init_ReTry();
            kzTD_Change_Job();
        }
    }
}

static u32 kzTD_Job_Mom_RetrySel_vision;
static s32 kzTD_Job_Mom_RetrySel_status;

void kzTD_Job_Mom_RetrySel() {
    if (td_jobcnt == 156) {
        GameGbl.pause_flag2 = 1;
        kzTD_Init_Window(29, 0, 0);
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 157) {
        kzTD_Job_Mom_RetrySel_status = kzTD_Draw_Window(29);
        if (kzTD_Job_Mom_RetrySel_status != 16) {
            if (kzTD_Job_Mom_RetrySel_status == 0) {
                kzTD_Job_Mom_RetrySel_vision = kz_Get_RetryVision();
            } else {
                kzTD_Job_Mom_RetrySel_vision = 0;
            }
            hGameAreaEnd(-1);
            kzTD_Step_Job(1);
        }
    }
    if (td_jobcnt == 158 && kzTD_Set_Fade(1) == 1) {
        if (kzTD_Job_Mom_RetrySel_vision != 0) {
            nkChangeArea(kzTD_Job_Mom_RetrySel_vision, 0, 0, 0.0f);
            GameGbl.vision = kzTD_Job_Mom_RetrySel_vision;
            Init_ReTry();
        } else {
            kzReturnSave();
        }
        hBgmStop();
        GameGbl.pause_flag2 = 0;
        td_jobcnt_next0 = 0;
        kzTD_Change_Job();
    }
}

void kzTD_Job_Mom_PuppetTop() {
    s32 sel_no = 28;
    s32 status;
    static u32 vision = 0x100;

    kzTD_Draw_SelViewer(11);
    if (td_jobcnt == 159) {
        kzTD_Init_Selector(sel_no, -1, -1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            puppet_group_no = kzTD_Get_IdxPlate(sel_no);
            td_jobcnt_next0 = 162;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            td_jobcnt_next0 = 147;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        } else if (pPAD_TRG_LEFT(kpd0)) {
            kzTD_CsrMoveRing_Left(sel_no);
        } else if (pPAD_TRG_RIGHT(kpd0)) {
            kzTD_CsrMoveRing_Right(sel_no);
        }
    }
    if (td_jobcnt == 161 && status == 2) {
        kzTD_Change_Job();
    }
}

static s32 kzTD_Job_Mom_PuppetGroup_area_end_arg;

void kzTD_Job_Mom_PuppetGroup() {
    static s32 sel_group[] = {
        29, 30, 31, 32, 33, 34, 35, 36, 37, 38,
        39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
        49, 50, 51, 52, 53
    };
    static s32 sel_no = 29;
    static u32 vision = 0x100;
    static s32 area_end_flag = 0;
    s32 status;

    kzTD_Draw_SelViewer(11);
    if (td_jobcnt == 162) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        area_end_flag = 0;
        sel_no = sel_group[puppet_group_no];
        kzTD_Init_Selector(sel_no, -1, -1);
        kzTD_Step_Job(1);
    }
    status = kzTD_Draw_Selector(sel_no);
    if (status == 3) {
        if (pPAD_TRG_CROSS(kpd0)) {
            vision = hr_pflag_get_vs(kzTD_Get_PuppetID(sel_no, 0));
            area_end_flag = 1;
            kzTD_Job_Mom_PuppetGroup_area_end_arg = -1;
            mommet_mode = 2;
            td_jobcnt_next0 = 0;
            kzTD_Close_Selector(sel_no, 1);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            td_jobcnt_next0 = 159;
            kzTD_Close_Selector(sel_no, 0);
            kzTD_Step_Job(1);
        } else if (pPAD_TRG_UP(kpd0)) {
            kzTD_CsrMove_Up(sel_no);
        } else if (pPAD_TRG_DOWN(kpd0)) {
            kzTD_CsrMove_Down(sel_no);
        }
    }
    if (td_jobcnt == 164 && status == 2) {
        if (area_end_flag) {
            area_end_flag = 0;
            hGameAreaEnd(kzTD_Job_Mom_PuppetGroup_area_end_arg);
        }
        if (td_jobcnt_next0 == 0) {
            if (kzTD_Set_Fade(1) == 1) {
                nkChangeArea(vision, 0, 0, 0.0f);
                kzTD_Change_Job();
            }
        } else {
            kzTD_Change_Job();
        }
    }
}

void kzTD_Job_Mom_Concert() {
    static s32 mode = 0;
    static s32 btn_fwd = 0;
    static s32 btn_rew = 0;
    static s32 btn_count = 0;
    static s32 sndfade_count = 0;

    ch_req = 0;
    ch_arg = 0;
    if (td_jobcnt == 165) {
        if (gamdat.clear & (1ULL << 35)) {
            bgm_list_no = 1;
        } else {
            bgm_list_no = 0;
        }
        bgm_index = 0;
        mode = 0;
        ch_ret = -1;
        btn_fwd = btn_rew = 0;
        btn_count = 0;
        hCHallInit();
        kzTD_Step_Job(1);
    }

    kzTD_Draw_Ground(0xFFFF, 5);
    kzTD_Draw_Ground(0xFFFF, 6);
    kzTD_Draw_SelViewer(15);
    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(&GIMBASE_MOM_PLAYFWD, 0xFFFF, btn_fwd ? &GCOL_MOM_PLYPRS : &GCOL_MOM_PLYNML, 123);
    kzGIM_Draw(&GIMBASE_MOM_PLAYREW, 0xFFFF, btn_rew ? &GCOL_MOM_PLYPRS : &GCOL_MOM_PLYNML, 124);
    if (mode) {
        kzGIM_Draw(&GIMBASE_MOM_PLAYSTP, 0xFFFF, &GCOL_MOM_PLYPRS, 122);
    } else {
        kzGIM_Draw(&GIMBASE_MOM_PLAYSTP, 0xFFFF, &GCOL_MOM_PLYNML, 125);
    }
    kzGIM_Draw(&GIMBASE_MOM_PLAYBGM, 0xFFFF, &FCOL_STD, 126);
    kzNUM_Draw(&NUMBASE_MOM_PLAYBGM, 0xFFFF, &FCOL_STD, 1, 2, bgm_index);
    kzSTR_Draw(&STRBASE_MOM_BGMNAME, 0xFFFF, &FCOL_STD, kz_Get_BgmNameStr(bgm_index));

    if (td_jobcnt == 166) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
    }

    if (btn_count) {
        btn_count--;
        if (btn_count <= 10) {
            btn_fwd = btn_rew = 0;
        }
        if (btn_count <= 0) {
            btn_count = 0;
        }
    }
    if (td_jobcnt == 167 && btn_count == 0) {
        if (pPAD_LVL_LEFT(kpd0)) {
            bgm_index = kz_Get_BgmIndex_Prev();
            if (mode) {
                ch_req = 1;
                ch_arg = bgm_index;
            }
            btn_rew = 1;
            btn_count = 30;
            hSeKeyOn(0x4B04B05CA00402, NULL, 0);
        } else if (pPAD_LVL_RIGHT(kpd0)) {
            bgm_index = kz_Get_BgmIndex_Next();
            if (mode) {
                ch_req = 1;
                ch_arg = bgm_index;
            }
            btn_fwd = 1;
            btn_count = 30;
            hSeKeyOn(0x4B04B05CA00402, NULL, 0);
        } else if (pPAD_TRG_CROSS(kpd0) && mode == 0 && ch_ret < 0) {
            ch_req = 1;
            ch_arg = bgm_index;
            mode = 1;
            btn_count = 30;
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        } else if (pPAD_TRG_SQUARE(kpd0) && mode == 1) {
            ch_req = 1;
            ch_arg = -1;
            mode = 0;
            btn_count = 30;
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        } else if (pPAD_TRG_TRIANG(kpd0)) {
            ch_req = 2;
            ch_arg = 64;
            sndfade_count = 0;
            td_jobcnt_next0 = 147;
            kzTD_Step_Job(1);
            hSeKeyOn(0xC80C85CA00400, NULL, 0);
        }
    }
    ch_ret = hCHallRun(ch_req, ch_arg);
    if (mode) {
        bgm_index = ch_ret;
    }
    if (td_jobcnt == 168) {
        if (sndfade_count < 64) {
            sndfade_count++;
        }
        if (sndfade_count >= 64 && kzTD_Set_Fade(1) == 1) {
            hCHallQuit();
            kzTD_Change_Job();
        }
    }
}

static s32 kzTD_Job_Mom_Gallery_next_pic;

void kzTD_Job_Mom_Gallery() {
    static s32 cur_pic = 0;
    static s32 disp_exp = 1;
    GALLERY_INFO *gallery = Galleries[cur_pic];
    s32 max_pic = kz_Get_YumeCompleteStages();
    DVECTOR pos;

    if (td_jobcnt == 169) {
        disp_exp = 1;
        cur_pic = 0;
        gallery = Galleries[cur_pic];
        kz_Load_CompGms(gallery->gms_no);
        kzTD_Step_Job(1);
    }
    kzTD_Set_GsEnv_Std();
    pos.vx = 0;
    pos.vy = kz_colsys_mode == 1 ? -32 : 0;
    kz_Set_TileF4(&pos, 0xFFFF, &FULLSCR, &GCOL_MOM_GALBACK);
    kzGIM_Draw(&ORIGIN, 0xFFFF, &GCOL_STD, gallery->gim_no);
    if (disp_exp) {
        kzTD_Draw_SelViewer(17);
    }
    if (disp_exp && kzCheckGameClear()) {
        kzNUM_Draw(&NUMBASE_MOM_GALNMRT, 0xFFFF, &FCOL_STD, 0, 2, cur_pic + 1);
        kzGIM_Draw(&GIMBASE_MOM_GALSLASH, 0xFFFF, &FCOL_STD, 119);
        kzNUM_Draw(&NUMBASE_MOM_GALDNMNT, 0xFFFF, &FCOL_STD, 0, 2, 19);
    }

    if (td_jobcnt == 170) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
    }

    if (td_jobcnt == 171) {
        if (pPAD_TRG_LEFT(kpd0)) {
            if (max_pic > 0) {
                kzTD_Job_Mom_Gallery_next_pic = cur_pic - 1;
                if (kzTD_Job_Mom_Gallery_next_pic < 0) {
                    kzTD_Job_Mom_Gallery_next_pic = max_pic;
                }
                kzTD_Step_Job(1);
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
        } else if (pPAD_TRG_RIGHT(kpd0)) {
            if (max_pic > 0) {
                kzTD_Job_Mom_Gallery_next_pic = cur_pic + 1;
                if (kzTD_Job_Mom_Gallery_next_pic > max_pic) {
                    kzTD_Job_Mom_Gallery_next_pic = 0;
                }
                kzTD_Step_Job(1);
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
        } else if (disp_exp) {
            if (pPAD_TRG_TRIANG(kpd0)) {
                td_jobcnt_next0 = 147;
                kzTD_Step_Job(2);
                hBgmChangeID(0, 0);
                hSeKeyOn(0xC80C85CA00400, NULL, 0);
            } else if (pPAD_TRG_SQUARE(kpd0)) {
                disp_exp = 0;
                hSeKeyOn(0x4B04B05CA00401, NULL, 0);
            }
        } else if (pPAD_TRG_TRIANG(kpd0) || pPAD_TRG_CIRCLE(kpd0) || pPAD_TRG_CROSS(kpd0) || pPAD_TRG_SQUARE(kpd0)) {
            disp_exp = 1;
            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
        }
    }

    if (td_jobcnt == 172) {
        if (kzTD_Set_Fade(1) == 1) {
            cur_pic = kzTD_Job_Mom_Gallery_next_pic;
            gallery = Galleries[cur_pic];
            kz_Load_CompGms(gallery->gms_no);
            kzTD_Back_Job(2);
        }
    } else if (td_jobcnt == 173 && kzTD_Set_Fade(1) == 1) {
        kzTD_Change_Job();
    }
}
