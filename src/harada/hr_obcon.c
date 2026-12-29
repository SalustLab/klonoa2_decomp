#include "harada/hr_obcon.h"
#include "harada/hr_mapdr.h"
#include "harada/hr_pall.h"
#include "harada/hr_tobc.h"
#include "harada/hr_obcon1.h"
#include "harada/hr_obcon2.h"
#include "harada/hr_obcon4.h"
#include "harada/hr_obcon3.h"
#include "harada/hr_pflag.h"
#include "harada/hr_vpa.h"
#include "hoshino/h_event.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "nakano/dma.h"
#include "hoshino/h_util.h"

static void hr_mapexpl_flag(HR_OBJW *ow);
static void hr_mapexpl_mot(HR_OBJW *ow);
static void hr_mapexpl_after(HR_OBJW *ow);
static void hr_mapexpl_erase(HR_OBJW *ow);
static void hr_mapexpl_aftm(HR_OBJW *ow);
static void hr_mapexpl(OBJWORK *objw);
static void hr_dummy_obcw(OBJWORK *objw);

static HR_RTC rt0701bill[2] = {
    {1, 0x01560000, 0x01BC0000, 0},
    {3, 0x01040000, 0x01580000, 0}
};
static HR_RTC rt0701syaw[2] = {
    {1, 0x02220000, 0x02E50000, 0},
    {3, 0x01E00000, 0x02300000, 0}
};
static HR_RTC rt0701brg[2] = {
    {1, 0x01FD0000, 0x02600000, 0},
    {3, 0x01B30000, 0x02180000, 0}
};
static HR_RTC rt0704tow[4] = {
    {1, 0x000E0000, 0x00280000, 0},
    {2, 0x00080000, 0x015A0000, 0},
    {3, 0x00500000, 0x006C0000, 0},
    {4, 0x00500000, 0x006C0000, 0}
};
static HR_RTC rt0206iwa[2] = {
    {0, 0x005D0000, 0x008B0000, 0},
    {1, 0x00300000, 0x00598000, 0}
};
static HR_RTC rt1402ashi0[2] = {
    {0, 0x05700000, 0x07000000, 0},
    {0, 0x03800000, 0x07000000, 0}
};
static HR_RTC rt1402ashi1[2] = {
    {0, 0x05880000, 0x07000000, 0},
    {0, 0x03800000, 0x07000000, 0}
};
static HR_RTC rt1402ashi2[2] = {
    {0, 0x05A00000, 0x07000000, 0},
    {0, 0x03800000, 0x07000000, 0}
};
static HR_RTC rt1404ashi0[3] = {
    {0, 0x02E00000, 0x04000000, 0},
    {0, 0x00E00000, 0x01800000, 0},
    {0, 0x01800000, 0x04000000, 0}
};
static HR_RTC rt1404ashi1[3] = {
    {0, 0x03100000, 0x04000000, 0},
    {0, 0x00E00000, 0x01800000, 0},
    {0, 0x01800000, 0x04000000, 0}
};
static HR_RTC rt1404megami0[3] = {
    {1, 0x00CA0000, 0x01300000, 0},
    {0, 0x04100000, 0x05000000, 0},
    {1, 0x00300000, 0x01300000, 0}
};
static HR_RTC rt1404megami1[3] = {
    {1, 0x00F70000, 0x01680000, 0},
    {0, 0x04100000, 0x05000000, 0},
    {1, 0x00300000, 0x01680000, 0}
};
static HR_RTC rt1404megami2[3] = {
    {1, 0x01200000, 0x01980000, 0},
    {0, 0x04100000, 0x05000000, 0},
    {1, 0x00300000, 0x01980000, 0}
};
static HR_RTC rt1404megami3[3] = {
    {1, 0x01500000, 0x01B80000, 0},
    {0, 0x04100000, 0x05000000, 0},
    {1, 0x00300000, 0x01B80000, 0}
};

static HR_OBJ hr_objtable[23] = {
    {-125.0656f, -315.8928f, -3494.9216f, 0.0f, 0.0f, 0.0f, 1, 0, 2, rt0701bill, 0x1, 0x3, 0},
    {-2634.08f, 187.5648f, -1082.1936f, 0.0f, 0.0f, 0.0f, 2, 1, 2, rt0701syaw, 0x4, 0x1, 1},
    {-2864.16f, -67.2352f, -2537.3777f, 0.0f, 0.0f, 0.0f, 0, 2, 2, rt0701brg, 0x2, 0x1, 2},
    {2703.4385f, -1170.2336f, -736.7456f, 0.0f, 0.0f, 0.0f, 1, 3, 4, rt0704tow, 0x1, 0x3, 3},
    {2364.6016f, -1170.2336f, -877.096f, 0.0f, 0.0f, 0.0f, 2, 4, 4, rt0704tow, 0x2, 0x3, 4},
    {2224.2512f, -1170.2336f, -1215.9327f, 0.0f, 0.0f, 0.0f, 3, 5, 4, rt0704tow, 0x4, 0x3, 5},
    {2364.6016f, -1170.2336f, -1554.768f, 0.0f, 0.0f, 0.0f, 4, 6, 4, rt0704tow, 0x8, 0x3, 6},
    {2703.4385f, -1170.2336f, -1695.12f, 0.0f, 0.0f, 0.0f, 5, 7, 4, rt0704tow, 0x10, 0x3, 7},
    {3042.2751f, -1170.2336f, -1554.768f, 0.0f, 0.0f, 0.0f, 6, 8, 4, rt0704tow, 0x20, 0x3, 8},
    {3182.6255f, -1170.2336f, -1215.9327f, 0.0f, 0.0f, 0.0f, 7, 9, 4, rt0704tow, 0x40, 0x3, 9},
    {3042.2751f, -1170.2336f, -877.096f, 0.0f, 0.0f, 0.0f, 8, 10, 4, rt0704tow, 0x80, 0x3, 10},
    {2699.6f, -1238.2592f, -1207.4f, 0.0f, 0.0f, 0.0f, 9, 11, 4, rt0704tow, 0x100, 0x3, 11},
    {2699.6f, -1238.2592f, -1207.4f, 0.0f, 0.0f, 0.0f, 0, 12, 4, rt0704tow, 0x200, 0x3, 12},
    {297.1904f, -549.184f, 159.6208f, 0.0f, 0.0f, 0.0f, 1, 13, 2, rt0206iwa, 0x1, 0x7, 0},
    {8912.874f, 961.0656f, 3342.656f, 0.0f, 0.0f, 0.0f, 0, 14, 2, rt1402ashi0, 0x0, 0xf, 0},
    {11394.507f, 1081.2832f, 3127.76f, 0.0f, 0.0f, 0.0f, 1, 15, 2, rt1402ashi1, 0x0, 0xf, 1},
    {13909.582f, 1166.376f, 3007.792f, 0.0f, 0.0f, 0.0f, 2, 16, 2, rt1402ashi2, 0x0, 0xf, 2},
    {3131.059f, 2102.384f, -1938.1056f, 0.0f, 0.0f, 0.0f, 4, 17, 3, rt1404ashi0, 0x0, 0xf, 3},
    {5097.549f, 2190.928f, -2098.5872f, 0.0f, 0.0f, 0.0f, 5, 18, 3, rt1404ashi1, 0x0, 0xf, 4},
    {7805.088f, 3601.984f, 504.7136f, 0.0f, 0.0f, 0.0f, 0, 19, 3, rt1404megami0, 0x0, 0x3c, 5},
    {7669.5312f, 3601.984f, 1085.056f, 0.0f, 0.0f, 0.0f, 1, 20, 3, rt1404megami1, 0x0, 0x3c, 6},
    {7298.72f, 3601.984f, 1392.6368f, 0.0f, 0.0f, 0.0f, 2, 21, 3, rt1404megami2, 0x0, 0x3c, 7},
    {6775.4897f, 3601.984f, 1557.8864f, 0.0f, 0.0f, 0.0f, 3, 22, 3, rt1404megami3, 0x0, 0x3c, 8}
};

static HR_HOBJ hr_hobjtable[23] = {
    {-156.9664f, -503.8576f, -3458.6704f, 0.0f, 0.0f, 0.0f, 63, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {-2629.264f, 133.9936f, -1063.3665f, 0.0f, 0.0f, 0.0f, 65, 2, 2, 0, 0xc80c804a0af01, 0, 0},
    {-2740.496f, -190.8128f, -2573.0815f, 0.0f, 0.0f, 0.0f, 64, 2, 2, 0, 0xc80c804a0af01, 0, 0},
    {2703.4385f, -1200.3536f, -736.7456f, 0.0f, 0.0f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2364.6016f, -1200.3536f, -877.096f, 0.0f, 0.785398f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2224.2512f, -1200.3536f, -1215.9327f, 0.0f, 1.570796f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2364.6016f, -1200.3536f, -1554.768f, 0.0f, 2.356194f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2703.4385f, -1200.3536f, -1695.12f, 0.0f, 3.141592f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {3042.2751f, -1200.3536f, -1554.768f, 0.0f, -2.356194f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {3182.6255f, -1200.3536f, -1215.9327f, 0.0f, -1.570796f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {3042.2751f, -1200.3536f, -877.096f, 0.0f, -0.785398f, 0.0f, 66, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2699.6f, -1238.2592f, -1207.4f, 0.0f, 0.0f, 0.0f, 67, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {2699.6f, -1238.2592f, -1207.4f, 0.0f, 0.0f, 0.0f, 68, 2, 4, 0, 0xc80c804a0af01, 0, 0},
    {297.1904f, -549.184f, 159.6208f, 0.0f, 0.0f, 0.0f, 74, 2, 0, 0, 0x0, 0, 0},
    {8906.226f, 849.76f, 3318.96f, 0.0f, 0.0f, 0.0f, 89, 2, 4, 0, 0xc80c800a0cb00, 0, 0},
    {11362.346f, 968.0592f, 3152.48f, 0.0f, 0.0f, 0.0f, 90, 2, 4, 0, 0xc80c800a0cb00, 0, 0},
    {13893.953f, 1066.2048f, 2992.064f, 0.0f, 0.0f, 0.0f, 91, 2, 4, 0, 0xc80c800a0cb00, 0, 0},
    {3131.059f, 2102.384f, -1938.1056f, 0.0f, 0.0f, 0.0f, 92, 2, 4, 0, 0xc80c800a0cb00, 0, 0},
    {5097.549f, 2193.536f, -2098.5872f, 0.0f, 0.0f, 0.0f, 93, 2, 4, 0, 0xc80c800a0cb00, 0, 0},
    {7805.088f, 3601.984f, 504.7136f, 0.0f, 0.0f, 0.0f, 94, 2, 9, 3, 0xc80c800a0c900, 0, 0},
    {7669.5312f, 3601.984f, 1085.056f, 0.0f, 0.0f, 0.0f, 95, 2, 9, 3, 0xc80c800a0c901, 0, 0},
    {7298.72f, 3601.984f, 1392.6368f, 0.0f, 0.0f, 0.0f, 96, 2, 9, 3, 0xc80c800a0c900, 0, 0},
    {6775.4897f, 3601.984f, 1557.8864f, 0.0f, 0.0f, 0.0f, 97, 2, 9, 3, 0xc80c800a0c901, 0, 0}
};

static s32 hr_me_0701[4] = {3, 0, 1, 2};
static s32 hr_me_0704[11] = {10, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
static s32 hr_me_1402[4] = {3, 14, 15, 16};
static s32 hr_me_1404[7] = {6, 17, 18, 19, 20, 21, 22};
static s32 hr_sw_0402[3] = {1, 0, 2};

static void (*hrMapExplTbl[5])(HR_OBJW *) = {
    hr_mapexpl_flag,
    hr_mapexpl_mot,
    hr_mapexpl_after,
    hr_mapexpl_erase,
    hr_mapexpl_aftm
};
static void (*hrObjFuncTbl[8])(OBJWORK *) = {
    hr_mapexpl,
    hr_switch_trg,
    hr_game_puppet,
    hr_ptefc_work,
    hr_game_puppet,
    hr_game_puppet,
    hr_obcex_work,
    hr_dummy_obcw
};

extern s32 hr_psw_0100[];
extern s32 hr_psw_0102[];
extern s32 hr_psw_0104[];
extern s32 hr_psw_0400[];
extern s32 hr_psw_040a[];
extern s32 hr_psw_040b[];
extern s32 hr_psw_0505[];
extern s32 hr_psw_0605[];
extern s32 hr_psw_0801[];
extern s32 hr_psw_0805[];
extern s32 hr_psw_0902[];
extern s32 hr_psw_1004[];
extern s32 hr_psw_1404[];
extern s32 hr_psw_1507[];
extern s32 hr_psw_160a[];
extern s32 hr_psw_2100[];
extern s32 hr_psw_2200[];
extern s32 hr_psw_2400[];
extern s32 hr_psw_2600[];
extern s32 hr_psw_2700[];
static s16 hr_respt040a[2] = {PT040A_S0, PT040A_S1};
static s16 hr_respt040b[3] = {PT040B_S0, PT040B_S1, PT040B_S2};
static s16 hr_respt1507[2] = {PT1507_S0, PT1507_S1};
static s16 hr_respt2400[2] = {PT20XX_S3, PT20XX_S4};


s32 hr_route_clipM(HR_RTC *hrtc, s32 count, s32 no, s32 mc) {
    s32 i;

    for (i = 0; i < count; i++, hrtc++) {
        if (no == hrtc->no && mc >= hrtc->min && mc <= hrtc->max) {
            return i + 1;
        }
    }

    return 0;
}

static s32 hr_route_clip(HR_OBJ *obj) {
    OBJWORK *kw;

    kw = GameGbl.klonoa;
    return hr_route_clipM(obj->rtcaddr, obj->rtc, GetMichiNo(kw->rtw.rtp), kw->rtw.mcn);
}

OBJWORK* hr_get_obcon(s16 stat1) {
    OBJWORK *objw;

    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw != NULL) {
        objw->stat0 = 5;
        objw->stat1 = stat1;
        objw->bun0 = 0;
        objw->dreff = NULL;
        objw->drmir = NULL;
        objw->draw = NULL;
    }
    return objw;
}

void hr_comm_drawVPO(sceVu0FMATRIX m, VPOINFO *info, s32 objno) {
    sceVu0FMATRIX sm;

    if (info != NULL) {
        sceVu0MulMatrix(sm, GameGbl.wsm, m);
        hrDrawVpoi(sm, info, objno);
    }
}

static void hr_mapexpl_draw(OBJWORK *objw) {
    HR_OBJW *ow;
    s32 i;

    for (i = 0, ow = (HR_OBJW *)objw->work; i < objw->reg0; i++, ow++) {
        switch (ow->drawno) {
            case DMAPEXPL_VPO:
                hr_comm_drawVPO(ow->m, ow->info, ow->objno);
                break;
            case DMAPEXPL_VPOMOT:
                if (!(ow->hh->flag & 1)) {
                    hr_to_modeldraw(ow->hobj);
                } else {
                    hr_to_modeldrawRL(ow->hobj, ow->hh->reg);
                }
                hr_comm_drawVPO(ow->m, ow->info, ow->objno);
                break;
            case DMAPEXPL_VPOS:
                if (!(ow->obj->extra & 2)) {
                    if (!(ow->hh->flag & 1)) {
                        hr_to_modeldraw(ow->hobj);
                    } else {
                        hr_to_modeldrawRL(ow->hobj, ow->hh->reg);
                    }
                }
                hr_comm_drawVPO(ow->m, ow->info, ow->objno);
                break;
            case DMAPEXPL_MOT:
                if (!(ow->hh->flag & 1)) {
                    hr_to_modeldraw(ow->hobj);
                } else {
                    hr_to_modeldrawRL(ow->hobj, ow->hh->reg);
                }
                break;
        }
    }
}

static s32 hr_mapexpl_getmem(OBJWORK *objw, s32 count) {
    objw->work = getmem(count * sizeof(HR_OBJW));
    if ((s32)objw->work == -1) {
        objw->stat0 = 0;
        return 0;
    } else {
        memset(objw->work, 0, count * sizeof(HR_OBJW));
        objw->reg0 = count;
        objw->draw = hr_mapexpl_draw;
        return 1;
    }
}

static void hr_mapexpl_set(HR_OBJW *ow, s32 no) {
    sceVu0FVECTOR v;
    HR_OBJ *ho;

    ho = ow->obj = &hr_objtable[no];
    ow->hh = &hr_hobjtable[no];
    ow->hobj = NULL;
    ow->objno = 0;
    ow->bun0 = 0;
    ow->drawno = 0;

    if ((s32)hr_obcvpo == -1) {
        ow->info = NULL;
    } else {
        ow->info = &hr_obcvpo[ow->obj->fhmno];
    }

    v[0] = ow->obj->rx;
    v[1] = ow->obj->ry;
    v[2] = ow->obj->rz;
    v[3] = 1.0f;
    sceVu0UnitMatrix(ow->m);
    sceVu0RotMatrix(ow->m, ow->m, v);
    v[0] = ow->obj->px;
    v[1] = ow->obj->py;
    v[2] = ow->obj->pz;
    sceVu0TransMatrix(ow->m, ow->m, v);

    if (hr_restart_check(ho->res)) {
        if (ho->extra & 4) {
            ow->bun0 = 3;
        } else {
            ow->bun0 = 2;
            ow->objno++;
        }
    }
}

s32* hr_init_obconM(s32 id, s32 *tbl) {
    OBJWORK *objw;
    HR_OBJW *ow;
    s32 i;
    s32 max;

    objw = (OBJWORK *)hr_get_obcon(id);
    if (objw == NULL) {
        return NULL;
    }

    switch (id) {
        case 0:
            max = *tbl++;
            if (hr_mapexpl_getmem(objw, max)) {
                ow = (HR_OBJW *)objw->work;
                for (i = 0; i < max; i++, ow++, tbl++) {
                    hr_mapexpl_set(ow, *tbl);
                }
            }
            break;
        case 1:
            hr_swtrg_getset(objw, tbl);
            break;
        case 2:
            if (hrpt_deb != 0) {
                hr_gpt_getset(objw, tbl);
            }
            break;
        case 4:
            if (hr_ptmini_getset(objw) == 0) {
                objw->stat0 = 0;
            }
            break;
        case 5:
            if (hr_pnt_getset(objw)) {
                objw->prty = 0xFF;
            } else {
                objw->stat0 = 0;
                objw = NULL;
            }
            break;
        case 3:
            hr_ptefc_set(objw);
            if (objw->stat0 == 0) {
                objw = NULL;
            }
            break;
        case 6:
            hr_obcex_getset(objw, (s32)tbl);
            break;
        default:
            objw->stat0 = 0;
            objw = NULL;
            break;
    }

    return (s32 *)objw;
}

static s32 hr_check_obcd(s32 data, s32 vpo) {
    s32 fg;

    fg = 0;
    if (vpo != 0) {
        if ((s32)hr_obcvpo == -1) {
            return 0;
        }
        fg++;
    }

    return fg;
}

void hr_init_obcon() {
    s32 var = 0;

    switch (GameGbl.vision) {
        case 0x0100:
            if (hr_pflag_check(PT0100_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0100);
            }
            hr_init_obconM(6, (s32 *)0x200);
            break;
        case 0x0102:
            if (hr_pflag_check(PT0102_S0) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0102);
            }
            break;
        case 0x0104:
            if (hr_pflag_check(PT0104_S0) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0104);
            }
            break;
        case 0x0400:
            if (hr_pflag_check(PT0400_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0400);
            }
            break;
        case 0x040A:
            if (hr_pflag_check(PT040A_S0) == 0) {
                var++;
            } else if (hr_pflag_check(PT040A_S1) == 0) {
                var++;
            }
            if (var != 0) {
                hr_gpt_resReg1((OBJWORK *)hr_init_obconM(HR_GPUPPET, hr_psw_040a), hr_respt040a, 2);
            }
            break;
        case 0x040B:
            if (hr_pflag_check(PT040B_S0) == 0) {
                var++;
            } else if (hr_pflag_check(PT040B_S1) == 0 && hr_pflag_check(PT040B_S2) == 0) {
                var++;
            }
            if (var != 0) {
                hr_gpt_resReg1((OBJWORK *)hr_init_obconM(HR_GPUPPET, hr_psw_040b), hr_respt040b, 3);
            }
            break;
        case 0x0505:
            if (hr_pflag_check(PT0505_S0) == 0 && hr_pflag_check(PT0505_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0505);
            }
            break;
        case 0x0605:
            if (hr_pflag_check(PT0605_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0605);
            }
            break;
        case 0x0701:
            if (hr_check_obcd(1, 1)) {
                hr_init_obconM(HR_MAPEXPL, hr_me_0701);
            }
            break;
        case 0x0704:
            if (hr_check_obcd(1, 1)) {
                hr_init_obconM(HR_MAPEXPL, hr_me_0704);
            }
            break;
        case 0x0801:
            if (hr_pflag_check(PT08XX_S0) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0801);
            }
            break;
        case 0x0805:
            if (hr_pflag_check(PT0805_S0) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0805);
            }
            break;
        case 0x0900:
            if (!(hr_resSV & 0x1)) {
                OBJWORK *objw = (OBJWORK *)hr_init_obconM(HR_OBCEX00, (s32 *)0x201);
                if (objw != NULL) {
                    objw->prty = 0xFF;
                }
            }
            break;
        case 0x0902:
            if (hr_pflag_check(PT09XX_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_0902);
            }
            break;
        case 0x0A04:
            if (hr_pflag_check(PT1004_S0) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_1004);
            }
            break;
        case 0x0E02:
            if (hr_check_obcd(1, 1)) {
                hr_init_obconM(HR_MAPEXPL, hr_me_1402);
            }
            break;
        case 0x0E04:
            if (hr_check_obcd(1, 1)) {
                hr_init_obconM(HR_MAPEXPL, hr_me_1404);
                if (hr_pflag_check(PT14XX_S1) == 0) {
                    hr_init_obconM(HR_GPUPPET, hr_psw_1404);
                }
            }
            break;
        case 0x0F07:
            if (hr_pflag_check(PT1507_S0) == 0) {
                var++;
            } else if (hr_pflag_check(PT1507_S1) == 0) {
                var++;
            }
            if (var != 0) {
                hr_gpt_resReg1((OBJWORK *)hr_init_obconM(HR_GPUPPET, hr_psw_1507), hr_respt1507, 2);
            }
            break;
        case 0x100A:
            if (hr_pflag_check(PT16XX_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_160a);
            }
            break;
        case 0x1500:
            if (hr_pflag_check(PT2100_S1) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_2100);
            }
            break;
        case 0x1600:
            if (hr_pflag_check(PT4002_S2) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_2200);
            }
            break;
        case 0x1800:
            if (hr_pflag_check(PT20XX_S3) == 0) {
                var++;
            } else if (hr_pflag_check(PT20XX_S4) == 0) {
                var++;
            }
            if (var != 0) {
                hr_gpt_resReg1((OBJWORK *)hr_init_obconM(HR_GPUPPET, hr_psw_2400), hr_respt2400, 2);
            }
            break;
        case 0x1A00:
            if (hr_pflag_check(PT20XX_S6) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_2600);
            }
            break;
        case 0x1B00:
            if (hr_pflag_check(PT2XXX_S2) == 0) {
                hr_init_obconM(HR_GPUPPET, hr_psw_2700);
            }
            break;
    }

    if ((s32)hrpt_mini_addr != -1) {
        hr_init_obconM(HR_GPTMINI, NULL);
    }

    if (hrpt_deb == 0) {
        return;
    }

    hr_pflag_AreaStart(0);
    if (hrpt_flag != 0) {
        OkLastBalloonPicClr();
        if (hr_init_obconM(HR_DPUPPET, NULL) == NULL) {
            hr_pt_fclear();
        }
    }
}

static void hr_mapexpl_flag(HR_OBJW *ow) {
    sceVu0FVECTOR v;
    HR_OBJ *obj;
    s32 flag;
    s32 stat1; // ?
    HR_HOBJ *hh; // ?
    sceVu0FVECTOR *vp; // ?

    obj = ow->obj;
    if (!(obj->extra & 0x8)) {
        flag = obj->on & hEvGetFlag();
    } else if ((flag = hr_route_clip(obj)) != 1) {
        flag = 0;
    }

    if (flag != 0) {
        hr_restart_set(ow->obj->res);

        if (!(obj->extra & 0x4)) {
            ow->objno++;
        }

        if (obj->extra & 0x21) {
            v[0] = obj->px;
            v[1] = obj->py;
            v[2] = obj->pz;
            v[3] = 1.0f;
            stat1 = obj->stat1;
            if (obj->extra & 0x20) {
                stat1 += 23;
                hSeKeyOn(0xc80c804a0c902, NULL, 0);
            }
            abSetExplosion(stat1, v);
        }

        if ((ow->hobj = (void *)hr_to_workget()) != NULL) {
            hr_set_hobject2(ow->hobj, ow->hh);
            hr_set_hobject3(ow);
            if (!(obj->extra & 4)) {
                ow->drawno = DMAPEXPL_VPOMOT;
            } else {
                ow->drawno = DMAPEXPL_MOT;
            }
            ow->bun0 = MAPEXPL_MOT;
            hh = ow->hh;
            if (!(hh->flag & 0x6)) {
                return;
            }
            if (hh->flag & 2) {
                v[0] = hh->px;
                v[1] = hh->py;
                v[2] = hh->pz;
                v[3] = 1.0f;
                vp = &v;
            } else {
                vp = NULL;
            }
            hSeKeyOn(hh->vag, *vp, 0);
        } else if (!(obj->extra & 0x4)) {
            ow->drawno = DMAPEXPL_VPO;
            ow->bun0 = MAPEXPL_AFTER;
        } else {
            ow->drawno = DMAPEXPL_NON;
            ow->bun0 = MAPEXPL_ERASE;
        }
    } else if (hr_route_clip(ow->obj)) {
        ow->drawno = DMAPEXPL_VPO;
    } else {
        ow->drawno = DMAPEXPL_NON;
    }
}

static void hr_mapexpl_mot(HR_OBJW *ow) {
    sceVu0FVECTOR v;

    if (hr_to_motion(ow->hobj, 0)) {
        if (ow->obj->extra & 2) {
            hr_to_workdel(ow->hobj);
            ow->hobj = NULL;
            if (!(ow->obj->extra & 4)) {
                ow->drawno = DMAPEXPL_VPO;
                ow->bun0 = MAPEXPL_AFTER;
            } else {
                ow->drawno = DMAPEXPL_NON;
                ow->bun0 = MAPEXPL_ERASE;
            }
        } else {
            hr_to_motionpause(ow->hobj, 1);
            if (!(ow->obj->extra & 4)) {
                ow->drawno = DMAPEXPL_VPOS;
                ow->bun0 = MAPEXPL_AFTER;
            } else {
                ow->drawno = DMAPEXPL_MOT;
                ow->bun0 = MAPEXPL_AFTM;
            }
        }
    }

    ow->count++;
    if (!(ow->obj->extra & 0x10) || ow->count != 125) {
        return;
    }
    v[0] = ow->obj->px;
    v[1] = ow->obj->py;
    v[2] = ow->obj->pz;
    v[3] = 1.0f;
    abSetExplosion(ow->obj->stat1, v);
    if (ow->hh->flag & 8) {
        hSeKeyOn(ow->hh->vag, NULL, 0);
    }
}

static void hr_mapexpl_after(HR_OBJW *ow) {
    if (hr_route_clip(ow->obj)) {
        if (ow->hobj != NULL) {
            ow->drawno = DMAPEXPL_VPOS;
        } else {
            ow->drawno = DMAPEXPL_VPO;
        }
    } else {
        ow->drawno = DMAPEXPL_NON;
    }
}

static void hr_mapexpl_erase(HR_OBJW *ow) {
    // Empty function
}

static void hr_mapexpl_aftm(HR_OBJW *ow) {
    if (hr_route_clip(ow->obj)) {
        ow->drawno = DMAPEXPL_MOT;
    } else {
        ow->drawno = DMAPEXPL_NON;
    }
}

static void hr_mapexpl(OBJWORK *objw) {
    HR_OBJW *ow;
    s32 i;

    for (i = 0, ow = (HR_OBJW *)objw->work; i < objw->reg0; i++, ow++) {
        hrMapExplTbl[ow->bun0](ow);
    }
}

static void hr_dummy_obcw(OBJWORK *objw) {
    // Empty function
}

void hr_work_obcon(OBJWORK *objw) {
    hrObjFuncTbl[objw->stat1](objw);
}

void hrLoadObcData(char *stname) {
    char Name[128];
    char GName[128];
    char VName[128];
    s32 i;
    s32 j;
    VPOINFO *info;

    hr_obcvpf = (u32 *)-1;
    hr_obcdata = (u32 *)-1;
    hr_obcvpo = (VPOINFO *)-1;
    strcpy(Name, stname);
    strcat(Name, "/hro");
    hr_stage_no(Name, 0);
    strcpy(GName, Name);
    strcpy(VName, Name);
    strcat(Name, ".bin");
    strcat(GName, ".gms");
    strcat(VName, ".vpf");
    hr_obcdata = (u32 *)getBuff(0, 0, GName, &i);
    if ((s32)hr_obcdata != -1) {
        nkLoadGms((qword *)hr_obcdata);
        sceGsSyncPath(0, 0);
        freeBuff(0, 0, GName);
    }
    hr_obcvpf = (u32 *)getBuff(0, 0, VName, &i);
    if ((s32)hr_obcvpf != -1) {
        j = *hr_obcvpf;
        hr_obcvpo = (VPOINFO *)getBuff(1, j * 16, "obcvpo", &i);
        if ((s32)hr_obcvpo != -1) {
            for (i = 0, info = hr_obcvpo; i < j; i++, info++) {
                DecodeVpo2(GetFHMAddress(hr_obcvpf, i), info);
            }
        }
    }
    hr_obcdata = (u32 *)-1;
}

