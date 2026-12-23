#include "abe/ab_effecttable.h"

extern "C" s32 OkGetSwitchFlag2(s32 type, s32 id);

class CSwitch {
public:
    s32 id;
    virtual void On() = 0;
    virtual void Off() = 0;
};

class CSwitchManager {
    s32 m_enable;
    s32 m_flag[1];
    s32 m_on[1];
    s32 m_off[1];
    CSwitch *m_switch[32];
    s32 m_count;

public:
    void Update();
};

void CSwitchManager::Update() {
    s32 change = 0;
    for (s32 i = 0; i < 1; i++) {
        s32 flag = 0;
        for (s32 j = 0; j < 32; j++) {
            if (OkGetSwitchFlag2(5, i * 32 + j) == 1) {
                flag |= 1 << j;
            }
        }
        m_on[i] = ~m_flag[i] & flag;
        m_off[i] = m_flag[i] & ~flag;
        change |= m_on[i] | m_off[i];
        m_flag[i] = flag;

        if (m_on[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_on[i] >> j) & 1) {
                    D_003BC690.Create(i * 32 + j);
                }
            }
        }
        if (m_off[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_off[i] >> j) & 1) {
                    D_003BC690.Delete(i * 32 + j);
                }
            }
        }
    }
    if (change) {
        CSwitch **p = m_switch;
        for (s32 i = 0; i < m_count; i++, p++) {
            CSwitch *sw = *p;
            s32 id = sw->id;
            s32 mask = 1 << (id % 32);
            if (m_on[id / 32] & mask) {
                sw->On();
            } else if (m_off[id / 32] & mask) {
                sw->Off();
            }
        }
    }
}
