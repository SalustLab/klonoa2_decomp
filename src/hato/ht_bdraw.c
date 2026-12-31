#include "hato.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_geometry.h"
#include "nakano/main.h"
#include "okanoyo/okmain.h"

typedef struct {
    qword_uni *buf;
    qword_uni *dmatag;
    qword_uni *giftag;
    s32 size;
    u32 nloop;
} htGifPacket;

extern void htTexEnvSet0(s32 tex, s32 f_abe, s32 alpha);
extern void htGetTWTH(s32 tex, s32 *tw, s32 *th);
extern void htTexEnvSet3(s32 tex, s32 f_abe);

htGifPacket *htGifPacketInit(htGifPacket *pack, qword_uni *buf) {
    pack->buf = buf;
    pack->size = 0;
    pack->nloop = 0;
    pack->dmatag = pack->buf;
    pack->dmatag->u_u128 = 0;
    pack->buf++;
    pack->size++;
    pack->giftag = pack->buf;
    pack->buf++;
    pack->size++;
    return pack;
}

void htGifPacketAdd4(htGifPacket *pack, u32 a, u32 b, u32 c, u32 d) {
    pack->buf->u_u32[0] = a;
    pack->buf->u_u32[1] = b;
    pack->buf->u_u32[2] = c;
    pack->buf->u_u32[3] = d;
    pack->buf++;
    pack->size++;
}

void htGifPacketAdd4E(htGifPacket *pack, u32 a, u32 b, u32 c, u32 d) {
    pack->buf->u_u32[0] = a;
    pack->buf->u_u32[1] = b;
    pack->buf->u_u32[2] = c;
    pack->buf->u_u32[3] = d;
    pack->buf++;
    pack->size++;
    pack->nloop++;
}

void htGifPacketAdd2(htGifPacket *pack, u64 a, u64 b) {
    pack->buf->u_u64[0] = a;
    pack->buf->u_u64[1] = b;
    pack->buf++;
    pack->size++;
}

void htGifPacketAdd2E(htGifPacket *pack, u64 a, u64 b) {
    pack->buf->u_u64[0] = a;
    pack->buf->u_u64[1] = b;
    pack->buf++;
    pack->size++;
    pack->nloop++;
}

f32 htCalcDist(sceVu0FVECTOR a, sceVu0FVECTOR b) {
    f32 dist;

    dist = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    return sqrtf(dist);
}

void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src) {
    ee_load_matrix(mat);
    ee_transform_homogeneous(dst, src);
}

void htNormalVectorFromPos3(sceVu0FVECTOR norm, sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR p2) {
    ee_load_unit_edges(p0, p1, p2);
    ee_store_unit_cross(norm);
}

s32 htClipPos(sceVu0IVECTOR vi, sceVu0FVECTOR pos, sceVu0FMATRIX mat, sceVu0IVECTOR clip) {
    sceVu0FVECTOR v;
    s32 xy, z, ret;

    htRotTrans(v, mat, pos);
    xy = 0;
    if (vi[0] < 0x6C00) {
        xy |= 0x8000;
    } else if (vi[0] > 0x9400) {
        xy |= 0x8000;
    }
    if (vi[1] < 0x7900) {
        xy |= 0x8000;
    } else if (vi[1] > 0x8700) {
        xy |= 0x8000;
    }
    z = 0;
    if (v[2] < 0.0f) {
        z |= 0x8000;
    }
    ret = (xy & clip[0] & clip[1]) | (z | clip[2] | clip[3]);
    clip[0] = clip[1];
    clip[1] = xy;
    clip[2] = clip[3];
    clip[3] = z;
    return ret;
}

f32 htCheckNormal(sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR p2, sceVu0FVECTOR p3) {
    sceVu0FVECTOR a, b;

    a[0] = p1[0] - p0[0];
    a[1] = p1[1] - p0[1];
    a[2] = p1[2] - p0[2];
    b[0] = p3[0] - p2[0];
    b[1] = p3[1] - p2[1];
    b[2] = p3[2] - p2[2];
    sceVu0Normalize(a, a);
    sceVu0Normalize(b, b);
    return sceVu0InnerProduct(a, b);
}

void htDrawSphere(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 len, s32 tex, s32 x_max, s32 y_max, s32 f_abe) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR light0 = {1.5f, -1.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light1 = {1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light2 = {-1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR col0 = {0.3f, 0.3f, 1.0f, 1.0f};
    sceVu0FVECTOR col1 = {0.5f, 1.0f, 0.5f, 1.0f};
    sceVu0FVECTOR col2 = {0.8f, 0.3f, 0.3f, 1.0f};
    sceVu0FVECTOR ambient = {0.2f, 0.2f, 0.2f, 0.0f};
    sceVu0FMATRIX nlm, lcm, lightmat;
    sceVu0FVECTOR light, pos, normal;
    sceVu0IVECTOR clip;
    s32 i, j, adc, r, g, b;
    f32 s, t, q, angle, sn, cs, prev_sn, prev_cs, radius, dist, diffuse, spec, col;

    htTexEnvSet3(tex, f_abe);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0NormalLightMatrix(nlm, light0, light1, light2);
    sceVu0LightColorMatrix(lcm, col0, col1, col2, ambient);
    sceVu0MulMatrix(lightmat, nlm, lmat);
    sceVu0MulMatrix(lightmat, GameGbl.wvm, lightmat);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    sceVu0Normalize(light, light0);

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    sn = 0.0f;
    cs = 1.0f;
    packet.buf = SPR_MEM;
    for (i = 0; i < x_max; i++) {
        pack = htGifPacketInit(&packet, SPR_MEM);
        prev_sn = sn;
        prev_cs = cs;
        angle = (i + 1) * M_TWOPIf / x_max;
        sn = sinf(angle);
        cs = cosf(angle);
        for (j = 0; j < y_max; j++) {
            pos[1] = len * sinf(j * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * prev_sn;
            pos[2] = radius * prev_cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            sceVu0Normalize(normal, pos);
            s = (normal[0] + 1.0f) * 0.5f;
            s = s * 0.5f + 0.5f;
            s *= q;
            t = (normal[1] + 1.0f) * 0.5f;
            t = t * 0.25f + 0.5f;
            t *= q;
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = len * sinf((j + 1) * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            sceVu0Normalize(normal, pos);
            s = (normal[0] + 1.0f) * 0.5f;
            s = s * 0.5f + 0.5f;
            s *= q;
            t = (normal[1] + 1.0f) * 0.5f;
            t = t * 0.25f + 0.5f;
            t *= q;
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

void htDrawSphereNoTex(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 len, s32 x_max, s32 y_max, s32 f_abe) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR light0 = {1.5f, -1.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light1 = {1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light2 = {-1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR col0 = {0.6f, 0.2f, 0.0f, 1.0f};
    sceVu0FVECTOR col1 = {0.5f, 1.0f, 0.5f, 1.0f};
    sceVu0FVECTOR col2 = {0.8f, 0.3f, 0.3f, 1.0f};
    sceVu0FVECTOR ambient = {0.2f, 0.2f, 0.2f, 0.0f};
    sceVu0FMATRIX nlm, lcm, lightmat;
    sceVu0FVECTOR light, pos, normal;
    sceVu0IVECTOR clip;
    s32 i, j, adc, r, g, b;
    f32 angle, sn, cs, prev_sn, prev_cs, radius, dist, diffuse, spec, col;

    htTexEnvSet3(0, f_abe);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0NormalLightMatrix(nlm, light0, light1, light2);
    sceVu0LightColorMatrix(lcm, col0, col1, col2, ambient);
    sceVu0MulMatrix(lightmat, nlm, lmat);
    sceVu0MulMatrix(lightmat, GameGbl.wvm, lightmat);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    sceVu0Normalize(light, light0);

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    sn = 0.0f;
    cs = 1.0f;
    for (i = 0; i < x_max; i++) {
        pack = htGifPacketInit(&packet, SPR_MEM);
        prev_sn = sn;
        prev_cs = cs;
        angle = (i + 1) * M_TWOPIf / x_max;
        sn = sinf(angle);
        cs = cosf(angle);
        for (j = 0; j < y_max; j++) {
            pos[1] = len * sinf(j * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * prev_sn;
            pos[2] = radius * prev_cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            sceVu0Normalize(normal, pos);
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = len * sinf((j + 1) * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            sceVu0Normalize(normal, pos);
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
        pack->giftag->u_u64[1] = 0x51;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

void func_0012B0F8(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 len, s32 x_max, s32 y_max, s32 f_abe, f32 mix) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR light0 = {1.5f, -1.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light1 = {1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR light2 = {-1.5f, -0.5f, 0.5f, 0.0f};
    sceVu0FVECTOR col0 = {0.0f, 0.0f, 0.0f, 1.0f};
    sceVu0FVECTOR col1 = {0.5f, 1.0f, 0.5f, 1.0f};
    sceVu0FVECTOR col2 = {0.8f, 0.3f, 0.3f, 1.0f};
    sceVu0FVECTOR from = {0.6f, 0.2f, 0.0f, 1.0f};
    sceVu0FVECTOR to = {0.0f, 0.4f, 0.6f, 1.0f};
    sceVu0FVECTOR ambient = {0.2f, 0.2f, 0.2f, 0.0f};
    sceVu0FMATRIX nlm, lcm, lightmat;
    sceVu0FVECTOR light, pos, normal;
    sceVu0IVECTOR clip;
    s32 i, j, adc, r, g, b;
    f32 angle, sn, cs, prev_sn, prev_cs, radius, dist, diffuse, spec, col;

    htTexEnvSet3(0, f_abe);
    if (mix == 0.0f) {
        for (j = 0; j < 4; j++) {
            col0[j] = from[j];
        }
    }
    if (mix == 1.0f) {
        for (j = 0; j < 4; j++) {
            col0[j] = to[j];
        }
    } else {
        for (j = 0; j < 4; j++) {
            f32 delta = to[j] - from[j];

            col0[j] = delta * mix + from[j];
        }
    }
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0NormalLightMatrix(nlm, light0, light1, light2);
    sceVu0LightColorMatrix(lcm, col0, col1, col2, ambient);
    sceVu0MulMatrix(lightmat, nlm, lmat);
    sceVu0MulMatrix(lightmat, GameGbl.wvm, lightmat);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    sceVu0Normalize(light, light0);

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    sn = 0.0f;
    cs = 1.0f;
    for (i = 0; i < x_max; i++) {
        pack = htGifPacketInit(&packet, SPR_MEM);
        prev_sn = sn;
        prev_cs = cs;
        angle = (i + 1) * M_TWOPIf / x_max;
        sn = sinf(angle);
        cs = cosf(angle);
        for (j = 0; j < y_max; j++) {
            pos[1] = len * sinf(j * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * prev_sn;
            pos[2] = radius * prev_cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            sceVu0Normalize(normal, pos);
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = len * sinf((j + 1) * M_PIf / y_max - M_PI_2f);
            dist = len * len - pos[1] * pos[1];
            radius = sqrtf(dist);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            sceVu0Normalize(normal, pos);
            diffuse = sceVu0InnerProduct(normal, light);
            diffuse = diffuse < 0.0f ? 0.0f : diffuse;
            spec = diffuse * diffuse;
            spec *= spec;
            spec *= spec;
            spec *= spec;
            col = diffuse * col0[0] + spec * col1[0] + col0[0] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            r = col * 255.0f;
            col = diffuse * col0[1] + spec * col1[1] + col0[1] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            g = col * 255.0f;
            col = diffuse * col0[2] + spec * col1[2] + col0[2] * 0.2f;
            col = col > 1.0f ? 1.0f : col;
            b = col * 255.0f;
            htGifPacketAdd4(pack, r, g, b, 0x80);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
        pack->giftag->u_u64[1] = 0x51;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

void func_0012B978(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 height, s32 *tex, s32 div, s32 f_abe, s32 alpha) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 tw, th, id, i, j, count, first, last, adc, index, strips;
    f32 u0, v0, v1, width, u, s, t, q, angle, sn, cs;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    if (alpha < 0) {
        alpha = 0;
    }
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    index = 0;
    strips = 8;
    count = div / strips;
    for (i = 0; i < strips; i++) {
        first = div * i / strips;
        last = (i + 1) * div / strips;
        count = last - first;
        pack = htGifPacketInit(&packet, SPR_MEM);
        id = tex[index];
        htGetTWTH(id, &tw, &th);
        u0 = (f32)(texinfo[id].px + 1) / tw;
        v0 = (f32)(texinfo[id].py + 1) / th;
        width = (f32)(texdeb[id].pw - 2) / tw;
        v1 = v0 + (f32)(texdeb[id].ph - 2) / th;
        htTexEnvSet0(id, f_abe, 0x46);
        for (j = first; j <= last; j++) {
            pos[1] = -height;
            angle = j * -M_TWOPIf / div;
            sn = sinf(angle);
            cs = cosf(angle);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            u = u0 + width * ((f32)(j - first) / count);
            s = u * q;
            t = v0 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 255, 255, 255, alpha);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = height;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            s = u * q;
            t = v1 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 255, 255, 255, alpha);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
        index++;
        index &= 3;
    }
}

void htDrawObi2(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 height, s32 *tex, s32 div, s32 f_abe, s32 blend) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 tw, th, id, i, j, count, first, last, adc, index, strips;
    f32 u0, v0, v1, width, u, s, t, q, angle, sn, cs;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    index = 0;
    strips = 8;
    count = div / strips;
    for (i = 0; i < strips; i++) {
        first = div * i / strips;
        last = (i + 1) * div / strips;
        count = last - first;
        pack = htGifPacketInit(&packet, SPR_MEM);
        id = tex[index];
        htGetTWTH(id, &tw, &th);
        u0 = (f32)(texinfo[id].px + 1) / tw;
        v0 = (f32)(texinfo[id].py + 1) / th;
        width = (f32)(texdeb[id].pw - 2) / tw;
        v1 = v0 + (f32)(texdeb[id].ph - 2) / th;
        htTexEnvSet0(id, f_abe, 0x44);
        for (j = first; j <= last; j++) {
            pos[1] = -height;
            angle = j * -M_TWOPIf / div;
            sn = sinf(angle);
            cs = cosf(angle);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            u = u0 + width * ((f32)(j - first) / count);
            s = u * q;
            t = v0 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = height;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            s = u * q;
            t = v1 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
        index++;
        index &= 3;
    }
}

void htDrawObi3(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 height, s32 *tex, s32 div, s32 f_abe, s32 blend) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 tw, th, id, i, j, count, first, last, adc, index, strips;
    f32 u0, v0, v1, width, u, s, t, q, angle, sn, cs;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    index = 0;
    strips = 4;
    count = div / strips;
    for (i = 0; i < strips; i++) {
        first = div * i / strips;
        last = (i + 1) * div / strips;
        count = last - first;
        pack = htGifPacketInit(&packet, SPR_MEM);
        id = tex[index];
        htGetTWTH(id, &tw, &th);
        u0 = (f32)(texinfo[id].px + 1) / tw;
        v0 = (f32)(texinfo[id].py + 1) / th;
        width = (f32)(texdeb[id].pw - 2) / tw;
        v1 = v0 + (f32)(texdeb[id].ph - 2) / th;
        htTexEnvSet0(id, f_abe, 0x44);
        for (j = first; j <= last; j++) {
            pos[1] = -height;
            angle = j * -M_TWOPIf / div;
            sn = sinf(angle);
            cs = cosf(angle);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            u = u0 + width * ((f32)(j - first) / count);
            s = u * q;
            t = v0 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = height;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            s = u * q;
            t = v1 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
        index++;
        index &= 1;
    }
}

void htDrawObi4(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 height, s32 *tex, s32 div, s32 f_abe, s32 blend) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 tw, th, id, i, j, count, first, last, adc, index, strips;
    f32 u0, v0, v1, width, u, s, t, q, angle, sn, cs;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    index = 0;
    strips = 2;
    count = div / strips;
    for (i = 0; i < strips; i++) {
        first = div * i / strips;
        last = (i + 1) * div / strips;
        count = last - first;
        pack = htGifPacketInit(&packet, SPR_MEM);
        id = tex[index];
        htGetTWTH(id, &tw, &th);
        u0 = (f32)(texinfo[id].px + 1) / tw;
        v0 = (f32)(texinfo[id].py + 1) / th;
        width = (f32)(texdeb[id].pw - 2) / tw;
        v1 = v0 + (f32)(texdeb[id].ph - 2) / th;
        htTexEnvSet0(id, f_abe, 0x44);
        for (j = first; j <= last; j++) {
            pos[1] = -height;
            angle = j * -M_TWOPIf / div;
            sn = sinf(angle);
            cs = cosf(angle);
            pos[0] = radius * sn;
            pos[2] = radius * cs;
            pos[3] = 1.0f;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            u = u0 + width * ((f32)(j - first) / count);
            s = u * q;
            t = v0 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            pos[1] = height;
            sceVu0RotTransPers(vi, lsm, pos, 1);
            adc = htClipPos(vi, pos, lvm, clip);
            q = 16.0f / vi[3];
            s = u * q;
            t = v1 * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, 128, 128, 128, 128);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

void htDrawBeam(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 len, s32 color, s32 div, s32 f_abe, s32 alpha) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 i, adc, r, g;
    f32 start, angle, sn, cs;

    htTexEnvSet3(0, f_abe);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);

    if (color < 2) {
        r = 0x80;
        g = 0x20;
    } else {
        r = 0xA0;
        g = 0xE0;
    }
    if (alpha < 0) {
        alpha = 0;
    }
    start = len * 0.1f;

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    pack = htGifPacketInit(&packet, SPR_MEM);
    for (i = 0; i <= div; i++) {
        pos[1] = -start;
        angle = i * -M_TWOPIf / div;
        sn = sinf(angle);
        cs = cosf(angle);
        pos[0] = radius * sn;
        pos[2] = radius * cs;
        pos[3] = 1.0f;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, r, g, 0, alpha);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

        pos[1] = -len;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, r, g, 0, 0);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    }

    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
    pack->giftag->u_u64[1] = 0x51;
    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    pack = htGifPacketInit(&packet, SPR_MEM);
    SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    sceVu0RotTransPers(vi, lsm, pos, 1);
    adc = htClipPos(vi, pos, lvm, clip);
    htGifPacketAdd4(pack, r, g, 0, alpha);
    htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    for (i = 0; i <= div; i++) {
        pos[1] = -start;
        angle = i * -M_TWOPIf / div;
        sn = sinf(angle);
        cs = cosf(angle);
        pos[0] = radius * sn;
        pos[2] = radius * cs;
        pos[3] = 1.0f;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, r, g, 0, alpha);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    }

    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(5, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
    pack->giftag->u_u64[1] = 0x51;
    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawHitBeam(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 len, f32 radius, s32 color, s32 div, f32 start, s32 alpha) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    sceVu0IVECTOR colors[8] = {
        {128, 0, 0, 128}, {0, 128, 0, 128}, {0, 0, 128, 128}, {128, 128, 0, 128},
        {0, 128, 128, 128}, {128, 0, 128, 128}, {128, 128, 128, 128}, {128, 0, 0, 128}
    };
    s32 i, adc, r, g, b, f_abe;
    f32 angle, sn, cs;

    f_abe = 1;
    htTexEnvSet3(0, f_abe);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);

    color &= 7;
    r = colors[color][0];
    g = colors[color][1];
    b = colors[color][2];
    if (alpha < 0) {
        alpha = 0;
    }

    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    pack = htGifPacketInit(&packet, SPR_MEM);
    for (i = 0; i <= div; i++) {
        pos[1] = start;
        angle = i * -M_TWOPIf / div;
        sn = sinf(angle);
        cs = cosf(angle);
        pos[0] = radius * sn;
        pos[2] = radius * cs;
        pos[3] = 1.0f;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, r, g, b, alpha);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

        pos[1] = -len;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, r, g, b, alpha);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    }

    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
    pack->giftag->u_u64[1] = 0x51;
    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawCircle(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 width, s32 tex, s32 div, s32 f_abe, s32 alpha) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 tw, th, g, b, a, i, adc;
    f32 u0, v0, u1, v1, s, t, q, angle, sn, cs;

    htGetTWTH(tex, &tw, &th);
    u0 = (f32)texinfo[tex].px / tw;
    v0 = (f32)texinfo[tex].py / th;
    u1 = (f32)(texinfo[tex].px + texdeb[tex].pw) / tw;
    v1 = (f32)(texinfo[tex].py + texdeb[tex].ph) / th;
    htTexEnvSet0(tex, f_abe, 0x48);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    g = 255;
    b = 255;
    a = alpha;
    if (a < 0) {
        a = 0;
    }
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    pack = htGifPacketInit(&packet, SPR_MEM);
    for (i = 0; i <= div; i++) {
        pos[1] = center[1];
        angle = i * -M_TWOPIf / div;
        sn = sinf(angle);
        cs = cosf(angle);
        pos[0] = radius * sn;
        pos[2] = radius * cs;
        pos[3] = 1.0f;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        q = 16.0f / vi[3];
        s = (i & 1 ? u0 : u1) * q;
        t = v1 * q;
        htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
        htGifPacketAdd4(pack, 255, g, b, 0x10);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

        pos[0] = (radius + width) * sn;
        pos[2] = (radius + width) * cs;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        q = 16.0f / vi[3];
        s = (i & 1 ? u0 : u1) * q;
        t = v0 * q;
        htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
        htGifPacketAdd4(pack, 255, g, b, a);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    }

    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
    pack->giftag->u_u64[1] = 0x512;
    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

typedef struct {
    f32 height[30][8];
    s32 x_max, y_max;
    f32 width, depth;
} htIceGrid;

void func_0012E030(sceVu0FVECTOR center, s32 tex, htIceGrid *grid, s32 mode, sceVu0IVECTOR color, f32 scale, f32 angle) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos, p0, p1, rot;
    sceVu0IVECTOR clip;
    s32 i, j, adc, f_abe, r, g, b, a, x_max, y_max;
    f32 width, depth, dx, dz, s, t, q, u, v;

    f_abe = 1;
    htTexEnvSet0(tex, f_abe, 0x44);
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, center);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);

    width = grid->width;
    depth = grid->depth;
    x_max = grid->x_max;
    y_max = grid->y_max;
    SETVEC(pos, -width * 0.5f, 0.0f, -depth * 0.5f, 1.0f);
    dx = width / x_max;
    dz = depth / y_max;
    SETVEC(p0, pos[0], pos[1], pos[2], 1.0f);
    SETVEC(p1, pos[0], pos[1], dz + pos[2], 1.0f);
    r = color[0];
    g = color[1];
    b = color[2];
    a = color[3];
    packet.buf = SPR_MEM;
    for (j = 0; j < y_max - 1; j++) {
        pack = htGifPacketInit(&packet, SPR_MEM);
        p0[0] = pos[0];
        p1[0] = pos[0];
        for (i = 0; i < x_max; i++) {
            p0[1] = scale * grid->height[i][j];
            sceVu0RotTransPers(vi, lsm, p0, 1);
            adc = htClipPos(vi, p0, lvm, clip);
            q = 16.0f / vi[3];
            u = (f32)i / x_max;
            v = (f32)j / y_max;
            s = u * q;
            t = v * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, r, g, b, a);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            p1[1] = scale * grid->height[i][j + 1];
            sceVu0RotTransPers(vi, lsm, p1, 1);
            adc = htClipPos(vi, p1, lvm, clip);
            q = 16.0f / vi[3];
            v = (f32)(j + 1) / y_max;
            s = u * q;
            t = v * q;
            htGifPacketAdd4(pack, *(u32 *)&s, *(u32 *)&t, *(u32 *)&q, 0);
            htGifPacketAdd4(pack, r, g, b, a);
            htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);

            p0[0] = dx + p0[0];
            p1[0] = dx + p1[0];
        }

        pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(4, 1, 1, 0, f_abe, 0, 0, 1, 0), 0, 3);
        pack->giftag->u_u64[1] = 0x512;
        pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
        DmaChGIF->chcr.TTE = 1;
        FlushCache(0);
        sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
        sceDmaSync(DmaChGIF, 0, 0);
        p0[2] = p1[2];
        p1[2] = dz + p1[2];
    }
}

void htDrawSprite(s32 x, s32 y, s32 w, s32 h, s32 r, s32 g, s32 b, s32 a) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0IVECTOR vi;

    pack = htGifPacketInit(&packet, SPR_MEM);
    htGifPacketAdd2E(pack, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0x80), SCE_GS_ALPHA_2);
    htGifPacketAdd2E(pack, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3), SCE_GS_TEST_2);
    htGifPacketAdd2E(pack, SCE_GS_SET_ZBUF(0x8C, SCE_GS_PSMZ16S, 1), SCE_GS_ZBUF_2);

    vi[0] = (x << 4) + 0x6C00;
    vi[1] = (y << 4) + 0x7900;
    vi[2] = 0xFFFF;
    htGifPacketAdd4E(pack, r, g, b, a);
    htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], 0);
    vi[0] = ((x + w) << 4) + 0x6C00;
    vi[1] = ((y + h) << 4) + 0x7900;
    htGifPacketAdd4E(pack, r, g, b, a);
    htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], 0);

    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 1, 0), 0, 7);
    pack->giftag->u_u64[1] = 0x5151EEE;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawBezierLine(sceVu0FVECTOR *point, s32 div, s32 f_abe) {
    htGifPacket packet;
    htGifPacket *pack;
    sceVu0FMATRIX lmat, lsm, lvm;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR clip;
    s32 i, j, adc, alpha;
    f32 t, dt, u;

    htTexEnvSet3(0, f_abe);
    SETVEC(clip, 0x8000, 0x8000, 0, 0);
    alpha = 0x40;
    sceVu0UnitMatrix(lmat);
    sceVu0MulMatrix(lsm, GameGbl.wsm, lmat);
    sceVu0MulMatrix(lvm, GameGbl.wvm, lmat);
    pack = htGifPacketInit(&packet, SPR_MEM);
    dt = 1.0f / div;
    t = 0.0f;
    for (i = 0; i <= div; i++, t += dt) {
        u = 1.0f - t;
        for (j = 0; j < 3; j++) {
            pos[j] = u * u * u * point[0][j] + 3.0f * u * u * t * point[1][j]
                   + 3.0f * u * t * t * point[2][j] + t * t * t * point[3][j];
        }
        pos[3] = 1.0f;
        sceVu0RotTransPers(vi, lsm, pos, 1);
        adc = htClipPos(vi, pos, lvm, clip);
        htGifPacketAdd4(pack, 0xFF, 0xFF, 0xFF, alpha);
        htGifPacketAdd4E(pack, vi[0], vi[1], vi[2], adc);
    }

    pack->giftag->u_u64[0] = SCE_GIF_SET_TAG(pack->nloop, 1, 1, SCE_GS_SET_PRIM(2, 1, 0, 0, f_abe, 0, 0, 1, 0), 0, 2);
    pack->giftag->u_u64[1] = 0x51;
    pack->dmatag->u_u32[0] = DMAend | (pack->size - 1);
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SRC(pack->dmatag));
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawBezierAbeEffect(sceVu0FVECTOR *point, s32 div, s32 f_abe, sceVu0FVECTOR *pos) {
    s32 i, j;
    f32 t, dt, u;

    if (div > 16)
        div = 16;
    dt = 1.0f / div;
    t = 0.0f;
    for (i = 0; i <= div; i++, t += dt) {
        u = 1.0f - t;
        for (j = 0; j < 3; j++) {
            pos[i][j] = u * u * u * point[0][j] + 3.0f * u * u * t * point[1][j]
                      + 3.0f * u * t * t * point[2][j] + t * t * t * point[3][j];
        }
        pos[i][3] = 1.0f;
    }
}

extern OBJWORK *htGetObjworkMem(s32 size);

void func_0012EB08(sceVu0FVECTOR pos) {
    OBJWORK *objw = htGetObjworkMem(0);
    if (objw != NULL) {
        objw->stat0 = 7;
        objw->stat1 = 27;
        objw->bun0 = 1;
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        objw->posi[3] = 1.0f;
    }
}

void func_0012EB78(void) {
}
