#include "tk_effect.h"

// The vtable at 0x003F24E8 refers to the CMoveGim and CTkEffect RTTI.
class CTkEffect {
public:
    virtual void Init(s32 id);
    virtual void func_002E70B8();
    virtual void Draw();
    virtual void func_002E70A8();
    virtual void Setup();

    u8 unk[0x7FC];
};

struct CMoveGim : CTkEffect {
    sceVu0FVECTOR pos[32][2];
    s32 u[32][2];
    s32 v[32][2];
    s32 alpha[32][2];
    u8 unkF00[8];
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    s32 unkF18;
    s32 unkF1C;
};

extern "C" {

void func_002E6860(CTkEffect *obj, s32 id);
void func_002EF168(CMoveGim *obj);

void func_002EF330(CMoveGim *obj, s32 id) {
    func_002E6860(obj, id);
    obj->Setup();
    obj->unkF1C = 0;
    obj->unkF18 = 0;
    func_002EF168(obj);
}

}
