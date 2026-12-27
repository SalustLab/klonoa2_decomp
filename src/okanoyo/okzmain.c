#include "okanoyo/okzmain.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"
#include "nakano/main.h"

extern OBJWORK *OkGetKloPtr(void);
extern HITTBL2 okkldmhitR;
extern s32 OkjumpTrg;
extern s32 klmcn;
extern void OkHandyCamMan(void);
extern void OkCamDispTest(void);
extern void ZAKO_Out(void);

sceVu0FVECTOR klspd = {};
sceVu0FVECTOR klposb = {};
void OkZakoJobInit(void) {
}

void OkZakoJobMain(void) {
    OBJWORK *klo = OkGetKloPtr();

    if (OkZakoFuncOn) {
        OkjumpTrg = 0;
        klspd[0] = klo->posi[0] - klposb[0];
        klspd[1] = klo->posi[1] - klposb[1];
        klspd[2] = klo->posi[2] - klposb[2];
        klposb[0] = klo->posi[0];
        klposb[1] = klo->posi[1];
        klposb[2] = klo->posi[2];
        klposb[3] = klo->posi[3];
        klmcn = GetMichinori(&klo->rtw);
        switch (klo->bun1) {
            case 2:
            case 3:
                okkldmhit = &okkldmhitB;
                okkzathit = &okkzathitB;
                okitgthit = okdefhittbl2I2;
                break;
            default:
                okkldmhit = &okkldmhitN;
                okkzathit = &okkzathitN;
                okitgthit = okdefhittbl2I;
                if (klo->reg0 & 0x400) {
                    okkldmhit = &okkldmhitR;
                }
                break;
        }
        if (zakodataflag == -1) {
            return;
        } else {
            if (!GameGbl.pause_flag) {
                OkHandyCamMan();
                ZAKO_Out();
            }
            OkCamDispTest();
        }
    }
}

extern void Z_Walk00(OBJWORK *objw);
extern void func_001F1658(OBJWORK *objw);
extern void func_001F21A8(OBJWORK *objw);
extern void func_001F2C90(OBJWORK *objw);
extern void func_001BA500(OBJWORK *objw);
extern void func_001B98A0(OBJWORK *objw);
extern void func_001BB600(OBJWORK *objw);
extern void func_001F49A0(OBJWORK *objw);
extern void Z_Walk10(OBJWORK *objw);
extern void Z_Flic00(OBJWORK *objw);
extern void func_001CC9F0(OBJWORK *objw);
extern void G_Wnd00(OBJWORK *objw);
extern void func_001CECC0(OBJWORK *objw);
extern void func_001CA690(OBJWORK *objw);
extern void G_Gun00(OBJWORK *objw);
extern void G_Base00(OBJWORK *objw);
extern void func_001C4080(OBJWORK *objw);
extern void func_001C5F38(OBJWORK *objw);
extern void func_001C6D18(OBJWORK *objw);
extern void func_001C71F0(OBJWORK *objw);
extern void func_001C7998(OBJWORK *objw);
extern void func_001C8A80(OBJWORK *objw);
extern void Z_Walk04(OBJWORK *objw);
extern void Z_Walk05(OBJWORK *objw);
extern void Z_Walk06(OBJWORK *objw);
extern void Z_Walk07(OBJWORK *objw);
extern void Z_Walk08(OBJWORK *objw);
extern void func_001D70B8(OBJWORK *objw);
extern void func_001D7408(OBJWORK *objw);
extern void func_001D7CA8(OBJWORK *objw);
extern void M_Snd00(OBJWORK *objw);
extern void Z_Walk02(OBJWORK *objw);
extern void Z_Walk03(OBJWORK *objw);
extern void Z_Walk01(OBJWORK *objw);
extern void func_001D8BF8(OBJWORK *objw);
extern void M_Msil01(OBJWORK *objw);
extern void abObjFireB(OBJWORK *objw);
extern void I_Sub00(OBJWORK *objw);
extern void I_Swit00(OBJWORK *objw);
extern void func_001D6C50(OBJWORK *objw);
extern void func_001C9720(OBJWORK *objw);
extern void func_001F33C8(OBJWORK *objw);
extern void func_001F39B8(OBJWORK *objw);
extern void func_001C9508(OBJWORK *objw);

void ObjOFunc(OBJWORK *objw) {
    switch (objw->stat1) {
        case 0x800:
            Z_Walk00(objw);
            break;
        case 0x801:
            func_001F1658(objw);
            break;
        case 0x802:
            func_001F21A8(objw);
            break;
        case 0x811:
            func_001F2C90(objw);
            break;
        case 0x803:
            func_001BA500(objw);
            break;
        case 0x804:
            func_001B98A0(objw);
            break;
        case 0x805:
            func_001BB600(objw);
            break;
        case 0x1000:
            func_001F49A0(objw);
            break;
        case 0x80B:
            Z_Walk10(objw);
            break;
        case 0x80A:
            Z_Flic00(objw);
            break;
        case 0x2000:
            func_001CC9F0(objw);
            break;
        case 0x2001:
            G_Wnd00(objw);
            break;
        case 0x2008:
            func_001CECC0(objw);
            break;
        case 0x2002:
            func_001CA690(objw);
            break;
        case 0x2003:
            G_Gun00(objw);
            break;
        case 0x2004:
            G_Base00(objw);
            break;
        case 0x2005:
            func_001C4080(objw);
            break;
        case 0x2006:
            func_001C5F38(objw);
            break;
        case 0x2007:
            func_001C6D18(objw);
            break;
        case 0x200C:
            func_001C71F0(objw);
            break;
        case 0x200E:
            func_001C7998(objw);
            break;
        case 0x2010:
            func_001C8A80(objw);
            break;
        case 0x808:
            Z_Walk04(objw);
            break;
        case 0x80C:
            Z_Walk05(objw);
            break;
        case 0x80D:
            Z_Walk06(objw);
            break;
        case 0x80E:
            Z_Walk07(objw);
            break;
        case 0x80F:
            Z_Walk08(objw);
            break;
        case 0x3000:
            func_001D70B8(objw);
            break;
        case 0x3001:
            func_001D7408(objw);
            break;
        case 0x3002:
            func_001D7CA8(objw);
            break;
        case 0x3007:
            M_Snd00(objw);
            break;
        case 0x806:
            Z_Walk02(objw);
            break;
        case 0x810:
            Z_Walk03(objw);
            break;
        case 0x807:
            Z_Walk01(objw);
            break;
        case 0x3800:
            func_001D8BF8(objw);
            break;
        case 0x3801:
            M_Msil01(objw);
            break;
        case 0x4000:
            abObjFireB(objw);
            break;
        case 0x4100:
            I_Sub00(objw);
            break;
        case 0x4101:
            I_Swit00(objw);
            break;
        case 0x4102:
            func_001D6C50(objw);
            break;
        case 0x2009:
            func_001C9720(objw);
            break;
        case 0x200A:
            func_001F33C8(objw);
            break;
        case 0x200F:
            func_001F39B8(objw);
            break;
        case 0x200B:
            func_001C9508(objw);
            break;
    }
}

extern void Z_Balloon00(OBJWORK *objw);
extern void Z_Balloon01(OBJWORK *objw);
extern void Z_BalloonXX(OBJWORK *objw);
extern void B_Man00(OBJWORK *objw);
extern void D_Csr00(OBJWORK *objw);
extern void I_Main(OBJWORK *objw);
extern void M_Chip00(OBJWORK *objw);

void ObjOTest(OBJWORK *objw) {
    switch (objw->stat1) {
        case 0:
            Z_Balloon00(objw);
            break;
        case 1:
            Z_Balloon01(objw);
            break;
        case 2:
            Z_BalloonXX(objw);
            break;
        case 3:
            B_Man00(objw);
            break;
        case 0x3400:
            D_Csr00(objw);
            break;
        case 0x1000:
            I_Main(objw);
            break;
        case 0x4080:
            M_Chip00(objw);
            break;
    }
}
