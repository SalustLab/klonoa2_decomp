#include "harada/hr_pbgm.h"
#include "harada/hr_pall.h"
#include "harada/hr_prm.h"
#include "hoshino/h_str.h"

static PTBGM ptbgm_table[PTSCENE_NUM] = {
    /* PTOPENING  */ { 0, 0, 0x01, 0},
    /* PT0100_S2  */ { 3, 0, 0x01, 0},
    /* PT0100_S0  */ { 1, 0, 0x11, 0},
    /* PT0100_S1  */ { 0, 0, 0x00, 0},
    /* PT0104_S0  */ { 0, 0, 0x08, 0},
    /* PT0104_S1  */ { 0, 0, 0x00, 0},
    /* PT4001_S0  */ { 0, 0, 0x00, 0},
    /* PT0204_S0  */ { 0, 0, 0x00, 0},
    /* PT0207_S0  */ { 0, 0, 0x01, 0},
    /* PT2100_S0  */ { 4, 0, 0x11, 0},
    /* PT2100_S1  */ { 2, 0, 0x01, 0},
    /* PT2100_S2  */ { 3, 0, 0x01, 0},
    /* PT4001_S1  */ { 0, 0, 0x00, 0},
    /* PT4002_S0  */ { 0, 0, 0x00, 0},
    /* PT0400_S1  */ { 1, 0, 0x11, 0},
    /* PT0403_S0  */ { 0, 0, 0x00, 0},
    /* PT040A_S0  */ { 1, 0, 0x11, 0},
    /* PT040A_S1  */ { 0, 0, 0x00, 0},
    /* PT040B_S0  */ { 2, 3, 0x11, 0},
    /* PT040B_S1  */ { 4, 0, 0x01, 0},
    /* PT040B_S2  */ { 4, 0, 0x01, 0},
    /* PT0500_S0  */ { 1, 0, 0x11, 0},
    /* PT0505_S2  */ { 0, 2, 0x10, 0},
    /* PT0505_S0  */ { 1, 0, 0x01, 0},
    /* PT0505_S1  */ { 1, 0, 0x01, 0},
    /* PT4002_S1  */ { 2, 0, 0x01, 0},
    /* PT4002_S2  */ { 1, 0, 0x01, 0},
    /* PT2201_S0  */ { 0, 0, 0x00, 0},
    /* PT4001_S2  */ { 0, 0, 0x00, 0},
    /* PTXXXX_S0  */ { 1, 0, 0x01, 0},
    /* PT0605_S0  */ { 1, 2, 0x11, 0},
    /* PT0605_S1  */ { 3, 0, 0x01, 0},
    /* PT0609_S0  */ { 0, 0, 0x00, 0},
    /* PT0706_S0  */ { 0, 0, 0x01, 0},
    /* PT20XX_S0  */ { 1, 0, 0x11, 0},
    /* PT20XX_S1  */ { 2, 0, 0x01, 0},
    /* PT08XX_S0  */ { 1, 0, 0x01, 0},
    /* PT0805_S0  */ { 0, 0, 0x00, 0},
    /* PT0706_S1  */ { 0, 0, 0x01, 0},
    /* PT4001_S3  */ { 0, 0, 0x00, 0},
    /* PT09XX_S0  */ { 0, 0, 0x00, 0},
    /* PT09XX_S1  */ {-1, 0, 0x01, 0},
    /* PT0908_S1  */ { 1, 0, 0x01, 0},
    /* PT1000_S0  */ { 1, 0, 0x11, 0},
    /* PT1004_S0  */ { 1, 0, 0x01, 0},
    /* PT1100_S0  */ { 1, 0, 0x11, 0},
    /* PT1111_S0  */ { 0, 0, 0x00, 0},
    /* PT20XX_S2  */ { 1, 0, 0x11, 0},
    /* PT20XX_S3  */ { 0, 4, 0x10, 0},
    /* PT20XX_S4  */ { 1, 0, 0x01, 0},
    /* PT4001_S4  */ { 2, 0, 0x01, 0},
    /* PT1200_S0  */ { 0, 0, 0x00, 0},
    /* PT1207_S0  */ { 0, 0, 0x00, 0},
    /* PT1207_S1  */ { 0, 0, 0x00, 0},
    /* PT1207_S2  */ { 0, 0, 0x01, 0},
    /* PT1304_S0  */ { 1, 0, 0x01, 0},
    /* PT1207_S3  */ { 0, 0, 0x01, 0},
    /* PT13XX_S0  */ { 2, 0, 0x01, 0},
    /* PT13XX_S1  */ { 1, 0, 0x01, 0},
    /* PT13XX_S2  */ { 1, 0, 0x01, 0},
    /* PT14XX_S0  */ { 2, 0, 0x11, 0},
    /* PT14XX_S1  */ { 0, 0, 0x20, 0},
    /* PT20XX_S5  */ { 1, 0, 0x11, 0},
    /* PT20XX_S6  */ { 2, 0, 0x09, 0},
    /* PT20XX_S7  */ { 0, 0, 0x00, 0},
    /* PT1502_S0  */ { 0, 0, 0x00, 0},
    /* PT1507_S0  */ { 0, 0, 0x00, 0},
    /* PT1507_S1  */ { 0, 0, 0x00, 0},
    /* PT1500_S0  */ { 0, 0, 0x00, 0},
    /* PT1502_S2  */ { 0, 0, 0x00, 0},
    /* PT1502_S1  */ { 0, 0, 0x00, 0},
    /* PT16XX_S0  */ { 1, 0, 0x11, 0},
    /* PT16XX_S1  */ { 0, 0, 0x20, 0},
    /* PT17XX_S0  */ { 1, 0, 0x11, 0},
    /* PT2XXX_S0  */ { 1, 0, 0x01, 0},
    /* PT2701_S0  */ { 2, 0, 0x11, 0},
    /* PT2XXX_S1  */ { 0, 3, 0x10, 0},
    /* PT2XXX_S2  */ {-1, 0, 0x01, 0},
    /* PT2XXX_S3  */ { 2, 0, 0x01, 0},
    /* PTENDING   */ { 2, 0, 0x01, 0},
    /* PTMOME_S0 through PT1908_S0 are zero. */
};

static PTBGM *ptb;
s32 hrpt_sbgm = 0;

s32 hr_ptchk_45(s32 id) {
    s32 var;

    var = id & 2 ? HRPSFG_CHK040B : HRPSFG_CHK0505 ;
    return pt_flagj_P(var);
}

void hr_pt_setBGM(HR_PSYS *ps, s16 bgm, s32 mode) {
    ps->reqbgm = bgm;
    if (mode == 0) {
        ps->flag |= 0x20000000;
    } else {
        ps->flag |= 0x10000000;
    }
}

void hr_pt_reqBGM(HR_PSYS *ps) {
    s32 mode;

    mode = ps->flag & 0x20000000 ? 0 : 2;
    ps->flag &= -0x30000001;
    hBgmChangeID(ps->reqbgm, mode);
}

void hr_ptbgm_init(HR_PSYS *ps) {
    s32 id;

    ps->reqbgm = -1;
    if (hrpt_id != -1 && hrpt_flag != 4) {
        ptb = &ptbgm_table[hrpt_id];
        if (ptb->flag & 1) {
            hr_pt_setBGM(ps, ptb->sbgm, 0);
        }
        return;
    }
}

void hr_ptbgm_end(HR_PSYS *ps, s32 mode) {
    s32 id;

    if (hrpt_id == -1 || hrpt_flag == 4) {
        return;
    }

    ptb = &ptbgm_table[hrpt_id];
    if (ptb->flag & 0xC) {
        id = ptb->flag & 8;
        hBgmChangeID(-1, id ? 0 : 2);
    } else if (ptb->flag & 0x10) {
        if (ps->reqbgm == -1 || ps->reqbgm != ptb->ebgm) {
            hBgmChangeID(ptb->ebgm, mode);
        }
    }
}
