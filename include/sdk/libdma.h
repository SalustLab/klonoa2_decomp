/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_LIBDMA_H
#define KL2_SDK_LIBDMA_H

#include <eetypes.h>
#include <eeregs.h>

/* Channel numbers passed to sceDmaGetChan: nkInitDma passes 0, 1, 2, 8 and 9 (tools/kl2.py asm nkInitDma). */
#define SCE_DMA_VIF0    0
#define SCE_DMA_VIF1    1
#define SCE_DMA_GIF     2
#define SCE_DMA_fromSPR 8
#define SCE_DMA_toSPR   9

/*
 * A DMA tag: QWC in bits 0-15, ID in bits 28-30, the address in bits 32-63, then 64 bits the channel
 * passes on (hardware tag format). MapVDrawBG inlines sceDmaAddRef/sceDmaAddEnd as sh qwc to +0, sb
 * 0x30 or 0x70 to +3 and sw addr to +4, then steps 16 bytes. 16-byte aligned like every DMA quadword
 * (inference; the placement of MapVDrawBG's static tag[3] tests it).
 */
typedef struct sceDmaTag {
    unsigned short qwc;
    unsigned char p0;
    unsigned char id;
    struct sceDmaTag *next;
    unsigned int p[2];
} sceDmaTag __attribute__((aligned(16)));

/*
 * A channel's register block (eeregs.h), as the pointer sceDmaGetChan returns. The game names three
 * registers: chcr at +0x00, qwc at +0x20 and tadr at +0x30 (retail DmaSend_Mac stores tadr, then qwc, then
 * CHCR). The block runs to 0x90, past SADR at +0x80 (inference: the game never takes its size).
 */
typedef struct {
    tD_CHCR chcr;
    unsigned int p0[7];
    unsigned int qwc;
    unsigned int p1[3];
    sceDmaTag *tadr;
    unsigned int p2[23];
} sceDmaChan;

/* Opaque, 0x14 bytes, word aligned: DMAPTR in src/take/object.h puts the next field at 0x14. */
typedef struct {
    unsigned int opaque[0x14 / 4];
} sceDmaEnv;

/* sceDmaReset and sceDmaSync leave a result in $v0 (a saved value; 0). sceDmaSend and sceDmaSendN leave only the
 * CHCR word they store last (0x00301D40 ori 0x105, 0x00301E20 ori 0x101), so they are void (inference).
 * C linkage under C++: retail's abJigenDraw (ab_jigen_a.cc) calls sceDmaSync, and the demo's symbol table
 * names these functions unmangled (sceDmaSync 0x002BAEC8). */
#ifdef __cplusplus
extern "C" {
#endif
int sceDmaReset(int mode);
sceDmaChan *sceDmaGetChan(int id);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
#ifdef __cplusplus
}
#endif

/* Not in the map: retail has them inlined (MapVDrawBG), in this store order. */
static __inline__ void sceDmaAddRef(sceDmaTag **tag, int qwc, void *addr) {
    (*tag)->id = 0x30;
    (*tag)->next = (sceDmaTag *)addr;
    (*tag)->qwc = qwc;
    (*tag)++;
}

static __inline__ void sceDmaAddEnd(sceDmaTag **tag, int qwc, void *addr) {
    (*tag)->id = 0x70;
    (*tag)->next = (sceDmaTag *)addr;
    (*tag)->qwc = qwc;
    (*tag)++;
}

#endif
