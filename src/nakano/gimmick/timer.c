#include "nakano/gscreen.h"
#include "nakano/k_math.h"
#include "harada/hr_pall.h"
#include "hoshino/h_gamesnd.h"

extern s32 ht_CheckBossEnd(void);
extern s32 kzCheckGenju(void);
extern s32 kzSaveExtraTime(s32 stage, s32 time);
extern s32 kzSaveGenjuTime(s32 stage, s32 time);
extern u32 randMT(void);

static nkTEXIF ta_num = { 0x2004FBC66141A640, 0, 0x10C0, 0x8C0, 0x140 };
static nkTEXIF ta_min = { 0x2004FBE66141A640, 0x8C0, 0x10C0, 0x80, 0x140 };
static nkTEXIF ta_sec = { 0x2004FC066141A640, 0x940, 0x10C0, 0x80, 0x140 };
static nkTEXIF ta_time = { 0x2004FC865D41A640, 0, 0x1200, 0x600, 0x140 };
static nkTEXIF ta_best = { 0x2004FCA62541A640, 0x1200, 0xC40, 0x600, 0x140 };

static s32 nkBossCheck(void) {
    if ((GameGbl.vision >> 8) < 21)
        return 0;
    return ht_CheckBossEnd();
}

static s32 nkCheckTimerFlag(void) {
    s32 vision = GameGbl.vision;
    s32 area = vision & 0xFF;
    s32 flag;

    if (kzCheckGenju() == 1)
        area = 1;

    flag = 0;
    if ((area != 0 || GameGbl.time_atack_cnt > 0) && GameGbl.pause_flag == 0 &&
        GameGbl.wipe.outtime == 0 && GameGbl.wipe.intime == 0 && GameGbl.kloLife[0] > 0 &&
        vision != 0x1205 && vision != 0x1308 && nkBossCheck() == 0) {
        flag = 1;
    }
    return flag;
}

static void nkDrawTimerNum(nkGifPacket *pp, s32 sx, s32 sy, s32 num, nkTEXIF *texp, s32 col) {
    s32 px, py, pw, ph;
    s32 r, g, b, a;

    px = texp->px + num * 0xE0 + 8;
    py = texp->py + 8;
    if (texp == &ta_num) {
        pw = 0xE0;
        ph = 0x140;
    } else {
        pw = texp->pw;
        ph = texp->ph;
    }

    a = 128;
    switch (col) {
        case 1:
            r = 128;
            g = b = 32;
            break;
        case 2:
            r = b = 32;
            g = 128;
            break;
        case 3:
            r = 128;
            g = 80 + (s32)(48.0f * _sin(GameGbl.fcnt0));
            b = 32;
            a = 63.0f * _sin(GameGbl.fcnt0) + 192.0f;
            break;
        default:
            r = g = b = 128;
            break;
    }

    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(1, 0, 0, 0, 0, 1);
    pp->buf[pp->size++].ul64[1] = SCE_GIF_PACKED_AD;
    pp->buf[pp->size].ul64[1] = SCE_GS_TEX0_2;
    pp->buf[pp->size++].ul64[0] = texp->tex0;
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(4, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 1, 1, 0), 0, 3);
    pp->buf[pp->size++].ul64[1] = SCE_GS_UV | SCE_GS_RGBAQ << 4 | SCE_GS_XYZF2 << 8;

    pp->buf[pp->size].ul32[0] = px;
    pp->buf[pp->size].ul32[1] = py;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = r;
    pp->buf[pp->size].ul32[1] = g;
    pp->buf[pp->size].ul32[2] = b;
    pp->buf[pp->size].ul32[3] = a;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00 + sx;
    pp->buf[pp->size].ul32[1] = 0x7900 + sy;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = px + pw;
    pp->buf[pp->size].ul32[1] = py;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = r;
    pp->buf[pp->size].ul32[1] = g;
    pp->buf[pp->size].ul32[2] = b;
    pp->buf[pp->size].ul32[3] = a;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00 + sx + pw;
    pp->buf[pp->size].ul32[1] = 0x7900 + sy;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = px;
    pp->buf[pp->size].ul32[1] = py + ph;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = r;
    pp->buf[pp->size].ul32[1] = g;
    pp->buf[pp->size].ul32[2] = b;
    pp->buf[pp->size].ul32[3] = a;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00 + sx;
    pp->buf[pp->size].ul32[1] = 0x7900 + sy + (ph >> 1);
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = px + pw;
    pp->buf[pp->size].ul32[1] = py + ph;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = r;
    pp->buf[pp->size].ul32[1] = g;
    pp->buf[pp->size].ul32[2] = b;
    pp->buf[pp->size].ul32[3] = a;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00 + sx + pw;
    pp->buf[pp->size].ul32[1] = 0x7900 + sy + (ph >> 1);
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
}

// All callers pass digit positions 1 through 6. Retail has no fallback assignment.
static s32 nkGetTimerNum(s32 time, s32 type) {
    if (time < 216000) {
        switch (type) {
            case 1: return time / 36000 % 6;
            case 2: return time / 3600 % 10;
            case 3: return time / 600 % 6;
            case 4: return time / 60 % 10;
            case 5: return time / 6 % 10;
            case 6: return time * 100 / 60 % 10;
        }
    } else {
        switch (type) {
            case 1: return 5;
            case 2: return 9;
            case 3: return 5;
            case 4: return 9;
            case 5: return 9;
            case 6: return 9;
        }
    }
}

static void nkDrawTimeCounter(nkGifPacket *pp, s32 sx, s32 sy, s32 time, s32 col) {
    s32 min, sec;

    if (time < 216000) {
        // Retail retains both division checks at 0x00227CBC and 0x00227CC8.
        min = time / 3600;
        sec = time / 60;

        nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 1), &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 2), &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 0, &ta_min, col);
        sx += 0x80;
        nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 3), &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 4), &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 0, &ta_sec, col);
        sx += 0x80;
        nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 5), &ta_num, col);
        sx += 0xE0;
        if (nkCheckTimerFlag() == 1 && col == 0) {
            nkDrawTimerNum(pp, sx, sy, (time * 100 / 60 + randMT() % 2) % 10, &ta_num, col);
        } else {
            nkDrawTimerNum(pp, sx, sy, nkGetTimerNum(time, 6), &ta_num, col);
        }
        sx += 0xE0;
    } else {
        nkDrawTimerNum(pp, sx, sy, 5, &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 9, &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 0, &ta_min, col);
        sx += 0x80;
        nkDrawTimerNum(pp, sx, sy, 5, &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 9, &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 0, &ta_sec, col);
        sx += 0x80;
        nkDrawTimerNum(pp, sx, sy, 9, &ta_num, col);
        sx += 0xE0;
        nkDrawTimerNum(pp, sx, sy, 9, &ta_num, col);
        sx += 0xE0;
    }
}

void nkDrawTimer(nkGifPacket *pp) {
    s32 col = 0;
    s32 bestcol = 1;
    s32 vision = GameGbl.vision;
    s32 stage = vision >> 8;

    if (stage != 18 && stage != 19 && !kzCheckGenju())
        return;
    if (hr_pt_check() == 1 && kzCheckGenju() == 1)
        return;

    if (vision == 0x1205 || vision == 0x1308 || nkBossCheck()) {
        if ((!GameGbl.time_atack_best || GameGbl.time_atack_cnt < GameGbl.time_atack_best) && !(GameGbl.stage_flag & 1)) {
            GameGbl.time_atack_best = GameGbl.time_atack_cnt;
            if (stage == 18 || stage == 19) {
                kzSaveExtraTime(stage - 18, GameGbl.time_atack_best);
            } else {
                switch (GameGbl.vision >> 8) {
                    case 21:
                        kzSaveGenjuTime(0, GameGbl.time_atack_best);
                        break;
                    case 22:
                        kzSaveGenjuTime(1, GameGbl.time_atack_best);
                        break;
                    case 23:
                        kzSaveGenjuTime(2, GameGbl.time_atack_best);
                        break;
                    case 24:
                        kzSaveGenjuTime(3, GameGbl.time_atack_best);
                        break;
                    case 26:
                        kzSaveGenjuTime(4, GameGbl.time_atack_best);
                        break;
                    case 27:
                        kzSaveGenjuTime(5, GameGbl.time_atack_best);
                        break;
                }
            }
            hSeKeyOn(0x000C80C81CA0D400, NULL, 0);
            GameGbl.stage_flag |= 4;
        }
    }

    if (nkCheckTimerFlag() == 1)
        GameGbl.time_atack_cnt++;

    if (GameGbl.stage_flag & 1)
        col = 2;
    nkDrawTimerNum(pp, 0x1A20, 0xBD0, 0, &ta_time, col);
    nkDrawTimeCounter(pp, 0x2060, 0xBD0, GameGbl.time_atack_cnt, col);

    if (GameGbl.time_atack_best == GameGbl.time_atack_cnt)
        bestcol = 3;
    if (GameGbl.time_atack_best) {
        nkDrawTimerNum(pp, 0x1A20, 0xCA0, 0, &ta_best, bestcol);
        nkDrawTimeCounter(pp, 0x2060, 0xCA0, GameGbl.time_atack_best, bestcol);
    }
}
