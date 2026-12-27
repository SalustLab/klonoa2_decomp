#include "kazuya/bios.h"
#include "kazuya/cvar.h"

extern s32 ClearStrings[31];
extern void (*kzClearEventTbl[32])(void);

static void SetPK(s32 point, s32 kind) {
    gamdat.pnt_kind[point] = kind;
}

static void SetCS(s32 index) {
    gamdat.clear_string = ClearStrings[index];
}

static void kz_Clr_Event_Stg_01(void) {
    wmap_start_act_flag = 1;
    if (!(s32)(gamdat.clear & 0x1)) {
        SetCS(1);
        SetPK(0, 2);
        SetPK(1, 1);
        route_anime_no = 0;
        gamdat.clear |= 0x1;
    }
}

static void kz_Clr_Event_Ppt_Bg1(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x2)) {
        SetCS(2);
        SetPK(0, 3);
        SetPK(2, 0);
        route_anime_no = 1;
        gamdat.clear |= 0x2;
    }
}

static void kz_Clr_Event_Stg_02(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x4)) {
        SetCS(3);
        SetPK(2, 1);
        SetPK(14, 0);
        route_anime_no = 2;
        gamdat.clear |= 0x4;
    }
}

static void kz_Clr_Event_Boss_1(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x8)) {
        SetCS(4);
        SetPK(0, 2);
        SetPK(14, 1);
        route_anime_no = 3;
        gamdat.clear |= 0x8;
    }
}

static void kz_Clr_Event_Ppt_Bg2(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x10)) {
        SetCS(5);
        SetPK(0, 3);
        SetPK(15, 2);
        route_anime_no = 4;
        gamdat.clear |= 0x10;
    }
}

static void kz_Clr_Event_Ppt_Joy(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x20)) {
        SetCS(6);
        SetPK(15, 3);
        SetPK(3, 0);
        SetPK(4, 0);
        route_anime_no = 5;
        gamdat.clear |= 0x20;
    }
}

static void kz_Clr_Event_Stg_04(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x40)) {
        SetCS(7);
        SetPK(3, 1);
        if (gamdat.clear & 0x80) {
            SetPK(15, 0);
            route_anime_no = 6;
        } else {
            route_anime_no = -1;
        }
        gamdat.clear |= 0x40;
    }
}

static void kz_Clr_Event_Stg_05(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x80)) {
        SetCS(8);
        SetPK(4, 1);
        if (gamdat.clear & 0x40) {
            gamdat.diverge |= 1;
            SetPK(15, 0);
            route_anime_no = 7;
        } else {
            route_anime_no = -1;
        }
        gamdat.clear |= 0x80;
    }
}

static void kz_Clr_Event_Boss_2(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x100)) {
        SetCS(9);
        SetPK(0, 2);
        SetPK(15, 1);
        SetPK(20, 4);
        route_anime_no = 8;
        gamdat.clear |= 0x100;
    }
}

static void kz_Clr_Event_Ppt_Bg3(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x200)) {
        SetCS(10);
        SetPK(0, 3);
        SetPK(16, 2);
        route_anime_no = 9;
        gamdat.clear |= 0x200;
    }
}

static void kz_Clr_Event_Ppt_Bor(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x400)) {
        SetCS(11);
        SetPK(16, 3);
        SetPK(5, 0);
        SetPK(6, 0);
        route_anime_no = 10;
        gamdat.clear |= 0x400;
    }
}

static void kz_Clr_Event_Stg_06(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x800)) {
        SetCS(12);
        SetPK(5, 1);
        if (gamdat.clear & 0x1000) {
            SetPK(16, 0);
            route_anime_no = 11;
        } else {
            route_anime_no = -1;
        }
        gamdat.clear |= 0x800;
    }
}

static void kz_Clr_Event_Stg_07(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x1000)) {
        SetCS(13);
        SetPK(6, 1);
        if (gamdat.clear & 0x800) {
            gamdat.diverge |= 2;
            SetPK(16, 0);
            route_anime_no = 12;
        } else {
            route_anime_no = -1;
        }
        gamdat.clear |= 0x1000;
    }
}

static void kz_Clr_Event_Boss_3(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x2000)) {
        SetCS(14);
        SetPK(16, 1);
        SetPK(6, 0);
        route_anime_no = 13;
        gamdat.clear |= 0x2000;
    }
}

static void kz_Clr_Event_Stg_08(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x4000)) {
        SetCS(15);
        SetPK(0, 2);
        SetPK(6, 1);
        route_anime_no = 14;
        gamdat.clear |= 0x4000;
    }
}

static void kz_Clr_Event_Ppt_Bg4(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x8000)) {
        SetCS(16);
        SetPK(0, 3);
        SetPK(7, 0);
        route_anime_no = 15;
        gamdat.clear |= 0x8000;
    }
}

static void kz_Clr_Event_Stg_09(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x10000)) {
        SetCS(17);
        SetPK(7, 1);
        SetPK(8, 0);
        route_anime_no = 16;
        gamdat.clear |= 0x10000;
    }
}

static void kz_Clr_Event_Stg_10(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x20000)) {
        SetCS(18);
        SetPK(8, 1);
        SetPK(9, 0);
        route_anime_no = 17;
        gamdat.clear |= 0x20000;
    }
}

static void kz_Clr_Event_Stg_11(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x40000)) {
        SetCS(19);
        SetPK(9, 1);
        SetPK(17, 0);
        route_anime_no = 18;
        gamdat.clear |= 0x40000;
    }
}

static void kz_Clr_Event_Boss_4(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x80000)) {
        SetCS(20);
        SetPK(0, 2);
        SetPK(17, 1);
        route_anime_no = 19;
        gamdat.clear |= 0x80000;
    }
}

static void kz_Clr_Event_Ppt_Bg5(void) {
    wmap_start_act_flag = 0;
    if (!(gamdat.clear & 0x100000)) {
        SetCS(21);
        SetPK(0, 3);
        SetPK(2, 0);
        route_anime_no = 20;
        gamdat.clear |= 0x100000;
    }
}

static void kz_Clr_Event_Stg_12(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x200000)) {
        SetCS(22);
        SetPK(1, 0);
        SetPK(2, 1);
        route_anime_no = 21;
        gamdat.clear |= 0x200000;
    }
}

static void kz_Clr_Event_Stg_13(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x400000)) {
        SetCS(23);
        SetPK(1, 1);
        SetPK(10, 0);
        route_anime_no = 22;
        gamdat.clear |= 0x400000;
    }
}

static void kz_Clr_Event_Stg_14(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x800000)) {
        SetCS(24);
        SetPK(10, 1);
        SetPK(18, 0);
        route_anime_no = 23;
        gamdat.clear |= 0x800000;
    }
}

static void kz_Clr_Event_Boss_5(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x1000000)) {
        SetCS(25);
        SetPK(18, 1);
        SetPK(11, 0);
        route_anime_no = 24;
        gamdat.clear |= 0x1000000;
    }
}

static void kz_Clr_Event_Stg_15(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x2000000)) {
        SetCS(26);
        SetPK(11, 1);
        SetPK(23, 5);
        SetPK(24, 5);
        SetPK(12, 0);
        route_anime_no = 25;
        gamdat.clear |= 0x2000000;
    }
}

static void kz_Clr_Event_Stg_16(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x4000000)) {
        SetCS(27);
        SetPK(12, 1);
        SetPK(13, 0);
        route_anime_no = 26;
        gamdat.clear |= 0x4000000;
    }
}

static void kz_Clr_Event_Stg_17(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x8000000)) {
        SetCS(28);
        SetPK(13, 1);
        SetPK(19, 0);
        route_anime_no = 27;
        gamdat.clear |= 0x8000000;
    }
}

static void kz_Clr_Event_Boss_6(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x10000000)) {
        if (gamdat.clear & 0x1000000000ULL) {
            SetCS(30);
        } else {
            SetCS(29);
        }
        SetPK(19, 1);
        route_anime_no = -1;
        gamdat.point = 20;
        gamdat.clear |= 0x10000000;
    }
}

static void kz_Clr_Event_Mommet(void) {
    wmap_start_act_flag = 0;
    route_anime_no = -1;
    if (!(gamdat.clear & 0x80000000ULL)) {
        gamdat.clear |= 0x80000000ULL;
    } else if (!(gamdat.clear & 0x100000000ULL) && kz_Get_FinishedDolls() >= 6) {
        gamdat.clear |= 0x100000000ULL;
        gamdat.pnt_kind[21] = 0;
        route_anime_no = 28;
    } else if (!(gamdat.clear & 0x200000000ULL) && kz_Get_FinishedDolls() >= 16) {
        gamdat.clear |= 0x200000000ULL;
        gamdat.pnt_kind[22] = 0;
        route_anime_no = 29;
    }
}

static void kz_Clr_Event_Stg_Ex1(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x20000000)) {
        SetPK(21, 1);
        route_anime_no = -1;
        gamdat.clear |= 0x20000000;
    }
}

static void kz_Clr_Event_Stg_Ex2(void) {
    wmap_start_act_flag = 1;
    if (!(gamdat.clear & 0x40000000)) {
        SetPK(22, 1);
        route_anime_no = -1;
        gamdat.clear |= 0x40000000;
    }
}

void kz_Exec_Clear_Event(void) {
    if (clear_event_no >= 0) {
        kzClearEventTbl[clear_event_no]();
        clear_event_no = -1;
    }
}
