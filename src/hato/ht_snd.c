#include "ht_bcommon.h"
#include "hoshino/h_gamesnd.h"

#define DELAY(objw) ((htSoundDelayData *)(objw)->work)

s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data) {
    s32 n_obj;

    if (!data) {
        n_obj = hSeKeyOn(sound, pos, 0);
    } else if (data->f_used == 1) {
        n_obj = data->n_obj;
    } else {
        n_obj = hSeKeyOn(sound, pos, 0);
        data->n_obj = n_obj;
        data->n_snd = sound;
        data->f_used = 1;
    }
    return n_obj;
}

void htSoundSEKeyOFF(htSndData *data) {
    if (data->f_used) {
        hSeKeyOff(data->n_obj);
        data->f_used = 0;
    }
}

void htSoundSEPitch(htSndData *data, s32 pitch) {
    hSePitch(data->n_obj, pitch);
    data->pitch = pitch;
}

void htSoundSEVolDirect(s32 n_obj, f32 vol) {
    hSeSetObjVol(n_obj, vol);
}

void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw) {
        objw->stat0 = 7;
        objw->stat1 = 24;
        objw->bun0 = 1;
        DELAY(objw)->n_snd = sound;
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        DELAY(objw)->d_count = data->count;
        DELAY(objw)->d_inter = data->inter;
        DELAY(objw)->d_pitch = data->d_pitch;
        DELAY(objw)->d_vol = data->d_vol;
        DELAY(objw)->pitch = 0;
        DELAY(objw)->vol = 1.0f;
        objw->reg0 = DELAY(objw)->d_inter;
        objw->reg7 = (s32)data;
    }
}

static void htSoundDelayInit(OBJWORK *objw) {
    hSeKeyOn(DELAY(objw)->n_snd, objw->posi, 0);
    objw->bun0++;
    if (!DELAY(objw)->d_count) {
        objw->bun0++;
    }
}

static void htSoundDelayMain(OBJWORK *objw) {
    s32 n_obj;

    if (!objw->reg0--) {
        n_obj = hSeKeyOn(DELAY(objw)->n_snd, objw->posi, 0);
        DELAY(objw)->vol += DELAY(objw)->d_vol;
        if (DELAY(objw)->vol > 1.0f) {
            DELAY(objw)->vol = 1.0f;
        }
        if (DELAY(objw)->vol < 0.0f) {
            DELAY(objw)->vol = 0.0f;
        }
        hSeSetObjVol(n_obj, DELAY(objw)->vol);
        DELAY(objw)->pitch += DELAY(objw)->d_pitch;
        if (DELAY(objw)->pitch > 1200) {
            DELAY(objw)->pitch = 1200;
        }
        if (DELAY(objw)->pitch < -1200) {
            DELAY(objw)->pitch = -1200;
        }
        hSePitch(n_obj, DELAY(objw)->pitch);
        DELAY(objw)->d_count--;
        if (DELAY(objw)->d_count) {
            objw->reg0 = DELAY(objw)->d_inter;
        } else {
            objw->bun0++;
        }
    }
}

static void htSoundDelayEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

static void htSoundNull(OBJWORK *objw) {
}

static void (*ObjSoundTbl[])(OBJWORK *) = {
    htSoundNull,
    htSoundDelayInit,
    htSoundDelayMain,
    htSoundDelayEnd
};

void htSound(OBJWORK *objw) {
    ObjSoundTbl[objw->bun0](objw);
}
