#include "okanoyo/okmain.h"

extern s32 OkWrite_file(char *name, char *buff, s32 size);

void OkZakoCommonValInit(void) {
    OKDEBDATAEX *debp = okDebData.debp;

    debp->okzcom_team = 0;
    debp->okzcom_csr = 0;
    debp->okzcom_set = 0;
    debp->okzcom_valf = 4.0f;
    debp->okzcom_vali = 0;
}

// OkZakoCommonValSet in the demo.
void func_002043A0(void) {
    OKDEBDATAEX *debp = okDebData.debp;
    s32 delta = 0;
    f32 steps[] = { 0.00001f, 0.0001f, 0.001f, 0.01f, 0.1f, 1.0f, 10.0f, 100.0f };

    if (GameGbl.kpd[1].trg & 8) {
        if (--debp->okzcom_vali < 0) {
            debp->okzcom_vali = 0;
        }
    }
    if (GameGbl.kpd[1].trg & 2) {
        if (++debp->okzcom_vali > 7) {
            debp->okzcom_vali = 7;
        }
    }
    if (GameGbl.kpd[1].rep & 0x1000) {
        debp->okzcom_csr--;
    }
    if (GameGbl.kpd[1].rep & 0x4000) {
        debp->okzcom_csr++;
    }
    if (GameGbl.kpd[1].rep & 0x2000) {
        delta = 1 << (debp->okzcom_vali * 4);
        debp->okzcom_set = 1;
    }
    if (GameGbl.kpd[1].rep & 0x8000) {
        delta = -(1 << (debp->okzcom_vali * 4));
        debp->okzcom_set = 1;
    }
    switch (debp->okzcom_team) {
        case 0:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 7;
            }
            if (debp->okzcom_csr > 7) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.tetton2_upspd += delta;
                        break;
                    case 1:
                        debp->zak_com.tetton2_upmax += delta;
                        break;
                    case 2:
                        debp->zak_com.tetton2_dwspd += delta;
                        break;
                    case 3:
                        debp->zak_com.tetton2_dwmax += delta;
                        break;
                    case 4:
                        debp->zak_com.tetton2_mcspd += delta;
                        break;
                    case 5:
                        debp->zak_com.tetton2_mcmax += delta;
                        break;
                    case 6:
                        debp->zak_com.tetton2_count += delta;
                        break;
                    case 7:
                        debp->zak_com.tetton2_ypmax += delta;
                        break;
                }
            }
            break;
        case 1:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 3;
            }
            if (debp->okzcom_csr > 3) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.gomgumi_cntmax += delta;
                        break;
                    case 1:
                        debp->zak_com.gomgumi_ydown += delta;
                        break;
                    case 2:
                        debp->zak_com.gomgumi_mdown += delta;
                        break;
                    case 3:
                        debp->zak_com.gomgumi_nobih += delta;
                        break;
                }
            }
            break;
        case 2:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 1;
            }
            if (debp->okzcom_csr > 1) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.trmprn_upspd0 += delta;
                        break;
                    case 1:
                        debp->zak_com.trmprn_upspd1 += delta;
                        break;
                }
            }
            break;
        case 3:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 3;
            }
            if (debp->okzcom_csr > 3) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.jetimo_upspd += delta;
                        break;
                    case 1:
                        debp->zak_com.jetimo_acctim += delta;
                        break;
                    case 2:
                        debp->zak_com.jetimo_livtim += delta;
                        break;
                    case 3:
                        debp->zak_com.jetimo_dietim += delta;
                        break;
                }
            }
            break;
        case 4:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 0;
            }
            if (debp->okzcom_csr > 0) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.klonoa_dwmax += delta;
                        break;
                }
            }
            break;
        case 5:
            if (debp->okzcom_csr == 0x7FFF) {
                debp->okzcom_csr = 0;
            }
            if (debp->okzcom_csr > 0) {
                debp->okzcom_team++;
                debp->okzcom_csr = 0;
            } else if (debp->okzcom_csr < 0) {
                debp->okzcom_team--;
                debp->okzcom_csr = 0x7FFF;
            } else if (debp->okzcom_set) {
                switch (debp->okzcom_csr) {
                    case 0:
                        debp->zak_com.rocketmuu_pspd += delta;
                        break;
                }
            }
            break;
    }
    if (debp->okzcom_team > 5) {
        debp->okzcom_team = 0;
    }
    if (debp->okzcom_team < 0) {
        debp->okzcom_team = 5;
    }
    debp->okzcom_set = 0;
}

void OkZakoCommonValSave(void) {
    OKDEBDATAEX *debp = okDebData.debp;
    char buf[0x40000];
    char *p = buf;
    s32 size;

    p += sprintf(p, "tetton2_upspd = %d\n", debp->zak_com.tetton2_upspd);
    p += sprintf(p, "tetton2_upmax = %d\n", debp->zak_com.tetton2_upmax);
    p += sprintf(p, "tetton2_dwspd = %d\n", debp->zak_com.tetton2_dwspd);
    p += sprintf(p, "tetton2_dwmax = %d\n", debp->zak_com.tetton2_dwmax);
    p += sprintf(p, "tetton2_mcspd = %d\n", debp->zak_com.tetton2_mcspd);
    p += sprintf(p, "tetton2_mcmax = %d\n", debp->zak_com.tetton2_mcmax);
    p += sprintf(p, "tetton2_count = %d\n", debp->zak_com.tetton2_count);
    p += sprintf(p, "tetton2_ypmax = %d\n", debp->zak_com.tetton2_ypmax);
    p += sprintf(p, "gomgumi_cntmax = %d\n", debp->zak_com.gomgumi_cntmax);
    p += sprintf(p, "gomgumi_ydown = %d\n", debp->zak_com.gomgumi_ydown);
    p += sprintf(p, "gomgumi_mdown = %d\n", debp->zak_com.gomgumi_mdown);
    p += sprintf(p, "gomgumi_nobih = %d\n", debp->zak_com.gomgumi_nobih);
    p += sprintf(p, "trmprn_upspd0 = %d\n", debp->zak_com.trmprn_upspd0);
    p += sprintf(p, "trmprn_upspd1 = %d\n", debp->zak_com.trmprn_upspd1);
    p += sprintf(p, "jetimo_upspd = %d\n", debp->zak_com.jetimo_upspd);
    p += sprintf(p, "jetimo_acctim = %d\n", debp->zak_com.jetimo_acctim);
    p += sprintf(p, "jetimo_livtim = %d\n", debp->zak_com.jetimo_livtim);
    p += sprintf(p, "jetimo_dietim = %d\n", debp->zak_com.jetimo_dietim);
    p += sprintf(p, "klonoa_dwmax = %d\n", debp->zak_com.klonoa_dwmax);
    p += sprintf(p, "rocketmuu_pspd = %d\n", debp->zak_com.rocketmuu_pspd);
    size = OkWrite_file("host0:debugdata/zako_common.txt", buf, p - buf);
    printf("size %d\n", size);
}

void OkZakoCommonValMain(void) {
    OKDEBDATAEX *debp = okDebData.debp;

    switch (debp->okzcom_mode) {
        case 0:
            OkZakoCommonValInit();
            debp->okzcom_mode++;
            break;
        case 1:
            func_002043A0();
            if (GameGbl.kpd[1].trg & 0x800) {
                debp->okzcom_mode++;
            }
            break;
        case 2:
            OkZakoCommonValSave();
            debp->okzcom_mode--;
            break;
    }
}
