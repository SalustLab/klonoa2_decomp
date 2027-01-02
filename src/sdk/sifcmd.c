/* Independent reconstruction from SLUS_201.51, 0x0032A100..0x0032A85F. */
#include <types.h>
#include <sif.h>
#include <ee_sync.h>
#include <ee_interrupt.h>

typedef struct {
    u32 packetSize : 8;
    u32 dataSize : 24;
    void *destination;
    u32 command;
    u32 option;
} CmdPacket;

typedef struct {
    CmdPacket header;
    u32 index;
    u32 value;
} RegisterCommand;

typedef void (*CmdFunction)(void *, void *);

typedef struct {
    CmdFunction handler;
    void *arg;
} CmdEntry;

typedef struct {
    u32 incoming;
    void *extra;
    void *destination;
    CmdEntry *system;
    int systemCount;
    CmdEntry *user;
    int userCount;
    u32 *registers;
} CmdState;

extern void FlushCache(int mode);
extern void sceSifSetDChain(void);
extern int AddDmacHandler(int channel, int (*handler)(int), int next);
extern int EnableDmac(int channel);
extern u32 sceSifGetReg(u32 reg);
extern int sceSifSetReg(int reg, u32 value);
extern u32 sceSifSendCmd(u32 command, void *packet, int packetSize, void *src, void *dst, int size);
extern int _sceSifCmdIntrHdlr(int channel);
extern int DisableDmac(int channel);
extern int RemoveDmacHandler(int channel, int handler);
extern u32 isceSifSetDma(sceSifDmaData *dma, int count);
extern void sceSifWriteBackDCache(void *data, int size);
extern void isceSifSetDChain(void);

/* sceSifInitCmd at 0x32A1C8..0x32A1F8 establishes input 0x6627C0,
 * extra 0x662840, state 0x662898, table 0x6628C0 and registers 0x6629C0.
 * Its 20-byte initial packet at 0x662880 precedes sif0_handleid.
 * The two buffer extents are inferred from the 64-byte boundaries. */
int _cmd_init_check = 0;
static u8 input[128] __attribute__((aligned(64)));
static u8 extra[64] __attribute__((aligned(64)));
static u32 initialCommand[5] __attribute__((aligned(64)));
static int sif0_handleid;
static CmdState state;
static CmdEntry table[32] __attribute__((aligned(64)));
static u32 registers[32] __attribute__((aligned(64)));

void func_0032A100(RegisterCommand *packet, CmdState *context) {
    context->registers[packet->index] = packet->value;
}

void func_0032A120(RegisterCommand *packet, CmdState *context) {
    context->destination = (void *)packet->index;
}

u32 sceSifGetSreg(int index) {
    return registers[index];
}

u32 func_0032A148(int index, u32 value) {
    return registers[index] = value;
}

CmdState *func_0032A168(void) {
    return &state;
}

void sceSifInitCmd(void) {
    int i;
    CmdEntry *entry;

    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    if (!_cmd_init_check) {
        _cmd_init_check = 1;
        state.incoming = (u32)input | 0x20000000;
        state.extra = (void *)((u32)extra | 0x20000000);
        state.destination = 0;
        state.system = table;
        state.systemCount = 32;
        state.user = 0;
        state.userCount = 0;
        state.registers = registers;
        entry = table;
        for (i = 0; i < 32; i++) {
            entry->handler = 0;
            entry->arg = 0;
            entry++;
        }
        for (i = 31; i >= 0; i--) {
            registers[i] = 0;
        }
        /* The loop counter becomes the SIF0 DMAC status mask. The
         * value in s0 survives the FlushCache call at 0x32A2A4. */
        i = 0x20;
        table[0].handler = (CmdFunction)func_0032A120;
        table[0].arg = &state;
        table[1].handler = (CmdFunction)func_0032A100;
        table[1].arg = &state;
        ee_enable_interrupts();
        FlushCache(0);

        if (*(vu32 *)0x1000E010 & i) {
            *(vu32 *)0x1000E010 = i;
        }
        if (!(*(vu32 *)0x1000C000 & 0x100)) {
            sceSifSetDChain();
        }
        sif0_handleid = AddDmacHandler(5, _sceSifCmdIntrHdlr, 0);
        EnableDmac(5);
        state.destination = (void *)sceSifGetReg(0x80000000);
        if (state.destination) {
            initialCommand[4] = (u32)input;
            sceSifSendCmd(0x80000000, initialCommand, sizeof(initialCommand), 0, 0, 0);
            return;
        }
        while (!(sceSifGetReg(4) & 0x20000)) {
        }
        state.destination = (void *)sceSifGetReg(2);
        sceSifSetReg(0x80000000, (u32)state.destination);
        sceSifSetReg(0x80000001, (u32)&state);
        initialCommand[4] = (u32)input;
        initialCommand[3] = 0;
        sceSifSendCmd(0x80000002, initialCommand, sizeof(initialCommand), 0, 0, 0);
        return;
    }
    ee_enable_interrupts();
}

void sceSifExitCmd(void) {
    DisableDmac(5);
    RemoveDmacHandler(5, sif0_handleid);
    _cmd_init_check = 0;
}

/* Two distinct setters follow the return and padding at 0x32A444..4F.
 * Each returns the previous table before installing the new one. */
CmdEntry *func_0032A450(CmdEntry *handlers, int count) {
    CmdEntry *old = state.user;
    state.user = handlers;
    state.userCount = count;
    return old;
}

CmdEntry *func_0032A468(CmdEntry *handlers, int count) {
    CmdEntry *old = state.system;
    state.system = handlers;
    state.systemCount = count;
    return old;
}

static inline CmdEntry *getCmdEntry(u32 command) {
    u32 address = (command & 0x7FFFFFFF) * sizeof(CmdEntry);

    if (command & 0x80000000) {
        command = (u32)state.system;
    } else {
        command = (u32)state.user;
    }
    address += command;
    return (CmdEntry *)address;
}

void sceSifAddCmdHandler(u32 command, CmdFunction handler, void *arg) {
    CmdEntry *slot = getCmdEntry(command);

    slot->handler = handler;
    slot->arg = arg;
}

/* The independent leaf at 0x32A4B0 follows a return and one alignment
 * word. It clears just the handler and keeps the existing argument. */
void func_0032A4B0(u32 command) {
    CmdEntry *slot = getCmdEntry(command);

    slot->handler = 0;
}

u32 _sceSifSendCmd(u32 command, int flags, CmdPacket *packet, int packetSize, void *src, void *dst, int size) {
    sceSifDmaData transfers[2];
    int count;

    if (packetSize < 16 || packetSize > 112) {
        return 0;
    }
    count = 0;
    if (size > 0) {
        transfers[count].data = (u32)src;
        transfers[count].addr = (u32)dst;
        transfers[count].size = size;
        transfers[count].mode = 0;
        count++;
        packet->destination = dst;
        packet->dataSize = size;
        if (flags & 4) {
            sceSifWriteBackDCache(src, size);
        }
    } else {
        packet->destination = 0;
        packet->dataSize = 0;
    }
    packet->command = command;
    packet->packetSize = packetSize;
    transfers[count].data = (u32)packet;
    transfers[count].addr = (u32)state.destination;
    transfers[count].size = packetSize;
    transfers[count].mode = 0x44;
    count++;
    sceSifWriteBackDCache(packet, packetSize);
    if (flags & 1) {
        return isceSifSetDma(transfers, count);
    }
    return sceSifSetDma(transfers, count);
}

u32 sceSifSendCmd(u32 command, void *packet, int packetSize, void *src, void *dst, int size) {
    return _sceSifSendCmd(command, 0, packet, packetSize, src, dst, size);
}

u32 func_0032A650(u32 command, void *packet, int packetSize, void *src, void *dst, int size) {
    return _sceSifSendCmd(command, 1, packet, packetSize, src, dst, size);
}

int _sceSifCmdIntrHdlr(int channel) {
    volatile union {
        u128 words[7];
        CmdPacket header;
    } packet;
    CmdState *context = &state;
    volatile CmdPacket *incoming;
    const volatile u128 *src;
    int size;
    int i;
    register u32 command __asm__("$3");
    CmdFunction handler;

    ee_enable_interrupts();
    incoming = (CmdPacket *)context->incoming;
    size = incoming->packetSize;
    if (!size) {
        return 0;
    }
    size = (size + 15) / 16;
    incoming->packetSize = 0;
    src = (const volatile u128 *)incoming;
    for (i = 0; i < size; i++) {
        packet.words[i] = *src++;
    }
    isceSifSetDChain();

    /* After the void interrupt call, 0x32A70C tests a fresh copy in v1.
     * The system and user paths each reload the volatile command. */
    command = packet.header.command;
    if (command & 0x80000000U) {
        size = packet.header.command & 0x7FFFFFFF;
        if (size < context->systemCount) {
            handler = context->system[size].handler;
            if (handler) {
                handler((void *)&packet, context->system[size].arg);
            }
        }
    } else {
        size = packet.header.command;
        if (size < context->userCount) {
            handler = context->user[size].handler;
            if (handler) {
                handler((void *)&packet, context->user[size].arg);
            }
        }
    }
    ee_sync();
    ee_enable_interrupts();
    return 0;
}
