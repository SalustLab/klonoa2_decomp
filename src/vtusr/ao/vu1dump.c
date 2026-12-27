#include "vtusr.h"
#include "sdk/ee_vu0.h"

void print_vu1_Mem(void) {
    s32 i;
    u32 *vu1mem = (u32 *)0x1100C000;

    printf("\033[41mV U 1  M e m o r y\033[m\n");
    for (i = 0; i < 0x2600; i += 16) {
        if (!(i & 0xFFF)) {
            printf("\033[1m        [128   96 95    64 63    32 31     0]\033[m\n");
        }
        printf("\033[1m0x%04x\033[m: [%08x %08x %08x %08x]\n", i, vu1mem[3], vu1mem[2], vu1mem[1], vu1mem[0]);
        vu1mem += 4;
    }
    printf("\n");
}

void print_vu1_Micro(void) {
    s32 i;
    u32 *vu1micro = (u32 *)0x11008000;

    printf("\033[44mV U 1  M i c r o M e m o r y\033[m\n");
    for (i = 0; i < 0x250; i += 8) {
        if (!(i & 0xFFF)) {
            printf("\033[1m        [63    32 31     0]\033[m\n");
        }
        if (vu1micro[0] == 0x800A06BC) {
            printf("\033[1m0x%04x\033[m: [\033[37m\03340m%08x %08x\033[m]\n", i, vu1micro[1], vu1micro[0]);
        }
        vu1micro += 2;
    }
    printf("\n");
}

void print_vu1_FloatRegister(void) {
    s32 i;
    sceVu0FVECTOR vf;

    printf("\033[44mV U 1  F l o t  R e g i s t e r\033[m\n");
    printf("\033[1m         [W        Z        Y        X       ]\033[m\n");
    ee_vu1_seek(0x400);
    for (i = 0; i < 32; i++) {
        ee_vu1_read(vf);
        printf("\033[1mVF(i)%02d\033[m: [\033[7m%08x %08x %08x %08x\033[m]\n",
               i, ((u32 *)vf)[3], ((u32 *)vf)[2], ((u32 *)vf)[1], ((u32 *)vf)[0]);
        printf("\033[1m  (f)%02d\033[m: [%f %f %f %f]\n", i, vf[3], vf[2], vf[1], vf[0]);
    }
    printf("\n");
}

void print_vu1_IntRegister(void) {
    s32 i;
    sceVu0IVECTOR vi;

    printf("\033[44mV U 1  I n t e g e r  R e g i s t e r\033[m\n");
    printf("\033[1m         [15      ]\033[m\n");
    ee_vu1_seek(0x420);
    for (i = 0; i < 16; i++) {
        ee_vu1_read(vi);
        printf("\033[1m  VI%02d \033[m: [%08x]\n", i, vi[0]);
    }
    printf("\n");
}
