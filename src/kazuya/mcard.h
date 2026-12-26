#ifndef KZ_MCARD_H
#define KZ_MCARD_H

#include "types.h"

typedef struct {
    u8 reserved;
    u8 second;
    u8 minute;
    u8 hour;
    u8 day;
    u8 month;
    u16 year;
} MC_TIME;

typedef struct {
    MC_TIME create;
    MC_TIME modify;
    s32 size;
    u16 attr;
    u8 unk16[10];
    char name[32];
} __attribute__((aligned(64))) MC_ENTRY;

// Retail stores a path and ten directory entries inline in mc_status.
typedef struct {
    s32 port;
    s32 slot;
    s32 type;
    s32 free;
    s32 status;
    s32 ent;
    s32 size;
    char path[100];
    MC_ENTRY entries[10];
} MCARD_STAT;

#endif
