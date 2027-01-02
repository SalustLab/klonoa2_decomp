/* Clean-room reconstruction from SLUS_201.51. sceIpuSync at 0x00305B90
 * uses bit 31 of IPU_CTRL. It waits in mode 0 and samples once in mode 1.
 * The second argument supplied by callers is unused. */
#include <types.h>
#include <libipu.h>
#include <eeregs.h>
#include <ee_interrupt.h>

/* sceIpuStopDMA reads IPU_BP at 0x3059A8. sceIpuInit writes the
 * quantiser rows at 0x305CD8 and the palette at 0x305D98 to one FIFO.
 * Keep volatile on the 128-bit type itself for repeated writes. */
#define IPU_BP ((vu32 *)0x10002020)
#define IPU_INPUT ((volatile u128 *)0x10007010)

static inline void setToIpu(u32 value) {
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    *D_ENABLEW = *D_ENABLER | D_ENABLER_CPND_M;
    *D4_CHCR = value;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLER_CPND_M;
    ee_enable_interrupts();
}

static inline void setFromIpu(u32 value) {
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    *D_ENABLEW = *D_ENABLER | D_ENABLER_CPND_M;
    *D3_CHCR = value;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLER_CPND_M;
    ee_enable_interrupts();
}

static inline void waitIpu(void) {
    while ((s32)*IPU_CTRL < 0) {
    }
}

/* libipu's two initialisation tables at 0x3D9690 and 0x3D96E0.
 * The last row of the first table is sent four times. */
static union {
    u8 values[80];
    volatile u128 rows[5];
} quant = {{
    8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
}};

static union {
    u16 colours[16];
    volatile u128 rows[2];
} palette = {{
    0x0000, 0x0421, 0x0842, 0x03E0, 0x1084, 0x14A5, 0x18C6, 0x1CE7,
    0x001F, 0x2529, 0x294A, 0x7C00, 0x318C, 0x35AD, 0x7FFF, 0x39CE,
}};

void sceIpuStopDMA(sceIpuDmaEnv *env) {
    setToIpu(1);
    env->opaque[0] = *D4_MADR;
    env->opaque[1] = *D4_TADR;
    env->opaque[2] = *D4_QWC;
    env->opaque[3] = *D4_CHCR;
    while (*IPU_CTRL & 0xF0) {
    }
    setFromIpu(0);
    env->opaque[4] = *D3_MADR;
    env->opaque[5] = *D3_QWC;
    env->opaque[6] = *D3_CHCR;
    env->opaque[7] = *IPU_BP;
    env->opaque[8] = *IPU_CTRL;
}

void sceIpuRestartDMA(sceIpuDmaEnv *env) {
    /* Rewind the source by the quadwords buffered before capture. */
    u32 bp = env->opaque[7];
    u32 pos = bp & 0x7F;
    u32 buffered = ((bp >> 16) & 3) + ((bp >> 8) & 15);
    u32 address = env->opaque[0] - (buffered << 4);
    u32 count = env->opaque[2] + buffered;

    if (env->opaque[4] && env->opaque[5]) {
        *D3_MADR = env->opaque[4];
        *D3_QWC = env->opaque[5];
        setFromIpu(env->opaque[6] | 0x100);
    }
    waitIpu();
    *IPU_CMD = pos;
    waitIpu();
    if (address && count) {
        *D4_MADR = address;
        *D4_TADR = env->opaque[1];
        *D4_QWC = count;
        setToIpu(env->opaque[3] | 0x100);
    }
}

int sceIpuSync(int mode, int timeout) {
    int busy = 0;

    switch (mode) {
        case 0:
            waitIpu();
            busy = 0;
            break;
        case 1:
            busy = *IPU_CTRL;
            busy = (u32)busy >> 31;
            break;
    }
    return busy;
}

void sceIpuInit(void) {
    setToIpu(1);
    *IPU_CTRL = 0x40000000;
    waitIpu();
    *IPU_CMD = SCE_IPU_BCLR;
    waitIpu();

    *IPU_INPUT = quant.rows[0];
    *IPU_INPUT = quant.rows[1];
    *IPU_INPUT = quant.rows[2];
    *IPU_INPUT = quant.rows[3];
    *IPU_INPUT = quant.rows[4];
    *IPU_INPUT = quant.rows[4];
    *IPU_INPUT = quant.rows[4];
    *IPU_INPUT = quant.rows[4];
    *IPU_CMD = 0x50000000;
    waitIpu();
    *IPU_CMD = 0x58000000;
    waitIpu();

    *IPU_INPUT = palette.rows[0];
    *IPU_INPUT = palette.rows[1];
    *IPU_CMD = SCE_IPU_SETVQ;
    waitIpu();
    *IPU_CMD = SCE_IPU_SETTH;
    waitIpu();

    *IPU_CTRL = 0x40000000;
    waitIpu();
    *IPU_CMD = SCE_IPU_BCLR;
    waitIpu();
}
