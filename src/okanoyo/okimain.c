#include "okanoyo/okimain.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/debug/i_alc.h"
#include "nakano/main.h"
#include "harada/hr_mapdr.h"
#include "hoshino/h_gamesnd.h"
#include "kazuya.h"

extern OKDATA okdata;
extern OBJWORK *OkGetKloPtr(void);
extern HERO_WORK *OkGetKloWork2(void);
extern HITTBL2 *OkZakoDefHITTBL2(s16 id);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *hit);
extern void abSetItemptclB(sceVu0FVECTOR pos, s32 count);
extern void abSetItemptclC(sceVu0FVECTOR pos, s32 count);
extern void OkVTDataSet(SI_WORK *si);
extern void func_001DD0B0(OBJWORK *objw, sceVu0FVECTOR pos, s32 id);

s32 *okitemflag = NULL;
s32 okitemflagX[9] = {};
s32 okitemflagD[9] = {};
s32 okitemflag2[33] = {};
s32 okitemKeyflag = 0;
s32 okitemKeyusedflag = 0;
s32 okitemKeyID = 0;
s32 okitemSwitchflag = 0;
s32 okitemSwitchID = 0;
s32 okitemKeyIDtrg = 0;
s32 okitemSwitchIDtrg = 0;
s32 repcnt = 0;
s32 reptrv = 0;
s32 baktrv = 0;
s32 trgtrv = 0;
s32 okitemDebugflag[9] = {};
sceVu0FMATRIX okdefnlx = {};
sceVu0FMATRIX okdeflcx = {};
f32 lip = 0.0f;
f32 lipx = 0.0f;
void OkDefLight(void) {
    sceVu0FVECTOR a, b, c, d;

    a[0] = 0.5f;
    a[1] = 0.5f;
    a[2] = 0.0f;
    a[3] = 0.0f;
    b[0] = -0.5f;
    b[1] = -0.5f;
    b[2] = 0.0f;
    b[3] = 0.0f;
    c[0] = 0.0f;
    c[1] = 0.0f;
    c[2] = 1.0f;
    c[3] = 0.0f;
    sceVu0NormalLightMatrix(okdefnlx, a, b, c);

    a[0] = 0.5f;
    a[1] = 0.5f;
    a[2] = 0.5f;
    a[3] = 0.0f;
    b[0] = 0.15f;
    b[1] = 0.15f;
    b[2] = 0.15f;
    b[3] = 0.0f;
    c[0] = 0.0f;
    c[1] = 0.0f;
    c[2] = 0.0f;
    c[3] = 0.0f;
    d[0] = 0.5f;
    d[1] = 0.5f;
    d[2] = 0.5f;
    d[3] = 0.0f;
    sceVu0LightColorMatrix(okdeflcx, a, b, c, d);
}

// Retail passes the full index to the EE variable shifts, which use its low five bits.
void oksetItemFlag(s32 id, s32 *flags) {
    flags[id / 32] |= 1U << id;
}

void okresetItemFlag(s32 id, s32 *flags) {
    flags[id / 32] &= ~(1U << id);
}

s32 okgetItemFlag(s32 id, s32 *flags) {
    return (flags[id / 32] >> id) & 1;
}

s32 okgetItemFlag2(s32 id, s32 *flags) {
    s32 index = id / 8;
    s32 shift = id * 4;
    return (flags[index] >> shift) & 15;
}

void ItemDrawTestCore(OBJWORK *objw, sceVu0FVECTOR pos, s32 type) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;

    switch (type) {
        case 0:
        case 1:
            sceVu0UnitMatrix(m);
            v[0] = pos[0];
            v[1] = pos[1];
            v[2] = pos[2];
            v[3] = 1.0f;
            sceVu0RotMatrixY(m, m, objw->rot[1]);
            sceVu0TransMatrix(m, m, v);
            sceVu0ScaleVectorXYZ(m[0], m[0], 0.35f);
            sceVu0ScaleVectorXYZ(m[1], m[1], 0.35f);
            sceVu0ScaleVectorXYZ(m[2], m[2], 0.35f);
            sceVu0MulMatrix(m, GameGbl.wsm, m);
            if (type == 0) {
                hrDrawVpoi(m, (VPOINFO *)objw->reg3, 0);
            } else {
                hrDrawVpoi(m, (VPOINFO *)objw->reg4, 0);
            }
            break;
    }
}

void ItemDrawTestMain(OBJWORK *objw) {
    SI_WORK *si = (SI_WORK *)objw->reg0;
    // Retail reserves 0xE0 bytes of vector and matrix locals and uses nlm at sp + 0x60.
    sceVu0FVECTOR pos, rot;
    sceVu0FMATRIX m, nlm, lcm;
    s32 i, type;

    sceVu0UnitMatrix(nlm);
    sceVu0RotMatrixY(nlm, nlm, objw->rot[1]);
    sceVu0MulMatrix(nlm, okdefnlx, nlm);
    hrDrawVpoLt(nlm, okdeflcx);
    for (i = 0; i < 256; i++, si++) {
        if (okgetItemFlag(i, okitemflagD)) {
            type = okgetItemFlag2(i, okitemflag2);
            if (type < 2) {
                ItemDrawTestCore(objw, si->pos, type);
            } else if (ItemSetFlag) {
                func_001DD0B0(objw, si->pos, type);
            }
        }
    }
}

s32 OkDPcnt(void) {
    return OkDebDPcnt;
}

s32 OkDPSTcnt(void) {
    return OkDebDPStcnt;
}

s32 OkHTcnt(void) {
    return OkDebHTcnt;
}

s32 OkKLcnt(void) {
    return OkDebKLcnt;
}

s32 OkEXcnt(void) {
    return OkDebEXcnt;
}

s32 OkMelfCnt(void) {
    return OkM_ElfCnt;
}

OKDATA *OkOkanoData(void) {
    okdata.ExID = OkDebEXId & 0xFF;
    okdata.pad0 = 0x123;
    okdata.pad1 = 0x4567;
    okdata.pad2 = 0x89AB;
    return &okdata;
}

s32 ItemMainHitJob(sceVu0FVECTOR pos, s32 type, s32 type2, s32 *sebuf, s32 bufc) {
    HERO_WORK *herow = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr();
    s32 old = OkDebDPcnt;
    HITTBL2 *hit;
    s32 life = GameGbl.kloLife[0];

    if (life) {
        hit = OkZakoDefHITTBL2(0x100 | type);
        switch (type) {
            case 0:
                if (OkZakoKLHitCheckGeneral(pos, hit)) {
                    if (OkDebM_Elf) {
                        abSetItemptclC(pos, 2);
                        hSeKeyOn(0x4B04B01CA00303L, pos, 0);
                        OkDebDPcnt += 2;
                        OkDebDPStcnt += 2;
                    } else {
                        abSetItemptclB(pos, 2);
                        hSeKeyOn(0x4B04B01CA00302L, pos, 0);
                        OkDebDPcnt += 1;
                        OkDebDPStcnt += 1;
                    }
                    OkDebDPTrg = 1;
                    if ((old < 100 && OkDebDPcnt >= 100) || (old < 200 && OkDebDPcnt >= 200)) {
                        s32 vision = GameGbl.vision >> 8;
                        if (vision != 18 && vision != 19) {
                            hSeKeyOn(0x4B04B01CA00306L, pos, 0);
                            GameGbl.kloZanki[0]++;
                        }
                    }
                    return 0;
                }
                break;
            case 1:
                if (OkZakoKLHitCheckGeneral(pos, hit)) {
                    if (OkDebM_Elf) {
                        abSetItemptclC(pos, 4);
                        hSeKeyOn(0x4B04B01CA00304L, pos, 0);
                        OkDebDPcnt += 10;
                        OkDebDPStcnt += 10;
                    } else {
                        abSetItemptclB(pos, 4);
                        hSeKeyOn(0x4B04B01CA00305L, pos, 0);
                        OkDebDPcnt += 5;
                        OkDebDPStcnt += 5;
                    }
                    OkDebDPTrg = 1;
                    if ((old < 100 && OkDebDPcnt >= 100) || (old < 200 && OkDebDPcnt >= 200)) {
                        s32 vision = GameGbl.vision >> 8;
                        if (vision != 18 && vision != 19) {
                            hSeKeyOn(0x4B04B01CA00306L, pos, 0);
                            GameGbl.kloZanki[0]++;
                        }
                    }
                    return 0;
                }
                break;
        }
        return -1;
    }
    return life;
}

void I_Main(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr();
    s32 i = 0;
    SI_WORK *si;
    s32 type;

    if (objw->bun0 == 0) {
        objw->reg0 = (s32)siworkp;
        if (itemdataflag != -1) {
            OkItemDataInport((s32 *)ITEMDataBuffp, (SI_WORK *)objw->reg0);
        }
        objw->draw = ItemDrawTestMain;
        objw->bun0++;
        objw->reg3 = (s32)OkDPGVpo;
        objw->reg4 = (s32)OkDPBVpo;
        OkDefLight();
        objw->reg5 = (s32)getmem(0x100);
        // The initialisation loop at 0x001CFCC8 has no item writes.
        for (i = 0; i < 256; i++) {
        }
        OkVTDataSet((SI_WORK *)objw->reg0);
    }
    for (i = 0; i < 9; i++) {
        okitemflagD[i] = 0;
    }
    si = (SI_WORK *)objw->reg0;
    for (i = 0; i < 256; i++, si++) {
        if (!okgetItemFlag(i, okitemflagX) || okgetItemFlag(i, okitemflag) == 1) {
            continue;
        }
        if (OkGetDistanceXYZ(si->pos, klo->posi) > 4096.0f) {
            continue;
        }
        oksetItemFlag(i, okitemflagD);
        type = okgetItemFlag2(i, okitemflag2);
        if (type == 0 || type == 1) {
            if (ItemMainHitJob(si->pos, type, 0, (s32 *)objw->reg5, 20) != -1) {
                oksetItemFlag(i, okitemflag);
            }
        }
    }
    objw->rot[1] += M_PIf / 64.0f;
    NORMRAD(objw->rot[1]);
}
