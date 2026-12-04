/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Controller library, called from src/nakano/cpad.cc (C++). C linkage: the demo's symbol table names
 * these functions unmangled (scePadPortOpen, scePadRead, ...), so a C++ caller binds to them only
 * through extern "C" declarations.
 *
 * Arguments (tools/kl2.py asm NAME): every function takes the port in $a0 and the slot in $a1 and
 * scales them whole (port * 0x70, slot * 0x1C), so both are int. scePadPortOpen's third argument is
 * the DMA buffer, which it tests for 64-byte alignment (andi 0x3F); scePadRead, scePadSetActDirect
 * and scePadSetActAlign take a byte buffer in $a2; scePadInfoAct, scePadInfoMode and
 * scePadSetMainMode also read $a2 and $a3; scePadInit reads only $a0. Results: the retail callers in
 * CBasicPad and CPadControl compare each function's $v0 with 0 or 1, or store it. Parameter names are
 * neutral (a0..a3, buf): nothing here shows the library's own.
 */
#ifndef KL2_SDK_LIBPAD_H
#define KL2_SDK_LIBPAD_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

int scePadInit(int a0);
int scePadPortOpen(int port, int slot, u_long128 *buf);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *buf);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoAct(int port, int slot, int a2, int a3);
int scePadInfoMode(int port, int slot, int a2, int a3);
int scePadSetMainMode(int port, int slot, int a2, int a3);
int scePadSetActDirect(int port, int slot, unsigned char *buf);
int scePadSetActAlign(int port, int slot, unsigned char *buf);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int scePadExitPressMode(int port, int slot);

#ifdef __cplusplus
}
#endif

#endif
