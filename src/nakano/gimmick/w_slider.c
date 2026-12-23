#include "nakano.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okzwk.h"

void klW_Slider(OBJWORK *objw, HERO_WORK *herow) {
    s32 vision;
    s32 rtn;
    s32 rtcnt;
    s32 flag = 0;
    s32 right, left;
    s32 sbspd;
    sceVu0FVECTOR efnor;
    sceVu0FVECTOR posi;

    vision = GameGbl.vision;
    rtn = objw->rtw.rtn;
    rtcnt = objw->rtw.mcn >> 12;
    if (vision == 0x700 && rtn == 2) {
        if (rtcnt > 2225 && rtcnt < 5693) {
            flag = 1;
        }
    }
    if (vision == 0x104 || vision == 0xD04) {
        if ((rtn == 3 && rtcnt > 976) || (rtn == 2 && rtcnt < 2224)) {
            flag = 1;
        }
    }
    if (vision == 0x607 && rtn == 2) {
        if (rtcnt > 848 && rtcnt < 2304) {
            flag = 2;
        }
    }

    if (flag < 2) {
        right = 0x2000;
        left = 0x8000;
    } else {
        right = 0x8000;
        left = 0x2000;
    }

    if (flag != 0) {
        if (herow->gimm_flag & 0x200) {
            if (herow->yuka_hit_buf == 0) {
                if (herow->se_id8 != -1) {
                    hSeKeyOff(herow->se_id8);
                    herow->se_id8 = -1;
                }
            } else {
                if (herow->se_id8 == -1) {
                    herow->se_id8 = hSeKeyOn(0x4B04B00DA08500, objw->posi, 0);
                }
                if ((SysGbl.irqc & 3) == 0) {
                    efnor[0] = 0.0f;
                    efnor[1] = 1.0f;
                    efnor[2] = 0.0f;
                    sceVu0CopyVector(posi, objw->posi);
                    posi[1] -= 8.0f;
                    abSetBoardEffectA(posi, efnor, 2);
                }
            }
            if (objw->bun0 == 11 || objw->bun0 == 1) {
                if (herow->lvl & right) {
                    sbspd = 0x5800;
                } else if (herow->lvl & left) {
                    sbspd = 0x3800;
                } else {
                    sbspd = 0x4954;
                }
            } else if (objw->bun0 == 20) {
                // Opposite input and no input give the same speed in this state.
                if (herow->lvl & right) {
                    sbspd = 0x1140;
                } else if (herow->lvl & left) {
                    sbspd = 0xC00;
                } else {
                    sbspd = 0xC00;
                }
            } else {
                if (herow->lvl & right) {
                    sbspd = 0x5800;
                } else if (herow->lvl & left) {
                    sbspd = 0x1800;
                } else {
                    sbspd = 0x4954;
                }
            }
        } else {
            sbspd = 0;
        }
        if (flag == 2) {
            sbspd = -sbspd;
        }
        herow->mispd = sbspd;
        if (!(herow->gimm_flag & 0x200)) {
            herow->gimm_flag |= 0x200;
        }
    } else {
        if (herow->gimm_flag & 0x200) {
            herow->gimm_flag &= ~0x200;
        }
        if (herow->se_id8 != -1) {
            hSeKeyOff(herow->se_id8);
            herow->se_id8 = -1;
        }
    }
}
