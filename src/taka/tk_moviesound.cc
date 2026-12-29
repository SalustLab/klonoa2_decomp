#include "types.h"

struct MovieRequest {
    s32 arg0, arg1, arg2;
    s32 unkC, unk10;
};

struct MovieQueue {
    s32 busy;
    s32 count;
    MovieRequest requests[512];
};

extern "C" {

s32 func_002FD890(MovieQueue *queue);

MovieQueue *func_002FD860(MovieQueue *queue) {
    queue->busy = 0;
    func_002FD890(queue);
    return queue;
}

s32 func_002FD890(MovieQueue *queue) {
    return 0;
}

s32 func_002FD898(MovieQueue *queue) {
    return 0;
}

s32 func_002FD8A0(MovieQueue *queue, s32 arg0, s32 arg1, s32 arg2) {
    if (queue->count + 1 >= 512) {
        return -1;
    }
    queue->requests[queue->count].arg0 = arg0;
    queue->requests[queue->count].arg1 = arg1;
    MovieRequest &request = queue->requests[queue->count++];
    request.arg2 = arg2;
    return 0;
}

s32 func_002FD900(MovieQueue *queue) {
    return queue->count <= 0;
}

s32 func_002FD9C0(MovieQueue *queue);

s32 func_002FD910(MovieQueue *queue) {
    if (!queue->busy && queue->count > 0) {
        func_002FD9C0(queue);
    }
    return 0;
}

s32 func_002FD948(MovieQueue *queue) {
    if (queue->count <= 0) {
        return -1;
    }
    for (s32 i = 0; i < queue->count - 1; i++) {
        queue->requests[i] = queue->requests[i + 1];
    }
    queue->count--;
    return 0;
}

s32 func_002FD9C0(MovieQueue *queue) {
    if (queue->count <= 0 || queue->busy) {
        return -1;
    }
    return 0;
}

}

struct MovieSound {
    s32 volume;
    s32 playing;
    u8 *buffer;
    s32 size;
    u32 dma;
    s32 fading;
    s32 target;
    s32 frame;
    s32 duration;
};

extern "C" {
#include <sif.h>

void hSndReset();
// 0x002FD9F8 writes four parameters. 0x002FDBF0 also passes a buffer and length.
s32 sceSdRemote(s32 core, s32 command, ...);
// 0x002FDAD0 frees the old buffer and allocates twice the block size.
void sceSifFreeIopHeap(void *buffer);
u8 *sceSifAllocIopHeap(s32 size);

MovieSound *func_002FD9E8(MovieSound *sound) {
    sound->buffer = 0;
    sound->fading = 0;
    return sound;
}

s32 func_002FD9F8(MovieSound *sound) {
    hSndReset();
    sceSdRemote(1, 0x8010, 0xF80, 0);
    sceSdRemote(1, 0x8010, 0x1080, 0);
    sceSdRemote(1, 0x8010, 0xF81, 0);
    sceSdRemote(1, 0x8010, 0x1081, 0);
    sound->volume = 0;
    sound->fading = 0;
    sound->buffer = 0;
    sound->size = 0;
    sound->dma = 0;
    sound->playing = 0;
    return 0;
}

s32 func_002FDC98(MovieSound *sound);

s32 func_002FDA88(MovieSound *sound) {
    if (sound->playing && func_002FDC98(sound)) {
        return -1;
    }
    return 0;
}

s32 func_002FDAC0(MovieSound *sound) {
    return !sound->playing;
}

s32 func_002FDAD0(MovieSound *sound, s32 size) {
    if (sound->buffer) {
        if (sound->size == size) {
            return 0;
        }
        sceSifFreeIopHeap(sound->buffer);
        sound->buffer = 0;
    }
    if (size) {
        sound->buffer = sceSifAllocIopHeap(size * 2);
        sound->size = size;
    } else {
        sound->size = 0;
    }
    return 0;
}

s32 func_002FDB38(MovieSound *sound, void *data, s32 index) {
    sceSifDmaData dma;
    if (!sound->buffer) {
        return -1;
    }
    dma.data = (u32)data;
    dma.addr = (u32)sound->buffer;
    if (index) {
        dma.addr += sound->size;
    }
    dma.size = sound->size;
    dma.mode = 0;
    sound->dma = sceSifSetDma(&dma, 1);
    return 0;
}

s32 func_002FDBA8(MovieSound *sound) {
    if (sound->dma) {
        if (sceSifDmaStat(sound->dma) >= 0) {
            return 1;
        }
        sound->dma = 0;
    }
    return 0;
}

s32 func_002FDBF0(MovieSound *sound) {
    if (!sound->buffer || !sound->size || sound->playing == 1) {
        return -1;
    }
    sceSdRemote(1, 0x8010, 0x800, 0xFC0);
    sceSdRemote(1, 0x8010, 0x801, 0xFFC);
    if (sceSdRemote(1, 0x80E0, 0, 16, sound->buffer, sound->size * 2) < 0) {
        return -1;
    }
    sound->playing = 1;
    return 0;
}

s32 func_002FDC98(MovieSound *sound) {
    if (sound->playing) {
        if (sceSdRemote(1, 0x80E0, 0, 2, 0, 0) < 0) {
            return -1;
        }
        sound->playing = 0;
    }
    return 0;
}

s32 func_002FDCF0(MovieSound *sound) {
    if (!sound->playing) {
        return -1;
    }
    if (sceSdRemote(1, 0x8100, 0, 0) & 0x1000000) {
        return 1;
    }
    return 0;
}

s32 func_002FDD38(MovieSound *sound, f32 volume, s32 duration) {
    if (volume < 0.0f || volume > 1.0f) {
        return -1;
    }
    if (sound->fading) {
        sound->volume = sound->target;
        sound->fading = 0;
    }
    sound->target = (s32)(volume * 16383.0f);
    if (duration <= 0) {
        sound->volume = sound->target;
        sceSdRemote(1, 0x8010, 0xF80, sound->volume);
        sceSdRemote(1, 0x8010, 0x1080, sound->volume);
    } else {
        sound->duration = duration;
        sound->fading = 1;
        sound->frame = 0;
    }
    return 0;
}

s32 func_002FDDF8(MovieSound *sound) {
    if (sound->fading) {
        if (sound->frame > sound->duration) {
            sound->volume = sound->target;
            sound->fading = 0;
        } else {
            s32 volume = (sound->volume * (sound->duration - sound->frame) +
                          sound->target * sound->frame) / sound->duration;
            sceSdRemote(1, 0x8010, 0xF80, volume);
            sceSdRemote(1, 0x8010, 0x1080, volume);
            sound->frame++;
        }
    }
    return 0;
}

}

// The two constructor arguments at 0x002FDEB0 are one MovieQueue apart.
static MovieQueue movieQueue = {};
MovieSound D_3D94D8 = {};

extern "C" void func_002FDEB0() {
    func_002FD860(&movieQueue);
    func_002FD9E8(&D_3D94D8);
}
