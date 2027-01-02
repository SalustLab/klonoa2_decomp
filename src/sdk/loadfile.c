/* Independent reconstruction from SLUS_201.51, 0x0032C700..0x0032CFCF.
 * The RPC calls use 0x665300 for both directions of a 0x200-byte packet.
 * The second string starts at 0x104. Client 0x665500 ends immediately
 * before the four version bytes compared at 0x32C814. */
#include <types.h>
#include <sifrpc.h>
#include <sifdev.h>
#include <string.h>

extern const char D_3DBBDC[4];

typedef struct {
    u32 entry;
    u32 gp;
} IopExecutable;

typedef union {
    u8 byte;
    u16 half;
    u32 word;
} IopValue;

typedef union {
    struct {
        int first;
        int second;
        char path[252];
        char args[252];
    } module;
    struct {
        u32 address;
        int width;
        IopValue value;
    } memory;
    IopValue response;
    int result;
    IopExecutable executable;
} LoadPacket;

static LoadPacket packet __attribute__((aligned(64)));
static sceSifClientData client __attribute__((aligned(64)));
static char _lfversion[4];
int _bind_check = -1;
char *_lfwildcard = "....";

int _lf_bind(void) {
    int i;

    if (_bind_check < 0) {
        for (;;) {
            if (sceSifBindRpc(&client, 0x80000006, 0) < 0) {
                return -1;
            }
            if (client.serve) {
                _bind_check = 0;
                if (sceSifCallRpc(&client, 0xFF, 0, 0, 0, &packet, 4, 0, 0) < 0) {
                    return -0x10001;
                }
                memcpy(_lfversion, &packet, 4);
                return 0;
            }
            for (i = 0x100000; i != -1; i--) {
            }
        }
    }
    return 0;
}

int _lf_version(void) {
    return memcmp(_lfversion, D_3DBBDC, 4) && memcmp(_lfversion, _lfwildcard, 4);
}

int sceSifLoadFileReset(void) {
    _bind_check = -1;
    memset(_lfversion, 0, 4);
    return 0;
}

int sceSifLoadModuleBuffer(void *buffer, int length, const char *args) {
    if (_lf_bind() < 0) {
        return -0x10000;
    }
    if (_lf_version()) {
        return -0x10004;
    }
    packet.module.first = (int)buffer;
    if (args) {
        if (length > 252) {
            memcpy(packet.module.args, args, 252);
            packet.module.second = 252;
        } else {
            memcpy(packet.module.args, args, length);
            packet.module.second = length;
        }
    } else {
        packet.module.second = 0;
    }
    if (sceSifCallRpc(&client, 6, 0, &packet, sizeof(packet), &packet, 4, 0, 0) < 0) {
        return -0x10001;
    }
    return packet.result;
}

int _sceSifLoadModule(const char *file, int length, const char *args, int command) {
    if (_lf_bind() < 0) {
        return -0x10000;
    }
    if (_lf_version()) {
        return -0x10004;
    }
    strncpy(packet.module.path, file, 252);
    packet.module.path[251] = 0;
    if (args) {
        if (length > 252) {
            memcpy(packet.module.args, args, 252);
            packet.module.first = 252;
        } else {
            memcpy(packet.module.args, args, length);
            packet.module.first = length;
        }
    } else {
        packet.module.args[0] = 0;
        packet.module.first = 0;
    }
    if (sceSifCallRpc(&client, command, 0, &packet, sizeof(packet), &packet, 4, 0, 0) < 0) {
        return -0x10001;
    }
    return packet.result;
}

int sceSifLoadModule(const char *file, int length, const char *args) {
    return _sceSifLoadModule(file, length, args, 0);
}

int _sceSifLoadElfPart(const char *file, const char *part, IopExecutable *exec, int command) {
    if (_lf_bind() < 0) {
        return -0x10000;
    }
    if (_lf_version()) {
        return -0x10004;
    }
    strncpy(packet.module.path, file, 252);
    packet.module.path[251] = 0;
    strncpy(packet.module.args, part, 252);
    packet.module.args[251] = 0;
    if (sceSifCallRpc(&client, command, 0, &packet, sizeof(packet), &packet, 16, 0, 0) < 0) {
        return -0x10001;
    }
    if (!packet.executable.entry) {
        return -0x10003;
    }
    exec->entry = packet.executable.entry;
    exec->gp = packet.executable.gp;
    return 0;
}

int sceSifLoadElfPart(const char *file, const char *part, IopExecutable *exec) {
    return _sceSifLoadElfPart(file, part, exec, 1);
}

/* New stack frame at 0x32CDDC. The two-argument entry requests all
 * ELF sections instead of taking a section name from the caller. */
int func_0032CDD8(const char *file, IopExecutable *exec) {
    return _sceSifLoadElfPart(file, "all", exec, 1);
}

int sceSifGetIopAddr(u32 address, void *dst, int width) {
    if (_lf_bind() < 0) {
        return -0x10000;
    }
    if ((u32)width > 2) {
        return -0x10002;
    }
    packet.memory.address = address;
    packet.memory.width = width;
    if (sceSifCallRpc(&client, 3, 0, &packet, 32, &packet, 32, 0, 0) < 0) {
        return -0x10001;
    }
    if (width == 0) {
        *(u8 *)dst = packet.response.byte;
    } else if (width == 1) {
        *(u16 *)dst = packet.response.half;
    } else if (width == 2) {
        *(u32 *)dst = packet.response.word;
    } else {
        return -0x10002;
    }
    return 0;
}

int sceSifSetIopAddr(u32 address, const void *src, int width) {
    if (_lf_bind() < 0) {
        return -0x10000;
    }
    packet.memory.address = address;
    packet.memory.width = width;
    if (width == 0) {
        packet.memory.value.byte = *(const u8 *)src;
    } else if (width == 1) {
        packet.memory.value.half = *(const u16 *)src;
    } else if (width == 2) {
        packet.memory.value.word = *(const u32 *)src;
    } else {
        return -0x10002;
    }
    if (sceSifCallRpc(&client, 2, 0, &packet, 32, &packet, 16, 0, 0) < 0) {
        return -0x10001;
    }
    return 0;
}
