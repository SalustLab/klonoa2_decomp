#include "okanoyo.h"
#include "nakano/route.h"

typedef struct { // 0x20
    ZAKO_BORN zgene;
    f32 height;
    s32 tg0;
    s32 tg1;
    s32 pad0;
} GIMM_WND10;

typedef struct {
    u8 unk00[0xC4];
    GIMM_WND10 *gimm_wnd10;
    u8 unkC8[0x18];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern OBJWORK *OkGetKloPtr2(void);
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern void func_00285610(sceVu0FVECTOR pos, f32 width, f32 height);

void OkGupWndSub(OBJWORK *klo, f32 height) {
    HERO_WORK *klw = klo->work;
    f32 fuwa = (SysGbl.irqc & 63) / 32.0f * M_PIf;
    f32 yspd;

    NORMRAD(fuwa);

    yspd = height - klo->posi[1] + sin(fuwa) * 16.0;
    if (yspd < -8.0f) {
        yspd = -8.0f;
    }
    if (yspd < klo->spd[1] && klo->bun0 != 27) {
        klw->spflag2 &= ~1;
        klo->spd[1] = yspd;
        if (klo->bun0 != 7) {
            klo->bun0 = 2;
        }
    }
}

void func_001CECC0(OBJWORK *objw) {
    GIMM_WND10 *gimv = &tekidata.gimm_wnd10[objw->option];
    OBJWORK *klo = OkGetKloPtr2();
    HERO_WORK *klw = klo->work;
    s32 mcn;
    sceVu0FVECTOR pos0, pos1;
    f32 width;

    if (!objw->bun0) {
        pos0[1] = pos1[1] = objw->posi[1];
        OkRoute2World2(NULL, &objw->rtw, pos0, objw->reg6, gimv->tg0 << 12, 0);
        OkRoute2World2(NULL, &objw->rtw, pos1, objw->reg6, gimv->tg1 << 12, 0);
        OkRoute2World2(NULL, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        width = OkGetDistanceXZ(pos0, pos1);
        pos0[0] = (pos0[0] + pos1[0]) * 0.5f;
        pos0[2] = (pos0[2] + pos1[2]) * 0.5f;
        func_00285610(pos0, width, objw->posi[1] - gimv->height);
        objw->bun0 = 1;
        objw->reg0 = 0;
    }

    if (!GameGbl.kloLife[0]) {
        return;
    }
    if (klw->gimm_flag & 0x1000000) {
        objw->reg0 = 18;
        return;
    }
    if (objw->reg0) {
        objw->reg0--;
        return;
    }
    if (GetMichiNo(klo->rtw.rtp) != objw->reg6) {
        return;
    }
    mcn = GetMichinori(&klo->rtw) >> 12;
    if (mcn >= gimv->tg0 && mcn <= gimv->tg1) {
        OkGupWndSub(klo, gimv->height);
    }
}

s32 func_001CEE88(void) {
    switch (GameGbl.vision) {
    case 0x0100:
        return 5;
    case 0x0101:
        return 5;
    case 0x0102:
        return 6;
    case 0x0103:
        return 5;
    case 0x0104:
        return 5;
    case 0x0200:
        return 3;
    case 0x0201:
        return 7;
    case 0x0202:
        return 3;
    case 0x0203:
        return 10;
    case 0x0204:
        return 3;
    case 0x0205:
        return 10;
    case 0x0206:
        return 4;
    case 0x0207:
        return 3;
    case 0x0400:
        return 14;
    case 0x0401:
        return 12;
    case 0x0402:
        return 7;
    case 0x0403:
        return 7;
    case 0x0404:
        return 9;
    case 0x0405:
        return 5;
    case 0x0406:
        return 6;
    case 0x0407:
        return 4;
    case 0x0408:
        return 6;
    case 0x0409:
        return 5;
    case 0x040A:
        return 6;
    case 0x040B:
        return 9;
    case 0x040C:
        return 15;
    case 0x0500:
        return 9;
    case 0x0501:
        return 9;
    case 0x0503:
        return 5;
    case 0x0504:
        return 9;
    case 0x0505:
        return 3;
    case 0x0600:
        return 7;
    case 0x0601:
        return 7;
    case 0x0602:
        return 7;
    case 0x0603:
        return 8;
    case 0x0604:
        return 9;
    case 0x0605:
        return 7;
    case 0x0606:
        return 9;
    case 0x0607:
        return 8;
    case 0x0608:
        return 7;
    case 0x0700:
        return 4;
    case 0x0701:
        return 13;
    case 0x0702:
        return 6;
    case 0x0703:
        return 4;
    case 0x0704:
        return 1;
    case 0x0705:
        return 4;
    case 0x0800:
        return 5;
    case 0x0801:
        return 13;
    case 0x0802:
        return 6;
    case 0x0803:
        return 4;
    case 0x0804:
        return 1;
    case 0x0805:
        return 4;
    case 0x0900:
        return 4;
    case 0x0901:
        return 4;
    case 0x0902:
        return 3;
    case 0x0903:
        return 3;
    case 0x0904:
        return 3;
    case 0x0905:
        return 4;
    case 0x0906:
        return 4;
    case 0x0907:
        return 4;
    case 0x0908:
        return 3;
    case 0x0A00:
        return 1;
    case 0x0A01:
        return 6;
    case 0x0A02:
        return 1;
    case 0x0A03:
        return 6;
    case 0x0A04:
        return 6;
    case 0x0B00:
        return 3;
    case 0x0B01:
        return 4;
    case 0x0B02:
        return 4;
    case 0x0B03:
        return 4;
    case 0x0B04:
        return 4;
    case 0x0B05:
        return 4;
    case 0x0B06:
        return 4;
    case 0x0B07:
        return 4;
    case 0x0B08:
        return 4;
    case 0x0B09:
        return 4;
    case 0x0B0A:
        return 4;
    case 0x0B0C:
        return 4;
    case 0x0B0D:
        return 4;
    case 0x0B0E:
        return 4;
    case 0x0B0F:
        return 4;
    case 0x0B10:
        return 3;
    case 0x0C00:
        return 3;
    case 0x0C01:
        return 8;
    case 0x0C02:
        return 3;
    case 0x0C03:
        return 11;
    case 0x0C04:
        return 3;
    case 0x0C05:
        return 11;
    case 0x0C06:
        return 4;
    case 0x0D00:
        return 4;
    case 0x0D01:
        return 5;
    case 0x0D02:
        return 5;
    case 0x0D03:
        return 5;
    case 0x0D04:
        return 5;
    case 0x0D05:
        return 5;
    case 0x0D06:
        return 5;
    case 0x0E00:
        return 3;
    case 0x0E01:
        return 3;
    case 0x0E02:
        return 3;
    case 0x0E03:
        return 4;
    case 0x0E04:
        return 4;
    case 0x0F00:
        return 3;
    case 0x0F01:
        return 4;
    case 0x0F02:
        return 3;
    case 0x0F03:
        return 3;
    case 0x0F04:
        return 3;
    case 0x0F05:
        return 4;
    case 0x0F06:
        return 4;
    case 0x0F07:
        return 4;
    case 0x0F08:
        return 3;
    case 0x1000:
        return 1;
    case 0x1001:
        return 2;
    case 0x1002:
        return 2;
    case 0x1003:
        return 2;
    case 0x1004:
        return 2;
    case 0x1005:
        return 2;
    case 0x1006:
        return 2;
    case 0x1007:
        return 2;
    case 0x1008:
        return 2;
    case 0x1009:
        return 2;
    case 0x100A:
        return 2;
    case 0x1100:
        return 5;
    case 0x1101:
        return 5;
    case 0x1102:
        return 5;
    case 0x1200:
        return 1;
    case 0x1201:
        return 1;
    case 0x1202:
        return 1;
    case 0x1203:
        return 2;
    case 0x1204:
        return 2;
    case 0x1205:
        return 2;
    case 0x1300:
        return 1;
    case 0x1301:
        return 1;
    case 0x1302:
        return 1;
    case 0x1303:
        return 2;
    case 0x1304:
        return 2;
    case 0x1305:
        return 2;
    case 0x1306:
        return 2;
    case 0x1307:
        return 2;
    case 0x1308:
        return 2;
    default:
        return 0;
    }
}
