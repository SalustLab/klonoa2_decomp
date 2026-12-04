/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Host and IOP file access, and IOP control. Constants: hFileSize opens with 1 (SCE_RDONLY) and seeks with
 * 2 then 0 (SCE_SEEK_END, SCE_SEEK_SET). MapConfFileWrite in src/harada/hr_mapv.c opens with
 * SCE_WRONLY | SCE_CREAT | SCE_TRUNC = 0x602 (0x00107884) and SCE_WRONLY | SCE_TRUNC = 0x402 (0x00107914), so
 * SCE_CREAT is 0x200; the split of 0x402 into SCE_WRONLY 0x2 and SCE_TRUNC 0x400 is an inference
 * (tools/kl2.py asm NAME). sceOpen saves all eight argument registers on entry, as a function with a
 * variable argument list does.
 */
#ifndef KL2_SDK_SIFDEV_H
#define KL2_SDK_SIFDEV_H

#include <eetypes.h>

#define SCE_RDONLY   0x0001
#define SCE_WRONLY   0x0002
#define SCE_CREAT    0x0200
#define SCE_TRUNC    0x0400
#define SCE_SEEK_SET 0
#define SCE_SEEK_END 2

int sceOpen(const char *a0, int a1, ...);
int sceClose(int a0);
int sceLseek(int a0, int a1, int a2);
int sceRead(int a0, void *a1, int a2);
int sceWrite(int a0, const void *a1, int a2);
int sceFsReset(void);

/* The IOP replacement image: retail hInitBoot reboots the IOP with 0x003EB798, "cdrom0:\M\IOPRP213.IMG;1",
   which src/hoshino/h_init.c spells "cdrom0:\\M\\"IOP_IMAGE_FILE";1". */
#define IOP_IMAGE_FILE "IOPRP213.IMG"

int sceSifRebootIop(const char *a0);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
int sceSifLoadFileReset(void);
int sceSifLoadModule(const char *a0, int a1, const char *a2);

#endif
