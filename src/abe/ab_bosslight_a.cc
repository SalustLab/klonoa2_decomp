#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct BossLightParticle : CObject {
    sceVu0FVECTOR pos;
    f32 scale;
    s16 alpha;
};

struct BossLightCommand {
    u8 unk00[0x10];
    sceVu0FVECTOR pos;
    u8 unk20[0xC];
    s32 alpha;
};

struct BossLightWork {
    u8 data[0xE0];
    static bool Create(OBJWORK *&objw, BossLightWork *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (BossLightWork *)getmem(sizeof(BossLightWork));
        objw->stat0 = 6;
        objw->stat1 = 69;
        objw->work = work;
        objw->bun0 = 0;
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" {

void func_00243520(BossLightParticle *p, BossLightCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    p->scale = 0.15f;
    p->alpha = cmd->alpha;
}

s32 func_00243548(BossLightParticle *p) {
    p->scale *= 1.075f;
    p->alpha -= 5;
    if (p->alpha < 6) p->Delete();
    return 1;
}

BossLightParticle *func_002443E0(ParticlePool<BossLightParticle> *pool, BossLightParticle *top) {
    return pool->Next(top);
}

void func_00243F40(void *, OBJWORK *);

void func_00244608(OBJWORK *objw) {
    func_00243F40(objw->work, objw);
}

void func_00243948(void *, f32 *, f32, f32, s32, s32 *);

OBJWORK *abSetBossLightA(f32 *pos, f32 scale, s32 life) {
    CIVector color(128, 128, 128, 192);
    OBJWORK *objw;
    BossLightWork *work;
    if (BossLightWork::Create(objw, work, pos)) {
        objw->drmiref = objw->dreff = func_00244608;
        func_00243948(work, pos, 5.0f, scale, life - 36, &color.x);
    }
    return objw;
}

void func_00244290(OBJWORK *objw) {
    if (objw) objw->bun0 = 2;
}
}
