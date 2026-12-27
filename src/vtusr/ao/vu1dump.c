#include "vtusr.h"
#include "sdk/ee_vu0.h"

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
