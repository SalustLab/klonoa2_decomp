#include "kazuya/bios.h"

typedef struct {
    u64 tex0;
    DVECTOR uv;
    DVECTOR wh;
} GIM_FORM;

extern GIM_FORM **FontTables[];
extern s16 *E_Strings[];
extern s16 *F_Strings[];
extern s16 *S_Strings[];
extern s16 *D_35CD80[];
extern s16 *G_Strings[];
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern void kzGIM_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern s32 nkGetTimerNum(s32 time, s32 type);

static s16 kzNUM_Draw_str[256];
static s16 kzNUM_Draw_Eff_str[256];

s16 *kzSTR_Get_StringPtr(s32 str_no) {
    switch (SysGbl.Language) {
        case 1:
            return E_Strings[str_no];
        case 2:
            return F_Strings[str_no];
        case 4:
            return D_35CD80[str_no];
        case 5:
            return G_Strings[str_no];
        case 3:
        default:
            return S_Strings[str_no];
    }
}

static void kzSTR_Draw_Core(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str, void (*ds_func)(DVECTOR *, u32, DVECTOR *, DVECTOR *, KZCOLOR *)) {
    DVECTOR pos;
    GIM_FORM **table;
    GIM_FORM *form;
    s16 code;
    s16 font;

    pos.vx = sxy->vx;
    pos.vy = sxy->vy;
    font = *str++;
    table = FontTables[font];
    code = *str;
    while (code) {
        if (code <= -1000) {
            pos.vx = sxy->vx;
            pos.vy += -1000 - code;
        } else if (code <= 0) {
            pos.vx -= code;
        } else {
            form = table[code - 1];
            kz_Set_Tex0_Imd(form->tex0);
            ds_func(&pos, sz, &form->wh, &form->uv, col);
            pos.vx += form->wh.vx;
        }
        code = *++str;
    }
}

void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no) {
    kzSTR_Draw_Core(sxy, sz, col, kzSTR_Get_StringPtr(str_no), kz_Set_SprtUV);
}

void kzSTR_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no) {
    kzSTR_Draw_Core(sxy, sz, col, kzSTR_Get_StringPtr(str_no), kz_Set_SprtUV_Eff);
}

void kzNUM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 figure, u32 num) {
    s32 i;

    kzNUM_Draw_str[0] = font;
    for (i = 0; i < figure; i++) {
        kzNUM_Draw_str[figure - i] = num % 10 + 1;
        num /= 10;
    }
    kzNUM_Draw_str[figure + 1] = 0;
    kzSTR_Draw_Core(sxy, sz, col, kzNUM_Draw_str, kz_Set_SprtUV);
}

void kzNUM_Draw_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 figure, u32 num) {
    s32 i;

    kzNUM_Draw_Eff_str[0] = font;
    for (i = 0; i < figure; i++) {
        kzNUM_Draw_Eff_str[figure - i] = num % 10 + 1;
        num /= 10;
    }
    kzNUM_Draw_Eff_str[figure + 1] = 0;
    kzSTR_Draw_Core(sxy, sz, col, kzNUM_Draw_Eff_str, kz_Set_SprtUV_Eff);
}

void kzCHR_Draw_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font_no, s16 code) {
    GIM_FORM **table;
    GIM_FORM *form;

    if (code > 0) {
        table = FontTables[font_no];
        form = table[code - 1];
        kz_Set_Tex0_Imd(form->tex0);
        kz_Set_SprtUV(sxy, sz, &form->wh, &form->uv, col);
    }
}

s16 kzCHR_Get_Indirect(s32 str_no, s16 idx) {
    return kzSTR_Get_StringPtr(str_no)[idx + 1];
}

void kzSTR_Draw_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str) {
    kzSTR_Draw_Core(sxy, sz, col, str, kz_Set_SprtUV);
}

void kzSTR_Draw_Direct_Eff(DVECTOR *sxy, u32 sz, KZCOLOR *col, s16 *str) {
    kzSTR_Draw_Core(sxy, sz, col, str, kz_Set_SprtUV_Eff);
}

static s32 kzSTR_Get_Width_Core(s16 *str) {
    s32 width = 0;
    s32 max = 0;
    GIM_FORM **table;
    s16 code;
    s16 font;

    font = *str++;
    table = FontTables[font];
    code = *str;
    while (code) {
        if (code <= -1000) {
            if (max < width) {
                max = width;
            }
            width = 0;
        } else if (code <= 0) {
            width -= code;
        } else {
            width += table[code - 1]->wh.vx;
        }
        code = *++str;
    }
    return max < width ? width : max;
}

static s32 func_0017C418(s16 *str) {
    s32 height = 0;
    s32 y = 0;
    s32 first = 1;
    GIM_FORM **table;
    s16 code;
    s16 font;

    font = *str++;
    table = FontTables[font];
    code = *str;
    while (code) {
        if (code <= -1000) {
            first = 1;
            y += -1000 - code;
        } else if (code > 0 && first) {
            first = 0;
            height = y + table[code - 1]->wh.vy;
        }
        code = *++str;
    }
    return height;
}

s32 kzSTR_Get_Width(s32 str_no) {
    return kzSTR_Get_Width_Core(kzSTR_Get_StringPtr(str_no));
}

s32 kzSTR_Get_Height(s32 str_no) {
    return func_0017C418(kzSTR_Get_StringPtr(str_no));
}

s32 func_0017C4F0(s16 *str) {
    return kzSTR_Get_Width_Core(str);
}

s32 func_0017C510(s16 *str) {
    return func_0017C418(str);
}

void func_0017C530(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 time) {
    DVECTOR pos;
    s32 min, sec, centisec;

    min = nkGetTimerNum(time, 1) * 10 + nkGetTimerNum(time, 2);
    sec = nkGetTimerNum(time, 3) * 10 + nkGetTimerNum(time, 4);
    centisec = nkGetTimerNum(time, 5) * 10 + nkGetTimerNum(time, 6);

    pos.vx = sxy->vx;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, min);
    pos.vx = sxy->vx + 25;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, sec);
    pos.vx = sxy->vx + 50;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, centisec);
    pos.vx = sxy->vx + 20;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw(&pos, 0xFFFF, col, 121);
    pos.vx = sxy->vx + 45;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw(&pos, 0xFFFF, col, 120);
}

void func_0017C6F8(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font, s32 time) {
    DVECTOR pos;
    s32 min, sec, centisec;

    min = nkGetTimerNum(time, 1) * 10 + nkGetTimerNum(time, 2);
    sec = nkGetTimerNum(time, 3) * 10 + nkGetTimerNum(time, 4);
    centisec = nkGetTimerNum(time, 5) * 10 + nkGetTimerNum(time, 6);

    pos.vx = sxy->vx;
    pos.vy = sxy->vy;
    kzNUM_Draw_Eff(&pos, sz, col, font, 2, min);
    pos.vx = sxy->vx + 25;
    pos.vy = sxy->vy;
    kzNUM_Draw_Eff(&pos, sz, col, font, 2, sec);
    pos.vx = sxy->vx + 50;
    pos.vy = sxy->vy;
    kzNUM_Draw_Eff(&pos, sz, col, font, 2, centisec);
    pos.vx = sxy->vx + 20;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw_Eff(&pos, 0xFFFF, col, 121);
    pos.vx = sxy->vx + 45;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw_Eff(&pos, 0xFFFF, col, 120);
}

void func_0017C8C0(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font) {
    DVECTOR pos;
    u32 total = 0;
    s32 i;
    s32 min, sec, centisec;

    for (i = 0; i < 6; i++) {
        s32 m10 = nkGetTimerNum(gamdat.genju_time[i], 1);
        s32 m1 = nkGetTimerNum(gamdat.genju_time[i], 2);
        s32 s10 = nkGetTimerNum(gamdat.genju_time[i], 3);
        s32 s1 = nkGetTimerNum(gamdat.genju_time[i], 4);
        s32 c10 = nkGetTimerNum(gamdat.genju_time[i], 5);
        s32 c1 = nkGetTimerNum(gamdat.genju_time[i], 6);
        total += m10 * 60000 + m1 * 6000 + s10 * 1000 + s1 * 100 + c10 * 10 + c1;
    }
    if (total >= 359999) {
        min = 59;
        sec = 59;
        centisec = 99;
    } else {
        min = total / 6000 % 60;
        sec = total / 100 % 60;
        centisec = total % 100;
    }

    pos.vx = sxy->vx;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, min);
    pos.vx = sxy->vx + 25;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, sec);
    pos.vx = sxy->vx + 50;
    pos.vy = sxy->vy;
    kzNUM_Draw(&pos, sz, col, font, 2, centisec);
    pos.vx = sxy->vx + 20;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw(&pos, 0xFFFF, col, 121);
    pos.vx = sxy->vx + 45;
    pos.vy = sxy->vy - 5;
    kzGIM_Draw(&pos, 0xFFFF, col, 120);
}
