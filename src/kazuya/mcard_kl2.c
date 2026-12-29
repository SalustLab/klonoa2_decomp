#include "kazuya/mcard.h"
#include "common.h"
#include <string.h>
#include <stdio.h>

extern s32 mcard_check(MCARD_STAT *);
extern s32 mcard_stat(MCARD_STAT *);
extern s32 mcard_read(MCARD_STAT *, void *, char *, s32);
extern s32 mcard_write(MCARD_STAT *, void *, char *, s32);
extern s32 mcard_format(MCARD_STAT *);
extern s32 mcard_mkdir(MCARD_STAT *, char *);
extern void mcard_init(void);
extern void mcparam_init(MCARD_STAT *, s32, s32, char *);
extern void kzTD_Init_SaveData(void *);
// calc_sum starts at +0x10 and visits 0x1C98 bytes in the retail save buffer.
extern u8 *savedata;
extern u8 D_34C680[];
extern s32 tmp_usd_no, tmp_gmd_no, userdata_no, gamedata_no;

u64 calc_sum(void) {
    u8 *p = savedata + 16;
    u64 sum = 0;
    u32 i;
    for (i = 0; i < 0x1C98; i++)
        sum += p[i];
    return sum;
}

void mcard_init_kl2(MCARD_STAT *pmc) {
    char dir[100];
    strcpy(dir, "BA");
    strcat(dir, "SLUS-20151");
    strcat(dir, "KL2");
    mcard_init();
    mcparam_init(pmc, 0, 0, dir);
    savedata = D_34C680;
    gamedata_no = userdata_no = 0;
    tmp_gmd_no = tmp_usd_no = 0;
    kzTD_Init_SaveData(savedata);
}

s32 mcard_check_kl2(MCARD_STAT *pmc) {
    s32 ret = mcard_check(pmc);
    return ret;
}

static s32 mcard_read_kl2_s_mode = 0;

s32 mcard_read_kl2(MCARD_STAT *pmc, void *data) {
    extern char D_517830[1024];
    u32 i;
    s32 ret;
    switch (mcard_read_kl2_s_mode) {
        case 0:
            sprintf(D_517830, "%s%s", pmc->path, pmc->path);
            {
                u8 *p = data;
                for (i = 0; i < 0x1CA0; i++)
                    p[i] = 0;
            }
            mcard_read_kl2_s_mode = 1;
        case 1:
            ret = mcard_read(pmc, data, D_517830, 0x1CA0);
            if (ret) {
                mcard_read_kl2_s_mode = 0;
                if (ret == 1) {
                    FlushCache(0);
                    if (calc_sum() != *(u64 *)data)
                        return -10;
                }
                return ret;
            }
    }
    return 0;
}

static s32 mcard_write_kl2_s_mode = 0;
static s32 D_3FADEC = 0;
extern char D_517C30[1024];
extern char D_350AD0[0x1CA0];

s32 mcard_write_kl2(MCARD_STAT *pmc, void *data, s32 size) {
    char *src = data;
    char *verify = D_350AD0;
    s32 ret;
    s32 i;
    u32 j;
    switch (mcard_write_kl2_s_mode) {
        case 0:
            strcpy(D_517C30, pmc->path);
            strcat(D_517C30, pmc->path);
            D_3FADEC = 0;
            for (j = 0; j < sizeof(D_350AD0); j++)
                verify[j] = 0;
            mcard_write_kl2_s_mode = 1;
        case 1:
            ret = mcard_write(pmc, src, D_517C30, size);
            if (ret == 1) {
                FlushCache(0);
                mcard_write_kl2_s_mode = 2;
            } else if (ret != 0) {
                mcard_write_kl2_s_mode = 0;
                return ret;
            }
            break;
        case 2:
            mcard_write_kl2_s_mode = 3;
            break;
        case 3:
            ret = mcard_read(pmc, verify, D_517C30, size);
            if (ret == 1) {
                FlushCache(0);
                mcard_write_kl2_s_mode = 4;
            } else if (ret != 0) {
                mcard_write_kl2_s_mode = 0;
                return ret;
            }
            break;
        case 4:
            for (i = 0; i < size; i++) {
                if (src[i] != verify[i]) {
                    if (++D_3FADEC >= 3) {
                        mcard_write_kl2_s_mode = 0;
                        return -2;
                    }
                    goto retry;
                }
            }
            mcard_write_kl2_s_mode = 0;
            return 1;
        retry:
            mcard_write_kl2_s_mode = 1;
            break;
    }
    return 0;
}

s32 mcard_format_kl2(MCARD_STAT *pmc) {
    static s32 D_3FADF0 = 0;
    s32 ret;
    switch (D_3FADF0) {
        case 0:
            D_3FADF0 = 2;
        case 2:
            ret = mcard_format(pmc);
            if (ret == 1) {
                D_3FADF0 = 3;
            } else if (ret != 0) {
                D_3FADF0 = 0;
                return ret;
            }
            break;
        case 3:
            ret = mcard_stat(pmc);
            if (ret == 1) {
                D_3FADF0 = 0;
                return pmc->status >= -10 ? ret : -2;
            } else if (ret != 0) {
                D_3FADF0 = 0;
                return ret;
            }
            break;
    }
    return 0;
}

static s32 D_3FADF4 = 0;
extern s32 D_3FC390;
extern char D_518030[];
extern struct {
    char names[4][256];
    void *data[4];
    s32 sizes[4];
} D_350320;

s32 mcard_create_kl2(MCARD_STAT *pmc) {
    s32 ret;
    switch (D_3FADF4) {
        case 0:
            ret = mcard_stat(pmc);
            if (ret == 1) {
                D_3FADF4 = 1;
            } else if (ret != 0) {
                D_3FADF4 = 0;
                return ret;
            }
            break;
        case 1:
            if (pmc->ent || pmc->status == -2 || pmc->status < -10 || pmc->type == 1 || pmc->type == 3) {
                D_3FADF4 = 0;
                return -2;
            }
            if (pmc->free < 370) {
                D_3FADF4 = 0;
                return -4;
            }
            D_3FADF4 = 3;
        case 3:
            ret = mcard_mkdir(pmc, pmc->path);
            if (ret == 1) {
                D_3FADF4 = 4;
                D_3FC390 = 0;
            } else if (ret != 0) {
                D_3FADF4 = 0;
                return ret;
            }
            break;
        case 4:
            strcpy(D_518030, pmc->path);
            strcat(D_518030, "/");
            strcat(D_518030, D_350320.names[D_3FC390]);
            D_3FADF4 = 5;
        case 5:
            ret = mcard_write(pmc, D_350320.data[D_3FC390], D_518030, D_350320.sizes[D_3FC390]);
            if (ret == 1) {
                if (++D_3FC390 >= 4) {
                    D_3FADF4 = 0;
                    return 1;
                }
                D_3FADF4 = 4;
            } else if (ret != 0) {
                D_3FADF4 = 0;
                return ret;
            }
            break;
    }
    return 0;
}

extern s32 mcard_delete(MCARD_STAT *pmc, char *fname);

s32 mcard_deldir_kl2(MCARD_STAT *pmc) {
    static char files[6][20] = {
        "/icon.sys", "/icon1.ico", "/icon2.ico", "/icon3.ico", "/BISLPS-00000xxx", ""
    };
    static s32 mode = 0;
    static s32 idx = 0;
    char path[1024];
    s32 ret;

    switch (mode) {
        case 0:
            sprintf(files[4], "%s", pmc->path);
            idx = 0;
            mode = 1;
        case 1:
            sprintf(path, "%s%s", pmc->path, files[idx]);
            ret = mcard_delete(pmc, path);
            if (ret) {
                if (idx == 5) {
                    if (ret == -6)
                        ret = -2;
                    mode = 0;
                } else if (ret == 1 || ret == -7) {
                    idx++;
                    ret = 0;
                } else {
                    mode = 0;
                    ret = -2;
                }
                return ret;
            }
    }
    return 0;
}
