#include "okanoyo/okimain.h"
#include "nakano/gssub.h"

extern s32 okgetItemFlag(s32 id, s32 *flags);
extern s32 okgetItemFlag2(s32 id, s32 *flags);
extern s32 kitSetFireCpu(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type);
extern s32 kitChangeFireCpu(sceVu0FVECTOR vec, sceVu0FVECTOR size, f32 particle, u8 type, s32 idx);

s32 OkVTFireInitAreaChk(void) {
    switch (GameGbl.vision) {
        case 0x403:
        case 0x701:
        case 0x702:
        case 0x703:
        case 0x705:
        case 0x800:
        case 0x801:
        case 0x802:
        case 0x803:
        case 0x804:
        case 0x805:
        case 0xD02:
            return 1;
        default:
            return 0;
    }
}

void OkVTDataSet(SI_WORK *si) {
    sceVu0FVECTOR size = {2.0f, 1.0f, 2.0f, 1.0f};
    f32 particle = 0.0f;
    f32 small = 1.0f;
    f32 medium = 2.0f;
    f32 large = 4.0f;
    s32 i, type;

    for (i = 0; i < 256; i++, si++) {
        if (!okgetItemFlag(i, okitemflagX)) {
            continue;
        }
        type = okgetItemFlag2(i, okitemflag2);
        if (type == 0 || type == 1) {
            continue;
        }
        switch (type) {
            case 2:
                SETVEC(size, small, small, small, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
            case 4:
                SETVEC(size, large, large, large, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
            case 5:
                SETVEC(size, small, small, small, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 1);
                break;
            case 6:
                SETVEC(size, medium, medium, medium, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 1);
                break;
            case 7:
                SETVEC(size, large, large, large, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 1);
                break;
            case 8:
                SETVEC(size, small, small, small, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
            case 3:
                SETVEC(size, medium, medium, medium, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
            case 9:
                SETVEC(size, medium, medium, medium, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
            case 10:
                SETVEC(size, large, large, large, 1.0f);
                kitSetFireCpu(si->pos, size, particle, 0);
                break;
        }
    }
}

s32 OkVFireSet(sceVu0FVECTOR pos, s32 type) {
    sceVu0FVECTOR size;
    f32 r = (rand() % 4096) / 4096.0f;

    SETVEC(size, r + 1.0f, r + 1.2f, r + 1.0f, 1.0f);
    switch (type) {
        case 0:
            break;
        case 1:
            SETVEC(size, r + 2.0f, r + 2.0f, r + 2.0f, 1.0f);
            break;
        case 2:
            SETVEC(size, r + 4.0f, r + 2.0f, r + 4.0f, 1.0f);
            break;
        case 3:
            SETVEC(size, r + 6.0f, r + 2.0f, r + 6.0f, 1.0f);
            break;
    }
    return kitSetFireCpu(pos, size, 0.1f, 0);
}

void OkVFireRePos(sceVu0FVECTOR pos, s32 type, s32 idx) {
    sceVu0FVECTOR size;
    f32 r = (rand() % 4096) / 4096.0f;

    SETVEC(size, r + 1.0f, r + 1.2f, r + 1.0f, 1.0f);
    switch (type) {
        case 0:
            break;
        case 1:
            SETVEC(size, r + 2.0f, r + 2.0f, r + 2.0f, 1.0f);
            break;
        case 2:
            SETVEC(size, r + 4.0f, r + 2.0f, r + 4.0f, 1.0f);
            break;
        case 3:
            SETVEC(size, r + 6.0f, r + 2.0f, r + 6.0f, 1.0f);
            break;
    }
    kitChangeFireCpu(pos, size, 0.1f, 0, idx);
}

// ItemDrawTestCoreV
void func_001DD0B0(OBJWORK *objw, sceVu0FVECTOR pos, s32 type) {
    f32 small = 16.0f, medium = 32.0f, large = 64.0f;
    sceVu0FVECTOR v0 = {0.0f, -small * 2.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v1 = {-small, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v2 = {small, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v3 = {0.0f, -medium * 2.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v4 = {-medium, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v5 = {medium, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v6 = {0.0f, -large * 2.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v7 = {-large, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR v8 = {large, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR org;
    sceVu0IVECTOR red = {255, 0, 0, 127};
    sceVu0IVECTOR blue = {0, 0, 255, 127};
    sceVu0IVECTOR yellow = {255, 255, 0, 127};

    switch (type) {
        case 8:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v0, v1, v2, org, objw->rot, yellow);
            break;
        case 9:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v3, v4, v5, org, objw->rot, yellow);
            break;
        case 10:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v6, v7, v8, org, objw->rot, yellow);
            break;
        case 5:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v0, v1, v2, org, objw->rot, blue);
            break;
        case 6:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v3, v4, v5, org, objw->rot, blue);
            break;
        case 7:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v6, v7, v8, org, objw->rot, blue);
            break;
        case 2:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v0, v1, v2, org, objw->rot, red);
            break;
        case 3:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v3, v4, v5, org, objw->rot, red);
            break;
        case 4:
            SETVEC(org, pos[0], pos[1], pos[2], 1.0f);
            _nkDrawTTriangle(v6, v7, v8, org, objw->rot, red);
            break;
        // The 34-entry retail table at 0x003EE280 routes 11 through 35 to the epilogue.
        case 11 ... 35:
            break;
    }
}
