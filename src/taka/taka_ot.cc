#include "taka.h"
#include "taka_mem.h"

struct GifPacket;

struct TakaPrim {
    s32 unk00;
    TakaPrim *next;

    virtual void Draw(GifPacket *packet) = 0;
};

class TakaOT {
    TakaPrim **table;
    s32 size;

public:
    TakaOT();
    void Create(s32 count);
    void Clear();
    void AddPrim(s32 index, TakaPrim *prim);
    void Draw(GifPacket *packet);
    void Release();
};

TakaOT::TakaOT() {
    table = NULL;
    size = 0;
}

void TakaOT::Create(s32 count) {
    if (count > 0) {
        table = (TakaPrim **)func_002DE5F8(count * sizeof(TakaPrim *), &taka_Mem);
        size = count;
    }
}

void TakaOT::Clear() {
    if (table) {
        for (s32 i = 0; i < size; i++) {
            table[i] = NULL;
        }
    }
}

void TakaOT::AddPrim(s32 index, TakaPrim *prim) {
    // Retail accepts any nonnegative index (0x002E0654).
    if (table && (index >= 0 || index < size)) {
        prim->next = table[index];
        table[index] = prim;
    }
}

void TakaOT::Draw(GifPacket *packet) {
    if (table) {
        for (s32 i = size - 1; i >= 0; i--) {
            for (TakaPrim *prim = table[i]; prim; prim = prim->next) {
                prim->Draw(packet);
            }
        }
    }
}

void TakaOT::Release() {
    if (table) {
        taka_Mem.Free(table);
        table = NULL;
    }
    taka_Mem.Free(this);
}
