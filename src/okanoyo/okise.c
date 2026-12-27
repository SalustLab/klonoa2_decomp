#include "okanoyo.h"
#include "hoshino/h_gamesnd.h"

extern s32 OkSeRequset(s64 spt, f32 *pos, s32 pad, s32 type, s32 *rq);

s32 OkSeOnReqI(sceVu0FVECTOR pos, s32 se_no, s32 *sebuf, s32 bufc) {
    s32 i;

    for (i = 0; i < bufc; i++) {
        if (!(sebuf[i] & 0xC0000000)) {
            sebuf[i] = se_no | 0x80000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeOffReqI(sceVu0FVECTOR pos, s32 se_no, s32 *sebuf, s32 bufc) {
    s32 i;

    for (i = 0; i < bufc; i++) {
        if (sebuf[i] & 0x80000000) {
            continue;
        }
        if ((sebuf[i] & 0x40000000) && (sebuf[i] & 0xFFFF) == se_no) {
            sebuf[i] |= 0x20000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeLoopClr(s32 *sebuf, s32 bufc) {
    s32 i, id;

    for (i = 0; i < bufc; i++) {
        if (sebuf[i] & 0x40000000) {
            id = (sebuf[i] >> 16) & 0xFFF;
            if (id == 0xFFF) {
                id = -1;
            }
            hSeKeyOff(id);
            sebuf[i] |= 0x20000000;
        }
    }
    return -1;
}

// setItemMainSndEff retains the empty loop in both demo and retail.
static void func_001D39C8(OBJWORK *objw, s32 *sebuf, s32 bufc) {
    s32 i;

    for (i = 0; i < bufc; i++) {
    }
}

static void setItemSndEff(OBJWORK *objw, s32 *sebuf, s32 bufc) {
    s32 i;

    for (i = 0; i < bufc; i++) {
        switch (sebuf[i] & 0xFFFF) {
            case 0x810:
            case 0x811:
            case 0x812:
            case 0x813:
                break;
            case 0x814:
                OkSeRequset(0x4B04B01CA00300L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x815:
                OkSeRequset(0x4B04B01CA00301L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x828:
                OkSeRequset(0xC80C81DA00307L, objw->posi, 0, 1, &sebuf[i]);
                break;
            case 0x818:
                OkSeRequset(0x4B04B01DA00308L, objw->posi, 0, 1, &sebuf[i]);
                break;
            case 0x819:
            case 0x81B:
                OkSeRequset(0x4B04B00CA0030BL, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x81A:
                OkSeRequset(0x4B04B000A0030FL, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x81D:
                OkSeRequset((s32)0x9CA0030C, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x81E:
                OkSeRequset(0xC80C80CA00901L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x81C:
                OkSeRequset(0x4B04B000A00311L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x820:
                OkSeRequset(0xC80C804A00313L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x826:
                OkSeRequset(0xC80C80CA0BA08L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x821:
                OkSeRequset((s32)0x84A00317, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x822:
                OkSeRequset(0xC80C804A00316L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x823:
                OkSeRequset(0xC80C804A00319L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x824:
                OkSeRequset(0xC80C805A00310L, objw->posi, 0, 1, &sebuf[i]);
                break;
            case 0x825:
                OkSeRequset(0xC80C81CA00312L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x829:
                OkSeRequset(0xC80C804A00318L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x82A:
                OkSeRequset(0xC80C81CA00309L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x82C:
                OkSeRequset(0xC80C804A1000AL, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x82F:
                OkSeRequset(0xC80C800A0A803L, objw->posi, 0, 0, &sebuf[i]);
                break;
            case 0x830:
                OkSeRequset(0xC80C804A0BC00L, objw->posi, 0, 0, &sebuf[i]);
                break;
        }
    }
}

void OkISe(OBJWORK *objw, s32 stat, s32 *sebuf, s32 bufc) {
    if (stat == 0x1000) {
        func_001D39C8(objw, sebuf, bufc);
    } else {
        setItemSndEff(objw, sebuf, bufc);
    }
}
