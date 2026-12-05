#include "ab_init.h"
#include "ab_tex.h"

extern s32 MfifoOn;

extern "C" {
    void abGimInit() {
        // TODO
        CTexManager::Initialize();
    }

    void abStageInitA() {
        MfifoOn = 0;
        abGimInit();
    }
}

