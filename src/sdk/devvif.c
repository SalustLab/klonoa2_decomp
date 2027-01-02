/* Clean-room reconstruction from SLUS_201.51. The VIF status decoders at
 * 0x00303140 and 0x00303470 have identical priorities. Only the register
 * addresses differ (0x10003800 and 0x10003C00). */
#include <types.h>
#include <ee_mmio.h>

/* 0x00303040 sets FBRST and returns the ERR mask in v0. */
int sceDevVif0Reset(void) {
    register int mask __asm__("$2");

    *(vu32 *)0x10003810 = 1;
    mask = 6;
    *ee_vif0_err() = mask;
    return mask;
}

int sceDevVif0PutErr(u32 me0, u32 me1, u32 mfe) {
    u32 mask = me0 | (me1 << 1) | (mfe << 2);
    *ee_vif0_err() = mask;
    return mask;
}

u32 sceDevVif0GetErr(void) {
    return *ee_vif0_err();
}

int sceDevVif0Sync(void) {
    u32 status = *(vu32 *)0x10003800;

    if (!(status & 3)) {
        return 0;
    }
    if (status & 0x700) {
        return 1;
    }
    if (status & 0xC) {
        return 2;
    }
    return (status & 0x3000) ? 3 : 4;
}

/* 0x00303190 snapshots CYCLE before checking the engine. */
typedef struct {
    u32 row[4];
    u32 col[4];
    u32 mask;
    u32 code;
    u32 status;
    u16 itop;
    u16 itops;
    u16 mark;
    u16 num;
    u8 err;
    u8 cl;
    u8 wl;
    u8 mode;
} Vif0State;

int sceDevVif0GetCnd(Vif0State *out) {
    u32 cycle = *ee_vif0_cycle();
    u32 status = sceDevVif0Sync();

    if (status >= 2) {
        return 0;
    }
    out->row[0] = *(vu32 *)0x10003900;
    out->row[1] = *(vu32 *)0x10003910;
    out->row[2] = *(vu32 *)0x10003920;
    out->row[3] = *(vu32 *)0x10003930;
    out->col[0] = *(vu32 *)0x10003940;
    out->col[1] = *(vu32 *)0x10003950;
    out->col[2] = *(vu32 *)0x10003960;
    out->col[3] = *(vu32 *)0x10003970;
    out->mask = *(vu32 *)0x10003870;
    out->code = *(vu32 *)0x10003880;
    out->status = *(vu32 *)0x10003800;
    out->itop = *(vu32 *)0x100038D0;
    out->itops = *(vu32 *)0x10003890;
    out->mark = *(vu32 *)0x10003830;
    out->num = *(vu32 *)0x10003860;
    out->err = *(vu32 *)0x10003820;
    out->cl = cycle;
    out->wl = cycle >> 8;
    out->mode = *(vu32 *)0x10003850;
    return 1;
}

int sceDevVif0Pause(int mode) {
    int status = sceDevVif0Sync();

    if (status == 0) {
        return 0;
    }
    if (status == 1) {
        return 0;
    }
    if (mode == 0) {
        *(vu32 *)0x10003810 = 2;
    } else if (mode == 1) {
        *(vu32 *)0x10003810 = 4;
    }
    return 1;
}

int sceDevVif0Continue(void) {
    int status = sceDevVif0Sync();

    if (status != 1) {
        return 0;
    }
    *(vu32 *)0x10003810 = 8;
    return 1;
}

int sceDevVif0PutFifo(const u128 *data, int count) {
    int done = 0;

    while (count--) {
        if (*(vu32 *)0x10003800 & 0x10000000) {
            return done;
        }
        *(vu128 *)0x10004000 = *data++;
        done++;
    }
    return done;
}

/* 0x00303370 sets FBRST and returns the ERR mask in v0. */
int sceDevVif1Reset(void) {
    register int mask __asm__("$2");

    *(vu32 *)0x10003C10 = 1;
    mask = 6;
    *ee_vif1_err() = mask;
    return mask;
}

int sceDevVif1PutErr(u32 me0, u32 me1, u32 mfe) {
    u32 mask = me0 | (me1 << 1) | (mfe << 2);
    *ee_vif1_err() = mask;
    return mask;
}

u32 sceDevVif1GetErr(void) {
    return *ee_vif1_err();
}

int sceDevVif1Sync(void) {
    u32 status = *(vu32 *)0x10003C00;

    if (!(status & 3)) {
        return 0;
    }
    if (status & 0x700) {
        return 1;
    }
    if (status & 0xC) {
        return 2;
    }
    return (status & 0x3000) ? 3 : 4;
}

/* 0x003034C0 snapshots CYCLE before checking the engine. */
typedef struct {
    u32 row[4];
    u32 col[4];
    u32 mask;
    u32 code;
    u32 status;
    u16 itop;
    u16 itops;
    u16 base;
    u16 offset;
    u16 top;
    u16 tops;
    u16 mark;
    u16 num;
    u8 err;
    u8 cl;
    u8 wl;
    u8 mode;
} Vif1State;

int sceDevVif1GetCnd(Vif1State *out) {
    u32 cycle = *ee_vif1_cycle();
    u32 status = sceDevVif1Sync();

    if (status >= 2) {
        return 0;
    }
    out->row[0] = *(vu32 *)0x10003D00;
    out->row[1] = *(vu32 *)0x10003D10;
    out->row[2] = *(vu32 *)0x10003D20;
    out->row[3] = *(vu32 *)0x10003D30;
    out->col[0] = *(vu32 *)0x10003D40;
    out->col[1] = *(vu32 *)0x10003D50;
    out->col[2] = *(vu32 *)0x10003D60;
    out->col[3] = *(vu32 *)0x10003D70;
    out->mask = *(vu32 *)0x10003C70;
    out->code = *(vu32 *)0x10003C80;
    out->status = *(vu32 *)0x10003C00;
    out->itop = *(vu32 *)0x10003CD0;
    out->itops = *(vu32 *)0x10003C90;
    out->base = *(vu32 *)0x10003CA0;
    out->offset = *(vu32 *)0x10003CB0;
    out->top = *(vu32 *)0x10003CE0;
    out->tops = *(vu32 *)0x10003CC0;
    out->mark = *(vu32 *)0x10003C30;
    out->num = *(vu32 *)0x10003C60;
    out->err = *(vu32 *)0x10003C20;
    out->cl = cycle;
    out->wl = cycle >> 8;
    out->mode = *(vu32 *)0x10003C50;
    return 1;
}

int sceDevVif1Pause(int mode) {
    int status = sceDevVif1Sync();

    if (status == 0) {
        return 0;
    }
    if (status == 1) {
        return 0;
    }
    if (mode == 0) {
        *(vu32 *)0x10003C10 = 2;
    } else if (mode == 1) {
        *(vu32 *)0x10003C10 = 4;
    }
    return 1;
}

int sceDevVif1Continue(void) {
    int status = sceDevVif1Sync();

    if (status != 1) {
        return 0;
    }
    *(vu32 *)0x10003C10 = 8;
    return 1;
}

int sceDevVif1PutFifo(const u128 *data, int count) {
    int done = 0;

    while (count--) {
        if (*(vu32 *)0x10003C00 & 0x10000000) {
            return done;
        }
        *(vu128 *)0x10005000 = *data++;
        done++;
    }
    return done;
}

/* 0x00303720..0x00303744 reads VIF1 only while the FIFO count is nonzero.
 * Keep the volatile qualifier on the actual 128-bit access. */
int sceDevVif1GetFifo(u128 *data, int count) {
    int done = 0;

    while (count--) {
        if (!(*(vu32 *)0x10003C00 & 0x1F000000)) {
            return done;
        }
        *data++ = *(volatile u128 *)0x10005000;
        done++;
    }
    return done;
}
