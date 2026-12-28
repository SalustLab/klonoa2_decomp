#include "nakano/rtconn.h"
#include "nakano/main.h"
#include "nakano/route.h"
#include "okanoyo/init.h"
#include "nakano/objklo0.h"
#include "hoshino/h_game.h"
#include "hoshino/h_gamesnd.h"
#include "taka/tk_effect.h"

extern s32 OkGetKeyDoorStat(s32 id);

static RT_CONN *rt_start;
static RT_CONN *rt_conn[128];
static s32 rtcon_area_max;

s32 nkRtconnKloMode(RT_WRK *rtw, s32 *muki);

void nkRtConnInit(qword *adr) {
    RT_CONN *rt_conw;
    s32 lp0;
    s32 *version;

    if (nkDG.flag & 4) {
        return;
    }
    if ((*adr)[0] != 2) {
        nkDG.flag |= 4;
        return;
    }

    adr++;
    rt_conw = (RT_CONN *)adr;
    rt_start = rt_conw++;

    lp0 = 0;
    while (1) {
        rt_conn[lp0] = rt_conw;
        while (rt_conw->mode != rcZONEE) {
            rt_conw++;
        }
        rt_conw++;
        lp0++;
        if (rt_conw->mode == rcSTAGEE) {
            break;
        }
        if (lp0 > 128) {
            exit(1);
        }
    };
    rtcon_area_max = lp0;
}

void nkSetRtConn(OBJWORK *objw) {
    RT_CONN *rt_conw = rt_start;
    s32 bun1;
    s32 sube_muki;

    if (nkDG.flag & 4) {
        GameGbl.st_rtn = 0;
        GameGbl.st_mcn = 0;
        return;
    }

    GameGbl.Re_st_rtn = rt_conw->ortn;
    GameGbl.Re_st_mcn = rt_conw->ortcnt << 12;
    GameGbl.Re_st_vision = GameGbl.vision & 0xFF00;
    if (GameGbl.flag & 8) {
        GameGbl.Re_st_height = GameGbl.retry_posy;
        GameGbl.Re_st_muki = GameGbl.retry_muki;
        GameGbl.Re_st_klomode = GameGbl.retry_bun1;
    } else {
        RT_WRK rtw;

        SetRouteNo(&rtw, GameGbl.Re_st_rtn);
        SetMichinori(&rtw, GameGbl.Re_st_mcn);
        GameGbl.Re_st_height = MichiPosiY(&rtw);
        GameGbl.retry_posy = GameGbl.Re_st_height;
        bun1 = nkRtconnKloMode(&rtw, &sube_muki);
        if (bun1 > 1) {
            GameGbl.Re_st_muki = sube_muki;
        } else {
            GameGbl.Re_st_muki = rt_conw->omuki;
        }
        GameGbl.retry_muki = GameGbl.Re_st_muki;
        GameGbl.Re_st_klomode = bun1;
        GameGbl.retry_bun1 = bun1;
    }

    GameGbl.st_flag = rt_conw->flag;
    if (rt_conw->flag & 8) {
        GameGbl.Re_st_height = rt_conw->oheight;
    }
    OkSaveforReStart(GameGbl.Re_st_rtn, GameGbl.Re_st_mcn >> 12, GameGbl.Re_st_height, GameGbl.Re_st_klomode, GameGbl.Re_st_muki);
    GameGbl.st_rtn = GameGbl.Re_st_rtn;
    GameGbl.st_mcn = GameGbl.Re_st_mcn;
    GameGbl.st_muki = GameGbl.Re_st_muki;
    GameGbl.st_height = GameGbl.Re_st_height;
    GameGbl.st_klomode = GameGbl.Re_st_klomode;
}

s32 nkRtConnMng(OBJWORK *objw) {
    s32 zone;
    RT_CONN *rt_conw;
    HERO_WORK *herow = objw->work;
    s32 rtn, mcn;

    if (nkDG.flag & 4) {
        return 0;
    }
    if (GameGbl.reverse_cnt > 0.0f) {
        return 0;
    }
    if (GameGbl.kloLife[0] <= 0) {
        return 0;
    }
    if (GameGbl.klonoa->bun0 == 0) {
        return 0;
    }
    zone = GameGbl.vision & 255;
    if (zone >= rtcon_area_max) {
        return 0;
    }
    if (objw->reg0 & 0x200) {
        rtn = GetMichiNo(herow->okuyuka->rtw.rtp);
        mcn = herow->okuyuka->rtw.mcn >> 12;
    } else {
        rtn = GetMichiNo(objw->rtw.rtp);
        mcn = objw->rtw.mcn >> 12;
    }
    if (objw->bun0 == 30) {
        // 0x001B3F74 branches straight to the epilogue. The callers at
        // 0x001908AC and 0x001B4854 both discard the result.
        return;
    }

    rt_conw = rt_conn[zone];
    while (1) {
        if (rt_conw->mode == rcDOOR && rt_conw->irtn == rtn) {
            if (rt_conw->flag & 4) {
                if (abs(rt_conw->irtcnt - mcn) < 64 && objw->posi[1] > rt_conw->iheight) {
                    zone = rt_conw->nextst;
                    GameGbl.wipe.rtn = rt_conw->ortn;
                    GameGbl.wipe.mcn = rt_conw->ortcnt << 12;
                    GameGbl.wipe.next_vision = zone;
                    GameGbl.wipe.outtime = 64;
                    GameGbl.wipe.imuki = rt_conw->imuki;
                    GameGbl.wipe.omuki = rt_conw->omuki;
                    GameGbl.wipe.flag = rt_conw->flag;
                    GameGbl.wipe.fdata = rt_conw->fdata;
                    GameGbl.st_flag = rt_conw->flag;
                    GameGbl.flag |= 0x20;
                    if (rt_conw->flag & 8) {
                        GameGbl.st_height = rt_conw->oheight;
                    } else {
                        RT_WRK rtw;

                        SetRouteNo(&rtw, GameGbl.wipe.rtn);
                        SetMichinori(&rtw, GameGbl.wipe.mcn);
                        GameGbl.st_height = MichiPosiY(&rtw);
                    }
                    hGameAreaEnd(zone);
                    return zone;
                }
            } else if (abs(rt_conw->irtcnt - mcn) < 32) {
                HERO_WORK *herow = GameGbl.klonoa->work;

                if (objw->bun1 == 1 && (!herow->yuka_hit || herow->movebox || (objw->reg0 & 0x200))) {
                    goto check_mode;
                }
                if ((rt_conw->flag & 0x20) && !OkGetKeyDoorStat(rt_conw->fdata)) {
                    goto check_mode;
                }
                if ((rt_conw->flag & 0x40) && (objw->reg0 & 1)) {
                    goto check_mode;
                }
                if (!(objw->reg0 & 0x200) && objw->bun1 == 1) {
                    switch (rt_conw->imuki) {
                        case 1:
                            if (!(herow->lvl & 0x2000)) {
                                goto check_mode;
                            }
                            break;
                        case 2:
                            if (!(herow->lvl & 0x8000)) {
                                goto check_mode;
                            }
                            break;
                        case 4:
                            if (!(herow->lvl & 0x4000)) {
                                goto check_mode;
                            }
                            break;
                        case 3:
                            if (!(herow->lvl & 0x1000)) {
                                goto check_mode;
                            }
                            break;
                    }
                }
                zone = rt_conw->nextst;
                if (rt_conw->flag & 0x10) {
                    sceVu0FVECTOR pos;
                    RT_WRK rtw;

                    GameGbl.wipe.rtn = rt_conw->ortn;
                    GameGbl.wipe.mcn = rt_conw->ortcnt << 12;
                    GameGbl.wipe.omuki = rt_conw->omuki;
                    GameGbl.wipe.flag = rt_conw->flag;
                    GameGbl.wipe.fdata = rt_conw->fdata;
                    GameGbl.reverse_cnt = 60.0f;
                    GameGbl.st_flag = rt_conw->flag;
                    if (rt_conw->flag & 8) {
                        GameGbl.st_height = rt_conw->oheight;
                    }
                    hSeKeyOn(0xC80C808A0C101L, NULL, 0);
                    sceVu0CopyVector(EffectParamObj.warpStartPos, objw->posi);
                    SetRouteNo(&rtw, GameGbl.wipe.rtn);
                    SetMichinori(&rtw, GameGbl.wipe.mcn);
                    MichiPosiXZ(&rtw, pos);
                    pos[1] = MichiPosiY(&rtw);
                    pos[3] = 1.0f;
                    sceVu0CopyVector(EffectParamObj.warpEndPos, pos);
                    TkAddEffect(7);
                } else {
                    GameGbl.wipe.rtn = rt_conw->ortn;
                    GameGbl.wipe.mcn = rt_conw->ortcnt << 12;
                    GameGbl.wipe.next_vision = zone;
                    GameGbl.wipe.outtime = 64;
                    GameGbl.wipe.imuki = rt_conw->imuki;
                    GameGbl.wipe.omuki = rt_conw->omuki;
                    GameGbl.wipe.flag = rt_conw->flag;
                    GameGbl.wipe.fdata = rt_conw->fdata;
                    GameGbl.st_flag = rt_conw->flag;
                    GameGbl.flag |= 0x20;
                    if (rt_conw->flag & 8) {
                        GameGbl.st_height = rt_conw->oheight;
                    }
                    if (!(GameGbl.wipe.flag & 2)) {
                        hGameAreaEnd(zone);
                    }
                    return zone;
                }
            }
        }
check_mode:
        if (rt_conw->mode == rcKLOMODE && rt_conw->irtn == rtn && abs(rt_conw->irtcnt - mcn) < 32) {
            OBJWORK *objw = GameGbl.klonoa;
            objw->bun1 = rt_conw->nextst;
            InitKlonoa(objw, rt_conw->imuki);
            break;
        }
        if (rt_conw->mode == rcZONEE) {
            break;
        }
        rt_conw++;
    }
    return 0;
}

s32 nkRtconnKloMode(RT_WRK *rtw, s32 *muki) {
    s32 area = GameGbl.vision & 255;
    s32 mode = 0;
    RT_CONN *rt_conw;

    if (area >= rtcon_area_max) {
        return 0;
    }
    rt_conw = rt_conn[area];
    while (1) {
        if (rt_conw->mode == rcKLOMODE && rt_conw->irtn == GetMichiNo(rtw->rtp) &&
            abs(rt_conw->irtcnt - (rtw->mcn >> 12)) < 32) {
            mode = rt_conw->nextst;
            *muki = rt_conw->imuki;
            break;
        }
        if (rt_conw->mode == rcZONEE) {
            break;
        }
        rt_conw++;
    }
    return mode;
}
