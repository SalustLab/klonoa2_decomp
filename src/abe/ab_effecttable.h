#ifndef AB_EFFECTTABLE_H
#define AB_EFFECTTABLE_H

#include "types.h"

union EffectCommand {
    u16 opcode;
    struct {
        u16 type;
        u16 id;
        void *object;
    } effect;
    struct {
        u16 type;
        union {
            s16 xyz[3];
            u8 rgba[4];
            u16 alpha;
        };
    } param;

    void Get(IVECTOR &v) {
        v.x = param.xyz[0];
        v.y = param.xyz[1];
        v.z = param.xyz[2];
        v.w = 1;
    }
};

struct EffectStatus {
    FVECTOR position, scale, direction, scroll, distance, power;
    IVECTOR color;
    s32 sw, group, alpha, life, count, start, end;
} __attribute__((aligned(16)));

typedef void (*EffectHandler)(EffectStatus *, EffectCommand *);

class CEffectTable {
    s32 m_size;
    EffectCommand *m_data;
    EffectStatus m_status;

public:
    static void NoOperation(EffectStatus *, EffectCommand *);
    static void Set(EffectStatus *, EffectCommand *);
    static void Delete(EffectStatus *, EffectCommand *);
    static void Position(EffectStatus *, EffectCommand *);
    static void Scale(EffectStatus *, EffectCommand *);
    static void Direction(EffectStatus *, EffectCommand *);
    static void Color(EffectStatus *, EffectCommand *);
    static void Switch(EffectStatus *, EffectCommand *);
    static void Group(EffectStatus *, EffectCommand *);
    static void Alpha(EffectStatus *, EffectCommand *);
    static void Life(EffectStatus *, EffectCommand *);
    static void Scroll(EffectStatus *, EffectCommand *);
    static void Count(EffectStatus *, EffectCommand *);
    static void Distance(EffectStatus *, EffectCommand *);
    static void Power(EffectStatus *, EffectCommand *);
    static void End(EffectStatus *, EffectCommand *);
    void Initialize();
    void InitStatus();
    void SetData(s32 *data);
    void Create(s32 group);
    void Delete(s32 group);
};

extern CEffectTable D_003BC690;

#endif
