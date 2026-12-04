#ifndef H_MOVIE_H
#define H_MOVIE_H

#include "hoshino.h"
#include <libcdvd.h>

typedef struct {
    sceCdlFILE file;
} hMOVDATA; // ?

#ifdef __cplusplus
extern "C" {
#endif

extern void hMovInit();
extern s32 func_002DA2B0();

#ifdef __cplusplus
}
#endif

#endif
