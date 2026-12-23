#ifndef AB_TEX_H
#define AB_TEX_H

#include "abe.h"

#ifdef __cplusplus

class CTexManager {
    protected:
        s32 m_texID[672];

    public:
        static CTexManager m_instance;
        static void Initialize();
        static CTexManager* Instance();
        s32 Index(s32 index) { return m_texID[index]; }
};

#endif // __cplusplus

#endif
