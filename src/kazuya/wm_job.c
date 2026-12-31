#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "kazuya/obj_wmp.h"
#include "harada/hr_mapdr.h"
#include "nakano/camera.h"

typedef struct {
    sceVu0FVECTOR campos;
    sceVu0FVECTOR camrot;
    f32 camps;
    s16 buf[2][2];
    s16 cam_move;
    s16 wait;
} RTANM_INFO;

extern void kzOWM_Setup(s32 obj_no);
extern void kzOWM_Erase(s32 obj_no);
extern void kzOWM_Set_Pos(s32 obj_no, sceVu0FVECTOR pos);
extern void kzOST_Setup(s32 obj_no);
extern void kzOVO_Setup(s32 obj_no);
extern void kzOVO_Erase(s32 obj_no);
extern void kzWM_Init_AllPoints();
extern void kzWM_Init_AllRoutes();
extern void kzWM_Draw_AllPoints();
extern void kzWM_Draw_AllRoutes();
extern void kzWM_Get_Point_Pos(s32 point, sceVu0FVECTOR pos);
extern RTANM_INFO *kzWM_Get_RtAnmInfo(s32 no);
extern void kzWM_Set_Camera_Nml(CAM_WORK *cam, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 pers);
extern void kzWM_Set_Camera_Ref(CAM_WORK *cam, sceVu0FVECTOR ref);
extern void kzWM_Init_CameraIntpl(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 pers, s32 count);
extern s32 kzWM_Move_CameraIntpl();

void kzWM_Step_Job(s32 add) {
    wm_jobcnt += add;
}

void kzWM_Back_Job(s32 sub) {
    wm_jobcnt -= sub;
}

void kzWM_Change_Job() {
    if (wm_jobcnt_next0 >= 0) {
        if (wm_jobcnt_next0 < 20) {
            wm_jobcnt = wm_jobcnt_current = wm_jobcnt_next0;
            wm_jobcnt_next0 = wm_jobcnt_next1;
            wm_jobcnt_next1 = -1;
        }
    }
}

void kzWM_Call_Job() {
    if (wm_jobcnt_sub >= 0) {
        if (wm_jobcnt_sub < 20) {
            wm_jobcnt_ret = wm_jobcnt_current;
            wm_jobcnt = wm_jobcnt_sub;
            wm_jobcnt_sub = -1;
        }
    }
}

void kzWM_Return_Job() {
    if (wm_jobcnt_ret >= 0) {
        if (wm_jobcnt_ret < 20) {
            wm_jobcnt = wm_jobcnt_ret;
            wm_jobcnt_ret = -1;
        }
    }
}

void kzWM_Init_All() {
    wm_jobcnt = wm_jobcnt_current = 0;
    wm_jobcnt_next0 = wm_jobcnt_next1 = wm_jobcnt_sub = wm_jobcnt_ret = -1;
}

void kzWM_Job_Idle() {
}

void kzWM_Job_Main() {
    CAM_WORK tmp;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    CAM_WORK *cam = &GameGbl.cam;
    OBJ_WMP_INFO *obj = kzOWM_Get_Info(0);
    RTANM_INFO *rtainfo;

    if (wm_jobcnt == 1) {
        kzOWM_Setup(0);
        CamInit(cam);
        kzWM_Init_AllPoints();
        kzWM_Init_AllRoutes();
        kzWM_Get_Point_Pos(gamdat.point, pos);
        kzOWM_Set_Pos(0, pos);
        SETVEC(rot, 0.0f, 0.0f, 0.0f, 1.0f);
        kzOWM_Set_Rot(0, rot);
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 2) {
        kzWM_Set_Camera_Ref(cam, obj->pos);
    }
    if (wm_jobcnt == 3) {
        kzOWM_Erase(0);
        wm_jobcnt_next0 = 0;
        kzWM_Change_Job();
    }
    if (wm_jobcnt == 4) {
        rtainfo = kzWM_Get_RtAnmInfo(route_anime_no);
        kzWM_Set_Camera_Nml(&tmp, rtainfo->campos, rtainfo->camrot, rtainfo->camps);
        kzWM_Init_CameraIntpl(tmp.posi, tmp.ang, tmp.scr_z, rtainfo->cam_move);
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 5 && kzWM_Move_CameraIntpl()) {
        kzWM_Step_Job(1);
    }
    CamCalMatrix(cam);
    kzWM_Draw_AllPoints();
    kzWM_Draw_AllRoutes();
}

// Shared by steps 7 and 9 at 0x0018932C and 0x00189368.
static RTANM_INFO *D_3FC444;

void kzWM_Job_RouteAnime() {
    CAM_WORK tmp;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    CAM_WORK *cam = &GameGbl.cam;
    OBJ_WMP_INFO *obj = kzOWM_Get_Info(0);

    if (wm_jobcnt == 7) {
        D_3FC444 = kzWM_Get_RtAnmInfo(route_anime_no);
        kzWM_Set_Camera_Nml(cam, D_3FC444->campos, D_3FC444->camrot, D_3FC444->camps);
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 9) {
        kzWM_Set_Camera_Ref(&tmp, obj->pos);
        kzWM_Init_CameraIntpl(tmp.posi, tmp.ang, tmp.scr_z, D_3FC444->cam_move);
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 10 && kzWM_Move_CameraIntpl()) {
        kzWM_Step_Job(1);
    }
    CamCalMatrix(cam);
    kzWM_Draw_AllPoints();
    kzWM_Draw_AllRoutes();
}

void kzWM_Job_Status() {
    sceVu0FMATRIX mat;
    sceVu0FVECTOR fv;
    s32 i;
    s32 last_doll = 0;
    static s32 rack_mode = 2;
    static VPOINFO *vpo = NULL;
    static VPOINFO *vpo1 = NULL;
    static VPOINFO *vpo2 = NULL;
    static s32 rack_vpo[4] = { 2, 3, 4, 5 };
    static sceVu0FVECTOR campos[4] = {
        { -77.0f, -166.0f, -860.0f, 1500.0f },
        { -77.0f, -145.0f, -860.0f, 1500.0f },
        { -77.0f, -124.0f, -860.0f, 1500.0f },
        { -77.0f, -103.0f, -860.0f, 1500.0f }
    };
    static s32 obj_array[16] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16
    };

    if (wm_jobcnt == 12) {
        for (i = 0; i < 16; i++) {
            if (gamdat.stg_mmd[i] >= 6) {
                kzOST_Setup(obj_array[i]);
                last_doll = i;
            }
        }
        if (last_doll < 4) {
            rack_mode = 0;
        } else if (last_doll < 8) {
            rack_mode = 1;
        } else if (last_doll < 12) {
            rack_mode = 2;
        } else {
            rack_mode = 3;
        }
        CamInit(&GameGbl.cam);
        GameGbl.cam.posi[0] = campos[rack_mode][0];
        GameGbl.cam.posi[1] = campos[rack_mode][1];
        GameGbl.cam.posi[2] = campos[rack_mode][2];
        GameGbl.cam.scr_z = campos[rack_mode][3];
        vpo = hrget_vpoinfo(rack_vpo[rack_mode]);
        if (gamdat.clear & 0x20000000) {
            vpo1 = hrget_vpoinfo(6);
        } else {
            vpo1 = NULL;
        }
        if (gamdat.clear & 0x40000000) {
            vpo2 = hrget_vpoinfo(7);
        } else {
            vpo2 = NULL;
        }
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 13) {
        CamCalMatrix(&GameGbl.cam);
        sceVu0UnitMatrix(mat);
        SETVEC(fv, 0.0f, 0.0f, 0.0f, 1.0f);
        sceVu0TransMatrix(mat, mat, fv);
        sceVu0MulMatrix(mat, GameGbl.wsm, mat);
        if (vpo != NULL) {
            hrDrawVpoi(mat, vpo, 0);
        }
        if (vpo1 != NULL) {
            hrDrawVpoi(mat, vpo1, 0);
        }
        if (vpo2 != NULL) {
            hrDrawVpoi(mat, vpo2, 0);
        }
    }
}

void kzWM_Job_MomTop() {
    if (wm_jobcnt == 14) {
        kzOST_Setup(0);
        CamInit(&GameGbl.cam);
        GameGbl.cam.posi[0] = -10.0f;
        GameGbl.cam.posi[1] = -20.0f;
        GameGbl.cam.posi[2] = -661.661f;
        GameGbl.cam.ang[0] = -0.21f;
        GameGbl.cam.ang[1] = 0.03f;
        GameGbl.cam.scr_z = 480.0f;
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 15) {
        CamCalMatrix(&GameGbl.cam);
    }
}

void kzWM_Job_VisionOver() {
    if (wm_jobcnt == 16) {
        kzOVO_Setup(0);
        CamInit(&GameGbl.cam);
        GameGbl.cam.posi[0] = 0.0f;
        GameGbl.cam.posi[1] = -60.0f;
        GameGbl.cam.posi[2] = -200.0f;
        kzWM_Step_Job(1);
    }
    if (wm_jobcnt == 17) {
        CamCalMatrix(&GameGbl.cam);
    }
    if (wm_jobcnt == 18) {
        kzOVO_Erase(0);
        wm_jobcnt_next0 = 0;
        kzWM_Change_Job();
    }
}

void (*kzWorldMapJobTbl[])() = {
    kzWM_Job_Idle,
    kzWM_Job_Main, kzWM_Job_Main, kzWM_Job_Main,
    kzWM_Job_Main, kzWM_Job_Main, kzWM_Job_Main,
    kzWM_Job_RouteAnime, kzWM_Job_RouteAnime, kzWM_Job_RouteAnime,
    kzWM_Job_RouteAnime, kzWM_Job_RouteAnime,
    kzWM_Job_Status, kzWM_Job_Status,
    kzWM_Job_MomTop, kzWM_Job_MomTop,
    kzWM_Job_VisionOver, kzWM_Job_VisionOver, kzWM_Job_VisionOver,
    NULL
};
