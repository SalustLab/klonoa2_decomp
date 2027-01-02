/* Reconstructed independently from SLUS_201.51. The decoder and its
 * work area are passed by src/taka/tk_mpeg.cc. */
#include <types.h>
#include <eeregs.h>
#include <ee_mmio.h>
#include <stdio.h>
#include <ee_interrupt.h>
#include <ee_sync.h>
#include <libipu.h>

typedef struct {
    u8 *base;
    unsigned size;
    u8 *next;
    u8 *saved;
} MpegWork;

typedef struct Mpeg Mpeg;
typedef struct {
    int type;
    const char *message;
} MpegEvent;

typedef union {
    MpegEvent event;
    struct {
        int type;
        s64 pts;
        s64 dts;
    } clock;
} MpegEventData;

typedef int (*MpegCallback)(Mpeg *, MpegEvent *, void *);
typedef struct {
    MpegCallback handler;
    void *data;
} Callback;

typedef struct {
    void *data;
    int width, height, columns, rows;
    s64 pts, dts;
    int active;
    int type, structure, progressive, progressiveFrame, topFieldFirst, repeatFirstField;
    int offsets[6];
    int displayWidth, displayHeight;
} MpegReference;

typedef struct {
    int end, available, decoded;
    Callback callback[7];
    void *scratch;
    int unk48;
    sceIpuDmaEnv dma;
    int useTime;
    s64 time;
    int lastPts;
    s64 fields;
    int halfTicks;
    int limit[3];
    int count[3];
    int frameBase;
    int rgb;
    int header[6];
    int displayWidth, displayHeight, structure;
    void *picture;
    int width, height, blocks;
    int option;
    s64 stamp;
    int useStamp;
    u8 *surface[3];
    MpegWork work;
} MpegState;

struct Mpeg {
    int width, height, frame;
    /* PTS, DTS and picture flags for each field. */
    s64 primary[3], secondary[3];
    MpegState *state;
};

typedef struct {
    u64 tag;
    u64 reserved;
} MpegDmaTag;

/* External entries preceding the quantizer tables. The reference pointers
 * are initialised in sceMpegCreate and rotated while pictures are decoded. */
extern u8 *D_3D9800;
extern MpegDmaTag *D_3D9804;
extern u8 *D_3D9808;
extern Mpeg *D_3D980C;
extern void *D_3D9810;
extern MpegReference *D_3D9840, *D_3D9844, *D_3D9848;
extern MpegReference *D_3D984C, *D_3D9850, *D_3D9854;
extern MpegReference *D_3D9858, *D_3D985C, *D_3D9860;
extern int D_3D9864;

/* Default intra and non-intra quantisation matrices in the IPU transfer
 * order. The sequence header loads them from 3D98C0 and 3D9900 when no
 * custom matrix is present. */
u8 mpegIntraMatrix[64] __attribute__((aligned(64))) = {
     8, 16, 16, 19, 16, 19, 22, 22,
    22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27,
    27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32,
    34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48,
    46, 46, 56, 56, 58, 69, 69, 83
};
u8 mpegNonIntraMatrix[64] __attribute__((aligned(64))) = {
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16
};

/* The fields below are independent words in .data. They follow the order
 * of the decoder's sequence, picture, extension and group headers. */
int mpegInputBytes = 0;
int mpegFrame = 0;
int mpegVlcError = 0;
int mpegWidth = 0;
int mpegHeight = 0;
int mpegChromaWidth = 0;
int mpegChromaHeight = 0;
int mpegSecondField = 0;
int mpegHorizontalSize = 0;
int mpegVerticalSize = 0;
int mpegMbWidth = 0;
int mpegMbHeight = 0;
int mpegAspectRatio = 0;
int mpegFrameRate = 0;
int mpegBitRate = 0;
int mpegVbvSize = 0;
int mpegConstrained = 0;
int mpegProfileLevel = 0;
int mpegProgressive = 0;
int mpegChromaFormat = 0;
int mpegLowDelay = 0;
int mpegRateNumerator = 0;
int mpegRateDenominator = 0;
int mpegVideoFormat = 0;
int mpegColorDescription = 0;
int mpegColorPrimaries = 0;
int mpegTransfer = 0;
int mpegMatrix = 0;
int mpegDisplayWidth = 0;
int mpegDisplayHeight = 0;
int mpegTemporalReference = 0;
int mpegPictureType = 0;
int mpegVbvDelay = 0;
int mpegFullPelForward = 0;
int mpegForwardCode = 0;
int mpegFullPelBackward = 0;
int mpegBackwardCode = 0;
int mpegFCodes[4] = {0};
int mpegIntraDcPrecision = 0;
int mpegPictureStructure = 0;
int mpegTopFieldFirst = 0;
int mpegFramePredDct = 0;
int mpegConcealmentVectors = 0;
int mpegIntraVlc = 0;
int mpegRepeatFirstField = 0;
int mpegChroma420 = 0;
int mpegProgressiveFrame = 0;
int mpegCompositeDisplay = 0;
int mpegVAxis = 0;
int mpegFieldSequence = 0;
int mpegSubCarrier = 0;
int mpegBurstAmplitude = 0;
int mpegPhase = 0;
int mpegHorizontalOffset[3] = {0};
int mpegVerticalOffset[3] = {0};
int mpegCopyrightFlag = 0;
int mpegCopyrightId = 0;
int mpegOriginal = 0;
int mpegCopyrightNumber1 = 0;
int mpegCopyrightNumber2 = 0;
int mpegCopyrightNumber3 = 0;
int mpegDropFrame = 0;
int mpegHours = 0;
int mpegMinutes = 0;
int mpegSeconds = 0;
int mpegPictures = 0;
int mpegClosedGop = 0;
int mpegBrokenLink = 0;
int mpegTemporalIndex = 0;
int mpegResetDc = 0;
int mpegQuantizer = 0;
MpegReference *mpegCurrentFrame = NULL;
MpegReference *mpegCurrentTop = NULL;
MpegReference *mpegCurrentBottom = NULL;

/* The nine 0x68-byte records at 3D9A90 are passed to func_00313340
 * as three frames, three top fields, then three bottom fields. */
MpegReference mpegRef0 = {0}, mpegRef1 = {0}, mpegRef2 = {0};
MpegReference mpegTop0 = {0}, mpegTop1 = {0}, mpegTop2 = {0};
MpegReference mpegBottom0 = {0}, mpegBottom1 = {0}, mpegBottom2 = {0};

typedef struct {
    u8 *dest;
    int x;
    int first, second;
    int stride;
    u8 *left, *right;
} MpegBlock;

typedef void (*MpegMotion)(MpegBlock *);
/* The two tables in 3DA108..3DA147 select the luma and chroma kernels
 * called at 3145CC and 3145E0. The low two bits select half-pel offsets. */
extern MpegMotion D_3DA108[8], D_3DA128[8];

/* The motion-compensation path selects one of two 0x140-byte records.
 * func_00315DE8 reads the index at +0x280 and writes +0x13C of that slot. */
typedef struct {
    u8 *input;
    sceIpuRAW16 *output;
    u8 *first[4], *second[4];
    MpegMotion putLuma[4], putChroma[4];
    MpegBlock luma[4], chroma[4];
    u8 *dest;
    int refCount;
    int intra, pattern, queued;
    int skipped;
} MpegSlot;

struct {
    MpegSlot slots[2];
    int index, count;
} mpegBuffers = {0};

int mpegPictureReady __attribute__((aligned(8))) = 0;
s64 mpegPts = 0;
s64 mpegDts = 0;
u32 mpegBits = 0;
int mpegBitsLeft = 0;
int mpegLoadIntra = 0;
int mpegLoadNonIntra = 0;
int mpegVersion2 __attribute__((aligned(16))) = 0;
int mpegQScaleType = 0;
int mpegAlternateScan = 0;
int mpegIntraSlice __attribute__((aligned(8))) = 0;

/* Command validity table, time-code counters, extension dispatch. */
extern int D_3DA148[10];
extern int D_3DA170, D_3DA174, D_3DA178;
extern void (*D_3DA180[11])(void);
extern int D_3DA1AC, D_3DA1B0;

extern int _getpic(Mpeg *m);
extern void _sceMpegError(const char *);
extern void func_00312DA8(void *, int);
extern void func_00312C40(void);
extern void func_00312B58(void);
extern void func_003154B8(u32);
extern int func_003168B0(int);

static inline void pauseChannels(void) {
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    *D_ENABLEW = *D_ENABLER | D_ENABLER_CPND_M;
}

static inline void resumeChannels(void) {
    *D_ENABLEW = *D_ENABLER & ~D_ENABLER_CPND_M;
    ee_enable_interrupts();
}

void sceMpegInit(void) {
    pauseChannels();
    *D3_CHCR &= ~0x100;
    *D4_CHCR &= ~0x100;
    resumeChannels();
    *D3_QWC = 0;
    *ee_d4_qwc() = 0;
    sceIpuInit();
}

/* Diagnostic at 3F4AB0, used by sceMpegCreate at 31224C and 312254. */
const char mpegWorkAreaError[] = "The size of work area is too small";

int sceMpegDelete(Mpeg *m) {
    return 1;
}

void func_00312288(Mpeg *m, void *data, int size) {
    D_3D9810 = data;
    size = (size + 4 + 15) / 16 * 16;
    mpegInputBytes = size;
    func_00312DA8(data, size);
}

int sceMpegGetPicture(Mpeg *m, void *picture, int blocks) {
    MpegState *s = m->state;
    s->rgb = 1;
    s->picture = (void *)(((u32)picture & 0x0FFFFFFF) | 0x20000000);
    s->blocks = blocks;
    s->height = 0;
    s->width = 0;
    return _getpic(m);
}

int sceMpegGetPictureRAW8(Mpeg *m, void *picture, int blocks) {
    MpegState *s = m->state;
    s->blocks = blocks;
    s->picture = (void *)(((u32)picture & 0x0FFFFFFF) | 0x20000000);
    s->rgb = 0;
    s->height = 0;
    s->width = 0;
    return _getpic(m);
}

int func_00312350(Mpeg *m, void *picture, int columns, int rows) {
    MpegState *s = m->state;
    s->height = rows * 16;
    s->picture = (void *)(((u32)picture & 0x0FFFFFFF) | 0x20000000);
    s->blocks = columns * rows;
    s->width = columns * 16;
    s->rgb = 0;
    return _getpic(m);
}

void func_003123A0(Mpeg *m, int i, int p, int b) {
    MpegState *s = m->state;
    s->limit[0] = i;
    s->limit[1] = p;
    s->limit[2] = b;
}

void func_003123B8(Mpeg *m, int *i, int *p, int *b) {
    MpegState *s = m->state;
    *i = s->limit[0];
    *p = s->limit[1];
    *b = s->limit[2];
}

int func_003123D8(Mpeg *m) {
    return m->state->end;
}

int func_003123E8(Mpeg *m) {
    return !m->state->available;
}

void func_003123F8(Mpeg *m) {
    MpegState *s = m->state;
    s->end = 0;
    s->available = 0;
    s->decoded = 0;
    m->frame = 0;
    s->lastPts = -1;
    s->frameBase = 0;
    func_00312C40();
    mpegFrame = 0;
    func_00312B58();
}

int func_00312438(Mpeg *m) {
    if (D_3D9840) D_3D9840->active = 0;
    if (D_3D984C) D_3D984C->active = 0;
    if (D_3D9858) D_3D9858->active = 0;
    if (D_3D9844) D_3D9844->active = 0;
    if (D_3D9850) D_3D9850->active = 0;
    if (D_3D985C) D_3D985C->active = 0;
    return 1;
}

MpegCallback func_003124A0(Mpeg *m, int type, MpegCallback fn, void *data) {
    MpegState *s = m->state;
    MpegCallback old = s->callback[type].handler;
    s->callback[type].handler = fn;
    s->callback[type].data = data;
    return old;
}

int _sceMpegDispatchMpegCallback(Mpeg *m, MpegEvent *event) {
    int result = 0;
    if (m && m->state) {
        MpegState *s = m->state;
        int type = event->type;
        if (s->callback[type].handler) {
            result = s->callback[type].handler(m, event, s->callback[type].data);
        }
    }
    return result;
}

int func_00312518(Mpeg *m) {
    MpegEventData data;
    data.event.type = 1;
    return _sceMpegDispatchMpegCallback(m, &data.event);
}

void func_00312540(Mpeg *m, s64 time) {
    MpegState *s = m->state;
    s->useTime = 1;
    s->time = time;
}

void func_00312558(Mpeg *m) {
    MpegState *s = m->state;
    s->useTime = 0;
    s->time = 0;
}

void func_00312568(void *picture) {
    D_3D980C->state->picture = picture;
}

int func_00312580(Mpeg *m) {
    return m->state->displayWidth;
}

int func_00312590(Mpeg *m) {
    return m->state->displayHeight;
}

void *func_003125A0(Mpeg *m) {
    return m->state->header;
}

void *func_003125B0(Mpeg *m) {
    return m->state->header;
}

int func_003125C0(Mpeg *m, int option) {
    MpegState *s = m->state;
    int old = s->option;
    s->option = option;
    return old;
}

void func_003125D0(Mpeg *m, s64 stamp) {
    MpegState *s = m->state;
    s->stamp = stamp;
    s->useStamp = 1;
}

void func_003125E8(MpegWork *work, u8 *base, u32 size) {
    work->base = base;
    work->size = size;
    work->next = base;
    work->saved = base;
}

void func_00312600(MpegWork *work) {
    work->saved = work->next;
}

void func_00312610(MpegWork *work) {
    work->next = work->saved;
}

void *func_00312620(MpegWork *work, u32 size, u32 alignment) {
    u8 *p = (u8 *)((((u32)work->next + alignment - 1) / alignment) * alignment);
    if (p + size <= work->base + work->size) {
        work->next = p + size;
    } else {
        _sceMpegError("work area size is too small");
        p = NULL;
    }
    return p;
}

u32 func_00312688(MpegWork *work) {
    return work->base + work->size - work->next;
}

extern int _sceMpegNextHeader(void);
extern void _sceMpegError1(const char *format, int value);
extern int func_00312AE8(Mpeg *m);
extern int func_00312938(Mpeg *m, int count, int limit);
extern int func_00312810(Mpeg *m, int count, int limit);
extern int func_00312978(Mpeg *m, int count, int limit);
extern void func_00312B68(int frame);
extern void func_003181F8(MpegReference *, int);
extern void func_00318310(MpegReference *, MpegReference *, int);

int _getpic(Mpeg *m) {
    MpegState *s = m->state;
    int type = 1;
    int result = 0;
    s->end = 0;
    if ((u32)s->picture & 63) {
        _sceMpegError1("image buffer needs to be aligned to 64byte boundary(0x%08x)", (u32)s->picture);
        return -1;
    }
    mpegPictureReady = 0;
    while (!mpegPictureReady) {
        if (result != -1) {
            do {
                type = _sceMpegNextHeader();
            } while (type && mpegPictureStructure != s->structure);
        }
        switch (type) {
        case 0:
            func_00312AE8(m);
            s->end = 1;
            break;
        case 1:
            s->count[0] = s->count[1] = s->count[2] = 0;
            result = func_00312938(m, s->count[0], s->limit[0]);
            ++s->count[0];
            break;
        case 2:
            result = func_00312938(m, s->count[1], s->limit[1]);
            ++s->count[1];
            break;
        case 3:
        case 4:
            result = func_00312938(m, s->count[2], s->limit[2]);
            ++s->count[2];
            break;
        }
    }
    return 1;
}

extern int func_003179B8(int);
extern int func_00317820(int, int);
extern void func_00317900(int, int);

int func_00312810(Mpeg *m, int count, int limit) {
    MpegState *s = m->state;
    int skip = 0;
    int result;
    if (limit == -1 || count < limit) {
        int selected, decoded;
        if (!s->decoded) {
            m->frame = 0;
            s->decoded = 1;
        }
        selected = func_003179B8(0) != 0;
        decoded = selected && func_00317820(mpegFrame, s->available);
        result = decoded;
    } else {
        result = func_003179B8(0);
        func_00312518(m);
        skip = 1;
    }
    func_00317900(mpegFrame, s->available);
    if (mpegPictureStructure != 3 && !skip) mpegSecondField = !mpegSecondField;
    m->frame = mpegFrame - s->frameBase;
    if (!mpegSecondField) {
        mpegFrame++;
        s->available++;
    }
    return result;
}

int func_00312938(Mpeg *m, int count, int limit) {
    if (mpegPictureStructure != 3) return func_00312978(m, count, limit);
    return func_00312810(m, count, limit);
}

int func_00312978(Mpeg *m, int count, int limit) {
    MpegState *s = m->state;
    int show = 0, result;
    int expected, selected;
    mpegSecondField = 0;
    if (limit == -1 || count < limit) show = 1;
    if (!s->decoded) {
        m->frame = 0;
        s->decoded = 1;
    }
    if (func_003179B8(0) && show) {
        func_00317820(mpegFrame, s->available);
    }
    mpegSecondField = 1;
    if (!_sceMpegNextHeader()) {
        func_00312AE8(m);
        s->end = 1;
        return 0;
    }
    expected = s->structure == 1 ? 2 : 1;
    if (mpegPictureStructure != expected) return -1;
    selected = 0;
    if (func_003179B8(1)) selected = 1;
    result = selected && show && func_00317820(mpegFrame, s->available);
    func_00317900(mpegFrame, s->available);
    mpegSecondField = 0;
    m->frame = mpegFrame - s->frameBase;
    mpegFrame++;
    s->available++;
    if (!show) func_00312518(m);
    return result;
}

int func_00312AE8(Mpeg *m) {
    MpegState *s = m->state;
    int result = 0;
    if (s->available && s->decoded) {
        func_00312B68(mpegFrame);
        m->frame = mpegFrame - s->frameBase;
        s->available = 0;
        result = 1;
    }
    return result;
}

void func_00312B58(void) {
    mpegVersion2 = 0;
    func_003154B8(1);
}

void func_00312B68(int frame) {
    if (mpegSecondField) {
        _sceMpegError("the second field is missing");
    } else if (mpegPictureStructure == 3) {
        func_003181F8(D_3D9844, frame - 1);
    } else {
        func_00318310(D_3D9850, D_3D985C, frame - 1);
    }
    mpegSecondField = 0;
}

/* At 0x70000000, each scratchpad slot has 0x1800 bytes of prediction
 * buffers followed by a 0x300-byte RAW16 macroblock for the IPU output. */
void func_00312BF0(void) {
    u8 *base;
    func_003154B8(1);
    base = D_3D9800;
    mpegBuffers.slots[0].input = base;
    mpegBuffers.slots[0].output = (sceIpuRAW16 *)(base + 0x1800);
    mpegBuffers.slots[1].input = base + 0x1B00;
    mpegBuffers.slots[1].output = (sceIpuRAW16 *)(base + 0x3300);
    mpegBuffers.index = 0;
}

void func_00312C40(void) {
    mpegResetDc = 0;
    D_3D9864 = 1;
    pauseChannels();
    *D3_CHCR = 0;
    *D4_CHCR = 0;
    *D9_CHCR = 0;
    resumeChannels();
    *D3_QWC = 0;
    *D4_QWC = 0;
    *D9_QWC = 0;
    *IPU_CTRL = 0x40000000;
    sceIpuSync(0, 0);
}

void _ErrMessage(const char *message) {
    printf("[MPEG ERROR]%s\n", message);
}

void _sceMpegError1(const char *format, int value) {
    char message[256];
    sprintf(message, format, value);
    _sceMpegError(message);
}

void _sceMpegError(const char *message) {
    if (D_3D980C && D_3D980C->state && D_3D980C->state->callback[0].handler) {
        MpegEvent event;
        event.type = 0;
        event.message = message;
        _sceMpegDispatchMpegCallback(D_3D980C, &event);
    } else {
        _ErrMessage(message);
    }
}

/* The chain starts at 0x6612C0. Each 16-byte tag points to at most
 * 0xFFF40 input bytes. The last tag uses REFE instead of REF. */
extern MpegDmaTag D_6612C0[];

void func_00312DA8(void *data, int size) {
    MpegDmaTag *tag = (MpegDmaTag *)(((u32)D_6612C0 & 0x0FFFFFFF) | 0x20000000);
    u8 *p = data;
    while (size > 0) {
        int bytes = size < 0xFFF40 ? size : 0xFFF40;
        int id;
        u32 address;
        size -= bytes;
        address = (u32)p & 0x0FFFFFFF;
        id = size ? 3 : 0;
        tag->tag = ((u64)address << 32) | ((u64)id << 28) | (u32)((bytes + 15) / 16);
        p += bytes;
        tag++;
    }
    *D4_TADR = (u32)D_6612C0 & 0x0FFFFFFF;
    *D4_QWC = 0;
    *ee_d4_chcr() = 0x105;
}

int func_00312E80(MpegReference *ref, int width, int height) {
    ref->width = width;
    ref->height = height;
    ref->columns = width >> 4;
    ref->rows = height >> 4;
    return 1;
}

extern u32 func_00316A68(int bits);
extern void func_00316BA0(int bits);
extern u32 func_00316CB8(int bits);
extern void func_00316728(u32 command);
extern void func_00316758(void);
extern void func_003173D0(void);
extern void func_00317020(void);
extern void func_003170F0(void);
extern void func_003174E8(void);
extern void func_00317408(void);

extern void GoBackGameFunc(u32 command, void *matrix);
extern void func_00312FF8(Mpeg *);
extern void func_00313340(MpegReference *, MpegReference *, MpegReference *,
                          MpegReference *, MpegReference *, MpegReference *,
                          MpegReference *, MpegReference *, MpegReference *, u8 *, u8 *, u8 *);

void func_00312EA0(void) {
    u32 bits;
    D_3D980C->state->structure = 0;
    bits = func_00316CB8(32);
    mpegFrameRate = bits & 15;
    mpegAspectRatio = (bits >> 4) & 15;
    mpegVerticalSize = (bits >> 8) & 0xFFF;
    mpegHorizontalSize = bits >> 20;
    if (mpegVerticalSize > 2800) _sceMpegError("vertical size > 2800");
    bits = func_00316CB8(30);
    mpegConstrained = bits & 1;
    mpegVbvSize = (bits >> 1) & 0x3FF;
    mpegBitRate = bits >> 12;
    mpegLoadIntra = func_00316CB8(1);
    if (mpegLoadIntra) {
        func_00316758();
        func_00316728(0x50000000);
        func_00316758();
    } else {
        GoBackGameFunc(0x50000000, mpegIntraMatrix);
    }
    mpegLoadNonIntra = func_00316CB8(1);
    if (mpegLoadNonIntra) {
        func_00316758();
        func_00316728(0x58000000);
        func_00316758();
    } else {
        GoBackGameFunc(0x58000000, mpegNonIntraMatrix);
    }
    func_003170F0();
    func_00312FF8(D_3D980C);
}

/* Tail jump at 312FEC after the previous frame has been restored.
 * Reallocate the three pictures only when the macroblock dimensions change. */
void func_00312FF8(Mpeg *m) {
    MpegState *s = m->state;
    u32 size;
    if (!mpegVersion2) {
        mpegProgressive = 1;
        mpegChromaFormat = 1;
        mpegProgressiveFrame = 1;
        mpegPictureStructure = 3;
        mpegFramePredDct = 1;
        mpegMatrix = 5;
    }
    mpegMbWidth = (mpegHorizontalSize + 15) >> 4;
    mpegMbHeight = mpegVersion2 && !mpegProgressive ?
                   ((mpegVerticalSize + 31) >> 5) * 2 : (mpegVerticalSize + 15) >> 4;
    mpegWidth = mpegMbWidth * 16;
    mpegHeight = mpegMbHeight * 16;
    if (mpegWidth == m->width && mpegHeight == m->height) return;
    m->width = mpegWidth;
    m->height = mpegHeight;
    mpegChromaWidth = mpegWidth >> 1;
    mpegChromaHeight = mpegHeight >> 1;
    size = ((mpegWidth * 384U) * mpegHeight) >> 8;
    func_00312610(&s->work);
    s->surface[0] = func_00312620(&s->work, size, 64);
    s->surface[1] = func_00312620(&s->work, size, 64);
    s->surface[2] = func_00312620(&s->work, size, 64);
    func_00313340(&mpegRef0, &mpegRef1, &mpegRef2, &mpegTop0, &mpegTop1, &mpegTop2,
                  &mpegBottom0, &mpegBottom1, &mpegBottom2, s->surface[0], s->surface[1], s->surface[2]);
    func_00312E80(&mpegRef0, mpegWidth, mpegHeight);
    func_00312E80(&mpegRef1, mpegWidth, mpegHeight);
    func_00312E80(&mpegRef2, mpegWidth, mpegHeight);
    func_00312E80(&mpegTop0, mpegWidth, mpegHeight / 2);
    func_00312E80(&mpegTop1, mpegWidth, mpegHeight / 2);
    func_00312E80(&mpegTop2, mpegWidth, mpegHeight / 2);
    func_00312E80(&mpegBottom0, mpegWidth, mpegHeight / 2);
    func_00312E80(&mpegBottom1, mpegWidth, mpegHeight / 2);
    func_00312E80(&mpegBottom2, mpegWidth, mpegHeight / 2);
}

static inline void *uncached(void *p) {
    return (void *)(((u32)p & 0x0FFFFFFF) | 0x20000000);
}

void func_00313340(MpegReference *a, MpegReference *b, MpegReference *c,
                   MpegReference *a1, MpegReference *b1, MpegReference *c1,
                   MpegReference *a2, MpegReference *b2, MpegReference *c2,
                   u8 *x, u8 *y, u8 *z) {
    int blocks;
    a->data = uncached(x);
    blocks = mpegWidth * mpegHeight / 512;
    b->data = uncached(y);
    c->data = uncached(z);
    a1->data = uncached(x);
    b1->data = uncached(y);
    c1->data = uncached(z);
    a2->data = uncached(x + blocks * 384);
    b2->data = uncached(y + blocks * 384);
    c2->data = uncached(z + blocks * 384);
}

void GoBackGameFunc(u32 command, void *matrix) {
    MpegEventData data;
    data.event.type = 2;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
    func_00316758();
    *ee_ipu_cmd() = 0;
    func_00316758();
    *D4_MADR = (u32)matrix & 0x0FFFFFFF;
    *D4_QWC = 4;
    *ee_d4_chcr() = 0x101;
    func_00316728(command);
    func_00316758();
    data.event.type = 3;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
}

void func_003134E8(void) {
    u32 bits;
    int bitrateExt, widthExt, heightExt, vbvExt;
    mpegVersion2 = 1;
    func_003154B8(0);
    bits = func_00316CB8(28);
    bitrateExt = (bits >> 1) & 0xFFF;
    heightExt = (bits >> 13) & 3;
    widthExt = (bits >> 15) & 3;
    mpegChromaFormat = (bits >> 17) & 3;
    if (mpegChromaFormat != 1) _sceMpegError("_chroma_format needs to be 1: 420");
    mpegProgressive = (bits >> 19) & 1;
    mpegProfileLevel = bits >> 20;
    bits = func_00316CB8(16);
    mpegRateDenominator = bits & 31;
    mpegRateNumerator = (bits >> 5) & 3;
    mpegLowDelay = (bits >> 7) & 1;
    vbvExt = bits >> 8;
    if (mpegProfileLevel != 0x48 && mpegProfileLevel != 0x58) _sceMpegError("Unsupported profile/level");
    mpegHorizontalSize = (widthExt << 12) | (mpegHorizontalSize & 0xFFF);
    mpegVerticalSize = (heightExt << 12) | (mpegVerticalSize & 0xFFF);
    mpegBitRate += bitrateExt << 18;
    mpegVbvSize += vbvExt << 10;
}

void func_00313650(void) {
    mpegVideoFormat = func_00316CB8(3);
    mpegColorDescription = func_00316CB8(1);
    if (mpegColorDescription) {
        mpegColorPrimaries = func_00316CB8(8);
        mpegTransfer = func_00316CB8(8);
        mpegMatrix = func_00316CB8(8);
    }
    mpegDisplayWidth = func_00316CB8(14);
    func_00316CB8(1);
    mpegDisplayHeight = func_00316CB8(14);
}

void func_003136F0(void) {
    _sceMpegError("_sequenceScalableExtension() is not implemented");
}

void func_00313700(void) {
    _sceMpegError("Unknown Extension");
}

void func_00313710(void) {
    _sceMpegError("_pictureSpatialScalableExtension is not supported");
}

void func_00313720(void) {
    _sceMpegError("_pictureTemporalScalableExtension is not supported");
}

/* DMA callbacks installed in the +1C and +24 slots by sceMpegCreate. */
void func_00313730(Mpeg *m) {
    sceIpuStopDMA(&m->state->dma);
}

void func_00313740(Mpeg *m) {
    sceIpuRestartDMA(&m->state->dma);
}

/* Motion and macroblock diagnostics used at 313804, 313CE4, 313F28,
 * 314104, 314624 and 315610 respectively. Keep the original spellings. */
const char mpegMotionTypeError[] = "Invalid modion type -- ignored(%d)";
const char mpegTypeErrorA[] = "(a) invalid motion_type(%d)-0";
const char mpegTypeErrorB[] = "(b) invalid motion_type(%d)-1";
const char mpegTypeErrorC[] = "(c) invalid motion_type(%d)-2";
const char mpegIntraSkipError[] = "intra && skip MB";
const char mpegBdecError[] = "Error code detected(BDEC)";

extern void _getAllRefs(int, int, int, int, int [2][2][2], int [2][2], int [2]);

int _motionComp0(int address, int increment, int type, int motion, int pmv[2][2][2], int field[2][2], int delta[2]) {
    int x = address % mpegMbWidth;
    int y = address / mpegMbWidth;
    int cx = x * 16;
    int cy = y * 16;
    int intra = type & 1;
    MpegReference *ref;
    if (intra) {
        while ((*D9_CHCR >> 8) & 1) {}
        mpegBuffers.slots[mpegBuffers.index].queued = 0;
    } else {
        MpegDmaTag *tag;
        int n, i;
        if (motion < 1 || motion > 3) {
            _sceMpegError1(mpegMotionTypeError, motion);
            mpegVlcError = 1;
            return 0;
        }
        _getAllRefs(cx, cy, type, motion, pmv, field, delta);
        while ((*D9_CHCR >> 8) & 1) {}
        n = mpegBuffers.slots[mpegBuffers.index].refCount;
        /* Two 48-qword transfers per reference. The final pair ends
         * with REFE instead of REF. Build the chain uncached. */
        tag = (MpegDmaTag *)(((u32)D_3D9804 & 0xFFFFFFF) | 0x20000000);
        for (i = 0; i < n; i++) {
            int id = i == n - 1 ? 0 : 3;
            tag[0].tag = ((u64)((u32)mpegBuffers.slots[mpegBuffers.index].first[i] & 0xFFFFFFF) << 32) | 0x30000030;
            tag[1].tag = ((u64)((u32)mpegBuffers.slots[mpegBuffers.index].second[i] & 0xFFFFFFF) << 32) | ((u64)id << 28) | 48;
            tag += 2;
        }
        ee_sync();
        *D9_SADR = (u32)mpegBuffers.slots[mpegBuffers.index].input;
        *(volatile u32 *)0x1000D430 = (u32)D_3D9804; /* D9_TADR */
        *D9_QWC = 0;
        *D9_CHCR = 0x105;
        mpegBuffers.slots[mpegBuffers.index].queued = 1;
    }
    if (increment == 1 && (type & 2)) mpegBuffers.slots[mpegBuffers.index].pattern = 1;
    else mpegBuffers.slots[mpegBuffers.index].pattern = 0;
    mpegBuffers.slots[mpegBuffers.index].intra = intra;
    if (mpegPictureStructure == 3) {
        mpegBuffers.slots[mpegBuffers.index].dest = (u8 *)mpegCurrentFrame->data + (x * mpegCurrentFrame->rows + y) * 384;
    } else {
        ref = mpegPictureStructure == 2 ? mpegCurrentBottom : mpegCurrentTop;
        mpegBuffers.slots[mpegBuffers.index].dest = (u8 *)ref->data + (x * ref->rows + y) * 384;
    }
    return 1;
}

extern void _getRef0(MpegReference *, int, int, int, int, int, int, int, int, int, int);
extern void _dualPrimeVector(int [2][2], int [2], int, int);

void _getAllRefs(int x, int y, int type, int motion, int pmv[2][2][2], int field[2][2], int delta[2]) {
    int dual[2][2];
    MpegReference *refs[2][2];
    int fieldStep = 1;
    int average = 0;
    mpegBuffers.slots[mpegBuffers.index].refCount = 0;
    if ((type & 8) || mpegPictureType == 2) {
        if (mpegPictureStructure == 3) {
            if (motion == 2 || !(type & 8)) {
                _getRef0(D_3D9840, 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion == 1) {
                _getRef0(D_3D9840, field[0][0], 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, fieldStep, 0);
                _getRef0(D_3D9840, field[1][0], 1, 0, 8, x, y, pmv[1][0][0], pmv[1][0][1] >> 1, fieldStep, 0);
            } else if (motion == 3) {
                _dualPrimeVector(dual, delta, pmv[0][0][0], pmv[0][0][1] >> 1);
                _getRef0(D_3D9840, 0, 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, fieldStep, 0);
                _getRef0(D_3D9840, 1, 0, 0, 8, x, y, dual[0][0], dual[0][1], fieldStep, 1);
                _getRef0(D_3D9840, 1, 1, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, fieldStep, 0);
                _getRef0(D_3D9840, 0, 1, 0, 8, x, y, dual[1][0], dual[1][1], fieldStep, 1);
            } else {
                _sceMpegError1(mpegTypeErrorA, motion);
            }
        } else {
            int current;
            int predicted = 2; /* P-picture */
            /* For field pictures the selector gives the current parity. */
            fieldStep = mpegPictureStructure == 2;
            refs[0][0] = D_3D984C;
            refs[0][1] = D_3D9858;
            refs[1][0] = D_3D9850;
            refs[1][1] = D_3D985C;
            current = mpegPictureType == predicted && mpegSecondField && fieldStep != field[0][0];
            if (motion == 1 || !(type & 8)) {
                _getRef0(refs[current][field[0][0]], 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion == 2) {
                _getRef0(refs[current][field[0][0]], 0, 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
                current = mpegPictureType == 2 && mpegSecondField && fieldStep != field[1][0];
                _getRef0(refs[current][field[1][0]], 0, 0, 8, 8, x, y, pmv[1][0][0], pmv[1][0][1], 0, 0);
            } else if (motion == 3) {
                current = 0;
                if (mpegSecondField) current = 1;
                _dualPrimeVector(dual, delta, pmv[0][0][0], pmv[0][0][1]);
                _getRef0(refs[0][fieldStep], 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
                _getRef0(refs[current][!fieldStep], 0, 0, 0, 16, x, y, dual[0][0], dual[0][1], 0, 1);
            } else {
                _sceMpegError1(mpegTypeErrorB, motion);
            }
        }
        average = 1;
    }
    if (type & 4) {
        if (mpegPictureStructure == 3) {
            int step = 1;
            if (motion == 2) {
                _getRef0(D_3D9844, 0, 0, 0, 16, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
            } else {
                _getRef0(D_3D9844, field[0][1], 0, 0, 8, x, y, pmv[0][1][0], pmv[0][1][1] >> 1, step, average);
                _getRef0(D_3D9844, field[1][1], 1, 0, 8, x, y, pmv[1][1][0], pmv[1][1][1] >> 1, step, average);
            }
        } else if (motion == 1) {
            _getRef0(field[0][1] ? D_3D985C : D_3D9850, 0, 0, 0, 16, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
        } else if (motion == 2) {
            _getRef0(field[0][1] ? D_3D985C : D_3D9850, 0, 0, 0, 8, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
            _getRef0(field[1][1] ? D_3D985C : D_3D9850, 0, 0, 8, 8, x, y, pmv[1][1][0], pmv[1][1][1], 0, average);
        } else {
            _sceMpegError1(mpegTypeErrorC, motion);
        }
    }
}

void _getRef0(MpegReference *ref, int field, int dst, int offset, int height, int x, int y, int mx, int my, int step, int average) {
    int i = mpegBuffers.slots[mpegBuffers.index].refCount;
    MpegBlock *luma = &mpegBuffers.slots[mpegBuffers.index].luma[i];
    MpegBlock *chroma = &mpegBuffers.slots[mpegBuffers.index].chroma[i];
    u8 *dest = D_3D9808;
    u8 *src;
    int chOffset, chHeight, chMx, chMy;
    u8 *chSrc;
    int lx, ly, cx, cy;
    int dx, dy, fx, fy;
    int lum, chr, index;

    /* Luma motion vectors use half-pel units. A vertical half-pel
     * interpolation consumes an extra source row at the boundary. */
    dx = (mx >> 1) + x;
    if (step) dy = ((my >> 1) * 2) + offset + (y + field);
    else dy = (my >> 1) + offset + (y + field);
    lx = dx >> 4;
    ly = dy >> 4;
    index = lx * ref->rows + ly;
    dy -= ly * 16;
    luma->x = dx - (lx * 16);
    luma->dest = dest + (dst + offset) * 32;
    fx = mx & 1;
    fy = my & 1;
    if (fy) {
        if (dy + (height << step) >= 16) {
            luma->first = (16 >> step) - (dy >> step) - 1;
            luma->second = height - luma->first;
        } else {
            luma->first = height;
            luma->second = 0;
        }
    } else {
        if (dy + (height << step) > 16) {
            luma->first = (16 >> step) - (dy >> step);
            luma->second = height - luma->first;
        } else {
            luma->first = height;
            luma->second = 0;
        }
    }
    src = mpegBuffers.slots[mpegBuffers.index].input + i * 1536;
    luma->left = src + dy * 16;
    luma->right = src + (dy * 16 + 768);
    luma->stride = 16 << step;
    lum = (average << 2) | (fx << 1) | fy;

    /* Chroma vectors truncate towards zero before the half-pel split. */
    chMy = my / 2;
    chMx = mx / 2;
    chOffset = offset >> 1;
    chHeight = height >> 1;
    dx = (chMx >> 1) + (x >> 1);
    if (step) dy = ((chMy >> 1) * 2) + chOffset + ((y >> 1) + field);
    else dy = (chMy >> 1) + chOffset + ((y >> 1) + field);
    cx = dx >> 3;
    cy = dy >> 3;
    dy -= cy * 8;
    fx = chMx & 1;
    fy = chMy & 1;
    chroma->x = dx - (cx * 8);
    chroma->dest = dest + ((dst + chOffset) * 16 + 512);
    if (fy) {
        if (dy + (chHeight << step) >= 8) {
            chroma->first = (8 >> step) - (dy >> step) - 1;
            chroma->second = chHeight - chroma->first;
        } else {
            chroma->first = chHeight;
            chroma->second = 0;
        }
    } else {
        if (dy + (chHeight << step) > 8) {
            chroma->first = (8 >> step) - (dy >> step);
            chroma->second = chHeight - chroma->first;
        } else {
            chroma->first = chHeight;
            chroma->second = 0;
        }
    }
    chSrc = src + ((cx - lx) * 2 + (cy - ly)) * 384;
    chroma->left = chSrc + (dy * 8 + 256);
    chroma->right = chSrc + (dy * 8 + 1024);
    chroma->stride = 8 << step;
    chr = (average << 2) | (fx << 1) | fy;

    mpegBuffers.slots[mpegBuffers.index].first[i] = (u8 *)ref->data + index * 384;
    mpegBuffers.slots[mpegBuffers.index].second[i] = (u8 *)ref->data + (index + ref->rows) * 384;
    mpegBuffers.slots[mpegBuffers.index].putLuma[i] = D_3DA108[lum];
    mpegBuffers.slots[mpegBuffers.index].putChroma[i] = D_3DA128[chr];
    mpegBuffers.slots[mpegBuffers.index].refCount++;
}

void func_003154B8(u32 enabled) {
    u32 *control = (u32 *)IPU_CTRL;
    *control = (*control & ~0x800000) | (enabled << 23);
}

int func_003154E0(void) {
    MpegEventData input, data;
    int ok = 1;
    u32 bp;
    s64 top;
    func_00316758();
    while (*D3_QWC && !(*IPU_CTRL & 0x4000)) {
        if (!*D4_QWC && !(*D4_CHCR & 0x100)) {
            input.event.type = 1;
            _sceMpegDispatchMpegCallback(D_3D980C, &input.event);
        }
    }
    bp = *(volatile u32 *)0x10002020;
    top = *(s64 *)0x10002030;
    mpegBits = (u32)top;
    if (top < 0) {
        mpegBitsLeft = (bp & 31) ? 32 - (bp & 31) : 0;
    } else {
        mpegBitsLeft = 32;
    }
    if (*IPU_CTRL & 0x4000) {
        _sceMpegError(mpegBdecError);
        data.event.type = 2;
        _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
        *IPU_CTRL = 0x40000000;
        data.event.type = 3;
        _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
        pauseChannels();
        *D3_CHCR = 0;
        resumeChannels();
        *D3_QWC = 0;
        ok = 0;
    }
    return ok;
}

int func_003156E0(void) {
    return func_003168B0(3);
}

extern void flushByteBoundary(void);
extern int func_00316E88(void);
extern void func_00314558(int);
extern int func_00315EB8(int *, int *, int *, int [2][2][2], int [2][2], int *);
extern int func_00315DE8(int [2][2][2], int *, int [2][2], int *);
extern int _slice0(int, int);

/* Both fields receive half-pel offsets with opposite vertical bias. */
void _dualPrimeVector(int out[2][2], int delta[2], int x, int y) {
    if (mpegPictureStructure == 3) {
        if (mpegTopFieldFirst) {
            out[0][0] = ((x + (x > 0)) >> 1) + delta[0];
            out[0][1] = ((y + (y > 0)) >> 1) + delta[1] - 1;
            out[1][0] = ((3 * x + (x > 0)) >> 1) + delta[0];
            out[1][1] = ((3 * y + (y > 0)) >> 1) + delta[1] + 1;
        } else {
            out[0][0] = ((3 * x + (x > 0)) >> 1) + delta[0];
            out[0][1] = ((3 * y + (y > 0)) >> 1) + delta[1] - 1;
            out[1][0] = ((x + (x > 0)) >> 1) + delta[0];
            out[1][1] = ((y + (y > 0)) >> 1) + delta[1] + 1;
        }
    } else {
        out[0][0] = ((x + (x > 0)) >> 1) + delta[0];
        out[0][1] = ((y + (y > 0)) >> 1) + delta[1];
        if (mpegPictureStructure == 1) out[0][1]--;
        else out[0][1]++;
    }
}

int func_00315888(void) {
    int more;
    int increment = 0;
    do {
        u32 code = func_003168B0(0);
        switch (code) {
        case 35:
            more = 1;
            increment += 33;
            break;
        case 0: {
            u32 bits = func_00316A68(11);
            if (mpegVersion2 && bits == 15) {
                func_00316BA0(11);
                more = 1;
                break;
            }
            _sceMpegError1("Invalid macroblock_address_increment code(0x%08x)", code);
            mpegVlcError = 1;
            return 1;
        }
        case 34:
            more = 1;
            break;
        default:
            increment += code;
            more = 0;
            break;
        }
    } while (more);
    return increment;
}

int func_00315998(int frame) {
    int blocks = mpegMbWidth * mpegMbHeight;
    int status;
    if (mpegPictureStructure != 3) blocks >>= 1;
    mpegBuffers.index = 0;
    mpegBuffers.count = 0;
    do {
        status = _slice0(frame, blocks);
    } while (status == 1 || status == 3);
    func_00316758();
    if (!func_003154E0()) status = 2;
    while ((*D9_CHCR >> 8) & 1) {}
    if (!status) func_00314558(!mpegBuffers.index);
    if (status == 1 || status == 2) _sceMpegError("= Skip to the next picture =");
    return !status;
}

int _sceMpegSliceA0(int blocks, int *address, int *increment, int pmv[2][2][2]) {
    u32 code;
    int vertical;
    mpegVlcError = 0;
    flushByteBoundary();
    code = func_00316A68(32);
    if (code < 0x101 || code > 0x1AF) {
        _sceMpegError1("slice_start_code(0x%08x) out of range", code);
        return 2;
    }
    func_00316BA0(32);
    vertical = func_00316E88();
    *increment = func_00315888();
    if (mpegVlcError) {
        _sceMpegError("_sliceA0(): error happens");
        return 1;
    }
    *address = (((vertical << 7) + (code & 255) - 1) * mpegMbWidth) + *increment - 1;
    *increment = 1;
    mpegResetDc = 1;
    pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] =
    pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    return 0;
}

int _slice0(int frame, int blocks) {
    /* Predictors indexed by vector, prediction direction and component. */
    int pmv[2][2][2], field[2][2], delta[4];
    int address = 0, increment = 0;
    int type, motion, dct;
    int status = _sceMpegSliceA0(blocks, &address, &increment, pmv);
    if (status) return status;
    mpegVlcError = 0;
    for (;;) {
        if (address >= blocks) return 0;
        mpegBuffers.slots[mpegBuffers.index].skipped = 0;
        if (!func_003154E0()) return 2;
        if (!increment) {
            if (!func_00316A68(23) || mpegVlcError) {
                mpegVlcError = 0;
                return 3;
            }
            increment = func_00315888();
            if (mpegVlcError) {
                mpegVlcError = 0;
                return 1;
            }
        }
        if (address >= blocks) {
            _sceMpegError("Too many macroblocks in picture");
            return 2;
        }
        if (increment == 1) {
            if (!func_00315EB8(&type, &motion, &dct, pmv, field, delta)) {
                mpegVlcError = 0;
                return 1;
            }
        } else if (!func_00315DE8(pmv, &motion, field, &type)) {
            mpegVlcError = 0;
            return 2;
        }
        if (!_motionComp0(address, increment, type, motion, pmv, field, delta)) {
            mpegVlcError = 0;
            return 2;
        }
        if (address) func_00314558(mpegBuffers.index ^ 1);
        ++address;
        --increment;
        mpegBuffers.index ^= 1;
    }
}

int func_00315DE8(int pmv[2][2][2], int *motion, int field[2][2], int *type) {
    int result = 1;
    mpegResetDc = 1;
    mpegBuffers.slots[mpegBuffers.index].skipped = 1;
    if (mpegPictureType == 2) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    }
    if (mpegPictureStructure == 3) {
        *motion = 2;
    } else {
        *motion = 1;
        field[0][0] = field[0][1] = mpegPictureStructure == 2;
    }
    if (mpegPictureType == 1) {
        _sceMpegError("skiped macroblock in I picure is not allowed");
        result = 0;
    }
    *type &= ~1;
    return result;
}

extern void func_00316468(int [2][2][2], int *, int [2][2], int, int, int, int, int, int, int);
extern void func_003165E8(int *, int *, int, int, int, int, int);

/* Macroblock decoder diagnostic at 315F44. */
const char mpegTypeZeroError[] = "Invalid macroblock_type code: 0";

int func_00315EB8(int *type, int *motion, int *dct, int pmv[2][2][2], int field[2][2], int *delta) {
    int count, format, dual, scale;
    *(u32 *)IPU_CTRL = (*IPU_CTRL & ~0x07000000) | (mpegPictureType << 24);
    *type = func_003168B0(1);
    if (!*type) {
        _sceMpegError(mpegTypeZeroError);
        mpegVlcError = 1;
        return 0;
    }
    /* Forward or backward motion vectors, or intra concealment. */
    if (*type & 12) {
        if (mpegPictureStructure == 3 && mpegFramePredDct) *motion = 2;
        else *motion = func_00316CB8(2);
    } else if ((*type & 1) && mpegConcealmentVectors) {
        *motion = mpegPictureStructure == 3 ? 2 : 1;
    }
    if (mpegPictureStructure == 3) {
        count = *motion == 1 ? 2 : 1;
        format = *motion == 2;
    } else {
        count = *motion == 2 ? 2 : 1;
        format = 0;
    }
    dual = *motion == 3;
    scale = !format && mpegPictureStructure == 3;
    *dct = mpegPictureStructure == 3 && !mpegFramePredDct && (*type & 3) ? func_00316CB8(1) : 0;
    if (*type & 16) mpegQuantizer = func_00316CB8(5);
    if ((*type & 8) || ((*type & 1) && mpegConcealmentVectors)) {
        if (mpegVersion2) {
            func_00316468(pmv, delta, field, 0, count, format, mpegFCodes[0] - 1,
                          mpegFCodes[1] - 1, dual, scale);
        } else {
            func_003165E8(pmv[0][0], delta, mpegForwardCode - 1, mpegForwardCode - 1,
                          0, 0, mpegFullPelForward);
        }
    }
    if (mpegVlcError) return 0;
    if (*type & 4) {
        if (mpegVersion2) {
            func_00316468(pmv, delta, field, 1, count, format, mpegFCodes[2] - 1,
                          mpegFCodes[3] - 1, 0, scale);
        } else {
            func_003165E8(pmv[0][1], delta, mpegBackwardCode - 1, mpegBackwardCode - 1,
                          0, 0, mpegFullPelBackward);
        }
    }
    if (mpegVlcError) return 0;
    if ((*type & 1) && mpegConcealmentVectors) func_00316BA0(1);
    /* Intra and coded-pattern blocks send the IPU a BDEC command. */
    if (*type & 3) {
        *D3_MADR = ((u32)mpegBuffers.slots[mpegBuffers.index].output & 0x0FFFFFFF) | 0x80000000;
        *D3_QWC = 48;
        *ee_d3_chcr() = 0x100;
        func_00316758();
        func_00316728(SCE_IPU_BDEC | ((*type & 1) << 27) | (mpegResetDc << 26) |
                      (*dct << 25) | (mpegQuantizer << 16));
    } else {
        mpegBuffers.slots[mpegBuffers.index].skipped = 1;
    }
    mpegResetDc = 0;
    if (mpegVlcError) return 0;
    if (!(*type & 1)) mpegResetDc = 1;
    if ((*type & 1) && !mpegConcealmentVectors) {
        pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] =
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    }
    if (mpegPictureType == 2 && !(*type & 9)) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
        if (mpegPictureStructure == 3) {
            *motion = 2;
        } else {
            *motion = 1;
            field[0][0] = mpegPictureStructure == 2;
        }
    }
    return 1;
}

void func_003163E0(int *component, int r_size, int code, int residual, int half) {
    int limit = 16 << r_size;
    int value = half ? *component >> 1 : *component;
    if (code > 0) {
        value += ((code - 1) << r_size) + residual + 1;
        if (value >= limit) value -= limit * 2;
    } else if (code < 0) {
        value -= ((-code - 1) << r_size) + residual + 1;
        if (value < -limit) value += limit * 2;
    }
    *component = half ? value * 2 : value;
}

void func_00316468(int pmv[2][2][2], int *delta, int field[2][2], int side,
                   int count, int format, int xbits, int ybits, int dual, int scale) {
    if (count == 1) {
        if (!format && !dual) field[1][side] = field[0][side] = func_00316CB8(1);
        func_003165E8(pmv[0][side], delta, xbits, ybits, dual, scale, 0);
        pmv[1][side][0] = pmv[0][side][0];
        pmv[1][side][1] = pmv[0][side][1];
    } else {
        field[0][side] = func_00316CB8(1);
        func_003165E8(pmv[0][side], delta, xbits, ybits, dual, scale, 0);
        field[1][side] = func_00316CB8(1);
        func_003165E8(pmv[1][side], delta, xbits, ybits, dual, scale, 0);
    }
}

void func_003165E8(int *pmv, int *delta, int xbits, int ybits, int dual, int scale, int full) {
    int code, residual;
    code = func_003168B0(2);
    residual = xbits && code ? func_00316CB8(xbits) : 0;
    func_003163E0(&pmv[0], xbits, code, residual, full);
    if (dual) delta[0] = func_003156E0();

    code = func_003168B0(2);
    residual = ybits && code ? func_00316CB8(ybits) : 0;
    if (scale) pmv[1] >>= 1;
    func_003163E0(&pmv[1], ybits, code, residual, full);
    if (scale) pmv[1] *= 2;
    if (dual) delta[1] = func_003156E0();
}

static inline void waitForIpu(void) {
    int counter = 0;
    while ((*IPU_CTRL & 0x80004000) == 0x80000000) {
        if (counter++ > 5000) {
            func_00312518(D_3D980C);
            counter = 0;
        }
    }
}

static inline void sendIpu(u32 command) {
    *IPU_CMD = command;
    D_3D9864 = D_3DA148[command >> 28];
}

void func_00316728(u32 command) {
    sendIpu(command);
}

void func_00316758(void) {
    waitForIpu();
}

s64 func_00316800(void) {
    int counter = 0;
    s64 command;
    while ((command = *(volatile s64 *)IPU_CMD) < 0 && !(*IPU_CTRL & 0x4000)) {
        if (counter++ > 5000) {
            func_00312518(D_3D980C);
            counter = 0;
        }
    }
    return command;
}

int func_003168B0(int table) {
    int counter = 0;
    int cmd;
    s64 result, top;
    u32 bp;
    waitForIpu();
    cmd = 0x30000000 | (table << 26);
    *IPU_CMD = cmd;
    D_3D9864 = D_3DA148[cmd >> 28];
    while ((result = *(volatile s64 *)IPU_CMD) < 0) {
        if (counter++ > 5000) {
            func_00312518(D_3D980C);
            counter = 0;
        }
    }
    bp = *(volatile u32 *)0x10002020;
    top = *(s64 *)0x10002030;
    mpegBits = (u32)top;
    if (top < 0) mpegBitsLeft = (32 - (bp & 31)) & 31;
    else mpegBitsLeft = 32;
    mpegVlcError = !(int)result;
    return (s16)result;
}

/* The bit reader refreshes a 32-bit window with IPU FDEC. */
u32 func_00316A68(int bits) {
    if (D_3D9864 || mpegBitsLeft < bits) {
        waitForIpu();
        sendIpu(0x40000000);
        mpegBits = func_00316800();
        mpegBitsLeft = 32;
    }
    return mpegBits >> (32 - bits);
}

void func_00316BA0(int bits) {
    waitForIpu();
    sendIpu(0x40000000 | bits);
    mpegBits = func_00316800();
    mpegBitsLeft = 32;
}

u32 func_00316CB8(int bits) {
    u32 result;
    waitForIpu();
    if (D_3D9864 || mpegBitsLeft < bits) {
        sendIpu(0x40000000);
        mpegBits = func_00316800();
    }
    mpegBitsLeft = 32;
    result = mpegBits >> (32 - bits);
    sendIpu(0x40000000 | bits);
    mpegBits = func_00316800();
    return result;
}

void flushByteBoundary(void) {
    u32 n;
    func_00316758();
    /* IPU_BP at 0x10002020 gives the current bit position. */
    n = (8 - (*(volatile u32 *)0x10002020 & 7)) & 7;
    if (n) func_00316BA0(n);
    while (func_00316A68(24) != 1) func_00316BA0(8);
}

int func_00316E88(void) {
    mpegQuantizer = func_00316CB8(5);
    if (func_00316CB8(1)) {
        mpegIntraSlice = func_00316CB8(1);
        func_00316BA0(7);
        func_003173D0();
    } else {
        mpegIntraSlice = 0;
    }
    return 0;
}

int _sceMpegNextHeader(void) {
    MpegEventData data;
    for (;;) {
        flushByteBoundary();
        switch (func_00316CB8(32)) {
        case 0x1B3:
            func_00312EA0();
            break;
        case 0x1B8:
            func_003174E8();
            break;
        case 0x100:
            func_00317020();
            data.clock.type = 5;
            data.clock.pts = -1;
            data.clock.dts = -1;
            _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
            mpegPts = data.clock.pts;
            mpegDts = data.clock.dts;
            return mpegPictureType;
        case 0x1B7:
            return 0;
        }
    }
}

void func_00317020(void) {
    mpegTemporalReference = func_00316CB8(10);
    mpegPictureType = func_00316CB8(3);
    mpegVbvDelay = func_00316CB8(16);
    if (mpegPictureType == 2 || mpegPictureType == 3) {
        mpegFullPelForward = func_00316CB8(1);
        mpegForwardCode = func_00316CB8(3);
    }
    if (mpegPictureType == 3) {
        mpegFullPelBackward = func_00316CB8(1);
        mpegBackwardCode = func_00316CB8(3);
    }
    func_003173D0();
    func_003170F0();
    func_00317408();
}

void func_003170F0(void) {
    u32 code;
    flushByteBoundary();
    while ((code = func_00316A68(32)) == 0x1B5 || code == 0x1B2) {
        if (code == 0x1B5) {
            u32 ext;
            func_00316BA0(32);
            ext = func_00316CB8(4);
            ext = ext <= 10 ? ext : 0;
            D_3DA180[ext]();
            flushByteBoundary();
        } else {
            func_00316BA0(32);
            flushByteBoundary();
        }
    }
}

void func_003171A0(void) {
    MpegState *s = D_3D980C->state;
    mpegFCodes[0] = func_00316CB8(4);
    mpegFCodes[1] = func_00316CB8(4);
    mpegFCodes[2] = func_00316CB8(4);
    mpegFCodes[3] = func_00316CB8(4);
    mpegIntraDcPrecision = func_00316CB8(2);
    *(u32 *)IPU_CTRL = (*IPU_CTRL & ~0x30000) | (mpegIntraDcPrecision << 16);
    mpegPictureStructure = func_00316CB8(2);
    if (!s->structure) s->structure = mpegPictureStructure;
    mpegTopFieldFirst = func_00316CB8(1);
    mpegFramePredDct = func_00316CB8(1);
    mpegConcealmentVectors = func_00316CB8(1);
    mpegQScaleType = func_00316CB8(1);
    *(u32 *)IPU_CTRL = (*IPU_CTRL & ~0x400000) | (mpegQScaleType << 22);
    mpegIntraVlc = func_00316CB8(1);
    *(u32 *)IPU_CTRL = (*IPU_CTRL & ~0x200000) | (mpegIntraVlc << 21);
    mpegAlternateScan = func_00316CB8(1);
    *(u32 *)IPU_CTRL = (*IPU_CTRL & ~0x100000) | (mpegAlternateScan << 20);
    mpegRepeatFirstField = func_00316CB8(1);
    mpegChroma420 = func_00316CB8(1);
    mpegProgressiveFrame = func_00316CB8(1);
    mpegCompositeDisplay = func_00316CB8(1);
    if (mpegCompositeDisplay) {
        mpegVAxis = func_00316CB8(1);
        mpegFieldSequence = func_00316CB8(3);
        mpegSubCarrier = func_00316CB8(1);
        mpegBurstAmplitude = func_00316CB8(7);
        mpegPhase = func_00316CB8(8);
    }
}

void func_003173D0(void) {
    while (func_00316CB8(1)) func_00316BA0(8);
}

void func_00317408(void) {
    if (mpegPictureType != 3 && mpegTemporalReference != D_3DA1B0) {
        if (D_3DA1AC) {
            D_3DA1AC = 0;
            D_3DA170 += 1024;
        }
        if (mpegTemporalReference < D_3DA1B0 && !D_3DA178) D_3DA1AC = 1;
        D_3DA178 = 0;
        D_3DA1B0 = mpegTemporalReference;
    }
    mpegTemporalIndex = D_3DA170 + mpegTemporalReference;
    if (D_3DA1AC && D_3DA1B0 >= mpegTemporalReference) mpegTemporalIndex += 1024;
    D_3DA174 = D_3DA174 < mpegTemporalIndex ? mpegTemporalIndex : D_3DA174;
}

void func_003174E8(void) {
    D_3D980C->state->option = 0;
    D_3DA170 = D_3DA174 + 1;
    D_3DA178 = 1;
    mpegDropFrame = func_00316CB8(1);
    mpegHours = func_00316CB8(5);
    mpegMinutes = func_00316CB8(6);
    func_00316CB8(1);
    mpegSeconds = func_00316CB8(6);
    mpegPictures = func_00316CB8(6);
    mpegClosedGop = func_00316CB8(1);
    mpegBrokenLink = func_00316CB8(1);
    func_003170F0();
}

void func_003175D0(void) {
    mpegLoadIntra = func_00316CB8(1);
    if (mpegLoadIntra) {
        func_00316758();
        func_00316728(0x50000000);
        func_00316758();
    }
    mpegLoadNonIntra = func_00316CB8(1);
    if (mpegLoadNonIntra) {
        func_00316758();
        func_00316728(0x58000000);
        func_00316758();
    }
    if (func_00316CB8(1)) _sceMpegError("load_chroma_intra_quantizer_matrix == 1");
    if (func_00316CB8(1)) _sceMpegError("load_chroma_non_intra_quantizer_matrix == 1");
}

void func_00317680(void) {
    int n, i;
    if (mpegProgressive) {
        if (mpegRepeatFirstField) n = mpegTopFieldFirst ? 3 : 2;
        else n = 1;
    } else if (mpegPictureStructure != 3) {
        n = 1;
    } else {
        n = mpegRepeatFirstField ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        mpegHorizontalOffset[i] = func_00316CB8(16);
        func_00316CB8(1);
        mpegVerticalOffset[i] = func_00316CB8(16);
        func_00316CB8(1);
    }
}

void func_00317770(void) {
    mpegCopyrightFlag = func_00316CB8(1);
    mpegCopyrightId = func_00316CB8(8);
    mpegOriginal = func_00316CB8(1);
    func_00316CB8(7);
    func_00316CB8(1);
    mpegCopyrightNumber1 = func_00316CB8(20);
    func_00316CB8(1);
    mpegCopyrightNumber2 = func_00316CB8(22);
    func_00316CB8(1);
    mpegCopyrightNumber3 = func_00316CB8(22);
}

int func_00317820(int frame, int available) {
    MpegReference *ref;
    int ok;
    if (mpegPictureStructure == 3 && mpegSecondField) {
        _sceMpegError("odd number of field pictures");
        mpegSecondField = 0;
    }
    switch (mpegPictureStructure) {
    case 3: ref = mpegCurrentFrame; break;
    case 1: ref = mpegCurrentTop; break;
    case 2: ref = mpegCurrentBottom; break;
    default:
        ref = mpegCurrentFrame;
        _sceMpegError("unknown picture sutructure");
        break;
    }
    ok = func_00315998(frame);
    if (ok) ref->active = 1;
    return ok;
}

void func_00317900(int frame, int available) {
    MpegState *s = D_3D980C->state;
    if (available) {
        if (mpegPictureStructure == 3) {
            func_003181F8(mpegPictureType == 3 ? D_3D9848 : D_3D9840, frame - 1);
        } else {
            MpegReference *top, *bottom;
            if (mpegPictureType == 3) {
                top = D_3D9854;
                bottom = D_3D9860;
            } else {
                top = D_3D984C;
                bottom = D_3D9858;
            }
            func_00318310(top, bottom, frame - 1);
        }
    }
    if (s->useStamp == 1) s->useStamp = 2;
}

int func_003179B8(int second) {
    MpegState *s = D_3D980C->state;
    int limit;
    MpegReference *ref = NULL;
    int ready = 0;
    s64 pts, dts;

    limit = mpegPictureStructure == 3 ? 2 : 4;
    /* B pictures use the third surface without rotating the references. */
    if (mpegPictureType == 3) {
        mpegCurrentFrame = D_3D9848;
        mpegCurrentTop = D_3D9854;
        mpegCurrentBottom = D_3D9860;
        if (s->count[0] + s->count[1] >= limit) {
            s->option = 0;
            mpegBrokenLink = 0;
            mpegClosedGop = 0;
        }
        if ((s->option || mpegBrokenLink) && !mpegClosedGop) {
            D_3D9840->active = 0;
            D_3D984C->active = 0;
            D_3D9858->active = 0;
        }
        s->option = 0;
        mpegBrokenLink = 0;
        if (mpegPictureStructure == 3) {
            if ((D_3D9840->active == 1 || mpegClosedGop) && D_3D9844->active == 1) ready = 1;
        } else {
            if (((D_3D984C->active == 1 && D_3D9858->active == 1) || mpegClosedGop) &&
                D_3D9850->active == 1 && D_3D985C->active == 1) ready = 1;
        }
    } else {
        if (!second) {
            MpegReference *temp;
            temp = D_3D9840;
            D_3D9840 = D_3D9844;
            D_3D9844 = temp;
            temp = D_3D984C;
            D_3D984C = D_3D9850;
            D_3D9850 = temp;
            temp = D_3D9858;
            D_3D9858 = D_3D985C;
            D_3D985C = temp;
        }
        mpegCurrentFrame = D_3D9844;
        mpegCurrentTop = D_3D9850;
        mpegCurrentBottom = D_3D985C;
        if (mpegPictureStructure == 3) {
            if (mpegPictureType != 2 || D_3D9840->active == 1) ready = 1;
        } else {
            MpegReference *other = mpegPictureStructure == 1 ? mpegCurrentBottom : mpegCurrentTop;
            if (mpegPictureType != 2 || (second && other->active == 1) ||
                (D_3D984C->active == 1 && D_3D9858->active == 1)) ready = 1;
        }
    }

    /* As in the decoder, this assumes a valid MPEG picture structure
     * (1 = top field, 2 = bottom field, 3 = frame). */
    switch (mpegPictureStructure) {
    case 3: ref = mpegCurrentFrame; break;
    case 1: ref = mpegCurrentTop; break;
    case 2: ref = mpegCurrentBottom; break;
    }
    pts = mpegPts;
    dts = mpegDts;
    ref->type = mpegPictureType;
    ref->structure = mpegPictureStructure;
    ref->progressive = mpegProgressive;
    ref->progressiveFrame = mpegProgressiveFrame;
    ref->topFieldFirst = mpegTopFieldFirst;
    ref->repeatFirstField = mpegRepeatFirstField;
    ref->active = 0;
    ref->pts = pts;
    ref->dts = dts;
    ref->offsets[0] = mpegHorizontalOffset[0];
    ref->offsets[1] = mpegHorizontalOffset[1];
    ref->offsets[2] = mpegHorizontalOffset[2];
    ref->offsets[3] = mpegVerticalOffset[0];
    ref->offsets[4] = mpegVerticalOffset[1];
    ref->offsets[5] = mpegVerticalOffset[2];
    ref->displayWidth = mpegDisplayWidth;
    ref->displayHeight = mpegDisplayHeight;
    return ready;
}

int func_00317D98(MpegReference *ref) {
    MpegState *s = D_3D980C->state;
    char message[256];
    int ok;
    if (s->height) ok = s->width >= ref->width && s->height >= ref->height;
    else ok = s->blocks >= ref->columns * ref->rows;
    if (!ok) {
        sprintf(message, "Too small buffer size for %dx%d picture\n", ref->width, ref->height);
        _sceMpegError(message);
    }
    return ok;
}

void func_00317E38(MpegReference *ref) {
    MpegState *s = D_3D980C->state;
    u32 src = (u32)ref->data & 0x0FFFFFFF;
    u32 base = (u32)s->picture & 0x0FFFFFFF;
    int length, qwc, stride, passes;
    int i, j;
    /* A YCbCr macroblock occupies 384 bytes. Interlaced pictures with
     * a fixed output height need a separate pass for each field. */
    if (mpegPictureStructure == 3 || !s->height) {
        length = ref->rows * 384;
        qwc = length >> 4;
        stride = s->height ? (s->height >> 4) * 384 : length;
        passes = 1;
    } else {
        length = (ref->rows >> 1) * 384;
        qwc = length >> 4;
        stride = (s->height >> 4) * 192;
        passes = 2;
    }
    for (i = 0; i < passes; i++) {
        u32 dst = base;
        for (j = 0; j < ref->columns; j++) {
            *D9_SADR = 0;
            *D9_MADR = src;
            *D9_QWC = qwc;
            *D9_CHCR = 0x101;
            while (*D9_CHCR & 0x100) {}
            *D8_SADR = 0;
            *D8_MADR = dst;
            *D8_QWC = qwc;
            *D8_CHCR = 0x100;
            while (*D8_CHCR & 0x100) {}
            while (*D8_QWC) {}
            dst += stride;
            src += length;
        }
        base += s->blocks * 192;
    }
}

void func_00318028(void) {
    MpegState *s = D_3D980C->state;
    if (s->decoded != 2) {
        s->frameBase = mpegFrame;
        s->decoded = 2;
    }
    mpegPictureReady = 1;
}

/* The four scan and field flags select a display duration in fields. */
extern u32 D_3DA1B8[16];
extern void func_00318820(MpegReference *ref);
extern void func_00318670(void *picture, int blocks);

void func_00318060(MpegReference *ref, s64 *pts, s64 *dts, s64 *flags) {
    MpegState *s = D_3D980C->state;
    if (s->useTime && ref->pts < 0 && s->lastPts >= 0) {
        int fields = s->fields;
        /* Alternate rounding on odd half ticks. */
        int fraction = (fields & 1) * (s->time & 1) * (s->halfTicks & 1);
        *pts = s->lastPts + ((int)((s->time * fields) >> 1) + fraction);
        if ((fields & 1) * (s->time & 1)) s->halfTicks++;
    } else {
        *pts = ref->pts;
    }
    if (s->useStamp == 2 && s->stamp >= 0) {
        *pts = s->stamp;
        s->stamp = -1;
        s->useStamp = 0;
    }
    *dts = ref->dts;
    *flags = (s64)ref->progressive << 8 | (s64)ref->progressiveFrame << 7 |
             (s64)ref->topFieldFirst << 6 | (s64)ref->repeatFirstField << 5 |
             (s64)ref->structure << 3 | (s64)ref->type;
}

void func_003181F8(MpegReference *ref, int frame) {
    MpegState *s = D_3D980C->state;
    func_00318060(ref, &D_3D980C->primary[0], &D_3D980C->primary[1], &D_3D980C->primary[2]);
    s->lastPts = D_3D980C->primary[0];
    s->fields = D_3DA1B8[(int)(D_3D980C->primary[2] >> 5) & 15];
    s->displayWidth = ref->displayWidth;
    s->displayHeight = ref->displayHeight;
    s->header[0] = ref->offsets[0];
    s->header[1] = ref->offsets[1];
    s->header[2] = ref->offsets[2];
    s->header[3] = ref->offsets[3];
    s->header[4] = ref->offsets[4];
    s->header[5] = ref->offsets[5];
    if (func_00317D98(ref) && ref->active == 1) {
        if (s->rgb) func_00318820(ref);
        else func_00317E38(ref);
        func_00318028();
    }
}

void func_00318310(MpegReference *top, MpegReference *bottom, int frame) {
    MpegState *s = D_3D980C->state;
    MpegReference *first, *second;
    int flags = 0;
    if (mpegPictureStructure == 2) {
        first = top;
        second = bottom;
        flags = 0x40;
    } else {
        first = bottom;
        second = top;
    }
    func_00318060(first, &D_3D980C->primary[0], &D_3D980C->primary[1], &D_3D980C->primary[2]);
    s->lastPts = D_3D980C->primary[0];
    s->fields = 1;
    func_00318060(second, &D_3D980C->secondary[0], &D_3D980C->secondary[1], &D_3D980C->secondary[2]);
    s->lastPts = D_3D980C->secondary[0];
    s->fields = 1;
    D_3D980C->primary[2] |= flags;
    D_3D980C->secondary[2] |= flags;
    s->displayWidth = first->displayWidth;
    s->displayHeight = first->displayHeight;
    s->header[0] = first->offsets[0];
    s->header[1] = second->offsets[1];
    s->header[3] = first->offsets[3];
    s->header[4] = second->offsets[4];
    if (func_00317D98(top) && top->active == 1 && bottom->active == 1) {
        top->rows <<= 1;
        if (s->rgb) func_00318820(top);
        else func_00317E38(top);
        top->rows >>= 1;
        func_00318028();
    }
}

void func_003184D0(void *picture, int blocks) {
    MpegEventData data;
    int count = blocks << 6;
    while ((int)*IPU_CTRL < 0) {}
    *D3_MADR = (u32)picture & 0x0FFFFFFF;
    *D3_QWC = count;
    *D3_CHCR = 0x100;
    func_00316728(blocks | 0x70000000);
    data.event.type = 4;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
    while ((*D3_CHCR >> 8) & 1) {}
    while ((int)*IPU_CTRL < 0) {}
}

/* Channel 3 callback registered at 318708. The second CSC transfer
 * starts after the first interrupt and the caller waits for both. */
extern int D_3DA1F8;
extern struct {
    volatile int completed;
    u32 address;
    int count, blocks;
} D_3DA200;

int func_003185B8(int channel) {
    *D_STAT = 8;
    if (*D3_QWC || (*D3_CHCR & 0x100)) {
        *(volatile int *)&D_3DA1F8 = 1;
        return 0;
    }
    if (!D_3DA200.completed) {
        *D3_MADR = D_3DA200.address;
        *D3_QWC = D_3DA200.count;
        *D3_CHCR = 0x100;
        *IPU_CMD = 0x70000000 | D_3DA200.blocks;
    }
    D_3DA200.completed++;
    ee_sync();
    ee_enable_interrupts();
    return 0;
}

extern int AddDmacHandler(int channel, int (*handler)(int), int next);
extern int RemoveDmacHandler(int channel, int id);
extern int EnableDmac(int channel);
extern int DisableDmac(int channel);

void func_00318670(void *picture, int blocks) {
    MpegEventData data;
    int id;
    /* The ten-bit CSC count requires two passes for this frame. */
    int second = 1023;
    int first = blocks - second;
    D_3DA200.completed = 0;
    D_3DA200.address = ((u32)picture + (first << 10)) & 0x0FFFFFFF;
    /* The handler accesses the error flag only while installed. */
    D_3DA1F8 = 0;
    D_3DA200.count = second << 6;
    D_3DA200.blocks = second;
    while ((int)*IPU_CTRL < 0) {}
    id = AddDmacHandler(3, func_003185B8, 0);
    *ee_d_stat() = 8;
    EnableDmac(3);
    *D3_MADR = (u32)picture & 0x0FFFFFFF;
    *D3_QWC = first << 6;
    *D3_CHCR = 0x100;
    *IPU_CMD = 0x70000000 | first;
    data.event.type = 4;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
    while (D_3DA200.completed < 2) {}
    if (*(volatile int *)&D_3DA1F8) _sceMpegError("CSC handler error\n");
    while ((int)*IPU_CTRL < 0) {}
    DisableDmac(3);
    RemoveDmacHandler(3, id);
}

void func_00318820(MpegReference *ref) {
    MpegEventData data;
    u32 address, qwc;
    MpegState *s = D_3D980C->state;
    int blocks = ref->columns * ref->rows;
    data.event.type = 2;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
    if (*IPU_CTRL & 0x4000) *IPU_CTRL = 0x40000000;
    while ((int)*IPU_CTRL < 0) {}
    func_00316728(0);
    while ((int)*IPU_CTRL < 0) {}
    address = (u32)ref->data & 0x0FFFFFFF;
    qwc = blocks * 24;
    *D4_MADR = address;
    *D4_QWC = qwc;
    *D4_CHCR = 0x101;
    /* CSC accepts a ten-bit macroblock count. */
    if (blocks < 1024) func_003184D0(s->picture, blocks);
    else func_00318670(s->picture, blocks);
    data.event.type = 3;
    _sceMpegDispatchMpegCallback(D_3D980C, &data.event);
}
