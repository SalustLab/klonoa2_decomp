#include "okanoyo/okmain.h"

// The header orders the sections differently from the pointers at 0x00394F00.
typedef struct {
    void *shutuid;
    void *mi_hasi;
    void *zako_walk00;
    void *zako_fly00;
    void *zako_fly01;
    void *zako_jalc00;
    void *zako_falc00;
    void *zako_walc00;
    void *zako_walk01;
    void *zako_walk02;
    void *zako_walk03;
    void *zako_walk04;
    void *zako_walk05;
    void *zako_walk06;
    void *zako_walk07;
    void *zako_walk08;
    void *zako_walk10;
    void *zako_walk11;
    void *zako_walk34;
    void *zako_fly02;
    void *zako_fly11;
    void *zako_flic00;
    void *zakoshutugen;
    void *zakoshutugen2;
    void *bake;
    void *hero_root_hani;
    void *gimm_gum00;
    void *gimm_wnd00;
    void *gimm_gun00;
    void *gimm_base00;
    void *gimm_base10;
    void *gimm_base11;
    void *gimm_base12;
    void *gimm_base20;
    void *gimm_base14;
    void *unk8c;
    void *gimm_base16;
    void *gimm_base17;
    void *gimm_door00;
    void *gimm_grnd00;
    void *item_jump00;
    void *misc_cam00;
    void *misc_cam01;
    void *misc_cam02;
    void *misc_snd00;
    void *efct_fire00;
    void *efct_fire10;
    void *item_sub00;
    void *item_swit00;
    void *gimm_wnd10;
    void *item_swit01;
    void *gimm_fix00;
    void *gimm_fix01;
    s64 end_code;
} TEKI_DATA;

extern TEKI_DATA tekidata;

void setTEKI_DATA(char *buf) {
    s16 *hdr = (s16 *)buf;
    char *dat;
    s32 i;

    dat = buf + (s16)(((s16)(*hdr * 2) + 15) / 16 * 16);
    hdr++;
    tekidata.zako_walk00 = dat;
    dat += *hdr++;
    tekidata.zako_walk10 = dat;
    dat += *hdr++;
    tekidata.zako_fly00 = dat;
    dat += *hdr++;
    tekidata.zako_fly01 = dat;
    dat += *hdr++;
    tekidata.zako_jalc00 = dat;
    dat += *hdr++;
    tekidata.zako_falc00 = dat;
    dat += *hdr++;
    tekidata.zako_walc00 = dat;
    dat += *hdr++;
    tekidata.zako_walk11 = dat;
    dat += *hdr++;
    tekidata.zako_fly11 = dat;
    dat += *hdr++;
    tekidata.hero_root_hani = dat;
    dat += *hdr++;
    tekidata.zakoshutugen = dat;
    dat += *hdr++;
    tekidata.bake = dat;
    dat += *hdr++;
    tekidata.zako_walk34 = dat;
    dat += *hdr++;
    tekidata.zakoshutugen2 = dat;
    dat += *hdr++;
    tekidata.item_jump00 = dat;
    dat += *hdr++;
    tekidata.gimm_gum00 = dat;
    dat += *hdr++;
    tekidata.gimm_wnd00 = dat;
    dat += *hdr++;
    tekidata.gimm_wnd10 = dat;
    dat += *hdr++;
    tekidata.gimm_gun00 = dat;
    dat += *hdr++;
    tekidata.gimm_grnd00 = dat;
    dat += *hdr++;
    tekidata.misc_cam00 = dat;
    dat += *hdr++;
    tekidata.misc_cam01 = dat;
    dat += *hdr++;
    tekidata.misc_cam02 = dat;
    dat += *hdr++;
    tekidata.misc_snd00 = dat;
    dat += *hdr++;
    tekidata.zako_walk02 = dat;
    dat += *hdr++;
    tekidata.zako_walk03 = dat;
    dat += *hdr++;
    tekidata.zako_walk01 = dat;
    dat += *hdr++;
    tekidata.efct_fire00 = dat;
    dat += *hdr++;
    tekidata.efct_fire10 = dat;
    dat += *hdr++;
    tekidata.item_sub00 = dat;
    dat += *hdr++;
    tekidata.item_swit00 = dat;
    dat += *hdr++;
    tekidata.item_swit01 = dat;
    dat += *hdr++;
    tekidata.gimm_base00 = dat;
    dat += *hdr++;
    tekidata.gimm_base10 = dat;
    dat += *hdr++;
    tekidata.gimm_base11 = dat;
    dat += *hdr++;
    tekidata.gimm_base12 = dat;
    dat += *hdr++;
    tekidata.gimm_base14 = dat;
    dat += *hdr++;
    tekidata.gimm_base16 = dat;
    dat += *hdr++;
    tekidata.gimm_base20 = dat;
    dat += *hdr++;
    tekidata.gimm_base17 = dat;
    dat += *hdr++;
    tekidata.gimm_door00 = dat;
    dat += *hdr++;
    tekidata.gimm_fix00 = dat;
    dat += *hdr++;
    tekidata.gimm_fix01 = dat;
    dat += *hdr++;
    tekidata.zako_walk04 = dat;
    dat += *hdr++;
    tekidata.zako_walk05 = dat;
    dat += *hdr++;
    tekidata.zako_walk06 = dat;
    dat += *hdr++;
    tekidata.zako_walk07 = dat;
    dat += *hdr++;
    tekidata.zako_walk08 = dat;
    dat += *hdr++;
    tekidata.zako_fly02 = dat;
    dat += *hdr++;
    tekidata.zako_flic00 = dat;
    dat += *hdr++;

    hdr = (s16 *)dat;
    for (i = 0; i < 65; i++) {
        shutu[i] = hdr;
        while (*hdr != -1) {
            hdr++;
        }
        hdr++;
    }
}

s32 OkGetVmodelIdx(s32 p_id) {
    switch (p_id) {
        case 2144:
        case 2146:
        case 2148:
        case 2150:
        case 2151:
        case 2152:
        case 2153:
        case 2154:
        case 2158:
        case 2162:
        case 2168:
        case 2171:
        case 2172:
        case 2173:
        case 2174:
        case 2175:
        case 2178:
        case 2180:
        case 2181:
        case 2182:
        case 2183:
        case 2184:
        case 2187:
        case 2200:
        case 2202:
        case 2204:
        case 2208:
        case 2210:
        case 2211:
            return 0;
        case 2145:
        case 2147:
        case 2155:
        case 2159:
        case 2163:
        case 2164:
        case 2166:
        case 2169:
        case 2177:
        case 2179:
        case 2185:
        case 2194:
        case 2201:
        case 2209:
            return 1;
        case 2156:
        case 2160:
        case 2165:
        case 2167:
        case 2176:
        case 2191:
        case 2195:
        case 2199:
        case 2203:
            return 2;
        case 2157:
        case 2161:
        case 2196:
        case 2198:
            return 3;
        case 2197:
            return 4;
        default:
            return -1;
    }
}
