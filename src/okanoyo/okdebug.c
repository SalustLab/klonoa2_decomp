#include "okanoyo/okprint.h"

void func_001C2448(s32 argc, char **argv) {
    OkSetIDprofile();
    OkDefaultSysInit(640, 224, 16, 8);
    OkDebugGame2pConInit(NULL);
}

void func_001C2480(s32 argc, char **argv) {
    OkSetIDprofile();
    OkPrintSysInit(2, 640, 224, 8, 8);
    OkPrintSysInit(0, 640, 224, 8, 8);
}
