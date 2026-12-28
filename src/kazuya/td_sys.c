#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/gssub.h"
#include "nakano/k_math.h"
#include <eekernel.h>

typedef struct {
    u64 tex0;
    DVECTOR uv;
    DVECTOR wh;
} GIM_FORM;

typedef struct {
    DVECTOR pos;
    s32 str_no;
} STR_INFO;

typedef struct {
    s32 use_color;
    DVECTOR str_pos;
    s32 str_no;
    DVECTOR gim_pos;
    s32 gim_no;
} GIM_INFO;

typedef struct {
    DVECTOR pos;
    s16 str[10];
} NAME_INFO;

typedef struct {
    DVECTOR pos;
    s32 str_no;
    s32 id[2];
} PUPPET_INFO;

// The pointer table at 0x00364F00 leads to 0x30-byte selectors with a plate list at +0x28.
typedef struct SELECTOR SELECTOR;

typedef struct {
    u8 disp;
    u8 sel;
    u8 move;
    u8 status;
    u8 form;
    KZCOLOR *col;
    void (*draw)(SELECTOR *, s32);
    void (*draw_contents)(SELECTOR *, s32);
    void *contents;
} PLATE;

struct SELECTOR {
    DVECTOR pos;
    DVECTOR up;
    DVECTOR down;
    s8 num;
    s8 cols;
    s8 rows;
    s8 total_rows;
    s8 idx_page;
    s8 idx_plate;
    s8 last_page;
    s8 last_plate;
    s16 slide;
    s16 pop;
    s16 count;
    s16 mark_count;
    s16 *offset_y;
    s16 *offset_x;
    s16 *delay;
    PLATE **plates;
    void (*draw_mark)(SELECTOR *);
};

typedef struct {
    DVECTOR pos;
    DVECTOR size;
    GIM_FORM **forms;
} GROUND;

typedef struct {
    u8 status;
    u8 wait;
    s8 grnd_no;
    DVECTOR str_pos;
    s32 str_no;
    KZCOLOR col;
    DVECTOR sel_pos;
    s32 sel_no;
} WINDOW;

extern GROUND *Grounds[];
extern WINDOW *Windows[];
extern GIM_FORM *GimForms[];
extern GIM_FORM **PlateForms[];
extern SELECTOR *Selectors[];
extern KZCOLOR *kzTD_Draw_Fade_col_array[];
extern DVECTOR D_3FB6A8;
extern DVECTOR D_3FB6B0;
extern DVECTOR D_3FB6B8;
extern DVECTOR D_3FB6C0;
extern DVECTOR D_3FB6C8;
extern DVECTOR D_3FB6D0;
extern DVECTOR D_3FB6D8;
extern DVECTOR D_3FB6E0;
extern DVECTOR D_3FB6E8;
extern DVECTOR D_3FB6F0;
extern DVECTOR ORIGIN;
extern DVECTOR FULLSCR;
extern KZCOLOR A_OFF;
extern KZCOLOR A_ON;
extern KZCOLOR GCOL_STD;
extern KZCOLOR GCOL_PSH;
extern DVECTOR D_3FB6F8;
extern DVECTOR D_3FB700;
extern DVECTOR D_3FB708;
extern DVECTOR D_3FB710;
extern KZCOLOR D_3FB718;
extern DVECTOR D_3FB720;
extern DVECTOR D_3FB728;
extern DVECTOR D_3FB740;
extern DVECTOR D_3FB748;
extern s32 D_3FB76C;
extern DVECTOR D_3FB770;
extern DVECTOR D_3FB778;
extern KZCOLOR D_3FB780;
extern KZCOLOR D_3FB788;
extern KZCOLOR D_3FB790[];
extern s32 D_3FB794;
extern KZCOLOR FCOL_STD;
extern s32 kzSTR_Get_Height(s32 str_no);
extern s32 kzSTR_Get_Width(s32 str_no);
extern s32 func_0017C510(s16 *str);
extern s32 func_0017C4F0(s16 *str);
extern void func_0017C530(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 time);
extern void kzNUM_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 figure, u32 num);
extern void func_0017C6F8(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 time);
extern void kzSTR_Draw_Direct_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzSTR_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);

s32 PUP_H = 17;
s32 PUP_STOP = 12;
s32 PUP_DIV = 14;
f32 PROT_INIT = M_PIf / 16;
s32 PROT_DIV = 15;
f32 PROT_SUB = M_PIf / 128;
s32 fade_color_no = 0;

void kzTD_Set_GsEnv_Std() {
    nkGsSetNormalFZ2();
    kz_Set_Alpha(2, 0, 1, 0, 1, 128);
    kz_Set_Clamp(2, 1, 1, 0, 0, 0, 0);
    kz_Set_Fba(2, 0);
    kz_Set_Pabe(0);
    kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 1);
    kz_Set_Tex1(2, 0, 0, 0, 0, 0, 0, 0);
    kz_Set_Texa(0, 0, 128);
}

GIM_FORM *kzGIM_Get_Form(s32 gim_no) {
    return GimForms[gim_no];
}

void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no) {
    GIM_FORM *form = GimForms[gim_no];

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV(sxy, sz, &form->wh, &form->uv, col);
}

void kzGIM_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no) {
    GIM_FORM *form = GimForms[gim_no];

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(sxy, sz, &form->wh, &form->uv, col);
}

void kzTD_Init_Fade(s32 mode) {
    if (mode < 0) {
        fade_count = 64;
    }
    if (mode > 0) {
        fade_count = 0;
    }
    fade_mode = 0;
}

s32 kzTD_Set_Fade(s32 mode) {
    s32 status = 2;

    fade_mode = mode;
    if (fade_count == 0) {
        status = 0;
    }
    if (fade_count == 64) {
        status = 1;
    }
    return status;
}

void kzTD_Set_FadeColor(s32 no) {
    if (no >= 0 && no < 2) {
        fade_color_no = no;
    }
}

void kzTD_Draw_Fade() {
    KZCOLOR *col;
    DVECTOR pos;

    fade_count += fade_mode;
    if (fade_count <= 0) {
        fade_count = 0;
    }
    if (fade_count >= 64) {
        fade_count = 64;
    }
    if (fade_count != 0) {
        nkGsSetNormalFZ2();
        kz_Set_Alpha(2, 0, 1, 0, 1, 128);
        kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 1);
        col = kzTD_Draw_Fade_col_array[fade_color_no];
        col->a = fade_count * 2;
        pos.vx = 0;
        pos.vy = kz_colsys_mode == 1 ? -32 : 0;
        kz_Set_TileF4(&pos, 0xFFFF, &FULLSCR, col);
    }
}

void kzTD_Clear_LastInfo() {
    s32 i;

    for (i = 0; i < 55; i++) {
        SELECTOR *sel = Selectors[i];
        sel->last_page = 0;
        sel->last_plate = 0;
    }
    FlushCache(0);
}

s32 kzTD_PlateIdx_To_StageNo(s32 idx) {
    switch (idx) {
        case 0:
            return STAGE_01;
        case 1:
            return STAGE_02;
        case 2:
            return STAGE_04;
        case 3:
            return STAGE_05;
        case 4:
            return STAGE_06;
        case 5:
            return STAGE_07;
        case 6:
            return STAGE_08;
        case 7:
            return STAGE_09;
        case 8:
            return STAGE_EX1;
        case 9:
            return STAGE_EX2;
        case 10:
            return STAGE_10;
        case 11:
            return STAGE_11;
        case 12:
            return STAGE_12;
        case 13:
            return STAGE_13;
        case 14:
            return STAGE_14;
        case 15:
            return STAGE_15;
        case 16:
            return STAGE_16;
        case 17:
            return STAGE_17;
        case 18:
        default:
            return STAGE_01;
    }
}

s8 kzTD_Get_IdxPlate(s32 sel_no) {
    return Selectors[sel_no]->idx_plate;
}

u8 kzTD_Get_SelFlag(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];

    return sel->plates[sel->idx_plate]->sel;
}

s32 kzTD_Get_PuppetID(s32 sel_no, s32 idx) {
    s32 idx_plate = kzTD_Get_IdxPlate(sel_no);
    PUPPET_INFO *info = Selectors[sel_no]->plates[idx_plate]->contents;

    return info->id[idx];
}

void kzTD_Set_PlateDisp(s32 sel_no, s32 idx_plate, u8 disp) {
    Selectors[sel_no]->plates[idx_plate]->disp = disp;
    FlushCache(0);
}

void kzTD_Set_PlateStr(s32 sel_no, s32 idx_plate, s16 *str) {
    NAME_INFO *info = Selectors[sel_no]->plates[idx_plate]->contents;
    s32 i;

    for (i = 0; i < 10; i++) {
        info->str[i] = str[i];
    }
    FlushCache(0);
}

s32 kzTD_Get_RowDisp(SELECTOR *sel, s32 row) {
    s32 i;
    s32 idx;
    s32 start = row * sel->cols;
    s32 count = 0;

    for (i = 0; i < sel->cols && (idx = start + i) < sel->num; i++) {
        if (sel->plates[idx]->disp) {
            count++;
        }
    }
    return count;
}

GIM_FORM *kzTD_Get_PlateForm(PLATE *plate) {
    return PlateForms[plate->form][plate->sel];
}

void kzTD_Set_PlateParam(PLATE *plate) {
    switch (plate->form) {
        case 0:
            PUP_H = 17;
            PUP_STOP = 12;
            PUP_DIV = 14;
            PROT_INIT = M_PIf / 18;
            PROT_DIV = 15;
            PROT_SUB = M_PIf / 128;
            break;
        case 2:
        case 3:
            PUP_H = 16;
            PUP_STOP = 12;
            PUP_DIV = 14;
            PROT_INIT = M_PIf / 29;
            PROT_DIV = 15;
            PROT_SUB = M_PIf / 128;
            break;
        case 4:
            PUP_H = 22;
            PUP_STOP = 12;
            PUP_DIV = 14;
            PROT_INIT = M_PIf / 25;
            PROT_DIV = 15;
            PROT_SUB = M_PIf / 128;
            break;
        case 5:
            PUP_H = 17;
            PUP_STOP = 12;
            PUP_DIV = 14;
            PROT_INIT = M_PIf / 16;
            PROT_DIV = 15;
            PROT_SUB = M_PIf / 128;
            break;
        case 6:
            PUP_H = 24;
            PUP_STOP = 12;
            PUP_DIV = 14;
            PROT_INIT = M_PIf / 30;
            PROT_DIV = 15;
            PROT_SUB = M_PIf / 128;
            break;
    }
    FlushCache(0);
}

void kzTD_Draw_AlphaBase(PLATE *plate) {
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    s32 width = (form->wh.vx - 1) * 16;
    s32 height = (form->wh.vy - 1) * 16;
    DVECTOR uv0;
    DVECTOR uv1;
    DVECTOR uv2;
    DVECTOR uv3;
    sceVu0IVECTOR crd0;
    sceVu0IVECTOR crd1;
    sceVu0IVECTOR crd2;
    sceVu0IVECTOR crd3;

    crd0[0] = 0;
    crd0[1] = 0;
    crd0[2] = 0xFFFF;
    crd0[3] = 0;
    crd1[0] = width;
    crd1[1] = 0;
    crd1[2] = 0xFFFF;
    crd1[3] = 0;
    crd2[0] = 0;
    crd2[1] = height;
    crd2[2] = 0xFFFF;
    crd2[3] = 0;
    crd3[0] = width;
    crd3[1] = height;
    crd3[2] = 0xFFFF;
    crd3[3] = 0;
    kz_Set_Test(2, 1, 0, 0, 1, 0, 0, 1, 1);
    kz_Set_PolyF4(&crd0, &crd1, &crd2, &crd3, &A_OFF);

    kz_Set_Tex0_Imd(form->tex0);
    uv0.vx = form->uv.vx;
    uv0.vy = form->uv.vy;
    uv1.vx = form->uv.vx + form->wh.vx;
    uv1.vy = form->uv.vy;
    uv2.vx = form->uv.vx;
    uv2.vy = form->uv.vy + form->wh.vy;
    uv3.vx = form->uv.vx + form->wh.vx;
    uv3.vy = form->uv.vy + form->wh.vy;
    kz_Set_PolyFT4UV(&crd0, &crd1, &crd2, &crd3, &uv0, &uv1, &uv2, &uv3, &A_ON);
}

void kzTD_Draw_AlphaMask(PLATE *plate, s16 count, s16 delay) {
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    s32 top = 0;
    s32 width = (form->wh.vx - 1) * 16;
    s32 height = (form->wh.vy - 1) * 16;
    s32 slope = _sin(M_PI_4f) / _cos(M_PI_4f) * height;
    s32 span = slope + 100 * 16;
    s32 max = width + span;
    s32 step;
    s32 x;
    sceVu0IVECTOR crd0;
    sceVu0IVECTOR crd1;
    sceVu0IVECTOR crd2;
    sceVu0IVECTOR crd3;
    sceVu0IVECTOR crd4;
    sceVu0IVECTOR crd5;
    sceVu0IVECTOR crd6;

    crd0[0] = 0;
    crd0[1] = 0;
    crd0[2] = 0xFFFF;
    crd0[3] = 0;
    crd1[0] = width;
    crd1[1] = 0;
    crd1[2] = 0xFFFF;
    crd1[3] = 0;
    crd2[0] = 0;
    crd2[1] = height;
    crd2[2] = 0xFFFF;
    crd2[3] = 0;
    crd3[0] = width;
    crd3[1] = height;
    crd3[2] = 0xFFFF;
    crd3[3] = 0;
    kz_Set_Test(2, 1, 0, 0, 1, 1, 1, 1, 1);
    if (count > 0) {
        step = count - delay;
        if (step < 0) {
            step = 0;
        }
        x = step * 20 * 16;
        if (x > max) {
            x = max;
            plate->status = 1;
        } else {
            plate->status = 0;
        }
        crd0[0] = x + crd0[0];
        crd1[0] = x + crd1[0];
        crd2[0] = x + crd2[0];
        crd3[0] = x + crd3[0];
        crd4[0] = x - slope;
        crd4[1] = height;
        crd4[2] = 0xFFFF;
        crd4[3] = 0;
        crd5[0] = x - 100 * 16;
        crd5[1] = top;
        crd5[2] = 0xFFFF;
        crd5[3] = 0;
        crd6[0] = x - span;
        crd6[1] = height;
        crd6[2] = 0xFFFF;
        crd6[3] = 0;
        kz_Set_PolyF4(&crd0, &crd1, &crd4, &crd3, &A_OFF);
        kz_Set_PolyG4(&crd5, &crd0, &crd6, &crd4, &A_ON, &A_OFF, &A_ON, &A_OFF);
    } else {
        if (count < 0) {
            step = count + delay;
            if (step > 0) {
                step = 0;
            }
            x = -step * 20 * 16;
            if (x > max) {
                x = max;
                plate->status = 3;
            } else {
                plate->status = 2;
            }
        } else {
            x = 0;
            plate->status = 1;
        }
        x -= max;
        crd0[0] = x + crd0[0];
        crd1[0] = x + crd1[0];
        crd2[0] = x + crd2[0];
        crd3[0] = x + crd3[0];
        crd4[0] = x + width + slope;
        crd4[1] = top;
        crd4[2] = 0xFFFF;
        crd4[3] = 0;
        crd5[0] = x + max;
        crd5[1] = top;
        crd5[2] = 0xFFFF;
        crd5[3] = 0;
        crd6[0] = x + width + 100 * 16;
        crd6[1] = height;
        crd6[2] = 0xFFFF;
        crd6[3] = 0;
        kz_Set_PolyF4(&crd0, &crd4, &crd2, &crd3, &A_OFF);
        kz_Set_PolyG4(&crd4, &crd5, &crd3, &crd6, &A_OFF, &A_ON, &A_OFF, &A_ON);
    }
}

void kzTD_Move_Plate_Crd(SELECTOR *sel, PLATE *plate, DVECTOR *pos, u32 sz,
                         sceVu0IVECTOR crd0, sceVu0IVECTOR crd1, sceVu0IVECTOR crd2, sceVu0IVECTOR crd3,
                         sceVu0IVECTOR shadow0, sceVu0IVECTOR shadow1, sceVu0IVECTOR shadow2, sceVu0IVECTOR shadow3) {
    DVECTOR wh;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR center;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR mid;
    s32 *crd[4];
    s32 *shadow[4];
    s32 *dst;
    s32 *src;
    s32 i;
    s32 phase = 0;
    s32 reverse;
    s32 h;
    s32 dx;
    s32 dy;
    f32 rot;

    wh = kzTD_Get_PlateForm(plate)->wh;
    crd[0] = crd0;
    crd[1] = crd1;
    crd[2] = crd2;
    crd[3] = crd3;
    shadow[0] = shadow0;
    shadow[1] = shadow1;
    shadow[2] = shadow2;
    shadow[3] = shadow3;
    if (sel->pop > 0) {
        if (sel->pop > PUP_STOP) {
            plate->status = 5;
            sel->count = 1;
            h = PUP_H * _sin(PUP_STOP * M_PIf / PUP_DIV);
        } else {
            plate->status = 4;
            h = PUP_H * _sin(sel->pop * M_PIf / PUP_DIV);
        }
    } else {
        plate->status = 5;
        h = PUP_H * _sin(PUP_STOP * M_PIf / PUP_DIV);
    }
    dx = h * 16;
    dy = h * 8;
    reverse = 0;
    if (sel->count > 0) {
        rot = PROT_INIT;
        for (i = 0; i < sel->count; i += PROT_DIV) {
            rot -= PROT_SUB;
            reverse = !reverse;
            phase = sel->count - i;
        }
        if (rot > 0.0f) {
            sel->count++;
            rot *= _sin(phase * M_PIf / PROT_DIV);
            if (reverse) {
                rot = -rot;
            }
        } else {
            sel->count = 0;
            rot = 0.0f;
        }
    } else {
        rot = 0.0f;
    }
    if (!plate->move) {
        dx = dy = 0;
        rot = 0.0f;
    }
    mid[0] = pos->vx + wh.vx / 2;
    mid[1] = pos->vy + wh.vy / 2;
    mid[2] = mid[3] = 0;
    sceVu0ITOF0Vector(center, mid);
    crd0[0] = crd2[0] = -(wh.vx / 2);
    crd1[0] = crd3[0] = wh.vx - wh.vx / 2 - 1;
    crd0[1] = crd1[1] = -(wh.vy / 2);
    crd2[1] = crd3[1] = wh.vy - wh.vy / 2 - 1;
    crd0[2] = crd1[2] = crd2[2] = crd3[2] = crd0[3] = crd1[3] = crd2[3] = crd3[3] = 0;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, rot);
    for (i = 0; i < 4; i++) {
        dst = crd[i];
        src = shadow[i];
        sceVu0ITOF0Vector(vec, dst);
        sceVu0ApplyMatrix(vec, mat, vec);
        sceVu0AddVector(vec, vec, center);
        sceVu0FTOI4Vector(src, vec);
        src[1] >>= 1;
        // Retail sets both depths and W values before copying all four components.
        dst[2] = src[2] = sz;
        dst[3] = src[3] = 0;
        dst[0] = src[0] - dx;
        dst[1] = src[1] - dy;
        dst[2] = src[2];
        dst[3] = src[3];
        src[0] -= dx / 4;
        src[1] -= dy / 4;
    }
}

s32 kzTD_Check_Plate_Status(SELECTOR *sel, s32 mode, s16 status) {
    s32 result = 1;
    s32 row;
    s32 col;
    s32 idx;
    PLATE *plate;

    switch (mode) {
        case 0:
            if (status != sel->plates[sel->idx_plate]->status) {
                result = 0;
            }
            break;
        case 1:
            if (status == sel->plates[sel->idx_plate]->status) {
                result = 0;
            }
            break;
        case 2:
            for (row = 0; row < sel->total_rows; row++) {
                if (row < sel->idx_page) {
                    continue;
                }
                if (row >= sel->idx_page + sel->rows) {
                    break;
                }
                for (col = 0; col < sel->cols; col++) {
                    idx = row * sel->cols + col;
                    if (idx >= sel->num) {
                        break;
                    }
                    plate = sel->plates[idx];
                    if (plate->disp && status != plate->status) {
                        result = 0;
                    }
                }
            }
            break;
        case 3:
            for (row = 0; row < sel->total_rows; row++) {
                if (row < sel->idx_page) {
                    continue;
                }
                if (row >= sel->idx_page + sel->rows) {
                    break;
                }
                for (col = 0; col < sel->cols; col++) {
                    idx = row * sel->cols + col;
                    if (idx >= sel->num) {
                        break;
                    }
                    plate = sel->plates[idx];
                    if (plate->disp && status == plate->status) {
                        result = 0;
                    }
                }
            }
            break;
        default:
            result = 0;
            break;
    }
    return result;
}

#define SET_PLATE_UV(u0, u1, u2, u3, org, wh) do { \
    (u0).vx = (org).vx; \
    (u0).vy = (org).vy; \
    (u1).vx = (org).vx + (wh).vx; \
    (u1).vy = (org).vy; \
    (u2).vx = (org).vx; \
    (u2).vy = (org).vy + (wh).vy; \
    (u3).vx = (org).vx + (wh).vx; \
    (u3).vy = (org).vy + (wh).vy; \
    if (kz_colsys_mode == 1) { \
        (u0).vy += 16; \
        (u1).vy += 16; \
        (u2).vy += 16; \
        (u3).vy += 16; \
    } \
} while (0)

#define SET_PLATE_TEXTURE(uv0, uv1, uv2, uv3, wh) do { \
    nkGsSetNormalFZ2(); \
    kz_Set_Test(2, 1, 6, 0, 0, 0, 0, 1, 1); \
    SET_PLATE_UV(uv0, uv1, uv2, uv3, ORIGIN, wh); \
} while (0)

void kzTD_Draw_Plate_Std(void *arg, s32 idx) {
    SELECTOR *sel = arg;
    PLATE *plate = sel->plates[idx];
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    DVECTOR pos;
    sceVu0IVECTOR crd0;
    sceVu0IVECTOR crd1;
    sceVu0IVECTOR crd2;
    sceVu0IVECTOR crd3;
    sceVu0IVECTOR crd4;
    sceVu0IVECTOR crd5;
    sceVu0IVECTOR crd6;
    sceVu0IVECTOR crd7;
    DVECTOR uv0;
    DVECTOR uv1;
    DVECTOR uv2;
    DVECTOR uv3;
    s32 row_no;
    s32 idx_top;
    s32 shadow = 0;
    s32 delay;

    kzTD_Set_PlateParam(plate);
    row_no = idx % sel->cols;
    pos.vx = sel->pos.vx + sel->offset_x[idx / sel->cols - sel->idx_page];
    pos.vy = sel->pos.vy + sel->offset_y[row_no];
    idx_top = sel->idx_page * sel->cols;
    delay = sel->delay[idx - idx_top];
    nkGsSetEffectFZ2();
    kzTD_Draw_AlphaBase(plate);
    if (sel->slide) {
        kzTD_Draw_AlphaMask(plate, sel->slide, delay);
    } else if (sel->idx_plate == idx) {
        if (sel->pop >= 0) {
            shadow = 1;
            kzTD_Move_Plate_Crd(sel, plate, &pos, 0xFFFF, crd0, crd1, crd2, crd3,
                                crd4, crd5, crd6, crd7);
            goto draw;
        } else if (sel->pop >= -10) {
            plate->status = 6;
        } else {
            plate->status = 7;
        }
    } else {
        plate->status = 1;
    }

    SETVEC(crd0, pos.vx * 16, pos.vy * 8, 0xFFFF, 1);
    SETVEC(crd1, (pos.vx + form->wh.vx - 1) * 16, pos.vy * 8, 0xFFFF, 1);
    SETVEC(crd2, pos.vx * 16, (pos.vy + form->wh.vy - 1) * 8, 0xFFFF, 1);
    SETVEC(crd3, (pos.vx + form->wh.vx - 1) * 16, (pos.vy + form->wh.vy - 1) * 8, 0xFFFF, 1);

draw:
    kz_Set_Test(2, 1, 0, 0, 3, 0, 0, 1, 1);
    plate->draw_contents(sel, idx);
    kz_Set_Texflush();
    SET_PLATE_TEXTURE(uv0, uv1, uv2, uv3, form->wh);
    if (shadow) {
        kz_Set_Tex0(0x1680, 10, 0, 10, 8, 1, 0, 0, 0, 0, 0, 0);
        kz_Set_PolyFT4UV(&crd4, &crd5, &crd6, &crd7, &uv0, &uv1, &uv2, &uv3, &GCOL_PSH);
    }
    kz_Set_Tex0(0x1680, 10, 0, 10, 8, 1, 1, 0, 0, 0, 0, 0);
    kz_Set_PolyFT4UV(&crd0, &crd1, &crd2, &crd3, &uv0, &uv1, &uv2, &uv3, &GCOL_STD);
}

#undef SET_PLATE_UV
#undef SET_PLATE_TEXTURE

void kzTD_Draw_Contents_Std(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    STR_INFO *info = plate->contents;
    GIM_FORM *form = kzTD_Get_PlateForm(plate);

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    kzSTR_Draw_Eff(&info->pos, 0xFFFF, &plate->col[plate->sel], info->str_no);
}

void kzTD_Draw_Contents_Gim(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    GIM_INFO *info = plate->contents;
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    KZCOLOR *col;

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    form = GimForms[info->gim_no];
    col = &plate->col[plate->sel];
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&info->gim_pos, 0xFFFF, &form->wh, &form->uv, info->use_color ? col : &GCOL_STD);
    kzSTR_Draw_Eff(&info->str_pos, 0xFFFF, col, info->str_no);
}

void kzTD_Draw_Contents_Stt(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    STR_INFO *info = plate->contents;
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    KZCOLOR *col;
    s32 yume;
    s32 mmd;

    // Retail looks up the same form twice at 0x0018695C and 0x00186964.
    form = kzTD_Get_PlateForm(plate);
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    col = &plate->col[plate->sel];
    if (idx != 18) {
        yume = gamdat.stg_yume[kzTD_PlateIdx_To_StageNo(idx)];
        kzGIM_Draw_Eff(&D_3FB6B0, 0xFFFF, &GCOL_STD, yume >= 150 ? 96 : 95);
        kzNUM_Draw_Eff(&D_3FB6C8, 0xFFFF, col, 0, 3, yume);
        if (idx != 8 && idx != 9) {
            mmd = gamdat.stg_mmd[kzTD_PlateIdx_To_StageNo(idx)];
            if (mmd >= 6) {
                kzGIM_Draw_Eff(&D_3FB6B8, 0xFFFF, &GCOL_STD, 99);
            } else {
                kzGIM_Draw_Eff(&D_3FB6B8, 0xFFFF, &GCOL_STD, 97);
                kzGIM_Draw_Eff(&D_3FB6C0, 0xFFFF, col, 119);
                kzNUM_Draw_Eff(&D_3FB6D0, 0xFFFF, col, 0, 1, mmd);
                kzNUM_Draw_Eff(&D_3FB6D8, 0xFFFF, col, 0, 1, 6);
            }
        }
    } else {
        kzGIM_Draw_Eff(&D_3FB6F0, 0xFFFF, &GCOL_STD, plate->sel ? 116 : 117);
    }
    kzSTR_Draw_Eff(&info->pos, 0xFFFF, col, info->str_no);
}

void kzTD_Draw_Contents_Gjk(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    STR_INFO *info = plate->contents;
    s32 time = gamdat.genju_time[idx];
    GIM_FORM *form = kzTD_Get_PlateForm(plate);
    KZCOLOR *col;

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    col = &plate->col[plate->sel];
    kzSTR_Draw_Eff(&info->pos, 0xFFFF, col, info->str_no);
    if (time) {
        kzSTR_Draw_Eff(&D_3FB6E0, 0xFFFF, col, 272);
        func_0017C6F8(&D_3FB6E8, 0xFFFF, col, 0, time);
    }
}

void kzTD_Draw_Contents_Fil(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    NAME_INFO *info = plate->contents;
    GIM_FORM *form = kzTD_Get_PlateForm(plate);

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    kzSTR_Draw_Direct_Eff(&info->pos, 0xFFFF, &plate->col[plate->sel], info->str);
}

void kzTD_Draw_Contents_Tht(SELECTOR *sel, s32 idx) {
    PLATE *plate = sel->plates[idx];
    PUPPET_INFO *info = plate->contents;
    GIM_FORM *form = kzTD_Get_PlateForm(plate);

    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV_Eff(&ORIGIN, 0xFFFF, &form->wh, &form->uv, &GCOL_STD);
    kzSTR_Draw_Eff(&info->pos, 0xFFFF, &plate->col[plate->sel], info->str_no);
}

void kzTD_Draw_Mark_Std(SELECTOR *sel) {
    sceVu0IVECTOR crd0;
    sceVu0IVECTOR crd1;
    sceVu0IVECTOR crd2;
    DVECTOR pos;
    s32 row;

    sel->mark_count++;
    if (sel->mark_count > 45) {
        sel->mark_count = 0;
    }
    if (sel->mark_count <= 30) {
        nkGsSetNormalFZ2();
        kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 1);
        // Retail still initializes three vertex depths at 0x00186D70..78 before drawing sprites.
        crd0[2] = crd1[2] = crd2[2] = 0xFFFF;
        row = sel->idx_page - 1;
        if (row >= 0 && kzTD_Get_RowDisp(sel, row) > 0) {
            pos.vx = sel->pos.vx + sel->up.vx;
            pos.vy = sel->pos.vy + sel->up.vy;
            kzGIM_Draw(&pos, 0xFFFF, &GCOL_STD, 108);
        }
        row = sel->idx_page + sel->rows;
        if (row < sel->total_rows && kzTD_Get_RowDisp(sel, row) > 0) {
            pos.vx = sel->pos.vx + sel->down.vx;
            pos.vy = sel->pos.vy + sel->down.vy;
            kzGIM_Draw(&pos, 0xFFFF, &GCOL_STD, 107);
        }
    }
}

void kzTD_CsrMove_Up(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_plate / sel->cols;
    s32 start;

    if (kzTD_Get_RowDisp(sel, row) < 2) {
        return;
    }
    sel->count = 0;
    sel->plates[sel->idx_plate]->sel = 0;
    start = row * sel->cols;
    do {
        if (sel->idx_plate - start <= 0) {
            sel->idx_plate += sel->cols - 1;
            if (sel->idx_plate >= sel->num) {
                sel->idx_plate = sel->num - 1;
            }
        } else {
            sel->idx_plate--;
        }
    } while (!sel->plates[sel->idx_plate]->disp);
    sel->plates[sel->idx_plate]->sel = 1;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_CsrMove_Down(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_plate / sel->cols;
    s32 start;

    if (kzTD_Get_RowDisp(sel, row) < 2) {
        return;
    }
    sel->count = 0;
    sel->plates[sel->idx_plate]->sel = 0;
    start = row * sel->cols;
    do {
        if (sel->idx_plate - start >= sel->cols - 1 || sel->idx_plate >= sel->num - 1) {
            sel->idx_plate = start;
        } else {
            sel->idx_plate++;
        }
    } while (!sel->plates[sel->idx_plate]->disp);
    sel->plates[sel->idx_plate]->sel = 1;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_CsrMoveRing_Left(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_plate / sel->cols - 1;
    s32 idx;
    s32 col;
    s32 start;

    if (row < 0 || kzTD_Get_RowDisp(sel, row) <= 0) {
        return;
    }
    start = row * sel->cols;
    idx = sel->idx_plate - sel->cols + 1;
    if (idx < 1) {
        idx = 1;
    }
    do {
        idx--;
        col = idx - start;
    } while (col >= 0 && !sel->plates[idx]->disp);
    if (col < 0) {
        idx = sel->idx_plate - sel->cols - 1;
        do {
            idx++;
            col = idx - start;
        } while (idx < sel->num && col < sel->cols && !sel->plates[idx]->disp);
    }
    if (idx >= sel->num || col >= sel->cols) {
        return;
    }
    sel->count = 0;
    sel->plates[sel->idx_plate]->sel = 0;
    if (row < sel->idx_page) {
        sel->idx_page = row;
        sel->mark_count = 0;
    }
    sel->idx_plate = idx;
    sel->plates[sel->idx_plate]->sel = 1;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_CsrMoveRing_Right(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_plate / sel->cols + 1;
    s32 idx;
    s32 col;
    s32 start;

    if (row >= sel->total_rows || kzTD_Get_RowDisp(sel, row) <= 0) {
        return;
    }
    start = row * sel->cols;
    idx = sel->idx_plate + sel->cols + 1;
    if (idx > sel->num) {
        idx = sel->num;
    }
    do {
        idx--;
        col = idx - start;
    } while (col >= 0 && !sel->plates[idx]->disp);
    if (col < 0) {
        idx = sel->idx_plate + sel->cols - 1;
        do {
            idx++;
            col = idx - start;
        } while (idx < sel->num && col < sel->cols && !sel->plates[idx]->disp);
    }
    if (idx >= sel->num || col >= sel->cols) {
        return;
    }
    sel->count = 0;
    sel->plates[sel->idx_plate]->sel = 0;
    if (row >= sel->idx_page + sel->rows) {
        sel->idx_page = row - sel->rows + 1;
        sel->mark_count = 0;
    }
    sel->idx_plate = idx;
    sel->plates[sel->idx_plate]->sel = 1;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_CsrMove_Left(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_page - 1;
    s32 idx;
    s32 col;
    s32 start;

    if (row < 0 || kzTD_Get_RowDisp(sel, row) <= 0) {
        return;
    }
    row = sel->idx_plate / sel->cols;
    if (row == sel->idx_page + sel->rows - 1) {
        row--;
        if (kzTD_Get_RowDisp(sel, row) <= 0) {
            return;
        }
        start = row * sel->cols;
        idx = sel->idx_plate - sel->cols + 1;
        if (idx < 1) {
            idx = 1;
        }
        do {
            idx--;
            col = idx - start;
        } while (col >= 0 && !sel->plates[idx]->disp);
        if (col < 0) {
            idx = sel->idx_plate - sel->cols - 1;
            do {
                idx++;
                col = idx - start;
            } while (idx < sel->num && col < sel->cols && !sel->plates[idx]->disp);
        }
        if (idx >= sel->num || col >= sel->cols) {
            return;
        }
        sel->count = 0;
        if (sel->plates[sel->idx_plate]->sel) {
            sel->plates[sel->idx_plate]->sel = 0;
            sel->plates[idx]->sel = 1;
        }
        sel->idx_plate = idx;
    }
    sel->idx_page--;
    sel->mark_count = 0;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_CsrMove_Right(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row = sel->idx_page + sel->rows;
    s32 idx;
    s32 col;
    s32 start;

    if (row >= sel->total_rows || kzTD_Get_RowDisp(sel, row) <= 0) {
        return;
    }
    row = sel->idx_plate / sel->cols;
    if (row == sel->idx_page) {
        row++;
        if (kzTD_Get_RowDisp(sel, row) <= 0) {
            return;
        }
        start = row * sel->cols;
        idx = sel->idx_plate + sel->cols + 1;
        if (idx > sel->num) {
            idx = sel->num;
        }
        do {
            idx--;
            col = idx - start;
        } while (col >= 0 && !sel->plates[idx]->disp);
        if (col < 0) {
            idx = sel->idx_plate + sel->cols - 1;
            do {
                idx++;
                col = idx - start;
            } while (idx < sel->num && col < sel->cols && !sel->plates[idx]->disp);
        }
        if (idx >= sel->num || col >= sel->cols) {
            return;
        }
        sel->count = 0;
        if (sel->plates[sel->idx_plate]->sel) {
            sel->plates[sel->idx_plate]->sel = 0;
            sel->plates[idx]->sel = 1;
        }
        sel->idx_plate = idx;
    }
    sel->idx_page++;
    sel->mark_count = 0;
    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
}

void kzTD_Init_Selector(s32 sel_no, s32 idx_page, s32 idx_plate) {
    SELECTOR *sel = Selectors[sel_no];
    s32 i;

    if (idx_page < 0 || idx_plate < 0) {
        sel->idx_page = sel->last_page;
        sel->idx_plate = sel->last_plate;
    } else {
        sel->idx_page = sel->last_page = idx_page;
        sel->idx_plate = sel->last_plate = idx_plate;
    }
    sel->slide = 1;
    sel->pop = 0;
    sel->count = 0;
    sel->mark_count = 0;
    for (i = 0; i < sel->num; i++) {
        PLATE *plate = sel->plates[i];
        plate->disp = 1;
        plate->sel = 0;
        plate->move = 1;
        plate->status = 0;
    }
}

s32 kzTD_Draw_Selector(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row;
    s32 col;
    s32 idx;
    PLATE *plate;

    kzTD_Set_GsEnv_Std();
    if (kzTD_Check_Plate_Status(sel, 2, 3)) {
        sel->slide = 0;
        sel->pop = 0;
        return 2;
    }
    for (row = 0; row < sel->total_rows; row++) {
        if (row < sel->idx_page) {
            continue;
        }
        if (row >= sel->idx_page + sel->rows) {
            break;
        }
        for (col = 0; col < sel->cols; col++) {
            idx = row * sel->cols + col;
            if (idx >= sel->num) {
                break;
            }
            if (idx == sel->idx_plate) {
                continue;
            }
            plate = sel->plates[idx];
            if (plate->disp) {
                plate->draw(sel, idx);
            }
        }
    }
    plate = sel->plates[sel->idx_plate];
    plate->draw(sel, sel->idx_plate);
    if (kzTD_Check_Plate_Status(sel, 0, 5)) {
        sel->draw_mark(sel);
    }
    if (sel->pop > 0) {
        sel->pop++;
        if (kzTD_Check_Plate_Status(sel, 0, 5)) {
            sel->slide = 0;
            sel->pop = 0;
        }
        return 0;
    } else if (sel->pop < 0) {
        sel->pop--;
        if (kzTD_Check_Plate_Status(sel, 0, 7)) {
            sel->slide = -1;
            sel->pop = 0;
        }
        return 1;
    } else if (sel->slide > 0) {
        sel->slide++;
        if (kzTD_Check_Plate_Status(sel, 2, 1)) {
            sel->slide = 0;
            sel->pop = 1;
            sel->plates[sel->idx_plate]->sel = 1;
        }
        return 0;
    } else if (sel->slide < 0) {
        sel->slide--;
        return 1;
    }
    return 3;
}

void kzTD_Close_Selector(s32 sel_no, s32 mode) {
    SELECTOR *sel = Selectors[sel_no];

    if (mode == 0) {
        sel->plates[sel->idx_plate]->sel = 0;
        hSeKeyOn(0xC80C85CA00400, NULL, 0);
    } else {
        sel->last_page = sel->idx_page;
        sel->last_plate = sel->idx_plate;
        hSeKeyOn(0x4B04B05CA00401, NULL, 0);
    }
    sel->slide = 0;
    sel->pop = -1;
    sel->count = 0;
}

void kzTD_Erase_Selector(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 i;

    sel->slide = 0;
    sel->pop = 0;
    for (i = 0; i < sel->num; i++) {
        sel->plates[i]->status = 3;
    }
}

void kzTD_Init_SelViewer(s32 sel_no, s32 idx_page, s32 idx_plate) {
    SELECTOR *sel = Selectors[sel_no];
    s32 i;

    kzTD_Init_Selector(sel_no, idx_page, idx_plate);
    sel->slide = 0;
    for (i = 0; i < sel->num; i++) {
        PLATE *plate = sel->plates[i];
        plate->move = 0;
        plate->status = 1;
    }
}

void kzTD_Draw_SelViewer(s32 sel_no) {
    SELECTOR *sel = Selectors[sel_no];
    s32 row;
    s32 col;
    s32 idx;
    PLATE *plate;

    kzTD_Set_GsEnv_Std();
    for (row = 0; row < sel->total_rows; row++) {
        if (row < sel->idx_page) {
            continue;
        }
        if (row >= sel->idx_page + sel->rows) {
            break;
        }
        for (col = 0; col < sel->cols; col++) {
            idx = row * sel->cols + col;
            if (idx >= sel->num) {
                break;
            }
            plate = sel->plates[idx];
            if (plate->disp) {
                plate->draw(sel, idx);
            }
        }
    }
    sel->draw_mark(sel);
    if (pPAD_TRG_LEFT(kpd0)) {
        kzTD_CsrMove_Left(sel_no);
    }
    if (pPAD_TRG_RIGHT(kpd0)) {
        kzTD_CsrMove_Right(sel_no);
    }
}

void kzTD_Draw_Ground(u32 sz, s32 grnd_no) {
    GROUND *grnd = Grounds[grnd_no];
    GIM_FORM *form;
    s32 width;
    s32 height;
    s32 right;
    s32 bottom;
    DVECTOR pos;
    DVECTOR wh;

    if (grnd->size.vx < 2 || grnd->size.vy < 2) {
        return;
    }
    kzTD_Set_GsEnv_Std();
    if (sz < 0xFFFF) {
        kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 2);
    }
    width = (grnd->size.vx - 2) * 16;
    height = (grnd->size.vy - 2) * 16;

    wh.vx = 16;
    wh.vy = 16;
    pos.vx = grnd->pos.vx;
    pos.vy = grnd->pos.vy;
    form = grnd->forms[5];
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    right = width + 16;
    pos.vx = grnd->pos.vx + right;
    form = grnd->forms[6];
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    pos.vx = grnd->pos.vx;
    bottom = height + 16;
    pos.vy = grnd->pos.vy + bottom;
    form = grnd->forms[7];
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    pos.vx = grnd->pos.vx + right;
    form = grnd->forms[8];
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);

    if (width > 0) {
        wh.vx = width;
        wh.vy = 16;
        pos.vx = grnd->pos.vx + 16;
        pos.vy = grnd->pos.vy;
        form = grnd->forms[1];
        kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
        pos.vy = grnd->pos.vy + bottom;
        form = grnd->forms[4];
        kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    }
    if (height > 0) {
        s32 offset;

        wh.vx = 16;
        wh.vy = height;
        pos.vx = grnd->pos.vx;
        pos.vy = grnd->pos.vy + 16;
        form = grnd->forms[2];
        kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
        offset = width + 16;
        pos.vx = grnd->pos.vx + offset;
        form = grnd->forms[3];
        kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    }
    if (width > 0 && height > 0) {
        wh.vx = width;
        wh.vy = height;
        pos.vx = grnd->pos.vx + 16;
        pos.vy = grnd->pos.vy + 16;
        form = grnd->forms[0];
        kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(&pos, sz, &wh, &form->uv, &GCOL_STD);
    }
    kz_Set_Clamp(2, 1, 1, 0, 0, 0, 0);
}

void func_001881C8() {
    static s32 count = 0;
    s32 y;
    DVECTOR pos;

    count++;
    if (count >= 64) {
        count = 0;
    }
    y = count / 4;
    if (y >= 8) {
        y = 16 - y;
    }
    pos.vx = D_3FB6A8.vx;
    pos.vy = D_3FB6A8.vy + y * 2;
    kzGIM_Draw(&pos, 0xFFFF, &GCOL_STD, 109);
}

void kzTD_Init_Window(s32 win_no, s32 idx_page, s32 idx_plate) {
    WINDOW *win = Windows[win_no];
    GROUND *grnd = Grounds[win->grnd_no];
    s32 sel_no = win->sel_no;
    SELECTOR *sel;
    PLATE *plate;
    s32 i;

    win->status = 16;
    if (sel_no >= 0) {
        sel = Selectors[sel_no];
        sel->pos.vx = grnd->pos.vx + win->sel_pos.vx;
        sel->pos.vy = grnd->pos.vy + win->sel_pos.vy;
        kzTD_Init_Selector(sel_no, idx_page, idx_plate);
        sel->slide = 0;
        for (i = 0; i < sel->num; i++) {
            plate = sel->plates[i];
            plate->status = 1;
        }
        plate = sel->plates[sel->idx_plate];
        plate->sel = 1;
        plate->status = 5;
    }
}

s32 kzTD_Draw_Window(s32 win_no) {
    WINDOW *win = Windows[win_no];
    s32 grnd_no = win->grnd_no;
    s32 str_no = win->str_no;
    s32 sel_no = win->sel_no;
    GROUND *grnd;
    SELECTOR *sel;
    DVECTOR pos;

    if (win->status != 16) {
        return win->status;
    }
    if (grnd_no < 0) {
        return win->status;
    }
    grnd = Grounds[grnd_no];
    kzTD_Draw_Ground(0xFFFF, grnd_no);
    if (str_no >= 0) {
        pos.vx = grnd->pos.vx + win->str_pos.vx;
        pos.vy = grnd->pos.vy + win->str_pos.vy;
        kzSTR_Draw(&pos, 0xFFFF, &win->col, str_no);
    }
    if (sel_no >= 0) {
        if (kzTD_Draw_Selector(sel_no) == 3) {
            if (pPAD_TRG_UP(kpd0)) {
                kzTD_CsrMove_Up(sel_no);
            }
            if (pPAD_TRG_DOWN(kpd0)) {
                kzTD_CsrMove_Down(sel_no);
            }
            if (pPAD_TRG_LEFT(kpd0)) {
                kzTD_CsrMoveRing_Left(sel_no);
            }
            if (pPAD_TRG_RIGHT(kpd0)) {
                kzTD_CsrMoveRing_Right(sel_no);
            }
            if (pPAD_TRG_CROSS(kpd0)) {
                kzTD_Close_Selector(sel_no, 1);
            }
        } else {
            sel = Selectors[sel_no];
            if (sel->slide < 0) {
                kzTD_Erase_Selector(sel_no);
                win->status = sel->idx_plate;
            }
        }
    }
    if (win->wait) {
        func_001881C8();
        if (pPAD_TRG_CROSS(kpd0)) {
            win->status = 0;
        }
    }
    return win->status;
}

void kzTD_Draw_Cloud(s32 flag) {
    cloud_flag = flag;
}

void kzTD_Draw_Cloud_Core(void) {
    sceVu0IVECTOR crd[4];
    DVECTOR uv0, uv1, uv2, uv3;
    DVECTOR pos;
    GIM_FORM *forms[2];
    s32 y;

    forms[0] = kzGIM_Get_Form(127);
    forms[1] = kzGIM_Get_Form(128);
    kzTD_Set_GsEnv_Std();
    kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 2);
    kz_Set_Tex1(2, 0, 0, 1, 1, 0, 0, 0);
    y = kz_colsys_mode == 1 ? 32 : 0;
    pos.vx = 0;
    pos.vy = -y;
    kz_Set_TileG4(&pos, 1, &FULLSCR, &D_3FB780, &D_3FB780, &D_3FB788, &D_3FB788);

    uv0.vx = D_3FB770.vx;
    uv0.vy = D_3FB770.vy;
    uv1.vx = D_3FB770.vx + D_3FB778.vx;
    uv1.vy = D_3FB770.vy;
    uv2.vx = D_3FB770.vx;
    uv2.vy = D_3FB770.vy + D_3FB778.vy;
    uv3.vx = D_3FB770.vx + D_3FB778.vx;
    uv3.vy = D_3FB770.vy + D_3FB778.vy;
    crd[0][2] = crd[1][2] = crd[2][2] = crd[3][2] = 1;
    if (!GameGbl.pause_flag) {
        D_3FB76C += 10;
    }
    if (D_3FB76C >= 0x37F0) {
        D_3FB76C -= 0x37F0;
    }
    pos.vy = 0;
    do {
        pos.vx = -D_3FB76C;
        do {
            crd[0][0] = crd[2][0] = pos.vx;
            crd[1][0] = crd[3][0] = pos.vx + 0x37F0;
            crd[0][1] = crd[1][1] = pos.vy - (y << 3);
            crd[2][1] = crd[3][1] = pos.vy + 0xDF8 - (y << 3);
            kz_Set_Tex0_Imd(forms[0]->tex0);
            kz_Set_PolyFT4UV_NC(&crd[0], &crd[1], &crd[2], &crd[3], &uv0, &uv1, &uv2, &uv3, &GCOL_STD);
            kz_Set_Tex0_Imd(forms[1]->tex0);
            kz_Set_PolyFT4UV_NC(&crd[0], &crd[1], &crd[2], &crd[3], &uv0, &uv1, &uv2, &uv3, &GCOL_STD);
            pos.vx += 0x37F0;
        } while (pos.vx < 0x27F0);
        pos.vy += 0xDF8;
    } while (pos.vy < 0xDF8);
}

void kzTD_Draw_BackDecoration(void) {
    kzTD_Set_GsEnv_Std();
    kz_Set_Test(2, 1, 1, 0, 0, 0, 0, 1, 2);
    kz_Set_TileF4(&D_3FB6F8, 1, &D_3FB700, &D_3FB718);
    kz_Set_TileF4(&D_3FB708, 1, &D_3FB710, &D_3FB718);
    if (kz_colsys_mode == 1) {
        kzTD_Draw_Ground(1, 14);
    } else {
        kzTD_Draw_Ground(1, 13);
    }
}

void kzTD_Draw_MiniLogo(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 width) {
    DVECTOR pos;
    DVECTOR wh;
    GIM_FORM *form;

    kzTD_Set_GsEnv_Std();
    kzGIM_Draw(sxy, sz, col, 132);
    pos.vx = sxy->vx;
    pos.vy = sxy->vy + 16;
    kzGIM_Draw(&pos, sz, col, 133);
    pos.vx = sxy->vx - 16;
    pos.vx -= width;
    pos.vy = sxy->vy;
    kzGIM_Draw(&pos, sz, col, 134);
    pos.vx = sxy->vx + 48;
    pos.vx += width;
    pos.vy = sxy->vy;
    kzGIM_Draw(&pos, sz, col, 135);

    form = GimForms[136];
    kz_Set_Clamp(2, 3, 3, 15, form->uv.vx, 15, form->uv.vy);
    kz_Set_Tex0_Imd(form->tex0);
    pos.vx = sxy->vx - width;
    pos.vy = sxy->vy;
    wh.vx = width;
    wh.vy = 16;
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, col);
    pos.vx = sxy->vx + 48;
    pos.vy = sxy->vy;
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, col);
    kz_Set_Clamp(2, 1, 1, 0, 0, 0, 0);
}

void kzTD_Draw_UnderLine(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no) {
    DVECTOR pos;
    DVECTOR wh;
    GIM_FORM *form;

    kzTD_Set_GsEnv_Std();
    form = GimForms[130];
    kz_Set_Clamp(2, 3, 3, 19, form->uv.vx, 3, form->uv.vy);
    kz_Set_Tex0_Imd(form->tex0);
    pos.vx = sxy->vx;
    pos.vy = sxy->vy + kzSTR_Get_Height(str_no);
    wh.vx = kzSTR_Get_Width(str_no);
    wh.vy = 4;
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, col);
    kz_Set_Clamp(2, 1, 1, 0, 0, 0, 0);
}

void kzTD_Draw_UnderLine_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str) {
    DVECTOR pos;
    DVECTOR wh;
    GIM_FORM *form;

    kzTD_Set_GsEnv_Std();
    form = GimForms[130];
    kz_Set_Clamp(2, 3, 3, 19, form->uv.vx, 3, form->uv.vy);
    kz_Set_Tex0_Imd(form->tex0);
    pos.vx = sxy->vx;
    pos.vy = sxy->vy + func_0017C510(str);
    wh.vx = func_0017C4F0(str);
    wh.vy = 4;
    kz_Set_SprtUV(&pos, sz, &wh, &form->uv, col);
    kz_Set_Clamp(2, 1, 1, 0, 0, 0, 0);
}

void kzTD_Draw_PressStart(s32 flag) {
    KZCOLOR col = D_3FB790[0];
    f32 angle;
    s32 alpha;

    if (++D_3FB794 > 120) {
        D_3FB794 = 0;
    }
    if (D_3FB794 > 100) {
        angle = M_PIf;
    } else {
        angle = D_3FB794 * M_PIf / 100.0f;
    }
    alpha = _sin(angle) * 128.0f;
    if (alpha < 0) {
        alpha = 0;
    }
    if (alpha > 128) {
        alpha = 128;
    }
    col.a = alpha;
    kzTD_Set_GsEnv_Std();
    kzSTR_Draw(flag ? &D_3FB720 : &D_3FB728, 0xFFFF, &col, 33);
}

void func_00188CB0(void) {
    s32 idx;
    s32 time;

    if (gamdat.point == POINT_STG_EX1) {
        idx = 0;
    } else if (gamdat.point == POINT_STG_EX2) {
        idx = 1;
    } else {
        return;
    }
    time = gamdat.ex_time[idx];
    if (!time) {
        return;
    }
    kzTD_Draw_Ground(0xFFFF, 10);
    kzTD_Set_GsEnv_Std();
    kzSTR_Draw(&D_3FB740, 0xFFFF, &FCOL_STD, 274);
    func_0017C530(&D_3FB748, 0xFFFF, &FCOL_STD, 0, time);
}

void kzTD_Set_StatusPlateDisp(void) {
    kzTD_Set_PlateDisp(18, 0, 1);
    kzTD_Set_PlateDisp(18, 1, gamdat.clear & (1UL << 2) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 2, gamdat.clear & (1UL << 6) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 3, gamdat.clear & (1UL << 7) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 4, gamdat.clear & (1UL << 11) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 5, gamdat.clear & (1UL << 12) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 6, gamdat.clear & (1UL << 14) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 7, gamdat.clear & (1UL << 16) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 8, gamdat.clear & (1UL << 29) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 9, gamdat.clear & (1UL << 30) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 10, gamdat.clear & (1UL << 17) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 11, gamdat.clear & (1UL << 18) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 12, gamdat.clear & (1UL << 21) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 13, gamdat.clear & (1UL << 22) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 14, gamdat.clear & (1UL << 23) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 15, gamdat.clear & (1UL << 25) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 16, gamdat.clear & (1UL << 26) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 17, gamdat.clear & (1UL << 27) ? 1 : 0);
    kzTD_Set_PlateDisp(18, 18, gamdat.clear & (1UL << 8) ? 1 : 0);
}

void kzTD_Set_MomTopPlateDisp(void) {
    kzTD_Set_PlateDisp(26, 0, 1);
    kzTD_Set_PlateDisp(26, 1, 1);
    kzTD_Set_PlateDisp(26, 2, gamdat.clear & (1UL << 34) ? 1 : 0);
}

void func_00188FE0(void) {
    kzTD_Set_PlateDisp(27, 0, 1);
    kzTD_Set_PlateDisp(27, 1, 1);
    kzTD_Set_PlateDisp(27, 2, gamdat.clear & (1UL << 13) ? 1 : 0);
    kzTD_Set_PlateDisp(27, 3, gamdat.clear & (1UL << 19) ? 1 : 0);
    kzTD_Set_PlateDisp(27, 4, gamdat.clear & (1UL << 24) ? 1 : 0);
    kzTD_Set_PlateDisp(27, 5, gamdat.clear & (1UL << 28) ? 1 : 0);
}
