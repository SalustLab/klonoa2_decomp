#include <sifdev.h>
#include "okio.h"
#include "okmain.h"

s32 OkCheck_file(char *name) {
    s32 fd;
    s32 size;

    if ((fd = sceOpen(name, SCE_RDONLY)) < 0 || (size = sceLseek(fd, 0, SCE_SEEK_END)) <= 0) {
        sceClose(fd);
        return -1;
    } else {
        sceClose(fd);
        return size;
    }
}

s32 OkRead_file(char *name, char *buff) {
    s32 fd;
    s32 size;

    if ((fd = sceOpen(name, SCE_RDONLY)) < 0 || (size = sceLseek(fd, 0, SCE_SEEK_END)) <= 0) {
        sceClose(fd);
        return -1;
    } else {
        size = ((size + 0xF) / 0x10) * 0x10;
        sceLseek(fd, 0, SCE_SEEK_SET);
        sceRead(fd, buff, size);
        sceClose(fd);
        return size;
    }
}

s32 OkWrite_file(char *name, char *buff, s32 size) {
    s32 fd;

    if ((fd = sceOpen(name, SCE_WRONLY | SCE_CREAT | SCE_TRUNC)) < 0) {
        sceClose(fd);
        return -1;
    } else {
        size = sceWrite(fd, buff, size);
        sceClose(fd);
        return size;
    }
}

typedef struct {
    QWdata *buf;
    u32 size;
    u32 *pBase;
} okGifPacket;

void OkClrTex() {
    okGifPacket packet;
    okGifPacket *pp;
    sceDmaChan *dmaVif;
    sceDmaChan *DmaChGIF;
    sceGsDrawEnv2 *env2;
    QWdata *buf;

    DmaChGIF = sceDmaGetChan(SCE_DMA_GIF);
    packet.size = 0;
    packet.buf = SPR_MEM;
    packet.buf->ul128 = 0;
    packet.buf[packet.size++].ui32[0] = 0x70000004;
    packet.buf[packet.size].ul64[0] = SCE_GIF_SET_TAG(3, 1, 0, 0, 0, 1);
    packet.buf[packet.size++].ul64[1] = SCE_GIF_PACKED_AD;
    packet.buf[packet.size].ul64[1] = SCE_GS_FRAME_2;
    packet.buf[packet.size++].ul64[0] = SCE_GS_SET_FRAME(0xB4, 10, SCE_GS_PSMCT32, 0);
    packet.buf[packet.size].ul64[1] = SCE_GS_XYOFFSET_2;
    packet.buf[packet.size++].ul64[0] = SCE_GS_SET_XYOFFSET(0x6C00, 0x7900);
    packet.buf[packet.size].ul64[1] = SCE_GS_ZBUF_2;
    packet.buf[packet.size++].ul64[0] = SCE_GS_SET_ZBUF(0xB4, SCE_GS_PSMZ16S, 0);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(packet.buf));
    sceDmaSync(DmaChGIF, 0, 0);

    dmaVif = sceDmaGetChan(SCE_DMA_GIF);
    dmaVif->chcr.TTE = 1;
    buf = SPR_MEM;
    buf[0].ul128 = 0;
    buf[1].ul64[0] = SCE_GIF_SET_TAG(3, 1, 1, 0x156, 0, 1);
    buf[1].ul64[1] = SCE_GIF_PACKED_AD;
    buf[2].ul64[1] = SCE_GS_TEX0_1;
    buf[2].ul64[0] = SCE_GS_SET_TEX0(0x3600, 2, 14, 8, 8, 0, 1, 0x3600, 0, 0, 0, 1);
    buf[3].ul64[1] = SCE_GS_TEXA;
    buf[3].ul64[0] = 0;
    buf[4].ul64[1] = SCE_GS_ALPHA_1;
    buf[4].ul64[0] = 0;
    buf[5].ul64[0] = SCE_GIF_SET_TAG(1, 0, 0, 0, 1, 2);
    buf[5].ul64[1] = 0x10;
    buf[6].ul64[1] = SCE_GS_SET_RGBAQ(255, 255, 255, 128, 1);
    buf[6].ul64[0] = 0x156;
    buf[7].ul64[1] = 0x4343;
    buf[8].ul64[0] = SCE_GS_SET_UV(0, 0);
    buf[9].ul64[0] = SCE_GS_SET_UV(16, 16);
    buf[8].ul64[1] = SCE_GS_SET_XYZ(0x6C00, 0x7900, 0x1FFFFF);
    buf[9].ul64[1] = SCE_GS_SET_XYZ(0xAC00, 0xB900, 0x1FFFFF);
    buf[7].ul64[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 1, 4);
    buf[0].ui32[0] = 0x70000009;
    FlushCache(0);
    sceDmaSend(dmaVif, SPR_SRC(buf));

    pp = &packet;
    if ((GameGbl.fr - 1) & 1) {
        env2 = &GameGbl.db.draw12;
    } else {
        env2 = &GameGbl.db.draw02;
    }
    pp->size = 0;
    pp->buf = SPR_MEM;
    pp->buf->ul128 = 0;
    pp->buf[pp->size++].ui32[0] = 0x70000004;
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(3, 1, 0, 0, 0, 1);
    pp->buf[pp->size++].ul64[1] = SCE_GIF_PACKED_AD;
    pp->buf[pp->size].ul64[1] = SCE_GS_FRAME_2;
    pp->buf[pp->size++].ul64[0] = *(u64 *)&env2->frame2;
    pp->buf[pp->size].ul64[1] = SCE_GS_XYOFFSET_2;
    pp->buf[pp->size++].ul64[0] = *(u64 *)&env2->xyoffset2;
    pp->buf[pp->size].ul64[1] = SCE_GS_ZBUF_2;
    pp->buf[pp->size++].ul64[0] = *(u64 *)&env2->zbuf2;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pp->buf));
    sceDmaSync(DmaChGIF, 0, 0);
}

s16 OkLoad_gim(u32 *addr, TEXINFO *info, s32 index) {
    sceGsLoadImage lp;
    char divid[5] = { 32, 24, 16, 8, 4 };
    GIM_TAG *g_tag;
    s32 ofs;
    s32 wx = 0;
    s32 hx = 0;
    s32 i;
    s16 psm, pw, ph, tbw, px, py;
    s16 cpsm, cw, ch, cbw, cx, cy;
    s32 check = 0;
    s32 dw;
    s32 nextbp = 0;

    info->flag = 1;
    g_tag = (GIM_TAG *)(addr + 4);
    if (g_tag->bp != 0) {
        check = 1;
    }
    if (check == 1) {
        nextbp = info->pbp;
        psm = g_tag->psm;
        pw = g_tag->w;
        ph = g_tag->h;
        px = g_tag->x;
        py = g_tag->y;
        tbw = g_tag->bw;
        info->pbp = g_tag->bp;
        info->px = px;
        info->py = py;
    } else {
        psm = g_tag->psm;
        pw = g_tag->w;
        ph = g_tag->h;
        px = 0;
        py = 0;
        tbw = g_tag->bw;
        info->px = px;
        info->py = py;
    }
    info->pw = pw;
    info->ph = ph;
    g_tag++;
    sceGsSetDefLoadImage(&lp, info->pbp, tbw, psm, px, py, pw, ph);
    FlushCache(0);
    sceGsExecLoadImage(&lp, (u128 *)g_tag);
    sceGsSyncPath(0, 0);

    if (tbw == 4) {
        dw = ((pw * divid[psm & 7] + 31) / 32) * 32;
    } else {
        dw = ((pw * divid[psm & 7] + 63) / 64) * 64;
    }
    ofs = ph * dw / 128;
    g_tag += ofs;
    cpsm = g_tag->psm;
    cw = g_tag->w;
    ch = g_tag->h;
    if (check == 1) {
        info->cbp = g_tag->bp;
        cx = g_tag->x;
        cy = g_tag->y;
        cbw = g_tag->bw;
    } else {
        info->cbp = info->pbp + ofs / 4;
        cx = 0;
        cy = 0;
        cbw = (g_tag->w + 63) / 64;
    }
    info->cx = cx;
    info->cy = cy;
    g_tag++;

    for (i = 10; i > 0; i--) {
        if (((px + pw) >> i) & 1) {
            if (wx != 0) {
                wx++;
                break;
            }
            wx = i;
        }
    }
    for (i = 10; i > 0; i--) {
        if (((py + ph) >> i) & 1) {
            if (hx != 0) {
                hx++;
                break;
            }
            hx = i;
        }
    }

    {
        s32 tbl[4][8] = {
            { 0, 1, 4, 5, 16, 17, 20, 21 },
            { 2, 3, 6, 7, 18, 19, 22, 23 },
            { 8, 9, 12, 13, 24, 25, 28, 29 },
            { 10, 11, 14, 15, 26, 27, 30, 31 }
        };
        s32 cox;
        s32 coy;
        s32 cofs;

        if (cx == 0) {
            cox = 0;
        } else {
            cox = cx / 8;
        }
        coy = 0;
        if (cy != 0) {
            coy = (cy / 8) % 4;
        }
        cofs = tbl[coy][cox] + (cy / 32) * 32;

        info->tex0 = SCE_GS_SET_TEX0(info->pbp, tbw, psm, wx, hx, 0, 1, info->cbp + cofs, cpsm, 0, 0, 1);
    }

    if ((psm & 0x10) == 0) {
        ofs = info->cbp;
    } else {
        sceGsSetDefLoadImage(&lp, info->cbp, cbw, cpsm, cx, cy, cw, ch);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(&lp, (u128 *)g_tag);
        ofs = ch * ((cw * divid[cpsm & 7] + 127) / 128);
        ofs /= 4;
        ofs *= 4;
        ofs += info->cbp;
    }
    texinfocnt++;
    info++;
    if (check == 1) {
        info->pbp = nextbp;
    } else {
        info->pbp = ofs;
    }
    sceGsSyncPath(0, 0);
    return ofs;
}

void OkGet_gim_wh(u32 *addr, TEXINFODEB *deb) {
    GIM_TAG *g_tag = (GIM_TAG *)(addr + 4);

    deb->pw = g_tag->w;
    deb->ph = g_tag->h;
    deb->px = 0;
    deb->py = 0;
}

// The call at 0x001D2870 corresponds to calloc in the demo.
extern void *func_0031EFB8(size_t count, size_t size);

s16 OkLoad_tim(u32 *addr, TEXINFO *info) {
    sceGsLoadImage lp;
    TIM_DATA *tim;
    TIM_RECT *crect;
    TIM_RECT *brect;
    s32 tim_mode;
    s32 w;
    s32 y, x;
    u16 *cp0, *cp1;
    u128 *buff = NULL;
    s32 buff_size = 0;
    char divid[5] = { 32, 24, 16, 8, 4 };
    s32 ofs;
    s16 tbp;
    s32 tim_psm[4] = { SCE_GS_PSMT4, SCE_GS_PSMT8, SCE_GS_PSMCT16, SCE_GS_PSMCT24 };
    s32 tim_w[4] = { 4, 2, 1, 1 };
    s32 wx = 0;
    s32 hx = 0;
    s32 i;
    s16 psm, pw, ph, tbw;
    s16 cpsm;
    s32 mode;

    cpsm = SCE_GS_PSMCT16;
    tbp = info->pbp;
    info->flag = 1;
    sceGsSyncPath(0, 0);
    tim = (TIM_DATA *)addr;
    if (tim->flag & 8) {
        crect = (TIM_RECT *)tim->data;
        brect = (TIM_RECT *)((u8 *)crect + crect->bnum);
        if (buff_size < brect->bnum) {
            buff_size = brect->bnum;
        }
        buff_size -= sizeof(TIM_RECT);
        buff = func_0031EFB8((buff_size + 15) / 16, 16);
        cp0 = (u16 *)(crect + 1);
        cp1 = (u16 *)buff;
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 += 8;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 -= 16;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 += 8;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
        }
        sceGsSetDefLoadImage(&lp, tbp, 1, cpsm, 0, 0, 16, 16);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(&lp, buff);
        info->cbp = tbp;
        {
            // A zero-width CLUT row ends at bit -1. Count full 128-bit transfers.
            s32 bit_offset = -1;
            s32 last_bit;

            ofs = crect->h;
            last_bit = bit_offset + crect->w * divid[SCE_GS_PSMCT16];
            ofs *= (last_bit + 128) / 128;
        }
        tbp += ofs;
    } else {
        brect = (TIM_RECT *)tim->data;
    }
    tim_mode = tim->flag & 7;
    mode = tim_psm[tim_mode];
    w = brect->w * tim_w[tim_mode];
    sceGsSetDefLoadImage(&lp, tbp, w / 64, mode, 0, 0, w, brect->h);
    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&lp, (u128 *)(brect + 1));
    free(buff);
    info->pbp = tbp;
    psm = mode;
    tbw = w / 64;
    pw = brect->w * tim_w[tim_mode];
    ph = brect->h;

    for (i = 10; i > 0; i--) {
        if ((pw >> i) & 1) {
            if (wx != 0) {
                wx++;
                break;
            }
            wx = i;
        }
    }
    for (i = 10; i > 0; i--) {
        if ((ph >> i) & 1) {
            if (hx != 0) {
                hx++;
                break;
            }
            hx = i;
        }
    }

    info->tex0 = SCE_GS_SET_TEX0(info->pbp, tbw, psm, wx, hx, 0, 1, info->cbp, cpsm, 0, 0, 1);
    ofs = ph * ((pw * divid[psm & 7] + 127) / 128);
    ofs += info->pbp;
    texinfocnt++;
    info++;
    info->pbp = ofs;
    sceGsSyncPath(0, 0);
    return ofs;
}

s16 OkGet_tim_wh(u32 *addr, TEXINFODEB *deb) {
    TIM_DATA *tim = (TIM_DATA *)addr;
    TIM_RECT *crect;
    TIM_RECT *brect;
    s32 tim_mode;
    s32 tim_w[4] = { 4, 2, 1, 1 };

    if (tim->flag & 8) {
        crect = (TIM_RECT *)tim->data;
        brect = (TIM_RECT *)((u8 *)crect + crect->bnum);
    } else {
        brect = (TIM_RECT *)tim->data;
    }
    tim_mode = tim->flag & 7;
    deb->pw = brect->w * tim_w[tim_mode];
    deb->ph = brect->h;
}

void OkTexAllocInit(s16 tbp) {
    s32 i;

    for (i = 0; i < 256; i++) {
        texinfo[i].flag = 0;
    }
    texinfo[0].pbp = tbp;
}

void OkTexAllocInit2(s16 tbp) {
    s32 i;

    for (i = 1; i < 256; i++) {
        texinfo[i].flag = 0;
    }
}

s32 OkSendTex(char *name, char *buff) {
    s32 index = 0;
    TEXINFO *info = texinfo;

    while (info->flag != 0) {
        info++;
        index++;
    }

    if (name != NULL) {
        OkRead_file(name, buff);
        strcpy(texdeb[index].name, name);
    } else {
        strcpy(texdeb[index].name, "no name");
    }

    if (*(u32 *)buff == 0x4D4947) {
        OkLoad_gim((u32 *)buff, info, index);
        OkGet_gim_wh((u32 *)buff, &texdeb[index]);
    } else if (*(u32 *)buff == 0x10) {
        OkLoad_tim((u32 *)buff, info);
        OkGet_tim_wh((u32 *)buff, &texdeb[index]);
    }
    return index;
}

u64 OkGetTex0(s32 index) {
    return texinfo[index].tex0;
}

void Okload_gms(s128 *gms) {
    sceDmaChan *dmaGif;

    FlushCache(0);
    dmaGif = sceDmaGetChan(SCE_DMA_GIF);
    *(u16 *)&dmaGif->chcr = 4;
    sceDmaSync(dmaGif, 0, 0);
    sceDmaSend(dmaGif, gms);
    sceGsSyncPath(0, 0);
}

void OkReLoad_tim(u32 *addr, TEXINFO *info) {
    sceGsLoadImage lp;
    TIM_DATA *tim;
    TIM_RECT *crect;
    TIM_RECT *brect;
    s32 tim_mode;
    s32 w;
    s32 y, x;
    u16 *cp0, *cp1;
    u128 buff[4096];
    char divid[5] = { 32, 24, 16, 8, 4 };
    s32 ofs;
    s16 tbp;
    s32 tim_psm[4] = { SCE_GS_PSMT4, SCE_GS_PSMT8, SCE_GS_PSMCT16, SCE_GS_PSMCT24 };
    s32 tim_w[4] = { 4, 2, 1, 1 };
    s32 mode;

    tbp = info->pbp;
    tbp -= 2;
    sceGsSyncPath(0, 0);
    tim = (TIM_DATA *)addr;
    if (tim->flag & 8) {
        crect = (TIM_RECT *)tim->data;
        brect = (TIM_RECT *)((u8 *)crect + crect->bnum);
        cp0 = (u16 *)(crect + 1);
        cp1 = (u16 *)buff;
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 += 8;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 -= 16;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
            cp0 += 8;
            for (x = 0; x < 8; x++) {
                *cp1++ = *cp0++;
            }
        }
        sceGsSetDefLoadImage(&lp, tbp, 1, SCE_GS_PSMCT16, 0, 0, 16, 16);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceGsExecLoadImage(&lp, buff);
        {
            // A zero-width CLUT row ends at bit -1. Count full 128-bit transfers.
            s32 bit_offset = -1;
            s32 tbp_range = 1 << 16;
            s32 height = crect->h;
            s32 width = crect->w;
            s32 last_bit;

            last_bit = bit_offset + width * divid[SCE_GS_PSMCT16];
            ofs = height * ((last_bit + 128) / 128);
            tbp = (ofs + tbp) & (tbp_range - 1);
        }
    } else {
        brect = (TIM_RECT *)tim->data;
    }
    tim_mode = tim->flag & 7;
    mode = tim_psm[tim_mode];
    w = brect->w * tim_w[tim_mode];
    sceGsSetDefLoadImage(&lp, tbp, w / 64, mode, 0, 0, w, brect->h);
    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&lp, (u128 *)(brect + 1));
    sceGsSyncPath(0, 0);
}

s32 testcbp = 0;
s32 memtest = 0;
s32 memblocksize[16] = {};

void memorySysFormat() {
    debmemorySysFormat();
    buffstartptrORG = (s32 *)0x00A00000;
    buffstartptr = (s32 *)0x00A00000;
    memtest = 0;
    memoryStageptrSet();
}

void memoryStageptrSet() {
    buffstagetop = buffstartptr;
}

void memoryStageFormat() {
    buffstartptr = buffstagetop;
    memtest = 0;
}

void memoryAreaptrSet() {
    buffareatop = buffstartptr;
}

void memoryAreaFormat() {
    s32 *ptr;
    s32 i;
    s32 j;
    s32 ofs[4] = { 0x40, 0x100, 0x400, 0x800 };
    s32 loop[4] = { 0x1000, 0x400, 0x80, 0x40 };

    buffstartptr = buffareatop;
    ptr = (s32 *)getBuff(1, 0x300000, NULL, &i);
    for (i = 0; i < 4; i++) {
        if (prgBufPtrIdxMax[i] != 0)
            prgBufPtrIdxMax[i] = 0;
        prgBufTop[i] = prgBufPtr[i] = (s32 *)ptr;

        for (j = 0; j < loop[i]; j++) {
            *ptr = (s32)(ptr + ofs[i]);
            ptr += ofs[i];
        }
        *ptr = 0;
    }
}

void OkMemDisp() {
    s32 i;
    s32 ofs[4] = { 0x40, 0x100, 0x400, 0x800 };
    s32 loop[4] = { 0x1000, 0x400, 0x80, 0x40 };

    for (i = 0; i < 4; i++) {
        // lol
    }
}

s32 * getmemblksize() {
    memblocksize[0] = 0x004;
    memblocksize[1] = 0x040;
    memblocksize[2] = 0x100;
    memblocksize[3] = 0x400;
    memblocksize[4] = 0x800;
    return memblocksize;
}

void * getmem(s32 byte) {
    s32 *ptr;
    s32 type;
    s32 i;
    s32 cnt;

    s32 ofs[4] = { 0x40, 0x100, 0x400, 0x800 };
    type = -1;
    for (i = 0; i < 4; i++) {
        if (byte / 4 <= ofs[i]) {
            type = i;
            break;
        }
    }

    if (type == -1 || type == 4) {
        return (void *)-1;
    } else {
        ptr = prgBufPtr[type];
        if (*ptr != 0) {
            prgBufPtr[type] = (s32 *)*ptr;
            {
                s32 ofs[4] = { 0x40, 0x100, 0x400, 0x800 };
                cnt = (((s32)prgBufPtr[type] - (s32)prgBufTop[type]) / 4) / ofs[type];
                if (cnt > prgBufPtrIdxMax[type])
                    prgBufPtrIdxMax[type] = cnt;
            }
            return ptr;
        }
        return (void *)-1;
    }
}

s32 freemem(void *ptr) {
    s32 i;

    for (i = 3; i >= 0; i--) {
        if ((s32)prgBufTop[i] <= (s32)ptr) {
            *(s32 *)ptr = (s32)prgBufPtr[i];
            prgBufPtr[i] = (s32 *)ptr;
            if (memtest == 0)
                memtest = (int)ptr;
            return 1;
        }
    }
    return -1;
}

void memview() {
    s32 *ptr = prgBufPtr[0];
    s32 *org = ptr;
    s32 cnt = 0;

    do {
        ptr = (s32 *)*ptr;
        cnt++;
    } while (ptr <= org);
}

void * getDebmem(s32 ID, s32 byte) {
    s32 *ptr;
    u8 *top;

    ptr = (s32 *)OkDebMem[ID].top;
    top = (u8 *)ptr + ((byte + 0xF) / 0x10) * 0x10;
    OkDebMem[ID].top = (s32)top;
    return ptr;
}

void DebmemFormat(s32 ID) {
    u32 tops[] = {
        0x0000000, 0x2000000, 0x2100000, 0x2300000,
        0x2400000, 0x2800000, 0x2B00000, 0x2F00000,
        0x5700000
    };

    u32 ends[] = {
        0x0000000, 0x20FFFFF, 0x22FFFFF, 0x23FFFFF,
        0x27FFFFF, 0x2AFFFFF, 0x2EFFFFF, 0x56FFFFF,
        0x57FFFFF
    };

    OkDebMem[ID].top = tops[ID];
    OkDebMem[ID].end = ends[ID];
}

void debmemorySysFormat() {
    s32 i;
    for (i = 0; i < 9; i++) {
        DebmemFormat(i);
    }
}

void * getBuff(s32 type, s32 byte, char *name, s32 *ret) {
    u8 *ptr = (u8 *)buffstartptr;
    u8 *org = ptr;
    
    if (type == 0) {
        byte = OkCheck_file(name);
        *ret = -1;
        if (byte == -1)
            return (u8 *)-1;
        *ret = OkRead_file(name, ptr);
    }
    
    byte = ((byte + 0x0F) / 0x10) * 0x10;
    ptr += byte;
    buffstartptr = (s32 *)ptr;
    return org;
}

void freeBuff(s32 type, s32 byte, char *name) {
    u8 *buff = (u8 *)buffstartptr;
    
    if (type == 0) {
        byte = OkCheck_file(name);
        if (byte == -1)
            return;
    }

    byte = ((byte + 0xF) / 0x10) * 0x10;
    buff -= byte;
    
    buffstartptr = (s32 *)buff;
}
