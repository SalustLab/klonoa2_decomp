#include "kazuya/td_job.h"
#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "hoshino/h_gamesnd.h"
#include "hoshino/h_str.h"
#include "nakano/k_math.h"

typedef struct {
    s8 exist;
    s8 last;
    union {
        struct {
            s16 name[10];
            s8 pad;
            s8 sound;
        } fields;
        s16 name_and_options[11];
    } user;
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
    u64 tex0;
    DVECTOR uv;
    DVECTOR wh;
} GIM_FORM;

extern s32 userdata_no;
extern SAVEDATA *savedata;
extern GIM_FORM *GimForms[];
extern GIM_FORM **FontTables[];
extern s32 crsU_H;
extern s16 name_array[10];
extern s16 *kzSTR_Get_StringPtr(s32 str_no);
extern KZCOLOR FCOL_STD;
extern COMMONDATA cmndat;
extern KZCOLOR GCOL_STD;
extern KZCOLOR GCOL_PSH;
extern s32 kzTD_Check_Unload(s32 job);
extern void kzTD_Init_UserData(USERDATA *usd);
extern void kzTD_Load_UserData(void);
extern void kzTD_Step_Job(s32 add);
extern void kzTD_Back_Job(s32 sub);
extern void kzTD_Draw_Cloud(s32 mode);
extern void kzTD_Set_GsEnv_Std(void);
extern void kzTD_Draw_Ground(u32 sz, s32 grnd_no);
extern void kzTD_Draw_MiniLogo(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 count);
extern void kzTD_Init_Window(s32 win_no, s32 idx_page, s32 idx_plate);
extern s32 kzTD_Draw_Window(s32 win_no);
extern s32 kzTD_Set_Fade(s32 mode);
extern void kzSTR_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 str_no);
extern void kzGIM_Draw(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no);
extern void kzCHR_Draw_Direct(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font_no, s16 code);
extern s16 kzCHR_Get_Indirect(s32 str_no, s16 idx);

DVECTOR GIMBASE_NAM_MARK0 = { 504, 251 };
DVECTOR GIMBASE_NAM_MARK1 = { 504, 307 };
DVECTOR GIMBASE_NAM_MINILOGO = { 488, 376 };
DVECTOR GIMBASE_NAM_ENTRY = { 246, 130 };
DVECTOR GIMBASE_NAM_PANEL = { 36, 28 };
DVECTOR GIMBASE_NAM_CRSS = { 65, 133 };
DVECTOR GIMBASE_NAM_CRSL = { 464, 133 };
DVECTOR GIMBASE_NAM_CRSU = { 64, 56 };
DVECTOR CHRBASE_NAM_UPPER = { 44, 36 };
DVECTOR CHRBASE_NAM_LOWER = { 81, 149 };
DVECTOR STRBASE_NAM_FUNC = { 472, 139 };
s32 chrrot_count = 0;
s32 chrmag_count = 0;
s32 usepage = 0;
s32 nextpage = 0;
s32 stpjob_count = 0;

static s32 kzTD_Delete_Chr(void) {
    if (crsU_H > 0) {
        crsU_H--;
        name_array[crsU_H] = 0;
        hSeKeyOn(0xC80C81CA0E703, NULL, 0);
        return 1;
    }
    return 0;
}

static s32 kzTD_Move_Counter(void) {
    s32 ret = 0;

    if (chrrot_count > 0) {
        if (++chrrot_count > 10) {
            chrrot_count = -10;
            usepage = nextpage;
        }
        ret = 1;
    } else if (chrrot_count < 0) {
        if (++chrrot_count >= 0) {
            chrrot_count = 0;
        }
        ret = 1;
    }
    if (chrmag_count > 0) {
        if (++chrmag_count > 5) {
            chrmag_count = -5;
        }
        ret = 1;
    } else if (chrmag_count < 0) {
        if (++chrmag_count >= 0) {
            chrmag_count = 0;
        }
        ret = 1;
    }
    return ret;
}

static s32 kzTD_Get_crsS_V(s32 crsL_V) {
    switch (crsL_V) {
        case 0: return 0;
        case 1: return 2;
        case 2: return 5;
        default: return 7;
    }
}

static s32 kzTD_Get_crsL_V(s32 crsS_V) {
    switch (crsS_V) {
        case 0:
        case 1:
            return 0;
        case 2:
        case 3:
        case 4:
            return 1;
        case 5:
        case 6:
            return 2;
        case 7:
        case 8:
        case 9:
        default:
            return 3;
    }
}

static s32 kzTD_Check_Overlap(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        COMMONDATA *cmd;
        s32 j;
        s32 same;

        if (i == userdata_no) {
            continue;
        }
        cmd = &savedata->buf[i].common;
        if (!cmd->exist) {
            continue;
        }
        j = -1;
        same = 1;
        do {
            j++;
            if (cmd->user.fields.name[j + 1] != name_array[j]) {
                same = 0;
            }
        } while (cmd->user.fields.name[j + 1]);
        if (same) {
            return 1;
        }
    }
    return 0;
}

static s32 kzTD_Check_AllSpace(void) {
    s32 i = -1;
    s32 allspace = 1;
    do {
        i++;
        if (name_array[i] > 0) {
            allspace = 0;
        }
    } while (name_array[i + 1]);
    return allspace;
}

static void kzTD_Draw_NameChrs(s32 str_no) {
    sceVu0IVECTOR crd0, crd1, crd2, crd3, crd4, crd5, crd6, crd7;
    sceVu0IVECTOR *src_array[4] = { &crd0, &crd1, &crd2, &crd3 };
    sceVu0IVECTOR *dst_array[4] = { &crd4, &crd5, &crd6, &crd7 };
    sceVu0IVECTOR *crdS;
    sceVu0IVECTOR *crdD;
    DVECTOR uv0, uv1, uv2, uv3;
    sceVu0FVECTOR fcrd;
    sceVu0FMATRIX mat;
    GIM_FORM **font_table = FontTables[4];
    GIM_FORM *form;
    s16 *chr_table = kzSTR_Get_StringPtr(str_no);
    f32 rot;
    s32 i, j, k;
    s32 add_X, add_Y, idx;

    if (!chrrot_count) {
        rot = 0.0f;
    } else {
        rot = chrrot_count * M_PI_2f / 10.0f;
    }
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, rot);
    crd0[0] = crd2[0] = -10;
    crd1[0] = crd3[0] = 9;
    crd0[1] = crd1[1] = -10;
    crd2[1] = crd3[1] = 9;
    crd0[3] = crd1[3] = crd2[3] = crd3[3] = 0;
    crd0[2] = crd1[2] = crd2[2] = crd3[2] = 0;
    for (i = 0; i < 4; i++) {
        crdS = src_array[i];
        sceVu0ITOF0Vector(fcrd, *crdS);
        sceVu0ApplyMatrix(fcrd, mat, fcrd);
        sceVu0FTOI4Vector(*crdS, fcrd);
        (*crdS)[1] >>= 1;
        (*crdS)[2] = 0xFFFF;
        (*crdS)[3] = 0;
    }

    for (i = 0; i < 10; i++) {
        add_Y = (CHRBASE_NAM_LOWER.vy + i * 26) << 3;
        for (j = 0; j < 9; j++) {
            add_X = (CHRBASE_NAM_LOWER.vx + j * 40) << 4;
            for (k = 0; k < 4; k++) {
                crdS = src_array[k];
                crdD = dst_array[k];
                (*crdD)[0] = add_X + (*crdS)[0];
                (*crdD)[1] = add_Y + (*crdS)[1];
                (*crdD)[2] = (*crdS)[2];
                (*crdD)[3] = (*crdS)[3];
            }

            idx = chr_table[i * 9 + j + 1];
            if (idx > 0) {
                form = font_table[idx - 1];
                uv0.vx = form->uv.vx;
                uv0.vy = form->uv.vy;
                uv1.vx = form->uv.vx + form->wh.vx;
                uv1.vy = form->uv.vy;
                uv2.vx = form->uv.vx;
                uv2.vy = form->uv.vy + form->wh.vy;
                uv3.vx = form->uv.vx + form->wh.vx;
                uv3.vy = form->uv.vy + form->wh.vy;
                kz_Set_Tex0_Imd(form->tex0);
                kz_Set_PolyFT4UV(&crd4, &crd5, &crd6, &crd7, &uv0, &uv1, &uv2, &uv3, &FCOL_STD);
            }
        }
    }
}

static void kzTD_Draw_Variable(DVECTOR *sxy, u32 sz, DVECTOR *wh, DVECTOR *uv, KZCOLOR *col) {
    sceVu0IVECTOR crd0, crd1, crd2, crd3;
    sceVu0IVECTOR *crd_array[4] = { &crd0, &crd1, &crd2, &crd3 };
    sceVu0IVECTOR icenter;
    sceVu0IVECTOR *crd;
    sceVu0FVECTOR fcenter, fcrd;
    DVECTOR uv0, uv1, uv2, uv3;
    f32 scale;
    s32 i;

    if (!chrmag_count) {
        kz_Set_SprtUV(sxy, sz, wh, uv, col);
        return;
    }
    if (chrmag_count > 0) {
        scale = chrmag_count * 0.5f / 5.0f + 1.0f;
    } else {
        scale = 1.0f - chrmag_count * 0.5f / 5.0f;
    }
    icenter[0] = sxy->vx + wh->vx / 2;
    icenter[1] = sxy->vy + wh->vy / 2;
    icenter[2] = icenter[3] = 0;
    sceVu0ITOF0Vector(fcenter, icenter);

    crd0[0] = crd2[0] = -(wh->vx / 2);
    crd1[0] = crd3[0] = crd0[0] + (wh->vx - 1);
    crd0[1] = crd1[1] = -(wh->vy / 2);
    crd2[1] = crd3[1] = crd0[1] + (wh->vy - 1);
    for (i = 0; i < 4; i++) {
        crd = crd_array[i];
        sceVu0ITOF0Vector(fcrd, *crd);
        sceVu0ScaleVector(fcrd, fcrd, scale);
        sceVu0AddVector(fcrd, fcrd, fcenter);
        sceVu0FTOI4Vector(*crd, fcrd);
        (*crd)[1] >>= 1;
        (*crd)[2] = sz;
        (*crd)[3] = 0;
    }
    uv0.vx = uv->vx;
    uv0.vy = uv->vy;
    uv1.vx = uv0.vx + wh->vx;
    uv1.vy = uv0.vy;
    uv2.vx = uv0.vx;
    uv2.vy = uv0.vy + wh->vy;
    uv3.vx = uv1.vx;
    uv3.vy = uv2.vy;
    kz_Set_PolyFT4UV(&crd0, &crd1, &crd2, &crd3, &uv0, &uv1, &uv2, &uv3, col);
}

static void kzTD_Draw_VrblGim(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 gim_no) {
    GIM_FORM *form = GimForms[gim_no];

    kz_Set_Tex0_Imd(form->tex0);
    kzTD_Draw_Variable(sxy, sz, &form->wh, &form->uv, col);
}

static void kzTD_Draw_VrblChr(DVECTOR *sxy, u32 sz, KZCOLOR *col, s32 font_no, s16 code) {
    if (code > 0) {
        GIM_FORM **font_table = FontTables[font_no];
        GIM_FORM *form = font_table[code - 1];

        kz_Set_Tex0_Imd(form->tex0);
        kzTD_Draw_Variable(sxy, sz, &form->wh, &form->uv, col);
    }
}

static void kzTD_Draw_CrsU(DVECTOR *sxy, u32 sz, KZCOLOR *col) {
    static s32 count = 0;
    sceVu0IVECTOR crd0, crd1, crd2, crd3, crd4, crd5, crd6, crd7;
    sceVu0IVECTOR *src_array[4] = { &crd0, &crd1, &crd2, &crd3 };
    sceVu0IVECTOR *dst_array[4] = { &crd4, &crd5, &crd6, &crd7 };
    sceVu0IVECTOR *crdS;
    sceVu0IVECTOR *crdD;
    DVECTOR uv0, uv1, uv2, uv3;
    sceVu0FVECTOR fcrd;
    sceVu0FMATRIX mat;
    GIM_FORM *form;
    f32 rot;
    s32 i;

    if (++count >= 30) {
        count = -30;
    }
    if (count == 0) {
        rot = 0.0f;
    } else {
        rot = _sin(count * M_PIf / 30.0f) * (M_PIf / 16.0f);
    }
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, rot);
    crd0[0] = crd2[0] = -24;
    crd1[0] = crd3[0] = 23;
    crd0[1] = crd1[1] = -24;
    crd2[1] = crd3[1] = 23;
    crd0[3] = crd1[3] = crd2[3] = crd3[3] = 0;
    crd0[2] = crd1[2] = crd2[2] = crd3[2] = 0;
    for (i = 0; i < 4; i++) {
        crdS = src_array[i];
        sceVu0ITOF0Vector(fcrd, *crdS);
        sceVu0ApplyMatrix(fcrd, mat, fcrd);
        sceVu0FTOI4Vector(*crdS, fcrd);
        (*crdS)[1] >>= 1;
        (*crdS)[2] = sz;
        (*crdS)[3] = 0;
    }

    for (i = 0; i < 4; i++) {
        crdS = src_array[i];
        crdD = dst_array[i];
        (*crdD)[0] = (sxy->vx << 4) + (*crdS)[0];
        (*crdD)[1] = (sxy->vy << 3) + (*crdS)[1];
        (*crdD)[2] = (*crdS)[2];
        (*crdD)[3] = (*crdS)[3];
    }
    form = GimForms[112];
    uv0.vx = form->uv.vx;
    uv0.vy = form->uv.vy;
    uv1.vx = form->uv.vx + form->wh.vx;
    uv1.vy = form->uv.vy;
    uv2.vx = form->uv.vx;
    uv2.vy = form->uv.vy + form->wh.vy;
    uv3.vx = form->uv.vx + form->wh.vx;
    uv3.vy = form->uv.vy + form->wh.vy;
    kz_Set_Tex0_Imd(form->tex0);
    kz_Set_PolyFT4UV(&crd4, &crd5, &crd6, &crd7, &uv0, &uv1, &uv2, &uv3, col);
}

void kzTD_Job_Nam_Entry(void) {
    static s32 crsS_H = 0;
    static s32 crsS_V = 0;
    static s32 crsL_V = 0;
    static s32 usecrs = 0;
    s32 cntmove;
    s32 win_conf = 28;
    s32 win_warn = 33;
    DVECTOR sxy;
    s32 i;
    s32 str_no;
    s32 status;
    s32 labels[4] = { 345, 346, 348, 349 };
    s32 offsets[4] = { 0, 41, 138, 194 };

    if (kzTD_Check_Unload(31)) {
        return;
    }
    if (td_jobcnt == 96) {
        kzTD_Init_UserData(&savedata->buf[userdata_no]);
        kzTD_Load_UserData();
        // Both retail loops copy ten halfwords starting at name[1], including pad and sound.
        for (i = 0; i < 10; i++) {
            name_array[i] = cmndat.user.name_and_options[i + 1];
        }
        hBgmChangeID(1, 0);
        kzTD_Step_Job(1);
    }
    cntmove = kzTD_Move_Counter();
    crsU_H = 0;
    while (name_array[crsU_H]) {
        crsU_H++;
    }

    kzTD_Draw_Cloud(1);
    kzTD_Set_GsEnv_Std();
    for (i = 0; i < 8; i++) {
        sxy.vx = GIMBASE_NAM_PANEL.vx + i * 72;
        sxy.vy = GIMBASE_NAM_PANEL.vy;
        if (i == crsU_H) {
            kzGIM_Draw(&sxy, 0xFFFF, &GCOL_PSH, 115);
            sxy.vx -= 4;
            sxy.vy -= 4;
        }
        kzGIM_Draw(&sxy, 0xFFFF, &GCOL_STD, 115);
    }
    str_no = usepage == 0 ? 350 : 351;
    for (i = 0; i < crsU_H; i++) {
        sxy.vx = CHRBASE_NAM_UPPER.vx + i * 72;
        sxy.vy = CHRBASE_NAM_UPPER.vy;
        kzCHR_Draw_Direct(&sxy, 0xFFFF, &FCOL_STD, 5, name_array[i]);
    }
    if (td_jobcnt == 96 || td_jobcnt == 98) {
        kzTD_Draw_Ground(0xFFFF, 4);
        kzTD_Draw_MiniLogo(&GIMBASE_NAM_MINILOGO, 0xFFFF, &GCOL_STD, 32);
        kzTD_Set_GsEnv_Std();
        kzGIM_Draw(&GIMBASE_NAM_MARK0, 0xFFFF, &GCOL_STD, 131);
        kzGIM_Draw(&GIMBASE_NAM_MARK1, 0xFFFF, &GCOL_STD, 131);
        for (i = 0; i < 4; i++) {
            sxy.vx = STRBASE_NAM_FUNC.vx;
            sxy.vy = STRBASE_NAM_FUNC.vy + offsets[i];
            kzSTR_Draw(&sxy, 0xFFFF, &FCOL_STD, labels[i]);
        }
    }
    if (td_jobcnt == 97) {
        if (kzTD_Set_Fade(-1) != 0) {
            return;
        }
        kzTD_Step_Job(1);
        crsS_H = crsS_V = crsL_V = usecrs = usepage = 0;
        chrrot_count = -10;
        chrmag_count = 0;
        stpjob_count = 0;
    }
    if (td_jobcnt == 98) {
        kzTD_Set_GsEnv_Std();
        kzTD_Draw_NameChrs(str_no);
        if (crsU_H < 8) {
            sxy.vx = GIMBASE_NAM_CRSU.vx + crsU_H * 72;
            sxy.vy = GIMBASE_NAM_CRSU.vy;
            kzTD_Draw_CrsU(&sxy, 0xFFFF, &GCOL_STD);
        }
        if (usecrs) {
            sxy.vx = GIMBASE_NAM_CRSL.vx;
            sxy.vy = GIMBASE_NAM_CRSL.vy + offsets[crsL_V];
            kzTD_Draw_VrblGim(&sxy, 0xFFFF, &GCOL_STD, 113);
            if (cntmove) {
                return;
            }
            if (stpjob_count) {
                if (++stpjob_count > 20) {
                    stpjob_count = 0;
                    if (kzTD_Check_Overlap()) {
                        kzTD_Init_Window(win_warn, 0, 1);
                        kzTD_Step_Job(2);
                    } else {
                        kzTD_Init_Window(win_conf, 0, 1);
                        kzTD_Step_Job(1);
                    }
                }
                return;
            }
            if (pPAD_TRG_CROSS(kpd0)) {
                switch (crsL_V) {
                    case 0:
                    case 1:
                        if (usepage != crsL_V) {
                            nextpage = crsL_V;
                            chrrot_count = 1;
                            chrmag_count = 1;
                            hSeKeyOn(0xC80C81CA0E705, NULL, 0);
                        }
                        break;
                    case 2:
                        if (kzTD_Delete_Chr()) {
                            chrmag_count = 1;
                        }
                        break;
                    case 3:
                    default:
                        if (crsU_H > 0 && !kzTD_Check_AllSpace()) {
                            chrmag_count = 1;
                            stpjob_count = 1;
                            hSeKeyOn(0x4B04B05CA00401, NULL, 0);
                        }
                        break;
                }
                return;
            }
            if (pPAD_TRG_TRIANG(kpd0)) {
                kzTD_Delete_Chr();
                return;
            }
            if (pPAD_TRG_R1(kpd0)) {
                nextpage = usepage - 1;
                if (nextpage < 0) {
                    nextpage = 1;
                }
                chrrot_count = 1;
                hSeKeyOn(0xC80C81CA0E705, NULL, 0);
                return;
            }
            if (pPAD_TRG_R2(kpd0)) {
                nextpage = usepage + 1;
                if (nextpage >= 2) {
                    nextpage = 0;
                }
                chrrot_count = 1;
                hSeKeyOn(0xC80C81CA0E705, NULL, 0);
                return;
            }
            if (pPAD_REP_UP(kpd0)) {
                if (--crsL_V < 0) {
                    crsL_V = 3;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_DOWN(kpd0)) {
                if (++crsL_V >= 4) {
                    crsL_V = 0;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_LEFT(kpd0)) {
                crsS_H = 8;
                crsS_V = kzTD_Get_crsS_V(crsL_V);
                usecrs = 0;
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_RIGHT(kpd0)) {
                crsS_H = 0;
                crsS_V = kzTD_Get_crsS_V(crsL_V);
                usecrs = 0;
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_TRG_START(kpd0)) {
                if (crsL_V != 3) {
                    crsL_V = 3;
                    hSeKeyOn(0x4B04B05CA00402, NULL, 0);
                } else if (crsU_H > 0 && !kzTD_Check_AllSpace()) {
                    chrmag_count = 1;
                    stpjob_count = 1;
                    hSeKeyOn(0x4B04B05CA00401, NULL, 0);
                }
            }
        } else {
            sxy.vx = GIMBASE_NAM_CRSS.vx + crsS_H * 40;
            sxy.vy = GIMBASE_NAM_CRSS.vy + crsS_V * 26;
            kzTD_Draw_VrblGim(&sxy, 0xFFFF, &GCOL_STD, 114);
            if (crsU_H > 0) {
                s32 x = (crsU_H - 1) * 72;
                sxy.vx = GIMBASE_NAM_PANEL.vx + x;
                sxy.vy = GIMBASE_NAM_PANEL.vy;
                kzTD_Draw_VrblGim(&sxy, 0xFFFF, &GCOL_STD, 115);
                sxy.vx = CHRBASE_NAM_UPPER.vx + x;
                sxy.vy = CHRBASE_NAM_UPPER.vy;
                kzTD_Draw_VrblChr(&sxy, 0xFFFF, &FCOL_STD, 5, name_array[crsU_H - 1]);
            }
            if (cntmove) {
                return;
            }
            if (pPAD_TRG_CROSS(kpd0)) {
                if (crsU_H < 8) {
                    name_array[crsU_H] = kzCHR_Get_Indirect(str_no, crsS_V * 9 + crsS_H);
                    chrmag_count = 1;
                    crsU_H++;
                    hSeKeyOn(0xC80C81CA0E704, NULL, 0);
                }
                return;
            }
            if (pPAD_TRG_TRIANG(kpd0)) {
                kzTD_Delete_Chr();
                return;
            }
            if (pPAD_TRG_R1(kpd0)) {
                nextpage = usepage - 1;
                if (nextpage < 0) {
                    nextpage = 1;
                }
                chrrot_count = 1;
                hSeKeyOn(0xC80C81CA0E705, NULL, 0);
                return;
            }
            if (pPAD_TRG_R2(kpd0)) {
                nextpage = usepage + 1;
                if (nextpage >= 2) {
                    nextpage = 0;
                }
                chrrot_count = 1;
                hSeKeyOn(0xC80C81CA0E705, NULL, 0);
                return;
            }
            if (pPAD_REP_UP(kpd0)) {
                if (--crsS_V < 0) {
                    crsS_V = 9;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_DOWN(kpd0)) {
                if (++crsS_V >= 10) {
                    crsS_V = 0;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_LEFT(kpd0)) {
                if (--crsS_H < 0) {
                    crsL_V = kzTD_Get_crsL_V(crsS_V);
                    usecrs = 1;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_REP_RIGHT(kpd0)) {
                if (++crsS_H >= 9) {
                    crsL_V = kzTD_Get_crsL_V(crsS_V);
                    usecrs = 1;
                }
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
            if (pPAD_TRG_START(kpd0)) {
                crsL_V = 3;
                usecrs = 1;
                hSeKeyOn(0x4B04B05CA00402, NULL, 0);
            }
        }
        return;
    }
    if (td_jobcnt == 99) {
        status = kzTD_Draw_Window(win_conf);
        switch (status) {
            case 0:
                for (i = 0; i < 10; i++) {
                    cmndat.user.name_and_options[i + 1] = name_array[i];
                }
                td_jobcnt_next0 = 102;
                td_jobcnt_next1 = 40;
                kzTD_Step_Job(2);
                break;
            case 1:
                kzTD_Back_Job(1);
                break;
        }
    }
    if (td_jobcnt == 100) {
        if (kzTD_Draw_Window(win_warn) != 16) {
            kzTD_Back_Job(2);
        }
    }
    if (td_jobcnt == 101) {
        if (kzTD_Set_Fade(1) == 1) {
            kzTD_Change_Job();
        }
    }
}

s32 crsU_H = 0;
s16 name_array[10] = {0};
