#include "ab_tex.h"

CTexManager CTexManager::m_instance;

void CTexManager::Initialize() {
    for (s32 index = 0; index < 672; ++index) {
        CTexManager::Instance()->m_texID[index] = 0;
    }
}

CTexManager* CTexManager::Instance() {
    return &m_instance;
}

extern "C" s32 abGetTexIndex(s32 index) {
    return CTexManager::m_instance.Index(index);
}

extern "C" s32 OkSendTex(char *name, char *buff);

void CTexManager::Load(void *fhm_buffer, void *id_buffer) {
    struct TexturePack {
        s32 count;
        s32 offsets[1];
    };
    TexturePack *pack = (TexturePack *)fhm_buffer;
    u16 *ids = (u16 *)id_buffer;
    for (s32 i = 0; i < pack->count; ++i) {
        s32 offset = pack->offsets[i];
        s32 id = OkSendTex(NULL, offset ? (char *)pack + offset : NULL);
        m_texID[ids[i]] = id;
    }
}
