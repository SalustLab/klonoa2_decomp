#include "abe/ab_effecttable.h"
#include <string.h>

extern EffectHandler D_003BC730[];

typedef void *(*SetEffect)(EffectStatus *);
typedef void (*DeleteEffect)(void *);
extern const SetEffect abeSetTableArray[7];
extern const DeleteEffect abeDelTableArray[7];

struct OBJWORK;

extern "C" {
extern void *abSetShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);
extern void abDeleteShibukiA(void *obj);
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

static void DeleteGate(void *obj) {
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

void CEffectTable::Count(EffectStatus *status, EffectCommand *cmd) {
    IVECTOR v;
    cmd->Get(v);
    status->count = v.y;
    status->start = v.x;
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
