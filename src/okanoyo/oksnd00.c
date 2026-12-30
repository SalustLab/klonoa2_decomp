#include "okanoyo/okmain.h"
#include "hoshino/h_gamesnd.h"
#include "hoshino/h_sound.h"
#include "hoshino/h_str.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 swid;
    s32 kyid;
    s32 mode;
    s32 inter;
    f32 vol;
    s32 dat0;
    s64 pad0;
} MISC_SND00;

typedef struct {
    u8 unk00[0xB0];
    MISC_SND00 *misc_snd00;
    u8 unkB4[0x2C];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkgetSwitchFlag(s32 id);
extern s32 OkgetSwitchFlag2(s32 id);
extern s16 OkZakoPoseCheck(s32 start, s32 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);

void M_Snd00(OBJWORK *objw) {
    MISC_SND00 *snd = &tekidata.misc_snd00[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    s32 flag;

    if (!objw->bun0) {
        objw->bun0 = 1;
        objw->reg0 = 0;
        zakow->flag2 = -1;
    }
    if (snd->pad0 & 0x100) {
        flag = OkgetSwitchFlag2(snd->swid);
    } else {
        flag = OkgetSwitchFlag(snd->swid);
    }
    if (flag && !objw->reg0) {
        objw->reg0 = 1;
        switch (snd->mode) {
            case 0:
                hSndEffSetVolIdx(snd->dat0);
                break;
            case 1:
                hSeEnvChangeVol(snd->dat0, snd->vol, snd->inter);
                break;
            case 2:
                hBgmChangeID(snd->dat0, (u8)snd->pad0);
                break;
            case 3:
                hSeKeyOn(snd->pad0 & 0xFF, objw->posi, 0);
                break;
        }
    }
    OkZakoPoseCheck(snd->zgene.bake, snd->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
}
