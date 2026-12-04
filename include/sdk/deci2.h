/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Host communication, as src/okanoyo/linux/pdriver.c uses it. Events: EventHandler (0x0022A540) switches on
 * event - 1 through a six-entry jump table at 0x003F0620; its targets, in order, are the READ, READDONE, WRITE,
 * WRITEDONE, CHSTATUS (no action) and ERROR (rbytes = -1) cases of pdriver.c, so the events are 1 to 6.
 * Argument widths are measured from the library's own prologues and the game's calls: the protocol and the
 * lengths are 16-bit (andi 0xFFFF at the call), the destination node a byte.
 */
#ifndef KL2_SDK_DECI2_H
#define KL2_SDK_DECI2_H

#define DECI2_READ      1
#define DECI2_READDONE  2
#define DECI2_WRITE     3
#define DECI2_WRITEDONE 4
#define DECI2_CHSTATUS  5
#define DECI2_ERROR     6

/* A packet header, 8 bytes: SystemOnHost stores len (sh +0), rsvd (sh +2), proto (sh +4), src (sb +6) and
 * dest (sb +7), and puts its data 8 + 4 bytes after the header. */
typedef struct {
    unsigned short len;
    unsigned short rsvd;
    unsigned short proto;
    unsigned char src;
    unsigned char dest;
} sceDeci2Hdr;

int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int event, int param, void *opt));
int sceDeci2ReqSend(int s, char dest);
int sceDeci2ExRecv(int s, void *buf, unsigned short len);
int sceDeci2ExSend(int s, void *buf, unsigned short len);

#endif
