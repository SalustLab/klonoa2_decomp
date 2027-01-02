/* Clean-room reconstruction from SLUS_201.51, 0x00302420..0x00302D87.
 * nkInitPS2 resets both units at 0x0018FC60 and 0x0018FC70. VU1 uses
 * the next byte of the same status and reset registers as VU0. */
#include <types.h>
#include <libdev.h>
#include <ee_vu_control.h>
#include <ee_vu_context.h>

extern void sceDevVu0Exec(u32 addr);
extern qword_uni sceVu0MemReadQ(u16 addr);

int sceDevVu0CheckBusy(void) {
    return (ee_vu_status() & 15) == 1;
}

int sceVuCheckBusy(void) {
    u32 status = ee_vu_status();
    if ((status & 15) == 1) {
        return 1;
    }
    if ((status & 0xF00) == 0x100) {
        return 1;
    }
    return 0;
}

int sceDevVu0Reset(void) {
    u32 control = ee_vu_fbrst() | 0x2;
    ee_vu_write_fbrst(control);
    return control;
}

int sceDevVu0Sync(void) {
    u32 status = ee_vu_status();
    if (status & 0x2) {
        return 1;
    }
    if (status & 0x4) {
        return 2;
    }
    if (status & 0x8) {
        return 3;
    }
    return (status & 0x1) ? 4 : 0;
}

int sceDevVu0Pause(void) {
    int changed = 0;

    switch (sceDevVu0Sync()) {
    case 1:
    case 2:
        break;
    case 4:
        ee_vu_write_fbrst(ee_vu_fbrst() | 0x1);
        /* fall through */
    case 0:
    case 3:
        changed = 1;
        break;
    }
    return changed;
}

/* The four entries at 0x00302500, 0x00302530, 0x00302560 and 0x00302570
 * each read vi28 and return separately. VU1 has the same D/T accessors
 * at 0x003029B0..0x00302A2F with the bits shifted up by eight. */
void sceDevVu0PutDBit(int enabled) {
    u32 control = ee_vu_fbrst();
    if (enabled == 1) {
        control |= 0x4;
    } else {
        control &= ~0x4;
    }
    ee_vu_write_fbrst(control);
}

void sceDevVu0PutTBit(int enabled) {
    u32 control = ee_vu_fbrst();
    if (enabled == 1) {
        control |= 0x8;
    } else {
        control &= ~0x8;
    }
    ee_vu_write_fbrst(control);
}

int sceDevVu0GetDBit(void) {
    return (ee_vu_fbrst() >> 2) & 1;
}

int sceDevVu0GetTBit(void) {
    return (ee_vu_fbrst() >> 3) & 1;
}

int sceDevVu1Reset(void) {
    u32 control = ee_vu_fbrst() | 0x200;
    ee_vu_write_fbrst(control);
    return control;
}

int sceDevVu1Sync(void) {
    u32 status = ee_vu_status();

    if (status & 0x200) {
        status = 1;
    } else if (status & 0x400) {
        status = 2;
    } else if (status & 0x800) {
        status = 3;
    } else {
        u32 active = status & 0x100;
        status = 4;
        if (!active) {
            status = 0;
        }
    }
    return status;
}

int sceDevVu1Pause(void) {
    int changed = 0;

    switch (sceDevVu1Sync()) {
    case 1:
    case 2:
        break;
    case 4:
        ee_vu_write_fbrst(ee_vu_fbrst() | 0x100);
        /* fall through */
    case 0:
    case 3:
        changed = 1;
        break;
    }
    return changed;
}

u32 sceDevVu0GetTpc(void) {
    return ee_vu_tpc() & 0xFFFF;
}

void sceDevVu1Exec(u32 addr) {
    ee_vu_start(addr & 0xFFFF);
}

u32 sceDevVu1GetTpc(void) {
    qword_uni state;

    state = sceVu0MemReadQ(0x43A);
    return state.u_u16[0];
}

void sceDevVu1PutDBit(int enabled) {
    u32 control = ee_vu_fbrst();
    if (enabled == 1) {
        control |= 0x400;
    } else {
        control &= ~0x400;
    }
    ee_vu_write_fbrst(control);
}

int sceDevVu1GetDBit(void) {
    return (ee_vu_fbrst() >> 10) & 1;
}

void sceDevVu1PutTBit(int enabled) {
    u32 control = ee_vu_fbrst();
    if (enabled == 1) {
        control |= 0x800;
    } else {
        control &= ~0x800;
    }
    ee_vu_write_fbrst(control);
}

int sceDevVu1GetTBit(void) {
    return (ee_vu_fbrst() >> 11) & 1;
}

int sceDevVu0Continue(void) {
    int changed = 0;

    switch (sceDevVu0Sync()) {
    case 1:
    case 2:
    case 3:
        sceDevVu0Exec(sceDevVu0GetTpc());
        changed = 1;
        break;
    }
    return changed;
}

int sceDevVu1Continue(void) {
    int changed = 0;

    switch (sceDevVu1Sync()) {
    case 1:
    case 2:
    case 3:
        sceDevVu1Exec(sceDevVu1GetTpc());
        changed = 1;
        break;
    }
    return changed;
}

/* 0x003025E0 only fills the VI and control fields. Despite its name,
 * 0x003026C0 saves all VF registers before writing the other fields.
 * Register indices for both operations are instruction immediates. */
typedef struct {
    u128 vf[32];
    u32 status;
    u32 mac;
    u32 clipping;
    u32 r;
    u32 i;
    u32 q;
    u16 vi[16];
} Vu0State;

int sceDevVu0GetCnd(Vu0State *out) {
    if (sceDevVu0CheckBusy()) {
        return 0;
    }
    out->status = ee_vu_read_vi(16);
    out->mac = ee_vu_read_vi(17);
    out->clipping = ee_vu_read_vi(18);
    out->r = ee_vu_read_vi(20);
    out->i = ee_vu_read_vi(21);
    out->q = ee_vu_read_vi(22);
    out->vi[0] = ee_vu_read_vi(0);
    out->vi[1] = ee_vu_read_vi(1);
    out->vi[2] = ee_vu_read_vi(2);
    out->vi[3] = ee_vu_read_vi(3);
    out->vi[4] = ee_vu_read_vi(4);
    out->vi[5] = ee_vu_read_vi(5);
    out->vi[6] = ee_vu_read_vi(6);
    out->vi[7] = ee_vu_read_vi(7);
    out->vi[8] = ee_vu_read_vi(8);
    out->vi[9] = ee_vu_read_vi(9);
    out->vi[10] = ee_vu_read_vi(10);
    out->vi[11] = ee_vu_read_vi(11);
    out->vi[12] = ee_vu_read_vi(12);
    out->vi[13] = ee_vu_read_vi(13);
    out->vi[14] = ee_vu_read_vi(14);
    out->vi[15] = ee_vu_read_vi(15);
    return 1;
}

int sceDevVu0PutCnd(Vu0State *state) {
    u32 value;
    u128 *vf = state->vf;

    if (sceDevVu0CheckBusy()) {
        return 0;
    }
    ee_vu_save_vf(vf, 0);
    ee_vu_save_vf(vf, 1);
    ee_vu_save_vf(vf, 2);
    ee_vu_save_vf(vf, 3);
    ee_vu_save_vf(vf, 4);
    ee_vu_save_vf(vf, 5);
    ee_vu_save_vf(vf, 6);
    ee_vu_save_vf(vf, 7);
    ee_vu_save_vf(vf, 8);
    ee_vu_save_vf(vf, 9);
    ee_vu_save_vf(vf, 10);
    ee_vu_save_vf(vf, 11);
    ee_vu_save_vf(vf, 12);
    ee_vu_save_vf(vf, 13);
    ee_vu_save_vf(vf, 14);
    ee_vu_save_vf(vf, 15);
    ee_vu_save_vf(vf, 16);
    ee_vu_save_vf(vf, 17);
    ee_vu_save_vf(vf, 18);
    ee_vu_save_vf(vf, 19);
    ee_vu_save_vf(vf, 20);
    ee_vu_save_vf(vf, 21);
    ee_vu_save_vf(vf, 22);
    ee_vu_save_vf(vf, 23);
    ee_vu_save_vf(vf, 24);
    ee_vu_save_vf(vf, 25);
    ee_vu_save_vf(vf, 26);
    ee_vu_save_vf(vf, 27);
    ee_vu_save_vf(vf, 28);
    ee_vu_save_vf(vf, 29);
    ee_vu_save_vf(vf, 30);
    ee_vu_save_vf(vf, 31);

    value = state->status;
    ee_vu_write_vi(16, value);
    value = state->mac;
    ee_vu_write_vi(17, value);
    value = state->clipping;
    ee_vu_write_vi(18, value);
    value = state->r;
    ee_vu_write_vi(20, value);
    value = state->i;
    ee_vu_write_vi(21, value);
    value = state->q;
    ee_vu_write_vi(22, value);
    value = state->vi[0];
    ee_vu_write_vi(0, value);
    value = state->vi[1];
    ee_vu_write_vi(1, value);
    value = state->vi[2];
    ee_vu_write_vi(2, value);
    value = state->vi[3];
    ee_vu_write_vi(3, value);
    value = state->vi[4];
    ee_vu_write_vi(4, value);
    value = state->vi[5];
    ee_vu_write_vi(5, value);
    value = state->vi[6];
    ee_vu_write_vi(6, value);
    value = state->vi[7];
    ee_vu_write_vi(7, value);
    value = state->vi[8];
    ee_vu_write_vi(8, value);
    value = state->vi[9];
    ee_vu_write_vi(9, value);
    value = state->vi[10];
    ee_vu_write_vi(10, value);
    value = state->vi[11];
    ee_vu_write_vi(11, value);
    value = state->vi[12];
    ee_vu_write_vi(12, value);
    value = state->vi[13];
    ee_vu_write_vi(13, value);
    value = state->vi[14];
    ee_vu_write_vi(14, value);
    value = state->vi[15];
    ee_vu_write_vi(15, value);
    return 1;
}

/* 0x00302860 takes its quadword via $a1. At 0x003028A0, $a0 holds the
 * result address and $a1 the VU address. Each caller uses the same
 * aggregate convention for the VU1 register window. */
void sceVu0MemWriteQ(u16 addr, qword_uni value) {
    u32 vi;
    u128 vf;

    vi = ee_vu_save_vi1();
    vf = ee_vu_save_vf1();
    ee_vu_write_qword(addr, value.u_u128, vi, vf);
}

qword_uni sceVu0MemReadQ(u16 addr) {
    qword_uni value;
    u32 vi;
    u128 vf;

    vi = ee_vu_save_vi1();
    vf = ee_vu_save_vf1();
    value.u_u128 = ee_vu_read_qword(addr, vi, vf);
    return value;
}

/* The VU1 window at 0x400 exposes the 32 VF registers followed by
 * VI0..VI15 and the control registers. The additional P register shifts
 * the VI array to 0x21C in both the getter and setter. */
typedef struct {
    u128 vf[32];
    u32 status;
    u32 mac;
    u32 clipping;
    u32 r;
    u32 i;
    u32 q;
    u32 p;
    u16 vi[16];
} Vu1State;

int sceDevVu1GetCnd(Vu1State *out) {
    u32 i;

    if (sceVuCheckBusy()) {
        return 0;
    }
    for (i = 0; i < 32; i++) {
        out->vf[i] = sceVu0MemReadQ(0x400 + i).u_u128;
    }
    out->status = sceVu0MemReadQ(0x430).u_u32[0];
    out->mac = sceVu0MemReadQ(0x431).u_u32[0];
    out->clipping = sceVu0MemReadQ(0x432).u_u32[0];
    out->r = sceVu0MemReadQ(0x434).u_u32[0];
    out->i = sceVu0MemReadQ(0x435).u_u32[0];
    out->q = sceVu0MemReadQ(0x436).u_u32[0];
    out->p = sceVu0MemReadQ(0x437).u_u32[0];
    for (i = 0; i < 16; i++) {
        out->vi[i] = sceVu0MemReadQ(0x420 + i).u_u16[0];
    }
    return 1;
}

int sceDevVu1PutCnd(const Vu1State *state) {
    qword_uni reg;
    u32 i;

    if (sceVuCheckBusy()) {
        return 0;
    }
    for (i = 0; i < 32; i++) {
        reg.u_u128 = state->vf[i];
        sceVu0MemWriteQ(0x400 + i, reg);
    }
    reg.u_u128 = 0;
    reg.u_u64[0] = state->status;
    sceVu0MemWriteQ(0x430, reg);
    reg.u_u64[0] = state->mac;
    sceVu0MemWriteQ(0x431, reg);
    reg.u_u64[0] = state->clipping;
    sceVu0MemWriteQ(0x432, reg);
    reg.u_u64[0] = state->r;
    sceVu0MemWriteQ(0x434, reg);
    reg.u_u64[0] = state->i;
    sceVu0MemWriteQ(0x435, reg);
    reg.u_u64[0] = state->q;
    sceVu0MemWriteQ(0x436, reg);
    reg.u_u64[0] = state->p;
    sceVu0MemWriteQ(0x437, reg);
    for (i = 0; i < 16; i++) {
        reg.u_u64[0] = state->vi[i];
        sceVu0MemWriteQ(0x420 + i, reg);
    }
    return 1;
}
