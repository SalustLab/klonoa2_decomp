// Unknown filename
#include "disp.h"
#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "nakano/gssub.h"

extern s16 disp_locate_X;
extern s16 disp_locate_Y;
// 0x002FF8EC..934 sign-extends a1 through t1. Stores through a0 cover 0x28 bytes.
extern void sceGsSetDefDispEnv(nkGsDispEnv *a0, short a1, short a2, short a3, short a4, short a5);
extern DVECTOR GIMBASE_KLW_LOGO;
extern DVECTOR GIMBASE_KLW_LINE;
extern DVECTOR GIMSIZE_KLW_LINE;
extern DVECTOR STRBASE_KLW_PRESENTS;
extern DVECTOR STRBASE_KLW_MAINTTL;
extern DVECTOR STRBASE_KLW_SUBTTL;
extern DVECTOR FULLSCR;
extern KZCOLOR GCOL_KLW_LINE;
extern KZCOLOR FCOL_KLW;
extern KZCOLOR FD_WHITE;
extern KZCOLOR FD_BLACK;
extern KZCOLOR GCOL_STD;
extern s32 klwcnt;
extern void kzTD_Set_GsEnv_Std(void);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);

s32 disp_mask_flag;

// kzSetLocateDisp updates FBP in the low 32 bits of DISPFB at 0x00175A14..28.
typedef struct {
    u32 FBP : 9;
    u32 : 23;
} KZDISPFB;

void kzSetLocateDisp(void) {
    s32 enable = !disp_mask_flag;
    s16 x = disp_locate_X;
    s16 y = disp_locate_Y;
    s16 width, height;
    nkGsDispEnv *disp;

    if (kz_Get_KazuyaStageNo() == 33) {
        width = 640;
        height = 448;
    } else {
        width = 640;
        height = 224;
    }
    disp = (nkGsDispEnv *)GameGbl.db.p0;
    sceGsSetDefDispEnv(disp, SCE_GS_PSMCT32, width, height, x, y);
    *(u64 *)&disp->pmode = ((u64)enable << 1) | 0x64;
    disp++;
    sceGsSetDefDispEnv(disp, SCE_GS_PSMCT32, width, height, x, y);
    ((KZDISPFB *)&disp->dispfb)->FBP = ((width + 63) / 64) * ((height + 31) / 32);
    *(u64 *)&disp->pmode = ((u64)enable << 1) | 0x64;
}

void kzSetDispMaskOn() {
    disp_mask_flag = 1;
}

void kzSetDispMaskOff() {
    disp_mask_flag = 0;
}

s32 kzGetBGMListNumber(void) {
    return kz_Get_Ptr_BgmListInfo()->num;
}

s32 kzGetBGM_No(s32 index) {
    return kz_Get_Ptr_BgmInfo(index)->bgm_no;
}

s32 kzGetBGM_Ch(s32 index) {
    return kz_Get_Ptr_BgmInfo(index)->ch_no;
}

void kzSetColorSystem(s32 mode) {
    kz_colsys_mode = mode;
    if (mode == 0) {
        *(s32 *)&KZOFFX = 0x6C00;
        *(s32 *)&KZOFFY = 0x7900;
    } else {
        *(s32 *)&KZOFFX = 0x6C00;
        *(s32 *)&KZOFFY = 0x7A00;
    }
}

void kz_Draw_StrMask(DVECTOR *sxy) {
    sceVu0IVECTOR crd0, crd1, crd2, crd3, crd4, crd5;
    KZCOLOR white, clear;
    s32 x0 = sxy->vx << 4;
    s32 x1 = (sxy->vx + 199) << 4;
    s32 x2 = (sxy->vx - 29) << 4;
    s32 x3 = (sxy->vx - 149) << 4;
    s32 x4 = (sxy->vx - 179) << 4;
    s32 y0 = sxy->vy << 3;
    s32 y1 = (sxy->vy + 19) << 3;

    SETVEC(crd0, x0, y0, 0xFFFF, 0);
    SETVEC(crd1, x1, y0, 0xFFFF, 0);
    SETVEC(crd2, x2, y1, 0xFFFF, 0);
    SETVEC(crd3, x1, y1, 0xFFFF, 0);
    SETVEC(crd4, x3, y0, 0xFFFF, 0);
    SETVEC(crd5, x4, y1, 0xFFFF, 0);
    white.r = FD_WHITE.r;
    white.g = FD_WHITE.g;
    white.b = FD_WHITE.b;
    white.a = FD_WHITE.a;
    clear.r = FD_WHITE.r;
    clear.g = FD_WHITE.g;
    clear.b = FD_WHITE.b;
    clear.a = 0;
    kz_Set_PolyF4(&crd0, &crd1, &crd2, &crd3, &white);
    kz_Set_PolyG4(&crd4, &crd0, &crd5, &crd2, &clear, &white, &clear, &white);
}

// kz_Init_KlonoaWorks
void func_00175C48(void) {
    klwcnt = 0;
}

s32 kz_Draw_KlonoaWorks(void) {
    DVECTOR mask;
    DVECTOR line;
    DVECTOR scr;
    KZCOLOR col;
    s32 done = 0;
    f32 fade, logo, width, presents, main, sub, fadeout;

    if (++klwcnt > 740) {
        klwcnt = 740;
        done = 1;
    }
    fade = kz_Get_Coef_Intpl(klwcnt, 0, 90);
    logo = kz_Get_Coef_Intpl(klwcnt, 90, 150);
    width = kz_Get_Coef_Intpl(klwcnt, 150, 180);
    presents = kz_Get_Coef_Intpl(klwcnt, 180, 230);
    main = kz_Get_Coef_Intpl(klwcnt, 230, 380);
    sub = kz_Get_Coef_Intpl(klwcnt, 380, 530);
    fadeout = kz_Get_Coef_Intpl(klwcnt, 650, 740);
    scr.vx = 0;
    scr.vy = kz_colsys_mode == 1 ? -32 : 0;
    kzTD_Set_GsEnv_Std();
    if (klwcnt < 90) {
        col.r = FD_WHITE.r;
        col.g = FD_WHITE.g;
        col.b = FD_WHITE.b;
        col.a = fade * 128.0f;
        kz_Set_TileF4(&scr, 0xFFFF, &FULLSCR, &col);
        return 0;
    }
    kz_Set_TileF4(&scr, 0xFFFF, &FULLSCR, &FD_WHITE);
    kzSTR_Draw(&STRBASE_KLW_SUBTTL, 0xFFFF, &FCOL_KLW, 197);
    mask.vx = STRBASE_KLW_SUBTTL.vx;
    mask.vy = STRBASE_KLW_SUBTTL.vy;
    mask.vx = (s32)(sub * 380.0f) + mask.vx;
    kz_Draw_StrMask(&mask);
    kzSTR_Draw(&STRBASE_KLW_MAINTTL, 0xFFFF, &FCOL_KLW, 196);
    mask.vx = STRBASE_KLW_MAINTTL.vx;
    mask.vy = STRBASE_KLW_MAINTTL.vy;
    mask.vx = (s32)(main * 380.0f) + mask.vx;
    kz_Draw_StrMask(&mask);
    kzSTR_Draw(&STRBASE_KLW_PRESENTS, 0xFFFF, &FCOL_KLW, 340);
    mask.vx = STRBASE_KLW_PRESENTS.vx;
    mask.vy = STRBASE_KLW_PRESENTS.vy;
    mask.vx = (s32)(presents * 380.0f) + mask.vx;
    kz_Draw_StrMask(&mask);
    line.vx = GIMSIZE_KLW_LINE.vx;
    line.vy = GIMSIZE_KLW_LINE.vy;
    line.vx *= width;
    kz_Set_TileF4(&GIMBASE_KLW_LINE, 0xFFFF, &line, &GCOL_KLW_LINE);
    col.r = GCOL_STD.r;
    col.g = GCOL_STD.g;
    col.b = GCOL_STD.b;
    col.a = logo * 128.0f;
    kzGIM_Draw(&GIMBASE_KLW_LOGO, 0xFFFF, &col, 140);
    col.r = FD_BLACK.r;
    col.g = FD_BLACK.g;
    col.b = FD_BLACK.b;
    col.a = fadeout * 128.0f;
    kz_Set_TileF4(&scr, 0xFFFF, &FULLSCR, &col);
    return done;
}
