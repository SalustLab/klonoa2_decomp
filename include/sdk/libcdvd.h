/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * The CD/DVD library as the game calls it. Constants: hInitBoot passes 0 to sceCdInit and 2 to sceCdMmode;
 * hCdMain treats errors 0 and 1 alike (it tests 0 <= e < 2) and compares with 0x13
 * (tools/kl2.py asm NAME). h_cdvd.c names SCECdErNO and SCECdErABRT only as adjacent cases, so which of the
 * two is 0 is an inference. The library takes no argument narrower than a word. Every function returns
 * int: the game tests each result it uses, and the rest return through $v0 too.
 * C linkage: the demo's symbol table names these functions unmangled, and src/hoshino/h_movie.cc (C++)
 * calls sceCdDiskReady and sceCdSearchFile.
 */
#ifndef KL2_SDK_LIBCDVD_H
#define KL2_SDK_LIBCDVD_H

#include <eetypes.h>

#define SCECdINIT    0x00
#define SCECdDVD     0x02
#define SCECdErNO    0x00
#define SCECdErABRT  0x01
#define SCECdErNORDY 0x13

/*
 * A file found by sceCdSearchFile, 0x20 bytes: src/hoshino/h_str.h puts the next field 0x20 after one and
 * ends sceCdlFILE files[4] at 0x80. lsn and size are the two words the game reads (h_cdvd.c); it never
 * reads the other 24 bytes, so they are unnamed.
 */
typedef struct {
    unsigned int lsn;
    unsigned int size;
    unsigned char p0[24];
} sceCdlFILE;

/* Read mode, four bytes: src/hoshino/h_cdvd.c sets trycount, spindlctrl, datapattern and pad one by one. */
typedef struct {
    unsigned char trycount;
    unsigned char spindlctrl;
    unsigned char datapattern;
    unsigned char pad;
} sceCdRMode;

#ifdef __cplusplus
extern "C" {
#endif

int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdDiskReady(int mode);
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdRead(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdReadIOPm(unsigned int lsn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdBreak(void);
int sceCdGetError(void);
int sceCdGetDiskType(void);
int sceCdInitEeCB(int priority, void *stack, int size);

#ifdef __cplusplus
}
#endif

#endif
