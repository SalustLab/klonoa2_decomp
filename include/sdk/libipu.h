/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Image processing unit, as src/vtusr/taro/taro_movie.c uses it. Values measured in retail
 * (tools/kl2.py asm NAME):
 *   IDEC 0x10000000  vtIPU_decode writes 0x10010000 | dtd << 24 for IDEC(0, 1, dtd, 0, 0, 0)
 *   BDEC 0x20000000  vtIPU_IDCT ors 0x28000000 = BDEC | INTRA << 27, so SCE_IPU_BDEC_INTRA is 1
 *   FDEC 0x40000000  vtIPU_syncDecode writes 0x40000020 for FDEC(0x20)
 *   SETVQ 0x60000000 vtIPU_SetVQ; PACK 0x80000000 vtIPU_VectorQuantization ors it with mbx * mby alone, so
 *                    NODITHER and INDX4 are 0; SETTH 0x90000000 vtIPU_decode
 *   BCLR 0           every BCLR(0) is a store of $zero to IPU_CMD
 *   the IDEC options NOOFFSET, NODITHER and RGB32 are 0: nothing else is ored into IDEC
 *   SCE_IPU_CTRL_PCT_IPIC 0x01000000: vtIPU_IDCT ors 0x100 << 16 into IPU_CTRL
 */
#ifndef KL2_SDK_LIBIPU_H
#define KL2_SDK_LIBIPU_H

#define SCE_IPU_BCLR  0x00000000
#define SCE_IPU_IDEC  0x10000000
#define SCE_IPU_BDEC  0x20000000
#define SCE_IPU_FDEC  0x40000000
#define SCE_IPU_SETVQ 0x60000000
#define SCE_IPU_PACK  0x80000000
#define SCE_IPU_SETTH 0x90000000

#define SCE_IPU_IDEC_NOOFFSET 0
#define SCE_IPU_IDEC_NODITHER 0
#define SCE_IPU_IDEC_RGB32    0
#define SCE_IPU_BDEC_INTRA    1
#define SCE_IPU_PACK_NODITHER 0
#define SCE_IPU_PACK_INDX4    0

#define SCE_IPU_CTRL_PCT_IPIC 0x01000000

/* One decoded macroblock, 16x16 pixels of 32 bits: vtIPU_decode sets D3_QWC to mbx * mby << 10 >> 4, so 0x400
 * bytes. The game never names its words, so it is opaque. */
typedef struct {
    unsigned int opaque[256];
} sceIpuRGB32;

/* One macroblock before colour conversion, 0x300 bytes (vtIPU_IDCT sets D3_QWC to 0x30): 16-bit samples, y at
 * 0, cb at 0x200 and cr at 0x280 (the YCbCr loop of vtIPU_IDCT loads them with lh from there). vtIPU_IDCT
 * names cb and cr; its format string "raw[%d].y[%d]" names y. */
typedef struct {
    short y[256];
    short cb[64];
    short cr[64];
} sceIpuRAW16;

/* One macroblock of 4-bit indices, 0x80 bytes (vtIPU_mkDmaTagOfSendINDX4VIF uses 0x80 as its size), opaque
 * like sceIpuRGB32. */
typedef struct {
    unsigned char opaque[128];
} sceIpuINDX4;

/* State that sceIpuStopDMA saves and sceIpuRestartDMA restores: sceIpuStopDMA stores nine words, at +0 to
 * +0x20 (tools/kl2.py asm 0x305840). Their meaning is the library's own. */
typedef struct {
    unsigned int opaque[9];
} sceIpuDmaEnv;

/* C linkage under C++: the demo's symbol table names these functions unmangled (sceIpuSync 0x002BE870). */
#ifdef __cplusplus
extern "C" {
#endif
void sceIpuInit(void);
/* sceIpuSync reads only its first argument and returns a value in $v0 (tools/kl2.py asm sceIpuSync). */
int sceIpuSync(int mode, int timeout);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);
#ifdef __cplusplus
}
#endif

#endif
