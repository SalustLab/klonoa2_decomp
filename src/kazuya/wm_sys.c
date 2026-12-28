#include "kazuya/bios.h"
#include "kazuya/cvar.h"
#include "harada/hr_mapdr.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/k_math.h"
#include "nakano/route.h"

extern sceVu0FVECTOR SrcCamPos;
extern sceVu0FVECTOR SrcCamRot;
extern sceVu0FVECTOR DstCamPos;
extern sceVu0FVECTOR DstCamRot;
extern f32 SrcCamPers;
extern f32 DstCamPers;
extern s32 IntplCount;
extern s32 IntplCountMax;

void kzWM_Load_FlickerClut() {
    static KZCOLOR red0 = {233, 0, 0, 128};
    static KZCOLOR red1 = {255, 114, 114, 128};
    static KZCOLOR pink0 = {255, 126, 126, 128};
    static KZCOLOR pink1 = {255, 195, 195, 128};
    static KZCOLOR orange0 = {255, 80, 0, 128};
    static KZCOLOR orange1 = {255, 245, 75, 128};
    static KZCOLOR yellow0 = {255, 130, 0, 128};
    static KZCOLOR yellow1 = {255, 255, 130, 128};
    static s32 count = 0;
    KZCOLOR red, pink, orange, yellow;
    f32 t;

    if (++count >= 20) {
        count = -20;
    }
    t = (_sin(count * M_PIf / 20.0f) + 1.0f) * 0.5f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    kz_Intpl_Color(t, &red, &red1, &red0);
    kz_Intpl_Color(t, &pink, &pink1, &pink0);
    kz_Intpl_Color(t, &orange, &orange1, &orange0);
    kz_Intpl_Color(t, &yellow, &yellow1, &yellow0);
    kz_Set_DrawPixel(0x3360, 0, 0, &red, &pink);
    kz_Set_DrawPixel(0x3364, 0, 0, &orange, &yellow);
}

void kzWM_Set_Camera_Nml(CAM_WORK *cam, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 pers) {
    cam->posi[0] = pos[0];
    cam->posi[1] = pos[1];
    cam->posi[2] = pos[2];
    cam->ang[0] = rot[0];
    cam->ang[1] = rot[1];
    cam->ang[2] = rot[2];
    cam->scr_z = pers;
    FlushCache(WRITEBACK_DCACHE);
}

void kzWM_Set_Camera_Ref(CAM_WORK *cam, sceVu0FVECTOR ref) {
    cam->posi[0] = ref[0] + 0.0f;
    cam->posi[1] = ref[1] + -607.0f;
    cam->posi[2] = ref[2] + -561.0f;
    cam->ang[0] = 0.82f;
    cam->ang[1] = 0.0f;
    cam->ang[2] = 0.0f;
    cam->scr_z = 688.0f;
    FlushCache(WRITEBACK_DCACHE);
}

void kzWM_Init_CameraIntpl(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 pers, s32 count) {
    CAM_WORK *cam = &GameGbl.cam;

    SETVEC(SrcCamPos, cam->posi[0], cam->posi[1], cam->posi[2], cam->posi[3]);
    SETVEC(SrcCamRot, cam->ang[0], cam->ang[1], cam->ang[2], cam->ang[3]);
    SrcCamPers = cam->scr_z;
    SETVEC(DstCamPos, pos[0], pos[1], pos[2], pos[3]);
    SETVEC(DstCamRot, rot[0], rot[1], rot[2], rot[3]);
    DstCamPers = pers;
    IntplCountMax = count > 0 ? count : 1;
    IntplCount = 0;
    FlushCache(WRITEBACK_DCACHE);
}

s32 kzWM_Move_CameraIntpl() {
    CAM_WORK *cam = &GameGbl.cam;
    f32 t;

    if (IntplCount >= IntplCountMax) {
        return 1;
    }
    t = (f32)++IntplCount / IntplCountMax;
    if (t > 1.0f) {
        t = 1.0f;
    }
    sceVu0InterVectorXYZ(cam->posi, DstCamPos, SrcCamPos, t);
    sceVu0InterVectorXYZ(cam->ang, DstCamRot, SrcCamRot, t);
    cam->scr_z = t * DstCamPers + (1.0f - t) * SrcCamPers;
    FlushCache(WRITEBACK_DCACHE);
    return 0;
}

typedef struct {
    VPOINFO *vpo;
    s8 id;
    s8 count;
    s8 point[2];
} ROUTE_INFO;

typedef struct {
    sceVu0FVECTOR campos;
    sceVu0FVECTOR camrot;
    f32 camps;
    s16 buf[2][2];
    s16 cam_move;
    s16 wait;
} RTANM_INFO;

extern POINT_INFO *Points[25];
extern ROUTE_INFO *Routes[23];
extern RTANM_INFO *RouteAnimes[30];
extern s8 kzWM_Draw_AllPoints_point_lnt[];
extern s8 kzWM_Draw_AllPoints_point_fpn[];
extern s8 kzWM_Draw_AllRoutes_route_lnt[];
extern s8 kzWM_Draw_AllRoutes_route_fpn[];

s8 kzWM_Get_Neighbor_Route(s32 point, s32 dir);
s32 kzWM_Get_RouteIndex(s32 route);

POINT_INFO *kzWM_Get_PointInfo(s32 point) {
    return Points[point];
}

void kzWM_Init_Point(s32 point) {
    POINT_INFO *info = kzWM_Get_PointInfo(point);

    info->vpo = hrget_vpoinfo(0);
}

void kzWM_Draw_Point(s32 point) {
    POINT_INFO *info = kzWM_Get_PointInfo(point);
    s32 idx = (s8)gamdat.pnt_kind[point];
    sceVu0FMATRIX mat;
    sceVu0FVECTOR pos;

    if (idx >= 0) {
        sceVu0UnitMatrix(mat);
        SETVEC(pos, (*info->pos)[0], (*info->pos)[1], (*info->pos)[2], 1.0f);
        sceVu0TransMatrix(mat, mat, pos);
        sceVu0MulMatrix(mat, GameGbl.wsm, mat);
        hrDrawVpoi(mat, info->vpo, idx);
    }
}

void kzWM_Init_AllPoints(void) {
    s32 i;

    for (i = 0; i < POINT_NUM; i++) {
        kzWM_Init_Point(i);
    }
}

void kzWM_Draw_AllPoints(void) {
    s8 *list;
    s32 i = 0;

    kzWM_Load_FlickerClut();
    if (GameGbl.vision != 0x2205) {
        list = kzWM_Draw_AllPoints_point_lnt;
    } else {
        list = kzWM_Draw_AllPoints_point_fpn;
    }
    for (; list[i] >= 0; i++) {
        kzWM_Draw_Point(list[i]);
    }
}

void kzWM_Get_Point_Pos(s32 point, sceVu0FVECTOR pos) {
    POINT_INFO *info = kzWM_Get_PointInfo(point);
    s32 dir;
    s32 route;
    RT_WRK rtw;

    for (dir = 0; dir < 4; dir++) {
        route = kzWM_Get_Neighbor_Route(point, dir);
        if (route >= 0) {
            break;
        }
    }
    if (route < 0) {
        SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        SetRouteNo(&rtw, route);
        SetMichinori(&rtw, 0);
        MichiPosi(&rtw, pos);
    }
}

s8 kzWM_Get_Neighbor_Point(s32 point, s32 dir) {
    POINT_INFO *info = kzWM_Get_PointInfo(point);
    s8 next = (s8)info->neighbor_point[dir];

    if (next < 0) {
        return -1;
    }
    if ((s8)gamdat.pnt_kind[next] == -1) {
        return -1;
    }
    return next;
}

s8 kzWM_Get_Neighbor_Route(s32 point, s32 dir) {
    POINT_INFO *info = kzWM_Get_PointInfo(point);
    s8 route = (s8)info->neighbor_route[dir];

    if (route >= 0) {
        return route;
    }
    return -1;
}

s32 kzWM_Move_Point_To_Point(void) {
    s32 dir = -1;
    s32 point, route;

    if (pPAD_LVL_UP(kpd0)) {
        dir = 0;
    }
    if (pPAD_LVL_DOWN(kpd0)) {
        dir = 1;
    }
    if (pPAD_LVL_LEFT(kpd0)) {
        dir = 2;
    }
    if (pPAD_LVL_RIGHT(kpd0)) {
        dir = 3;
    }
    if (dir < 0) {
        return -1;
    }
    point = kzWM_Get_Neighbor_Point(gamdat.point, dir);
    route = kzWM_Get_Neighbor_Route(gamdat.point, dir);
    if (point >= 0) {
        gamdat.point = point;
    } else {
        route = -1;
    }
    return route;
}

ROUTE_INFO *kzWM_Get_RouteInfo(s32 route) {
    return Routes[route];
}

void kzWM_Init_Route(s32 route) {
    ROUTE_INFO *info = kzWM_Get_RouteInfo(route);

    info->vpo = hrget_vpoinfo(info->id);
}

void kzWM_Draw_Route(s32 route, s32 idx) {
    ROUTE_INFO *info = kzWM_Get_RouteInfo(route);
    sceVu0FMATRIX mat;
    sceVu0FVECTOR pos;
    s32 point0 = info->point[0];
    s32 point1 = info->point[1];

    if ((s8)gamdat.pnt_kind[point0] == -1 || (s8)gamdat.pnt_kind[point1] == -1) {
        return;
    }
    sceVu0UnitMatrix(mat);
    SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    sceVu0TransMatrix(mat, mat, pos);
    sceVu0MulMatrix(mat, GameGbl.wsm, mat);
    hrDrawVpoi(mat, info->vpo, idx);
}

void kzWM_Init_AllRoutes(void) {
    s32 i;

    for (i = 0; i < 23; i++) {
        kzWM_Init_Route(i);
    }
}

void kzWM_Draw_AllRoutes(void) {
    s8 *list;
    s32 i = 0, j, idx;

    if (GameGbl.vision != 0x2205) {
        list = kzWM_Draw_AllRoutes_route_lnt;
    } else {
        list = kzWM_Draw_AllRoutes_route_fpn;
    }
    for (; list[i] >= 0; i++) {
        idx = kzWM_Get_RouteIndex(list[i]);
        if (idx < 0) {
            continue;
        }
        if (idx == 0) {
            kzWM_Draw_Route(list[i], 0);
        } else {
            for (j = 1; j <= idx; j++) {
                kzWM_Draw_Route(list[i], j);
            }
        }
    }
}

RTANM_INFO *kzWM_Get_RtAnmInfo(s32 no) {
    if (no < 0) {
        return NULL;
    }
    return RouteAnimes[no];
}

s32 kzWM_Get_RouteIndex(s32 route) {
    s32 i;
    RTANM_INFO *info;

    if (route_anime_no == -1) {
        return 0;
    }
    info = kzWM_Get_RtAnmInfo(route_anime_no);
    for (i = 0; i < 2; i++) {
        if (info->buf[i][0] >= 0 && info->buf[i][0] == route) {
            return info->buf[i][1];
        }
    }
    return 0;
}

s32 func_0018A828(void) {
    s32 i;
    RTANM_INFO *info;

    if (route_anime_no == -1) {
        return 1;
    }
    info = kzWM_Get_RtAnmInfo(route_anime_no);
    for (i = 0; i < 2; i++) {
        if (info->buf[i][0] >= 0) {
            return 0;
        }
    }
    return 1;
}

void kzWM_Init_RouteAnime(void) {
    s32 i;
    RTANM_INFO *info;

    if (route_anime_no != -1) {
        info = kzWM_Get_RtAnmInfo(route_anime_no);
        for (i = 0; i < 2; i++) {
            info->buf[i][1] = -1;
        }
        FlushCache(WRITEBACK_DCACHE);
    }
}

void func_0018A900(void) {
    s32 i;
    RTANM_INFO *info;
    ROUTE_INFO *route;
    s32 active = 0;

    if (route_anime_no == -1) {
        return;
    }
    info = kzWM_Get_RtAnmInfo(route_anime_no);
    for (i = 0; i < 2; i++) {
        if (info->buf[i][0] < 0 || info->buf[i][1] == 0) {
            continue;
        }
        if (!active) {
            hSeKeyOn(0xC80C80CA0EB01, NULL, 0);
        }
        active = 1;
        if (info->buf[i][1] < 0) {
            info->buf[i][1] = 1;
        } else {
            route = kzWM_Get_RouteInfo(info->buf[i][0]);
            if (++info->buf[i][1] >= route->count) {
                info->buf[i][1] = 0;
            }
        }
    }
    if (!active) {
        route_anime_no = -1;
    }
}
