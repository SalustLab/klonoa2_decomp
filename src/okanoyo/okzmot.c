#include "okanoyo/okzdraw.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

void OkSetMotStat(ZAKO_COMMON *zakow, s32 motno) {
    zakow->motno = motno | 0x80000000;
}

void OkResetMotStat(ZAKO_COMMON *zakow) {
    zakow->motno &= 0x7FFFFFFF;
}

s32 OkGetMotStat(ZAKO_COMMON *zakow) {
    return zakow->motno & 0x7FFFFFFF;
}

s32 OkGetMotTrg(ZAKO_COMMON *zakow) {
    return zakow->motno >> 31;
}

s32 func_001F5CC8(tOBJECT2 *hOp) {
    SFXOBJ *sfx = OkGetSfx(hOp);
    f32 cnt = GetActCnt(sfx);

    if (cnt == 0.0f || cnt == GetActEndCnt(sfx)) {
        return 1;
    }
    return 0;
}

// Keep the motion cases separate where the compiler merges identical calls.
// Grouping them earlier changes the dispatch tree and register allocation.
static void setGridzQMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                break;
            case 0:
                SetActIp(sfx, 2);
                break;
            case 5:
                SetActIp(sfx, 6);
                break;
            case 6:
                SetActIp(sfx, 6);
                break;
            case 7:
                SetActIp(sfx, 6);
                break;
            case 17:
                SetActIp(sfx, 5);
                break;
            case 2:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setSlasherMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 1:
            case 3:
                SetActIp(sfx, 2);
                break;
            case 17:
                SetActIp(sfx, 3);
                break;
            case 2:
                SetActIp(sfx, 4);
                break;
            case 4:
                SetActIp(sfx, 5);
                break;
            case 13:
                SetActIp(sfx, 6);
                break;
            case 0xF0:
                SetAct(sfx, 2);
                SetActSpeed(sfx, 1.0f);
                break;
            case 0:
                SetActIp(sfx, 3);
                SetActCnt(sfx, GetActEndCnt(sfx));
                SetActSpeed(sfx, -1.0f);
                break;
        }
        OkResetMotStat(zakow);
    }
}

void OksetMotion0(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 2:
                SetActIp(sfx, 4);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                break;
            case 0:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 4:
                SetActIp(sfx, 5);
                break;
            case 5:
                SetActIp(sfx, 7);
                break;
            case 6:
                SetActIp(sfx, 8);
                break;
            case 7:
                SetActIp(sfx, 9);
                break;
            case 8:
                SetActIp(sfx, 11);
                break;
            case 9:
                SetActIp(sfx, 12);
                break;
            case 10:
                SetActIp(sfx, 10);
                break;
            case 11:
                SetActIp(sfx, 13);
                break;
            case 12:
                SetActIp(sfx, 14);
                break;
        }
        OkResetMotStat(zakow);
    }
}

void OksetMotion4(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 2:
                SetActIp(sfx, 4);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                break;
            case 0:
                SetActIp(sfx, 2);
                break;
            case 4:
                SetActIp(sfx, 5);
                break;
            case 5:
                SetActIp(sfx, 7);
                break;
            case 6:
                SetActIp(sfx, 8);
                break;
            case 7:
                SetActIp(sfx, 9);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setMyu2Motion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
        SFXOBJ *sfx1 = ((tOBJECT2 *)zakow->mp0)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 2:
                SetActIp(sfx, 4);
                SetActIp(sfx1, 4);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                SetActIp(sfx1, 3);
                break;
            case 0:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 4:
                SetActIp(sfx, 5);
                SetActIp(sfx1, 5);
                break;
            case 5:
                SetActIp(sfx, 7);
                SetActIp(sfx1, 7);
                break;
            case 6:
                SetActIp(sfx, 8);
                SetActIp(sfx1, 8);
                break;
            case 7:
                SetActIp(sfx, 9);
                SetActIp(sfx1, 9);
                break;
            case 14:
                SetActIp(sfx, 11);
                SetActIp(sfx1, 11);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setMyu3Motion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
        SFXOBJ *sfx1 = ((tOBJECT2 *)zakow->mp0)->pSfx;
        SFXOBJ *sfx2 = ((tOBJECT2 *)zakow->mp1)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                SetActIp(sfx2, 2);
                break;
            case 2:
                SetActIp(sfx, 4);
                SetActIp(sfx1, 4);
                SetActIp(sfx2, 4);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                SetActIp(sfx1, 3);
                SetActIp(sfx2, 3);
                break;
            case 0:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                SetActIp(sfx2, 2);
                break;
            case 4:
                SetActIp(sfx, 5);
                SetActIp(sfx1, 5);
                SetActIp(sfx2, 5);
                break;
            case 5:
                SetActIp(sfx, 7);
                SetActIp(sfx1, 7);
                SetActIp(sfx2, 7);
                break;
            case 6:
                SetActIp(sfx, 8);
                SetActIp(sfx1, 8);
                SetActIp(sfx2, 8);
                break;
            case 7:
                SetActIp(sfx, 9);
                SetActIp(sfx1, 9);
                SetActIp(sfx2, 9);
                break;
            case 14:
                SetActIp(sfx, 12);
                SetActIp(sfx1, 11);
                SetActIp(sfx2, 11);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setBDRMyu2Motion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
        SFXOBJ *sfx1 = ((tOBJECT2 *)zakow->mp0)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 9);
                SetActIp(sfx1, 9);
                break;
            case 2:
                SetActIp(sfx, 7);
                SetActIp(sfx1, 7);
                break;
            case 0:
                SetActIp(sfx, 9);
                SetActIp(sfx1, 9);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 4:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 5:
                SetActIp(sfx, 3);
                SetActIp(sfx1, 2);
                break;
            case 6:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 7:
                SetActIp(sfx, 2);
                SetActIp(sfx1, 2);
                break;
            case 32:
                SetActIp(sfx, 6);
                SetActIp(sfx1, 6);
                break;
            case 33:
                SetActIp(sfx, 4);
                SetActIp(sfx1, 4);
                break;
            case 34:
                SetActIp(sfx, 5);
                SetActIp(sfx1, 5);
                break;
            case 35:
                SetActIp(sfx, 3);
                SetActIp(sfx1, 3);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setOinkMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

    if (zakow->motno < 0) {
        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 1);
                break;
            case 2:
                SetActIp(sfx, 3);
                break;
            case 1:
                SetActIp(sfx, 2);
                break;
            case 3:
                SetActIp(sfx, 2);
                break;
            case 0:
                SetActIp(sfx, 1);
                break;
            case 4:
                SetActIp(sfx, 4);
                break;
        }
        OkResetMotStat(zakow);
    }

    if (zakow->tekipic == 38 && objw->stat1 == 0x800 && zakow->bomtimer < 240) {
        SetSfxVariationClut(sfx, 3, 4, (sinf(objw->freg4 * M_TWOPIf / 30.0f) + 1.0f) * 0.5f);
    }
}

static void setSpindleMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 1:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 2:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setGridzPMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 14:
                SetActIp(sfx, 3);
                break;
            case 15:
                SetActIp(sfx, 4);
                break;
            case 3:
                SetActIp(sfx, 5);
                break;
            case 2:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setBurnieMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 1:
                SetActIp(sfx, 3);
                break;
            case 2:
                SetActIp(sfx, 4);
                break;
            case 4:
                SetActIp(sfx, 5);
                break;
            case 14:
                SetActIp(sfx, 6);
                break;
            case 15:
                SetActIp(sfx, 7);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setSummitMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 4:
                SetActIp(sfx, 5);
                break;
            case 2:
            case 15:
                SetActIp(sfx, 4);
                break;
            case 3:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setFMyuMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

    if (zakow->motno < 0) {
        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 1);
                break;
            case 17:
                SetActIp(sfx, 2);
                break;
            case 18:
                SetActIp(sfx, 4);
                break;
            case 19:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setFurorMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 2);
                break;
            case 17:
                SetActIp(sfx, 3);
                break;
            case 18:
                SetActIp(sfx, 3);
                break;
            case 19:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setElbilMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 2);
                break;
            case 17:
                SetActIp(sfx, 3);
                break;
            case 18:
                SetActIp(sfx, 5);
                break;
            case 19:
                SetActIp(sfx, 4);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setTettonMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 2);
                break;
            case 17:
                SetAct(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setKittonMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 1);
                break;
            case 18:
                SetAct(sfx, 3);
                break;
            case 19:
                SetAct(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setSasarunMotion(OBJWORK *objw) {
    s32 cnt = objw->freg5;
    ZAKO_COMMON *zakow = objw->work;
    s32 *movetbl = zakow->movetbl;
    f32 speed = fabs(cosf((zakow->count - movetbl[8] * 2) * M_PIf / (movetbl[8] * 2)));

    if (zakow->motno < 0) {
        zakow->motno &= 0x7FFFFFFF;
        OkResetMotStat(objw->work);
    }

    switch (zakow->motno) {
        case 18:
        case 19:
            break;
        default:
            objw->posi[1] += sinf(cnt % 30 * M_TWOPIf / 30.0f) * 2.0f;
            break;
    }
    objw->rot[1] -= speed * M_PI_32f + M_PI_32f * 0.5f;
}

static void setRikriMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 1);
                break;
            case 17:
                SetActIp(sfx, 3);
                break;
            case 18:
                SetActIp(sfx, 4);
                break;
            case 19:
                SetActIp(sfx, 5);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setGumiMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0x108:
                SetActIp(sfx, 3);
                break;
            case 0x109:
                SetActIp(sfx, 4);
                break;
            case 0x10A:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setGunMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0x100:
                SetAct(sfx, 2);
                break;
            case 0x101:
                SetAct(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setWndMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0x110:
                SetActIp(sfx, 4);
                break;
            case 0x111:
                SetActIp(sfx, 5);
                break;
            case 0x112:
                SetActIp(sfx, 6);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setJmpMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
                SetActIp(sfx, 2);
                break;
            case 1:
                SetActIp(sfx, 5);
                break;
            case 2:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setTrnMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
                SetActIp(sfx, 2);
                break;
            case 1:
                SetActIp(sfx, 3);
                SetActSpeed(sfx, -1.0f);
                SetActCnt(sfx, GetActEndCnt(sfx));
                break;
            case 2:
                SetActIp(sfx, 4);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setVolansMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 30:
            case 0xF0:
                SetAct(sfx, 2);
                break;
            case 31:
                SetAct(sfx, 3);
                break;
            case 1:
                SetAct(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setOuguMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

    if (zakow->motno < 0) {
        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 32:
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 33:
                SetActIp(sfx, 3);
                break;
            case 34:
                SetActIp(sfx, 4);
                break;
            case 35:
                SetActIp(sfx, 5);
                break;
            case 36:
                SetActIp(sfx, 6);
                break;
        }
        OkResetMotStat(objw->work);
    }
    SetSfxVariationClut(sfx, 1, 0, objw->freg3);
}

static void setDoorMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0x120:
                SetAct(sfx, 1);
                break;
            case 0x121:
                SetAct(sfx, 2);
                break;
            case 0x122:
                SetAct(sfx, 2);
                SetActCnt(sfx, GetActEndCnt(sfx));
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setCapMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0x120:
                SetAct(sfx, 2);
                SetActSpeed(sfx, 0.0f);
                break;
            case 0x121:
                SetAct(sfx, 2);
                SetActSpeed(sfx, 1.0f);
                break;
            case 0x122:
                SetAct(sfx, 2);
                SetActCnt(sfx, GetActEndCnt(sfx));
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setDiFloorMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;
    f32 scale = OkZakoDefScale(zakow->tekipic) * objw->freg7;
    sceVu0FVECTOR vec;

    zakow->motno &= 0x7FFFFFFF;
    switch (zakow->motno) {
        case 0x120:
            SetSfxVariationClut(sfx, 0, 0, 0.0f);
            break;
        case 0x121:
            SetSfxVariationClut(sfx, 0, 1, objw->freg0);
            break;
        case 0x122:
            SetSfxVariationClut(sfx, 1, 3, objw->freg0);
            break;
        case 0x123:
            SetSfxVariationClut(sfx, 3, 0, objw->freg0);
            break;
    }
    SETVECTOR(vec, scale, scale, scale, 1.0f);
    OkScaleSet(objw, vec);
}

static void setBaseMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetAct(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setFlyDpMotion(OBJWORK *objw) {
    s32 cnt = objw->freg5;
    ZAKO_COMMON *zakow = objw->work;
    s32 *movetbl = zakow->movetbl;
    // Retail computes this as in setSasarunMotion, then discards the result.
    f32 speed = fabs(cosf((zakow->count - movetbl[8] * 2) * M_PIf / (movetbl[8] * 2)));
    SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

    zakow->motno &= 0x7FFFFFFF;
    switch (zakow->motno) {
        case 0xF0:
            SetAct(sfx, 2);
            break;
        case 16:
            SetAct(sfx, 2);
            break;
    }
    objw->posi[1] += sinf(cnt % 30 * M_TWOPIf / 30.0f) * 2.0f;
}

static void setHopMyuMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 2:
            case 4:
                SetActIp(sfx, 3);
                break;
            case 13:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setJetpowMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 3);
                break;
            case 2:
                SetActIp(sfx, 5);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 2);
                break;
            case 0:
                SetActIp(sfx, 2);
                break;
            case 4:
                SetActIp(sfx, 2);
                break;
            case 16:
                SetActIp(sfx, 6);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setTattoMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        if (GameGbl.vision / 256 == 5) {
            switch (zakow->motno) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    SetActIp(sfx, 11);
                    break;
                case 17:
                case 18:
                    SetActIp(sfx, 11);
                    break;
                case 32:
                case 33:
                case 34:
                case 35:
                    SetActIp(sfx, 11);
                    break;
                case 19:
                    SetActIp(sfx, 11);
                    break;
            }
        } else {
            switch (zakow->motno) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                    SetActIp(sfx, 8);
                    break;
                case 17:
                case 18:
                    SetActIp(sfx, 8);
                    break;
                case 32:
                case 33:
                case 34:
                case 35:
                    SetActIp(sfx, 8);
                    break;
                case 19:
                    SetActIp(sfx, 8);
                    break;
            }
        }
        OkResetMotStat(zakow);
    }
}

static void setGullMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 19:
                SetActIp(sfx, 3);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void setBigGhostMyuMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
            case 1:
            case 3:
                SetActIp(sfx, 3);
                break;
            case 4:
                SetActIp(sfx, 3);
                break;
            case 0:
            case 2:
                SetActIp(sfx, 2);
                break;
            case 5:
                SetActIp(sfx, 2);
                break;
            case 6:
                SetActIp(sfx, 2);
                break;
            case 7:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setFolbeeMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 16:
                SetAct(sfx, 2);
                break;
            case 17:
                SetActIp(sfx, 2);
                break;
            case 18:
                SetActIp(sfx, 3);
                break;
            case 19:
                SetActIp(sfx, 5);
                break;
            case 30:
                SetActIp(sfx, 7);
                break;
        }
        OkResetMotStat(objw->work);
        SetSfxVariationClut(sfx, 0, 1, objw->freg1);
    }
}

static void func_001F83B0(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = OkGetSfx((tOBJECT2 *)objw->_hOp);

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(zakow);
    }
}

static void setMyuBallMotion(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0:
                if (zakow->tekipic == 89) {
                    SetActIp(sfx, 2);
                } else {
                    SetActIp(sfx, 3);
                }
                break;
            case 0xF0:
            case 1:
                if (zakow->tekipic == 89) {
                    SetActIp(sfx, 2);
                } else {
                    SetActIp(sfx, 3);
                }
                break;
            case 0x120:
                if (zakow->tekipic == 89) {
                    SetActIp(sfx, 2);
                } else {
                    SetActIp(sfx, 3);
                }
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void func_001F8500(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 17:
                SetActIp(sfx, 5);
                break;
            case 33:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

static void func_001F8590(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    if (zakow->motno < 0) {
        SFXOBJ *sfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

        zakow->motno &= 0x7FFFFFFF;
        switch (zakow->motno) {
            case 0xF0:
                SetActIp(sfx, 5);
                break;
            case 1:
                SetActIp(sfx, 2);
                break;
        }
        OkResetMotStat(objw->work);
    }
}

void OkZMot(OBJWORK *objw, s32 tekipic) {
    sceVu0FVECTOR scale;

    switch (tekipic) {
        case 48:
            func_001F8590(objw);
            break;
        case 41:
            func_001F8500(objw);
            break;
        case 87:
        case 88:
            break;
        case 89:
        case 90:
            setMyuBallMotion(objw);
            break;
        case 0x127:
        case 0x128:
            setFlyDpMotion(objw);
            // fall through
        case 1:
        case 29:
            OksetMotion0(objw);
            break;
        case 14:
        case 20:
        case 21:
        case 31:
        case 32:
        case 43:
            OksetMotion4(objw);
            break;
        case 22:
            setMyu2Motion(objw);
            break;
        case 30:
            setMyu3Motion(objw);
            break;
        case 12:
        case 13:
            setBDRMyu2Motion(objw);
            break;
        case 8:
            setGridzPMotion(objw);
            break;
        case 34:
            setGridzQMotion(objw);
            break;
        case 51:
            setSlasherMotion(objw);
            break;
        case 49:
        case 50:
            setSummitMotion(objw);
            break;
        case 27:
        case 35:
            setSpindleMotion(objw);
            break;
        case 37:
            if (++objw->freg4 > 30.0f) {
                objw->freg4 = 0.0f;
            }
            setOinkMotion(objw);
            break;
        case 38:
            if (++objw->freg4 > 30.0f) {
                objw->freg4 = 0.0f;
            }
            objw->rot[1] += sinf(objw->freg4 * M_TWOPIf / 30.0f) * 0.125f;
            NORMRAD(objw->rot[1]);
            scale[0] = scale[1] = scale[2] = sinf(objw->freg4 * (M_TWOPIf * 2.0f) / 30.0f) * 0.125f + 1.0f;
            scale[3] = 1.0f;
            OkScaleSet(objw, scale);
            setOinkMotion(objw);
            break;
        case 7:
            setFMyuMotion(objw);
            break;
        case 57:
            setFolbeeMotion(objw);
            break;
        case 52:
            setFurorMotion(objw);
            break;
        case 11:
            setTettonMotion(objw);
            break;
        case 17:
        case 18:
            setKittonMotion(objw);
            break;
        case 23:
            setElbilMotion(objw);
            break;
        case 56:
            setBurnieMotion(objw);
            break;
        case 9:
        case 39:
        case 42:
            setSasarunMotion(objw);
            break;
        case 36:
            setRikriMotion(objw);
            break;
        case 68:
        case 69:
            setGumiMotion(objw);
            break;
        case 66:
        case 67:
            setGunMotion(objw);
            break;
        case 64:
            setWndMotion(objw);
            break;
        case 70:
        case 71:
            setTrnMotion(objw);
            break;
        case 65:
            setJmpMotion(objw);
            break;
        case 28:
            setVolansMotion(objw);
            break;
        case 33:
            setOuguMotion(objw);
            break;
        case 0x200:
        case 0x201:
        case 0x202:
        case 0x203:
        case 0x205:
        case 0x207:
        case 0x208:
        case 0x209:
        case 0x20A:
        case 0x20B:
        case 0x20C:
        case 0x20D:
        case 0x20E:
        case 0x88C:
        case 0x88E:
        case 0x88F:
        case 0x8B0:
        case 0x8B1:
        case 0x8B2:
        case 0x8B3:
            setDoorMotion(objw);
            break;
        case 0x232:
        case 0x233:
            setDiFloorMotion(objw);
            break;
        case 0x234:
            setBaseMotion(objw);
            break;
        case 0xE4:
            func_001F83B0(objw);
            break;
        case 0x206:
        case 0x20F:
        case 0x220:
        case 0x221:
        case 0x222:
        case 0x223:
        case 0x224:
            setCapMotion(objw);
            break;
        case 44:
        case 45:
            setHopMyuMotion(objw);
            break;
        case 46:
            setJetpowMotion(objw);
            break;
        case 40:
            setTattoMotion(objw);
            break;
        case 0xE3:
            setGullMotion(objw);
            break;
        case 47:
            setBigGhostMyuMotion(objw);
            break;
        case 97:
            objw->rot[0] += M_PI_8f;
            NORMRAD(objw->rot[0]);
            objw->rot[2] += M_PI_32f * 0.5f;
            NORMRAD(objw->rot[2]);
            break;
    }
}
