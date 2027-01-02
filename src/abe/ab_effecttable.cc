extern "C" {
#include <libvu0.h>
}

#include "abe/ab_effecttable.h"
#include "abe/ab_worklist.h"
#include <string.h>
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern EffectHandler D_003BC730[];

typedef void *(*SetEffect)(EffectStatus *);
typedef void (*DeleteEffect)(void *);
extern const SetEffect abeSetTableArray[7];
extern const DeleteEffect abeDelTableArray[7];

struct OBJWORK;

extern "C" {
extern void *abSetShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);
extern void abDeleteShibukiA(void *obj);
extern OBJWORK *func_002C87F8(f32 *pos, f32 *speed, f32 scale, s32 *color, f32 dzoom, s32 life, s32 mode);
extern void abLocateSmokeE(OBJWORK *, f32 *);
extern void func_002C8978(OBJWORK *obj);
extern void *func_0023C560(f32 *pos, s32 id);
extern void abDeleteEnergyForgeFire(void *obj);
extern void *func_002C8E18(f32 *pos, f32 *dir, s32 start, s32 count);
extern void abDeleteSmokeTK(void *obj);
}

static void *SetShibukiA(EffectStatus *status) {
    f32 scale = status->scale.x;
    return abSetShibukiA(&status->position.x, scale * 50.0f, scale * 8.0f, scale * 0.15f, &status->color.x);
}

static void DeleteShibukiA(void *obj) {
    abDeleteShibukiA(obj);
}

static void *SetSmokeE(EffectStatus *status) {
    // Retail clears a local vector at 0x00255518 but passes the status colour.
    sceVu0IVECTOR color;
    color[0] = 0;
    color[1] = 0;
    color[2] = 0;
    color[3] = 0;
    ee_normalize_vf2((f32 *)0x70000000, &status->direction.x);
    ee_scale_xyz((f32 *)0x70000000, (f32 *)0x70000000, status->power.x);
    OBJWORK *obj = func_002C87F8(NULL, (f32 *)0x70000000, status->scale.x, &status->color.x,
                                 status->scroll.x, status->life, status->alpha);
    abLocateSmokeE(obj, &status->position.x);
    return obj;
}

static void DeleteSmokeE(void *obj) {
    func_002C8978((OBJWORK *)obj);
}

static void *SetAuraA(EffectStatus *status) {
    return func_0023C560(&status->position.x, 5);
}

static void DeleteAuraA(void *obj) {
    abDeleteEnergyForgeFire(obj);
}

static void *SetSmokeTK(EffectStatus *status) {
    return func_002C8E18(&status->position.x, &status->direction.x, status->start, status->count);
}

static void DeleteSmokeTK(void *obj) {
    abDeleteSmokeTK(obj);
}

struct EffectGate : CObject {
    sceVu0FVECTOR normal, position;
    f32 distance;
    s16 sw;
    u8 on, reverse;
    u8 pad[8];

    void Init(f32 *pos, f32 *dir, f32 radius, s32 id, bool enabled, bool rev) {
        ee_copy_qword(position, pos);
        f32 *plane = normal;
        ee_normalize_vf2(plane, dir);
        plane[3] = -sceVu0InnerProduct(pos, plane);
        distance = radius;
        sw = id;
        on = enabled;
        reverse = rev;
    }
};

struct GatePool {
    struct Iterator {
        EffectGate *ptr;
        Iterator(EffectGate *p) : ptr(p) {}
        Iterator(const Iterator &i) : ptr(i.ptr) {}
    };
    EffectGate *begin, *end;
    s32 capacity;
    EffectGate *available;
};

extern "C" GatePool D_3BC7A0;
extern "C" EffectGate *func_00255350(GatePool *, EffectGate *);

static void *SetGateOn(EffectStatus *status) {
    GatePool::Iterator it(D_3BC7A0.begin);
    EffectGate *gate = func_00255350(&D_3BC7A0, it.ptr);
    gate->Init(&status->position.x, &status->direction.x, status->distance.x, status->sw, true, false);
    return gate;
}

static void DeleteGate(void *obj) {
}

static void *SetGateOff(EffectStatus *status) {
    GatePool::Iterator it(D_3BC7A0.begin);
    EffectGate *gate = func_00255350(&D_3BC7A0, it.ptr);
    gate->Init(&status->position.x, &status->direction.x, status->distance.x, status->sw, false, false);
    return gate;
}

static void *SetGateRev(EffectStatus *status) {
    GatePool::Iterator it(D_3BC7A0.begin);
    EffectGate *gate = func_00255350(&D_3BC7A0, it.ptr);
    gate->Init(&status->position.x, &status->direction.x, status->distance.x, status->sw, false, true);
    return gate;
}

void CEffectTable::NoOperation(EffectStatus *, EffectCommand *) {
}

void CEffectTable::Set(EffectStatus *status, EffectCommand *cmd) {
    SetEffect table[7];
    memcpy(table, abeSetTableArray, sizeof(table));
    cmd->effect.object = table[cmd->effect.id](status);
}

void CEffectTable::Delete(EffectStatus *, EffectCommand *cmd) {
    DeleteEffect table[7];
    memcpy(table, abeDelTableArray, sizeof(table));
    table[cmd->effect.id](cmd->effect.object);
    cmd->effect.object = 0;
}

struct EffectXYZ {
    EffectCommand *cmd;

    EffectXYZ(EffectCommand *command) : cmd(command) {}

    void Store(FVECTOR &dst) {
        s32 x = cmd->param.xyz[0], y = cmd->param.xyz[1], z = cmd->param.xyz[2];
        ((s32 *)0x70000040)[0] = x;
        ((s32 *)0x70000040)[1] = y;
        ((s32 *)0x70000040)[2] = z;
        ee_itof0_vf2(&dst.x, (s32 *)0x70000040);
        dst.w = 1.0f;
    }
};

void CEffectTable::Position(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->position);
}

void CEffectTable::Scale(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->scale);
    ee_scale_xyzw(&status->scale.x, &status->scale.x, 0.01f);
}

void CEffectTable::Direction(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->direction);
}

void CEffectTable::Color(EffectStatus *status, EffectCommand *cmd) {
    s32 r = cmd->param.rgba[0];
    s32 g = cmd->param.rgba[1];
    s32 b = cmd->param.rgba[2];
    s32 a = cmd->param.rgba[3];
    status->color.x = r;
    status->color.y = g;
    status->color.z = b;
    status->color.w = a;
}

void CEffectTable::Switch(EffectStatus *status, EffectCommand *cmd) {
    IVECTOR v;
    cmd->Get(v);
    status->sw = v.x;
}

void CEffectTable::Group(EffectStatus *status, EffectCommand *cmd) {
    IVECTOR v;
    cmd->Get(v);
    status->group = v.x;
}

void CEffectTable::Alpha(EffectStatus *status, EffectCommand *cmd) {
    status->alpha = cmd->param.alpha;
}

void CEffectTable::Life(EffectStatus *status, EffectCommand *cmd) {
    IVECTOR v;
    cmd->Get(v);
    status->life = v.x;
}

void CEffectTable::Scroll(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->scroll);
    ee_scale_xyzw(&status->scroll.x, &status->scroll.x, 0.01f);
}

void CEffectTable::Count(EffectStatus *status, EffectCommand *cmd) {
    IVECTOR v;
    cmd->Get(v);
    status->count = v.y;
    status->start = v.x;
}

void CEffectTable::Distance(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->distance);
}

void CEffectTable::Power(EffectStatus *status, EffectCommand *cmd) {
    EffectXYZ(cmd).Store(status->power);
    ee_scale_xyzw(&status->power.x, &status->power.x, 0.01f);
}

void CEffectTable::End(EffectStatus *status, EffectCommand *) {
    status->end = 1;
}

void CEffectTable::Initialize() {
    m_data = 0;
}

void CEffectTable::InitStatus() {
    // Retail leaves group and power unchanged.
    m_status.position.x = 0.0f;
    m_status.position.y = 0.0f;
    m_status.position.z = 0.0f;
    m_status.position.w = 1.0f;
    m_status.scale.x = 1.0f;
    m_status.scale.y = 1.0f;
    m_status.scale.z = 1.0f;
    m_status.scale.w = 1.0f;
    m_status.direction.x = 0.0f;
    m_status.direction.y = 1.0f;
    m_status.direction.z = 0.0f;
    m_status.direction.w = 1.0f;
    m_status.scroll.x = 1.0f;
    m_status.scroll.y = 1.0f;
    m_status.scroll.z = 1.0f;
    m_status.scroll.w = 1.0f;
    m_status.distance.x = 0.0f;
    m_status.distance.y = 0.0f;
    m_status.distance.z = 0.0f;
    m_status.distance.w = 1.0f;
    m_status.color.x = 128;
    m_status.color.y = 128;
    m_status.color.z = 128;
    m_status.color.w = 128;
    m_status.sw = 0;
    m_status.alpha = 0;
    m_status.life = 0;
    m_status.count = 0;
    m_status.start = 0;
    m_status.end = 0;
}

void CEffectTable::SetData(s32 *data) {
    m_size = *data;
    m_data = (EffectCommand *)(data + 4);
}

void CEffectTable::Create(s32 group) {
    if (m_data) {
        InitStatus();
        D_003BC730[1] = Set;
        for (EffectCommand *cmd = m_data; cmd < m_data + m_size; cmd++) {
            if (cmd->opcode == 1 && m_status.group != group) {
                continue;
            }
            D_003BC730[cmd->opcode](&m_status, cmd);
            if (m_status.end) {
                break;
            }
        }
    }
}

void CEffectTable::Delete(s32 group) {
    if (m_data) {
        InitStatus();
        D_003BC730[1] = Delete;
        for (EffectCommand *cmd = m_data; cmd < m_data + m_size; cmd++) {
            if (cmd->opcode == 1 && m_status.group != group) {
                continue;
            }
            D_003BC730[cmd->opcode](&m_status, cmd);
            if (m_status.end) {
                break;
            }
        }
    }
}

extern "C" void func_00255F40(ParticleStorage<EffectGate> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" EffectGate *func_00255FE0(ParticleStorage<EffectGate> *pool, EffectGate *top) {
    ParticleStorage<EffectGate>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    EffectGate *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

// __sn_cpp_structors[1] at 0x00331920 points here. As in ab_effect.cc,
// the empty initializer follows the same particle storage search.
extern "C" void __unk_ctor1() {
}
