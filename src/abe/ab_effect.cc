#include "abe/ab_init.h"
#include "taka/tk_effect.h"

extern "C" {

extern void abStageInitB();
extern void abAreaInit();
extern void func_00287A98();

void abEffectInit() {
    abStageInitA();
    abStageInitB();
    abAreaInit();
}

void abEff2End() {
    TkMainLoop(!GameGbl.pause_flag);
    func_00287A98();
}

}
