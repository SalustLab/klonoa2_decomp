#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "kazuya/obj_wmp.h"
#include "hoshino/h_gamesnd.h"

extern void kzTD_Step_Job(s32 add);
extern POINT_INFO *kzWM_Get_PointInfo(s32 point);

s32 mmh_puppet_scene = -1;

static void kz_Pnt_Event_Step_Job_Normal(s32 *flag, s32 *arg) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(0);
    sceVu0FVECTOR rot;

    *flag = 1;
    *arg = -1;
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    rot[3] = 1.0f;
    kzOWM_Set_Rot(0, rot);
    kzOWM_Set_ActIp(0, info->act_decide);
    kzTD_Step_Job(5);
    hSeKeyOn(0xC80C80CA20204L, NULL, 0);
}

static void kz_Pnt_Event_Step_Job_Puppet(s32 *flag, s32 *arg) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(0);
    sceVu0FVECTOR rot;

    *flag = 1;
    *arg = -1;
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    rot[3] = 1.0f;
    kzOWM_Set_Rot(0, rot);
    kzOWM_Set_ActIp(0, info->act_decide);
    kzTD_Step_Job(5);
    hSeKeyOn(0xC80C80CA20204L, NULL, 0);
}

static void kz_Pnt_Event_Step_Job_Select(s32 *flag, s32 *arg) {
    kzTD_Step_Job(2);
    hSeKeyOn(0x4B04B05CA00401L, NULL, 0);
}

static void kz_Pnt_Event_Step_Job_Warp(s32 *flag, s32 *arg) {
    *flag = 1;
    *arg = point_vision;
    kzTD_Step_Job(4);
    hSeKeyOn(0xC80C80CA0EB00L, NULL, 0);
}

static s32 kz_Pnt_Event_Bugji(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BUGJI);

    if ((s8)gamdat.pnt_kind[POINT_BUGJI] == 2) {
        if (!(gamdat.clear & 2)) {
            clear_event_no = 1;
        } else if (!(gamdat.clear & 0x10)) {
            clear_event_no = 4;
        } else if (!(gamdat.clear & 0x200)) {
            clear_event_no = 9;
        } else if (!(gamdat.clear & 0x8000)) {
            clear_event_no = 15;
        } else {
            clear_event_no = 20;
        }
        point_vision = info->vision[0];
        kz_Pnt_Event_Step_Job_Puppet(flag, arg);
    }
    return -1;
}

static s32 kz_Pnt_Event_Stg_01(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_01);

    if (!(gamdat.clear & 0x400000)) {
        s32 index = (s32)(gamdat.clear >> 21) & 1;

        clear_event_no = info->clr_ev[index];
        point_vision = info->vision[index];
        kz_Pnt_Event_Step_Job_Normal(flag, arg);
        return -1;
    }
    kz_Pnt_Event_Step_Job_Select(flag, arg);
    return 20;
}

static s32 kz_Pnt_Event_Stg_02(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_02);

    if (!(gamdat.clear & 0x200000)) {
        s32 index = (s32)(gamdat.clear >> 20) & 1;

        clear_event_no = info->clr_ev[index];
        point_vision = info->vision[index];
        kz_Pnt_Event_Step_Job_Normal(flag, arg);
        return -1;
    }
    kz_Pnt_Event_Step_Job_Select(flag, arg);
    return 21;
}

static s32 kz_Pnt_Event_Stg_04(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_04);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_05(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_05);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_06(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_06);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_07(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_07);

    if (!(gamdat.clear & 0x4000)) {
        s32 index = (s32)(gamdat.clear >> 13) & 1;

        clear_event_no = info->clr_ev[index];
        point_vision = info->vision[index];
        kz_Pnt_Event_Step_Job_Normal(flag, arg);
        return -1;
    }
    kz_Pnt_Event_Step_Job_Select(flag, arg);
    return 22;
}

static s32 kz_Pnt_Event_Stg_09(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_09);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_10(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_10);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_11(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_11);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_14(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_14);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_15(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_15);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_16(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_16);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_17(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_17);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Boss_1(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_1);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Boss_2(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_2);

    if ((s8)gamdat.pnt_kind[POINT_BOSS_2] == 2) {
        clear_event_no = info->clr_ev[0];
        point_vision = info->vision[0];
        kz_Pnt_Event_Step_Job_Puppet(flag, arg);
    } else if ((gamdat.clear & 0xC0) == 0xC0) {
        clear_event_no = info->clr_ev[1];
        point_vision = info->vision[1];
        kz_Pnt_Event_Step_Job_Normal(flag, arg);
    }
    return -1;
}

static s32 kz_Pnt_Event_Boss_3(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_3);

    if ((s8)gamdat.pnt_kind[POINT_BOSS_3] == 2) {
        clear_event_no = info->clr_ev[0];
        point_vision = info->vision[0];
        kz_Pnt_Event_Step_Job_Puppet(flag, arg);
    } else if ((gamdat.clear & 0x1800) == 0x1800) {
        clear_event_no = info->clr_ev[1];
        point_vision = info->vision[1];
        kz_Pnt_Event_Step_Job_Normal(flag, arg);
    }
    return -1;
}

static s32 kz_Pnt_Event_Boss_4(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_4);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Boss_5(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_5);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Boss_6(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_BOSS_6);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

void func_0017B178(void) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_MOMMET);

    mmh_puppet_scene = -1;
    if (!(gamdat.clear & 0x80000000UL)) {
        mmh_puppet_scene = 0;
    } else if (!(gamdat.clear & 0x100000000UL) && kz_Get_FinishedDolls() >= 6) {
        mmh_puppet_scene = 1;
    } else if (!(gamdat.clear & 0x200000000UL) && kz_Get_FinishedDolls() >= 16) {
        mmh_puppet_scene = 2;
    } else if (!(gamdat.clear & 0x400000000UL) && (gamdat.clear & 0x60000000)) {
        mmh_puppet_scene = 3;
        gamdat.clear |= 0x400000000UL;
    } else if ((gamdat.clear & 0x860000000UL) == 0x60000000) {
        mmh_puppet_scene = 4;
        gamdat.clear |= 0x800000000UL;
    }
    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
}

static s32 kz_Pnt_Event_Mommet(s32 *flag, s32 *arg) {
    func_0017B178();
    kz_Pnt_Event_Step_Job_Puppet(flag, arg);
    return -1;
}

void func_0017B300(void) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_EX1);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
}

static s32 kz_Pnt_Event_Stg_Ex1(s32 *flag, s32 *arg) {
    func_0017B300();
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

void func_0017B370(void) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_STG_EX2);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
}

static s32 kz_Pnt_Event_Stg_Ex2(s32 *flag, s32 *arg) {
    func_0017B370();
    kz_Pnt_Event_Step_Job_Normal(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_Warp1(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_WARP1);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Warp(flag, arg);
    return -1;
}

static s32 kz_Pnt_Event_Stg_Warp2(s32 *flag, s32 *arg) {
    POINT_INFO *info = kzWM_Get_PointInfo(POINT_WARP2);

    clear_event_no = info->clr_ev[0];
    point_vision = info->vision[0];
    kz_Pnt_Event_Step_Job_Warp(flag, arg);
    return -1;
}

s32 (*kzPointEventTbl[POINT_NUM])(s32 *, s32 *) = {
    kz_Pnt_Event_Bugji,
    kz_Pnt_Event_Stg_01,
    kz_Pnt_Event_Stg_02,
    kz_Pnt_Event_Stg_04,
    kz_Pnt_Event_Stg_05,
    kz_Pnt_Event_Stg_06,
    kz_Pnt_Event_Stg_07,
    kz_Pnt_Event_Stg_09,
    kz_Pnt_Event_Stg_10,
    kz_Pnt_Event_Stg_11,
    kz_Pnt_Event_Stg_14,
    kz_Pnt_Event_Stg_15,
    kz_Pnt_Event_Stg_16,
    kz_Pnt_Event_Stg_17,
    kz_Pnt_Event_Boss_1,
    kz_Pnt_Event_Boss_2,
    kz_Pnt_Event_Boss_3,
    kz_Pnt_Event_Boss_4,
    kz_Pnt_Event_Boss_5,
    kz_Pnt_Event_Boss_6,
    kz_Pnt_Event_Mommet,
    kz_Pnt_Event_Stg_Ex1,
    kz_Pnt_Event_Stg_Ex2,
    kz_Pnt_Event_Stg_Warp1,
    kz_Pnt_Event_Stg_Warp2,
};

s32 kz_Exec_Point_Event(s32 *flag, s32 *arg) {
    return kzPointEventTbl[gamdat.point](flag, arg);
}
