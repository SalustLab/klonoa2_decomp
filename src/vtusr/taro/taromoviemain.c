#include "vtusr/taro/taro_movie.h"
#include "vtusr/kit/kitwave.h"
#include "vtusr/vtutil.h"
#include <eekernel.h>

extern void Exit(s32 status);

taroMovieStruct *taroMovieInit(void *moviebuff, u32 vram_addr, s32 movieNo) {
    u32 len;
    u128 *bsTags;
    u128 *dmaTag[2] = {};
    sceIpuRGB32 *cscBuff[2] = {};
    taroMovieStruct *env;

    if (moviebuff == NULL) {
        return NULL;
    }
    if (movieNo >= 8 && vtWaveGlobal.tarostruct[movieNo - 8] == NULL) {
        return NULL;
    }

    env = vtGetBuf64(sizeof(taroMovieStruct));
    memset(env, 0, sizeof(taroMovieStruct));
    if (movieNo >= 8) {
        vtCpMovieStruct(&env->movie, &vtWaveGlobal.tarostruct[movieNo - 8]->movie, vram_addr);
    }

    switch (vtIPU_setBsdata(&env->movie, moviebuff)) {
        case 0:
            break;
        case -1:
            Exit(0);
        case 1:
        default:
            env->vram_addr = env->movie.texbp ? env->movie.texbp : vram_addr;
            vtIPU_init(&env->movie, env->vram_addr);

            if (env->movie.type == 1) {
                len = vtIPU_getBsTags_buflen(&env->movie);
            } else {
                len = 11;
            }
            bsTags = vtGetBuf64(len * sizeof(u128));
            dmaTag[0] = vtGetBuf64(0x6400);
            dmaTag[1] = vtGetBuf64(0x6400);
            len = sizeof(sceIpuRGB32) * (env->movie.width >> 4) * (env->movie.height >> 4);
            cscBuff[0] = vtGetBuf64(len);
            cscBuff[1] = vtGetBuf64(len);
            vtIPU_setWorkBuff(&env->movie, bsTags, dmaTag[0], dmaTag[1], cscBuff[0], cscBuff[1]);
            vtIPU_mkDmaTagToIPU(&env->movie);
            vtIPU_mkDmaTagOfSendTexVIF(env->movie.dmaTags[0], env->movie.cscBuff[0], &env->movie);
            vtIPU_mkDmaTagOfSendTexVIF(env->movie.dmaTags[1], env->movie.cscBuff[1], &env->movie);

            len = sizeof(sceIpuINDX4) * env->movie.mbx * env->movie.mby;
            env->movie.vqBuff[0] = vtGetBuf64(len);
            env->movie.vqBuff[1] = vtGetBuf64(len);
            if (env->movie.field_0x18 == 0) {
                env->movie.field_0x18 = 2;
            }
            env->movie.field_0x1a = movieNo % env->movie.field_0x18;
            break;
    }
    FlushCache(0);
    return env;
}
