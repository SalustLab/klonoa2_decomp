#ifndef AB_SOUND_H
#define AB_SOUND_H

extern "C" {
#include "hoshino/h_gamesnd.h"
}

struct CSound {
    s32 m_obj;

    // 0x002659A0 forwards the split, position and reserve flag to hSeKeyOn.
    static void On(s64 split, f32 *pos, s32 reserve);

    void KeyOn(s64 split) {
        m_obj = hSeKeyOn(split, NULL, 0);
    }
};

#endif
