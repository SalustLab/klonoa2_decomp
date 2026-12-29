#include "vtusr.h"
#include "gbl.h"
#include "sdk/eekernel.h"
#include "taro/taro_movie.h"
#include "kit/kitwave.h"

typedef struct {
    u32 vision;
    u8 fire_flag;
    u8 pause;
    u32 fr;
    u32 odev;
    u32 count;
    u8 sent;
    void *renderers[2];
    vtIDEC_MOVIE *movie[2];
} FireState;

extern FireState vtFireGlobal;
extern u128 *p1_packet;
extern taroMovieStruct *taroMovieInit(void *moviebuff, u32 vram_addr, s32 movieNo);
extern void taroExecMovieDecode(s32 movieNo);
extern kitWaveStruct *kitWaveInit(vtDataPtr *data);
extern u128 *kitExecWave(u128 *packet);
extern void *aoWaveInit(vtDataPtr *data);
extern u128 *aoExecWave(u128 *packet);

vtWaveStruct vtWaveGlobal = {};

void vtInitWave(vtDataPtr *data) {
    s32 i;

    vtWaveGlobal.vision = GameGbl.vision;
    vtWaveGlobal.count = 0;
    vtWaveGlobal.pause = 1;
    vtWaveGlobal.movie_flag = 0;
    vtFireGlobal.movie[1] = NULL;
    for (i = 0; i < 8; i++) {
        if (data->movie_data_buf[i] != NULL) {
            vtWaveGlobal.movie_flag = 1;
            vtWaveGlobal.tarostruct[i] = taroMovieInit(data->movie_data_buf[i], 0x3480, i);
            if (i == 7) {
                vtFireGlobal.movie[1] = (vtIDEC_MOVIE *)taroMovieInit(data->movie_data_buf[7], 0x3480, 7);
            }
        } else {
            vtWaveGlobal.tarostruct[i] = NULL;
        }
    }

    if (data->wave_data_buf != NULL) {
        vtWaveGlobal.wave_flag = 1;
        vtWaveGlobal.kitstruct = kitWaveInit(data);
        switch (GameGbl.vision) {
            case 0xD00:
            case 0xD01:
            case 0xD02:
            case 0xD03:
            case 0xD04:
                vtWaveGlobal.kitstruct->field_6430 = 1;
                break;
            default:
                vtWaveGlobal.kitstruct->field_6430 = 0;
                break;
        }
    } else {
        vtWaveGlobal.wave_flag = 0;
    }
    if (data->spray_data_buf != NULL) {
        vtWaveGlobal.aostruct = aoWaveInit(data);
        vtWaveGlobal.splash_flag = 1;
    } else {
        vtWaveGlobal.splash_flag = 0;
    }
    FlushCache(0);
}

void vtExecMovieDecode(s32 movieNo) {
    u128 *packet = p1_packet;
    vtIDEC_MOVIE *movie;

    if (vtWaveGlobal.tarostruct[movieNo] == NULL || movieNo == 7) {
        return;
    }
    if (vtWaveGlobal.movie_flag == 1) {
        if (!vtWaveGlobal.pause) {
            taroExecMovieDecode(movieNo);
        }
        movie = &vtWaveGlobal.tarostruct[movieNo]->movie;
        p1_packet = vtIPU_mkDmaTagOfSendTexVIF(packet, movie->cscBuff[movie->currentBufNo], movie);
    }
}

void vtExecWaveBase(void) {
    u128 *packet = p1_packet;

    vtWaveGlobal.fr = GameGbl.fr;
    vtWaveGlobal.pause = GameGbl.pause_flag;
    vtWaveGlobal.count += vtWaveGlobal.pause ^ 1;
    vtWaveGlobal.odev = GameGbl.inter;
    sceVu0CopyVector(vtWaveGlobal.cam_posi, GameGbl.cam.posi);
    sceVu0CopyVector(vtWaveGlobal.cam_rot, GameGbl.cam.ang);
    if (vtWaveGlobal.wave_flag == 1) {
        p1_packet = kitExecWave(packet);
    }
}

void vtExecWaveEff(void) {
    u128 *packet = p1_packet;

    if (vtWaveGlobal.splash_flag) {
        p1_packet = aoExecWave(packet);
    }
}

void vtEndWave(void) {
}

void func_0021E168(void) {
    vtWaveGlobal.splash_flag = 1;
}

void func_0021E178(void) {
    vtWaveGlobal.splash_flag = 0;
}

s32 func_0021E188(void) {
    return vtWaveGlobal.splash_flag;
}
