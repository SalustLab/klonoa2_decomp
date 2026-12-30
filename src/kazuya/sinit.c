#include "sinit.h"
#include "interfac.h"
#include "bios.h"
#include "cvar.h"
#include "disp.h"
#include "td_job.h"
#include "nakano/gscreen.h"
#include "okanoyo/okio.h"

extern s32 tmp_gmd_no;
extern s32 gamedata_no;
extern s32 ttlppt_cancel_flag;
extern s32 ttllogo_flag;
extern s32 mommet_mode;
extern void kzSetColorSystem(s32 mode);
extern void kzTD_Init_SystemData();
extern void kzTD_Init_PadType();
extern void kzTD_Init_Fade(s32 mode);
extern void kz_Exec_Clear_Event();
extern s32 kzGetScene();
extern void kzWM_Change_Job();

extern void kzWM_Init_All();
extern void kzTD_Init_All();
extern void KumoInit(void);
extern void kzTD_Clear_LastInfo();
extern struct {
    char names[4][256];
    void *data[4];
    s32 sizes[4];
} D_350320;
extern u8 *D_3509A0[];

s32 ENGLISH_30[] = {0, 5, 10, 11, 12, 13, -1};
s32 FRENCH_30[]  = {1, 6, 10, 11, 12, 13, -1};
s32 SPANISH_30[] = {2, 7, 10, 11, 12, 13, -1};
s32 GERMAN_30[]  = {3, 8, 10, 11, 12, 13, -1};
s32 ITALIAN_30[] = {4, 9, 10, 11, 12, 13, -1};

s32 MUTLI_31[] = {0, 1, -1};

s32 ENGLISH_32[] = {0, -1};
s32 FRENCH_32[]  = {1, -1};
s32 SPANISH_32[] = {2, -1};
s32 GERMAN_32[]  = {3, -1};
s32 ITALIAN_32[] = {4, -1};

s32 ENGLISH_34[] = {0, 5, 6, -1};
s32 FRENCH_34[]  = {1, 5, 6, -1};
s32 SPANISH_34[] = {2, 5, 6, -1};
s32 GERMAN_34[]  = {3, 5, 6, -1};
s32 ITALIAN_34[] = {4, 5, 6, -1};

s32 MULTI_35[] = {0, -1};

void kzStageInit0() {
    s32 stage_no;
    s32 *gms_language;
    u8 *gms;
    s32 i;
    s32 index;
    u8 stackShiz[0x100];
    
    kzLoadCommonGms();
    stage_no = kz_Get_KazuyaStageNo();
    if (stage_no > -1) {
        switch (stage_no) {
            case 30:
                switch (SysGbl.Language) {
                    case 1:
                        gms_language = ENGLISH_30;
                        break;
                    case 2:
                        gms_language = FRENCH_30;
                        break;
                    case 4:
                        gms_language = SPANISH_30;
                        break;
                    case 5:
                        gms_language = GERMAN_30;
                        break;
                    case 3:
                    default:
                        gms_language = ITALIAN_30;
                        break;
                }
                break;
            case 31:
                gms_language = MUTLI_31;
                break;
            case 32:
                switch (SysGbl.Language) {
                    case 1:
                        gms_language = ENGLISH_32;
                        break;
                    case 2:
                        gms_language = FRENCH_32;
                        break;
                    case 4:
                        gms_language = SPANISH_32;
                        break;
                    case 5:
                        gms_language = GERMAN_32;
                        break;
                    case 3:
                    default:
                        gms_language = ITALIAN_32;
                        break;
                }
                break;
            case 34:
                switch (SysGbl.Language) {
                    case 1:
                        gms_language = ENGLISH_34;
                        break;
                    case 2:
                        gms_language = FRENCH_34;
                        break;
                    case 4:
                        gms_language = SPANISH_34;
                        break;
                    case 5:
                        gms_language = GERMAN_34;
                        break;
                    case 3:
                    default:
                        gms_language = ITALIAN_34;
                        break;
                }
                break;
            case 35:
                gms_language = MULTI_35;
                break;
            case 33:
            default:
                return;
        }

        i = 0;
        gms = (u8 *)hGetDataAddr(7);
        if (gms != NULL) {
            while ((index = gms_language[i]) >= 0) {
                nkLoadGms(gms + ((s32 *)gms)[index + 1]);
                sceGsSyncPath(0, 0);
                i++;
            }
        }
        FlushCache(WRITEBACK_DCACHE);
    }
}

void kzStageInit1() {
    s32 stage_no;
    u8 *gms;
    s32 ret;
    u8 work[0x100];

    kpd0 = &GameGbl.kpd[0];
    kpd1 = &GameGbl.kpd[1];
    kzWM_Init_All();
    kzTD_Init_All();
    KumoInit();
    stage_no = kz_Get_KazuyaStageNo();
    if (stage_no > -1) {
        if (stage_no != 35 || !mommet_mode) {
            kzTD_Clear_LastInfo();
        }
        if (stage_no == 30) {
            goto load_icons;
        }
        if (stage_no == 31) {
load_icons:
            gms = (u8 *)hGetDataAddr(7);
            if (gms != NULL) {
                D_350320.data[0] = gms + ((s32 *)gms)[1];
                D_350320.data[1] = gms + ((s32 *)gms)[2];
                D_350320.data[2] = gms + ((s32 *)gms)[3];
                D_350320.data[3] = gms + ((s32 *)gms)[4];
            }
        } else if (stage_no == 35) {
            D_3FAD70 = getBuff(1, 0x200000, NULL, &ret);
            gms = (u8 *)hGetDataAddr(7);
            if (gms != NULL) {
                D_3509A0[0] = gms + ((s32 *)gms)[1];
                D_3509A0[1] = gms + ((s32 *)gms)[2];
                D_3509A0[2] = gms + ((s32 *)gms)[3];
                D_3509A0[3] = gms + ((s32 *)gms)[4];
                D_3509A0[4] = gms + ((s32 *)gms)[5];
                D_3509A0[5] = gms + ((s32 *)gms)[6];
                D_3509A0[6] = gms + ((s32 *)gms)[7];
                D_3509A0[7] = gms + ((s32 *)gms)[8];
                D_3509A0[8] = gms + ((s32 *)gms)[9];
                D_3509A0[9] = gms + ((s32 *)gms)[10];
                D_3509A0[10] = gms + ((s32 *)gms)[11];
                D_3509A0[11] = gms + ((s32 *)gms)[12];
                D_3509A0[12] = gms + ((s32 *)gms)[13];
                D_3509A0[13] = gms + ((s32 *)gms)[14];
                D_3509A0[14] = gms + ((s32 *)gms)[15];
                D_3509A0[15] = gms + ((s32 *)gms)[16];
                D_3509A0[16] = gms + ((s32 *)gms)[17];
                D_3509A0[17] = gms + ((s32 *)gms)[18];
                D_3509A0[18] = gms + ((s32 *)gms)[19];
            }
        }
        FlushCache(WRITEBACK_DCACHE);
    }
}

void kzAreaInit() {
    switch (GameGbl.vision) {
        case 0x1E00:
            first_enter = 0;
            kzSetColorSystem(0);
            kzSetDispMaskOff();
            kzTD_Init_SystemData();
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 1;
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 1;
            break;
        case 0x1E01:
            kzTD_Init_Fade(1);
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0;
            ttlppt_cancel_flag = 0;
            break;
        case 0x1E02:
            kzTD_Init_PadType();
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 1;
            wm_jobcnt_next0 = 0;
            if (ttllogo_flag == 0) {
                td_jobcnt_next0 = 0x10;
            } else {
                td_jobcnt_next0 = 0x13;
            }
            break;
        case 0x1F00:
            tmp_gmd_no = gamedata_no;
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 3;
            kz_Exec_Clear_Event();
            wm_jobcnt_next0 = 0;
            if (saveornot_flag) {
                td_jobcnt_next0 = 0x57;
            } else {
                td_jobcnt_next0 = 0x39;
            }
            break;
        case 0x2000:
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 1;
            wm_jobcnt_next0 = 0x10;
            td_jobcnt_next0 = 0x8C;
            break;
        case 0x2100:
            kzTD_Init_Fade(1);
            GameGbl.flag |= 3;
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0xAE;
            break;
        case 0x2200:
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 3;
            kz_Exec_Clear_Event();
            nkGameDisp(0);
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0x72;
            break;
        case 0x2201:
            kzTD_Init_Fade(-1);
            GameGbl.flag |= 1;
            nkGameDisp(0);
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0x84;
            break;
        case 0x2202:
        case 0x2203:
        case 0x2204:
        case 0x2205:
        case 0x2206:
            kzTD_Init_Fade(-1);
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0x73;
            break;
        case 0x2300:
            wm_jobcnt_next0 = 0;
            if (kzGetScene() < 0) {
                kzTD_Init_Fade(-1);
                GameGbl.flag |= 3;
                td_jobcnt_next0 = 0x92;
            } else {
                kzTD_Init_Fade(1);
                td_jobcnt_next0 = 0;
            }
            break;
        case 0x2301:
            kzTD_Init_Fade(-1);
            switch (mommet_mode) {
                case 0:
                    wm_jobcnt_next0 = 0xE;
                    td_jobcnt_next0 = 0x93;
                    break;
                case 1:
                    wm_jobcnt_next0 = 0xE;
                    td_jobcnt_next0 = 0x96;
                    break;
                case 2:
                default:
                    wm_jobcnt_next0 = 0xE;
                    td_jobcnt_next0 = 0xA2;
                    break;
            }
            mommet_mode = 0;
            break;
        default:
            kzTD_Init_Fade(1);
            wm_jobcnt_next0 = 0;
            td_jobcnt_next0 = 0;
            break;
    }
    kzWM_Change_Job();
    kzTD_Change_Job();
}
