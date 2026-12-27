#include "nakano/main.h"

extern void nkSt01GimInit(void);
extern void func_00226068(void);
extern void nkSt04GimInit(void);
extern void nkSt05GimInit(void);
extern void func_00226298(void);
extern void nkSt07GimInit(void);
extern void func_00226408(void);
extern void func_00226490(void);
extern void func_00226588(void);
extern void func_002265C8(void);
extern void func_002266A0(void);
extern void func_00226740(void);
extern void func_00226838(void);
extern void func_002268D8(void);
extern void func_00226988(void);
extern void func_002269D8(void);
extern void func_00226A50(void);
extern void func_00226AC0(void);
extern void func_00226B20(void);
extern void func_00226B60(void);
extern void func_00226BA0(void);
extern void func_00226BE8(void);
extern void func_00226C28(void);
extern void func_00226CC8(void);
extern void func_00226D08(void);

extern void nkArea01GimInit(s32 vision);
extern void nkArea02GimInit(s32 vision);
extern void func_00226138(s32 vision);
extern void nkArea05GimInit(s32 vision);
extern void func_002262B0(s32 vision);
extern void func_00226370(s32 vision);
extern void func_00226420(s32 vision);
extern void func_002264A8(s32 vision);
extern void func_002265A0(s32 vision);
extern void func_002265E0(s32 vision);
extern void func_002266C0(s32 vision);
extern void func_00226758(s32 vision);
extern void func_00226850(s32 vision);
extern void func_002268F0(s32 vision);
extern void func_002269A0(s32 vision);
extern void func_002269F0(s32 vision);
extern void func_00226A68(s32 vision);
extern void func_00226AD8(s32 vision);
extern void func_00226B38(s32 vision);
extern void func_00226B78(s32 vision);
extern void func_00226BC0(s32 vision);
extern void func_00226C00(s32 vision);
extern void func_00226C40(s32 vision);
extern void func_00226CE0(s32 vision);
extern void func_00226D20(s32 vision);

extern void SetGimTrain(void);
extern void SetGimRtDoor0(void);
extern void SetGusSystem(void);
extern void SetKuLight(void);
extern void func_002202F0(void);
extern void SetGimPendulum(s32 vision);
extern void SetGimViking(void);
extern void SetGimBridgeB7(void);
extern void SetGimS2Bridge(void);
extern void SetGimGpDoor0(void);
extern void SetGimGpDoor1(void);

void GimStageInit(s32 vision) {
    switch (vision >> 8) {
        case 1: nkSt01GimInit(); break;
        case 2: func_00226068(); break;
        case 4: nkSt04GimInit(); break;
        case 5: nkSt05GimInit(); break;
        case 6: func_00226298(); break;
        case 7: nkSt07GimInit(); break;
        case 8: func_00226408(); break;
        case 9: func_00226490(); break;
        case 10: func_00226588(); break;
        case 11: func_002265C8(); break;
        case 12: func_002266A0(); break;
        case 13: func_00226740(); break;
        case 14: func_00226838(); break;
        case 15: func_002268D8(); break;
        case 16: func_00226988(); break;
        case 17: func_002269D8(); break;
        case 18: func_00226A50(); break;
        case 19: func_00226AC0(); break;
        case 22: func_00226B20(); break;
        case 23: func_00226B60(); break;
        case 26: func_00226BA0(); break;
        case 30: func_00226BE8(); break;
        case 34: func_00226C28(); break;
        case 39: func_00226CC8(); break;
        case 40: func_00226D08(); break;
    }
}

void GimAreaInit(s32 vision) {
    s32 i;

    vtWaveAdr = NULL;
    vtSprayAdr = NULL;
    for (i = 0; i < 8; i++) {
        vtMovieAdr[i] = NULL;
    }
    switch (vision >> 8) {
        case 1: nkArea01GimInit(vision); break;
        case 2: nkArea02GimInit(vision); break;
        case 4: func_00226138(vision); break;
        case 5: nkArea05GimInit(vision); break;
        case 6: func_002262B0(vision); break;
        case 7: func_00226370(vision); break;
        case 8: func_00226420(vision); break;
        case 9: func_002264A8(vision); break;
        case 10: func_002265A0(vision); break;
        case 11: func_002265E0(vision); break;
        case 12: func_002266C0(vision); break;
        case 13: func_00226758(vision); break;
        case 14: func_00226850(vision); break;
        case 15: func_002268F0(vision); break;
        case 16: func_002269A0(vision); break;
        case 17: func_002269F0(vision); break;
        case 18: func_00226A68(vision); break;
        case 19: func_00226AD8(vision); break;
        case 22: func_00226B38(vision); break;
        case 23: func_00226B78(vision); break;
        case 26: func_00226BC0(vision); break;
        case 30: func_00226C00(vision); break;
        case 34: func_00226C40(vision); break;
        case 39: func_00226CE0(vision); break;
        case 40: func_00226D20(vision); break;
    }
    if (vision == 0x705) {
        SetGimTrain();
    }
    if (vision == 0x607) {
        SetGimRtDoor0();
    }
    if ((vision >> 8) == 12) {
        SetGusSystem();
    }
    if ((vision >> 8) == 13) {
        SetKuLight();
    }
    if ((vision >> 8) == 15) {
        func_002202F0();
    }
    if (vision == 0x206) {
        SetGimPendulum(vision);
    }
    if (vision == 0xC06) {
        SetGimPendulum(vision);
    }
    if (vision == 0x400) {
        SetGimViking();
        SetGimBridgeB7();
    } else if (vision == 0x40C) {
        SetGimViking();
        SetGimS2Bridge();
        SetGimGpDoor0();
        SetGimGpDoor1();
    }
}
