#include "kazuya/td_job.h"
#include "kazuya/cvar.h"
#include "hoshino/h_game.h"
#include <eeregs.h>

typedef struct {
    s8 exist;
    s8 last;
    s16 name[10];
    s8 pad;
    s8 sound;
    s16 disploc_X;
    s16 disploc_Y;
} COMMONDATA;

extern COMMONDATA cmndat;
extern s32 kzTD_Job_End_StaffRoll_count;
extern DVECTOR STRBASE_GDM_GOOD;
extern DVECTOR STRBASE_GDM_NAME;
extern KZCOLOR FCOL_GDM;
extern void hMovStart(void);
extern s32 hMovRun(void);
extern void kzTD_Step_Job(s32 add);
extern void kzTD_Set_GsEnv_Std(void);
extern void kzSTR_Draw_Direct_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str);
extern void kzSTR_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzReturnTitle(s32 mode);

void kzTD_Job_End_StaffRoll(void) {
    s32 frame;
    KZCOLOR col;

    if (td_jobcnt == 174) {
        kzTD_Job_End_StaffRoll_count = 0;
        hMovStart();
        kzTD_Step_Job(1);
        return;
    }
    if (td_jobcnt == 175) {
        while (!sceGsSyncV(0)) {
        }
        kzTD_Step_Job(1);
    }
    if (td_jobcnt == 176) {
        *T0_COUNT = 0;
        frame = hMovRun();
        if (frame != -1) {
            if (frame >= 6030) {
                col.r = FCOL_GDM.r;
                col.g = FCOL_GDM.g;
                col.b = FCOL_GDM.b;
                col.a = FCOL_GDM.a;
                if (kzTD_Job_End_StaffRoll_count++ < 180) {
                    col.a = kzTD_Job_End_StaffRoll_count * 128 / 180;
                }
                kzTD_Set_GsEnv_Std();
                kzSTR_Draw_Eff(&STRBASE_GDM_GOOD, 0xFFFF, &col, 32);
                kzSTR_Draw_Direct_Eff(&STRBASE_GDM_NAME, 0xFFFF, &col, cmndat.name);
            }
        } else {
            kzTD_Job_End_StaffRoll_count = 0;
            hGameAreaEnd(-1);
            kzTD_Step_Job(1);
        }
        while (*T0_COUNT < 300) {
        }
    } else if (td_jobcnt == 177) {
        if (kzTD_Job_End_StaffRoll_count++ >= 64) {
            kzReturnTitle(3);
            td_jobcnt_next0 = 0;
            kzTD_Change_Job();
        }
    }
}
