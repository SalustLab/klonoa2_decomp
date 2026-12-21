#include "okanoyo.h"
#include "hoshino/h_gamesnd.h"

// OkSePitReq writes two halfword arrays at +0x30 and +0x38 in ZAKO_COMMON.sedat.
typedef struct {
    s16 pit[4];
    s16 add[4];
} SE_DATA;

s32 OkSeCheck(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFF) == se_no) {
            return 1;
        }
    }
    return -1;
}

s32 OkSeOnReq(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!(zakow->seno[i] & 0xC0000000)) {
            zakow->seno[i] = se_no | 0x80000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == se_no) {
            return -1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (!(zakow->seno[i] & 0xC0000000)) {
            zakow->seno[i] = se_no | 0x80000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeOffReq(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!(zakow->seno[i] & 0x80000000) && (zakow->seno[i] & 0x40000000) &&
            (zakow->seno[i] & 0xFFFF) == se_no) {
            zakow->seno[i] |= 0x20000000;
            return i;
        }
    }
    return -1;
}

s32 OkSePitReq(OBJWORK *objw, s32 se_no, s16 pit, s16 add) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == se_no) {
            ((SE_DATA *)zakow->sedat)->pit[i] = pit;
            ((SE_DATA *)zakow->sedat)->add[i] = add;
            zakow->seno[i] |= 0x10000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeClrReq(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == se_no) {
            zakow->seno[i] = 0;
            return i;
        }
    }
    return -1;
}

s32 OkSePitOffReq(OBJWORK *objw, s32 se_no) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == se_no) {
            zakow->seno[i] &= ~0x10000000;
            return i;
        }
    }
    return -1;
}

s32 OkSeRequset(s64 spt, f32 *pos, s32 pad, s32 type, s32 *rq) {
    s32 ret;

    if (spt == -1) {
        *rq = 0;
        return 1;
    }
    if (*rq & 0x80000000) {
        ret = hSeKeyOn(spt, pos, 0);
        if (type == 1) {
            *rq |= ((ret & 0xFFF) << 16) | 0x40000000;
            *rq &= 0x7FFFFFFF;
        } else {
            *rq |= (ret & 0xFFF) << 16;
            *rq &= 0x7FFFFFFF;
        }
        return 1;
    }
    if (*rq & 0x20000000) {
        ret = (*rq >> 16) & 0xFFF;
        if (ret != 0xFFF) {
            hSeKeyOff(ret);
        }
        *rq = 0;
        return 1;
    }
    return -1;
}

s32 OkSeRequset2(s64 spt, f32 *pos, s16 *pit, s16 add, s32 *rq) {
    if (*rq & 0x10000000) {
        hSePitch((*rq >> 16) & 0xFF, *pit);
        *pit += add;
        return 1;
    }
    return -1;
}

void setElbilSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 17:
                OkSeRequset(0x004B04B00DA0B101L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 16:
                OkSeRequset(0x0000003203A0B100L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x004B04B00CA0B102L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 19:
                OkSeRequset(0x000C80C80DA0B103L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
        }
    }
}

void setJethimoSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (zakow->seno[i] & 0xA0000000) {
            switch (zakow->seno[i] & 0xFFFF) {
                case 17:
                    // First entry in the retail jump table at 0x003EEFC0.
                    break;
                case 18:
                    OkSeRequset(0x004B04B00DA09801L, objw->posi, 0, 1, &zakow->seno[i]);
                    break;
                case 19:
                    OkSeRequset(0x004B04B00DA09802L, objw->posi, 0, 1, &zakow->seno[i]);
                    break;
                case 20:
                    OkSeRequset(0x004B04B00DA00801L, objw->posi, 0, 1, &zakow->seno[i]);
                    break;
                case 21:
                    OkSeRequset(0x000C80C80CA09803L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 22:
                    OkSeRequset(0x000C80C80DA09800L, objw->posi, 0, 1, &zakow->seno[i]);
                    break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 18:
                OkSeRequset2(0x004B04B00DA09801L, objw->posi,
                    &((SE_DATA *)zakow->sedat)->pit[i], ((SE_DATA *)zakow->sedat)->add[i], &zakow->seno[i]);
                break;
            case 20:
                OkSeRequset2(0x004B04B00DA00801L, objw->posi,
                    &((SE_DATA *)zakow->sedat)->pit[i], ((SE_DATA *)zakow->sedat)->add[i], &zakow->seno[i]);
                break;
            case 19:
                OkSeRequset2(0x004B04B00DA09802L, objw->posi,
                    &((SE_DATA *)zakow->sedat)->pit[i], ((SE_DATA *)zakow->sedat)->add[i], &zakow->seno[i]);
                break;
        }
    }
}

void setGimWnd00SndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x000C80C80CA00604L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x004B04B00CA00605L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x000C80C80CA20100L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setTrnprnSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x004B04B00CA00606L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setJmpSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xA0000000) && (zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x000C80C80CA00602L, objw->posi, 0, 0, &zakow->seno[i]);
            OkSeRequset2(0x000C80C80CA00602L, objw->posi,
                &((SE_DATA *)zakow->sedat)->pit[i], ((SE_DATA *)zakow->sedat)->add[i], &zakow->seno[i]);
        }
    }
}

void setGun00SndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (zakow->seno[i] & 0xA0000000) {
            switch (zakow->seno[i] & 0xFFFF) {
                case 16:
                    OkSeRequset(0x004B04B00CA00609L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 18:
                    OkSeRequset(0x004B04B00CA00607L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 17:
                    OkSeRequset(0x004B04B00CA00608L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 19:
                    OkSeRequset(0x000C80C80CA0060AL, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
            }
        }
    }
}

void setGum00SndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x004B04B00CA00603L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setGridzPSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x0003203200A0B400L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setMissleSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 17) {
            OkSeRequset(0x000C80C802A0B401L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setTettonSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 17) {
            OkSeRequset(0xFFFFFFFF8DA08600L, objw->posi, 0, 1, &zakow->seno[i]);
        }
    }
}

void setKittonSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 17) {
            OkSeRequset(0x000C80C80CA09700L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setMyuSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x004B04B002A08B00L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x0006400002A08700L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 19:
                OkSeRequset(0x0006400002A08702L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 23:
                OkSeRequset(0xFFFFFFFF80A08800L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            // Combining the identical cases changes register allocation.
            case 20:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 21:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 24:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 25:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setFMyuSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 32) {
            OkSeRequset(0xFFFFFFFF81A08B01L, objw->posi, 0, 1, &zakow->seno[i]);
        }
    }
}

void setBdrMyuSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x004B04B002A08B00L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x0006400002A08700L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 19:
                OkSeRequset(0x0006400002A08702L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 23:
                OkSeRequset(0xFFFFFFFF80A08800L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 24:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 25:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 26:
                OkSeRequset(0x000C80C823A0A205L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 27:
                OkSeRequset(0x000C80C823A0A204L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 28:
                OkSeRequset(0x000C80C823A0A203L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 29:
                OkSeRequset(0x000C80C823A0A204L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
        }
    }
}

void setSpindleSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x004B04B000A0B200L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setSasarunSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x0001D01D06A00600L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setVolansSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x0006406402A08900L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x0006406402A08901L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x0006406403A08902L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
        }
    }
}

void setOinkSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x004B04B000A0A801L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x004B04B000A0A800L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0x000C806402A0A802L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setOuguSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x000C80C800A08F00L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x000C80C800A08F01L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 18:
                OkSeRequset(0xFFFFFFFF81A08F02L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 19:
                OkSeRequset(0x000C80C800A08F03L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setGumiSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x004B04B00CA00603L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setSabotenSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            switch (zakow->tekipic) {
                case 72:
                case 73:
                case 74:
                case 75:
                case 80:
                case 81:
                    OkSeRequset(0x0012C12C22A09F00L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 76:
                case 77:
                case 78:
                case 79:
                case 82:
                case 83:
                    OkSeRequset(0x000C80C822A0BE00L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 84:
                case 85:
                case 86:
                    OkSeRequset(0x000C80C800A0CE02L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
            }
        }
    }
}

void setHopMyuSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x0003203202A08701L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 24:
                OkSeRequset(0x0001401406A00601L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setBurnieSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x004B04B000A0BB00L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x0001901903A0BB01L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
        }
    }
}

void setJetpowSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 18) {
            OkSeRequset(0x0006406402A08A00L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setFireManSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x000C80C803A0AA00L, objw->posi, 0, 1, &zakow->seno[i]);
        }
    }
}

void setRikriSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (zakow->seno[i] & 0xA0000000) {
            switch (zakow->seno[i] & 0xFFFF) {
                case 20:
                    OkSeRequset(0x000C80C804A0BC01L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 21:
                    OkSeRequset(0x000C80C804A0BC03L, objw->posi, 0, 0, &zakow->seno[i]);
                    break;
                case 22:
                    OkSeRequset(0x000C80C80DA0BC02L, objw->posi, 0, 1, &zakow->seno[i]);
                    OkSeRequset2(0x004B04B00DA09801L, objw->posi,
                    &((SE_DATA *)zakow->sedat)->pit[i], ((SE_DATA *)zakow->sedat)->add[i], &zakow->seno[i]);
                    break;
            }
        }
    }
}

void setFolbeeSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
                OkSeRequset(0x0006400003A0A901L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 17:
                OkSeRequset(0x000C806402A0A900L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setFurorSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 16) {
            OkSeRequset(0x004B04B000A0C800L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setBalloonSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 0:
                OkSeRequset(0x004B04B00CA10005L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 5:
                OkSeRequset(0x004B04B00CA10006L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 2:
                OkSeRequset(0x004B04B000A10007L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
            case 3:
                OkSeRequset(0x004B04B001A00806L, objw->posi, 0, 1, &zakow->seno[i]);
                break;
            case 4:
                OkSeRequset(0x000C80C80CA00A00L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setDoorSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 16:
            case 17:
                switch (zakow->tekipic) {
                    case 512:
                        OkSeRequset(0xFFFFFFFF84A09602L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 513:
                        OkSeRequset(0xFFFFFFFF84A09607L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 514:
                    case 515:
                        OkSeRequset(0xFFFFFFFF84A09600L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 2191:
                        OkSeRequset(0x000C80C804A09606L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 517:
                        OkSeRequset(0xFFFFFFFF84A0A60AL, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 519:
                        OkSeRequset(0xFFFFFFFF84A0A608L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 520:
                        OkSeRequset(0xFFFFFFFF84A0A609L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 521:
                        OkSeRequset(0xFFFFFFFF84A0A60AL, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 522:
                        OkSeRequset(0xFFFFFFFF84A0A60BL, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 523:
                        OkSeRequset(0xFFFFFFFF84A0D200L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 524:
                        OkSeRequset(0xFFFFFFFF84A0D200L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 525:
                    case 2224:
                    case 2225:
                    case 2226:
                    case 2227:
                        OkSeRequset(0xFFFFFFFF84A0BA09L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 526:
                    case 2188:
                        OkSeRequset(0xFFFFFFFF84A0BA07L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 2190:
                        OkSeRequset(0xFFFFFFFF84A0BA07L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 545:
                        OkSeRequset(0xFFFFFFFF8CA09604L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 546:
                    case 547:
                        OkSeRequset(0xFFFFFFFF8CA0BA05L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 548:
                        OkSeRequset(0x000C80C804A0D500L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 527:
                        OkSeRequset(0xFFFFFFFF84A0C100L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
        }
    }
}

void setFloorSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 33:
                switch (zakow->tekipic) {
                    case 2144:
                    case 2145:
                    case 2146:
                    case 2147:
                    case 2150:
                        OkSeRequset(0x0006406402A0A605L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    default:
                        OkSeRequset(-1, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
            case 34:
                switch (zakow->tekipic) {
                    case 2144:
                    case 2145:
                    case 2146:
                    case 2147:
                    case 2150:
                        OkSeRequset(0x0001901903A0A604L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 564:
                    case 2148:
                        OkSeRequset(0x000C80C80DA0A601L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 2151:
                    case 2152:
                    case 2153:
                    case 2154:
                    case 2161:
                    case 2194:
                    case 2198:
                    case 2202:
                    case 2203:
                    case 2204:
                        OkSeRequset(0x000C80C805A0BA03L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 228:
                        OkSeRequset(0x000C80C809A0CE01L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    default:
                        OkSeRequset(-1, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
            case 35:
                switch (zakow->tekipic) {
                    case 564:
                        OkSeRequset(0x000C80C80CA0A602L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 2151:
                    case 2152:
                    case 2153:
                    case 2154:
                    case 2161:
                    case 2194:
                    case 2198:
                    case 2202:
                    case 2203:
                    case 2204:
                        OkSeRequset(0x000C80C804A0BA04L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    default:
                        OkSeRequset(-1, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
            case 32:
                OkSeRequset(0x000C80C804A0AB00L, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setSwingSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        if ((zakow->seno[i] & 0xFFFF) == 33) {
            OkSeRequset(0x000C80C802A0BA00L, objw->posi, 0, 0, &zakow->seno[i]);
        }
    }
}

void setBossSndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 64:
                switch (zakow->tekipic) {
                    case 54:
                        OkSeRequset(0x000C80C801A0CB03L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 48:
                    case 58:
                        OkSeRequset(0x000C80C801A0B701L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 97:
                        OkSeRequset(0x000C80C804A0CB02L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                // fall through
            case 65:
                switch (zakow->tekipic) {
                    case 48:
                    case 58:
                        OkSeRequset(0x000C80C800A0B700L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 97:
                        OkSeRequset(0x000C80C804A0CB01L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
            default:
                OkSeRequset(-1, objw->posi, 0, 0, &zakow->seno[i]);
                break;
        }
    }
}

void setMissle2SndEff(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    s32 i;

    for (i = 0; i < 4; i++) {
        switch (zakow->seno[i] & 0xFFFF) {
            case 64:
                switch (zakow->tekipic) {
                    case 94:
                        OkSeRequset(0x000C80C800A09100L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 95:
                        OkSeRequset(0x0000A00A03A0D100L, objw->posi, 0, 1, &zakow->seno[i]);
                        break;
                    case 96:
                        OkSeRequset(0x000C80C800A0B300L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 98:
                        OkSeRequset(0x000C80C800A09101L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
            case 65:
                switch (zakow->tekipic) {
                    case 94:
                        OkSeRequset(0x0006406402A09102L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                    case 98:
                        OkSeRequset(0x0006406402A09103L, objw->posi, 0, 0, &zakow->seno[i]);
                        break;
                }
                break;
        }
    }
}

void OkZSe(OBJWORK *objw, s32 tekipic) {
    if (objw->stat0 == 0) {
        return;
    }

    switch (tekipic) {
        case 94:
        case 95:
        case 96:
        case 98:
            setMissle2SndEff(objw);
            break;
        case 48:
        case 54:
        case 58:
        case 97:
            setBossSndEff(objw);
            break;
        case 2158:
        case 2159:
        case 2178:
        case 2179:
            setSwingSndEff(objw);
            break;
        case 512:
        case 513:
        case 514:
        case 515:
        case 517:
        case 518:
        case 519:
        case 520:
        case 521:
        case 522:
        case 523:
        case 524:
        case 525:
        case 526:
        case 527:
        case 544:
        case 545:
        case 546:
        case 547:
        case 548:
        case 2188:
        case 2190:
        case 2191:
        case 2224:
        case 2225:
        case 2226:
        case 2227:
            setDoorSndEff(objw);
            break;
        case 228:
        case 562:
        case 563:
        case 564:
        case 2144:
        case 2145:
        case 2146:
        case 2147:
        case 2150:
        case 2151:
        case 2152:
        case 2153:
        case 2154:
        case 2161:
        case 2194:
        case 2198:
        case 2202:
        case 2203:
        case 2204:
            setFloorSndEff(objw);
            break;
        case 57:
            setFolbeeSndEff(objw);
            break;
        case 36:
            setRikriSndEff(objw);
            break;
        case 52:
            setFurorSndEff(objw);
            break;
        case 55:
            setFireManSndEff(objw);
            break;
        case 56:
            setBurnieSndEff(objw);
            break;
        case 46:
            setJetpowSndEff(objw);
            break;
        case 23:
            setElbilSndEff(objw);
            break;
        case 19:
            setJethimoSndEff(objw);
            break;
        case 12:
        case 13:
            setBdrMyuSndEff(objw);
            break;
        case 37:
        case 38:
            setOinkSndEff(objw);
            break;
        case 64:
            setGimWnd00SndEff(objw);
            break;
        case 65:
            setJmpSndEff(objw);
            break;
        case 70:
        case 71:
        case 87:
        case 88:
            setTrnprnSndEff(objw);
            break;
        case 66:
        case 67:
            setGun00SndEff(objw);
            break;
        case 68:
        case 69:
            setGumiSndEff(objw);
            break;
        case 8:
            setGridzPSndEff(objw);
            break;
        case 130:
            setMissleSndEff(objw);
            break;
        case 11:
            setTettonSndEff(objw);
            break;
        case 17:
        case 18:
            setKittonSndEff(objw);
            break;
        case 1:
        case 14:
        case 20:
        case 21:
        case 22:
        case 29:
        case 30:
        case 31:
        case 32:
        case 43:
        case 47:
            setMyuSndEff(objw);
            break;
        case 27:
        case 35:
            setSpindleSndEff(objw);
            break;
        case 9:
        case 39:
        case 42:
            setSasarunSndEff(objw);
            break;
        case 28:
            setVolansSndEff(objw);
            break;
        case 33:
            setOuguSndEff(objw);
            break;
        case 72:
        case 73:
        case 74:
        case 75:
        case 76:
        case 77:
        case 78:
        case 79:
        case 80:
        case 81:
        case 82:
        case 83:
        case 84:
        case 85:
        case 86:
            setSabotenSndEff(objw);
            break;
        case 44:
        case 45:
            setHopMyuSndEff(objw);
            break;
        case 7:
            setFMyuSndEff(objw);
            break;
    }

    if (objw->stat0 == 2 && (objw->stat1 == 0 || objw->stat1 == 1)) {
        setBalloonSndEff(objw);
    }
}
