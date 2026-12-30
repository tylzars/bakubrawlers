#pragma once
/* The wireless manager's work area and state, shared by its units. */

#include <nitro/private/os_types.h>

typedef void (*WMCb)();

/* shared status block (0x800 bytes read from ARM7) */
typedef struct WMStatus {
    u16 h00;
    u8 pad02[0xa];
    u32 w0c;
    u8 pad10[0x2c];
    u16 h3c;
    u16 h3e;
    u8 pad40[0x32];
    u16 h72;
    u8 pad74[0x8];
    u32 w7c;
    u8 pad80[6];
    u16 h86;
    u8 pad88[0x14];
    u16 h9c;
    u8 pad9e[0x1e];
    u16 hbc;
    u8 padbe[0x8];
    u16 hc6;
    u8 padc8[0x30];
    u16 hf8;
    u8 padfa[0x88];
    u16 h182;
    u8 pad184[0x2];
    u16 h186;
    u16 h188;
    u8 pad18a[0x6];
} WMStatus;

/* ARM9 work area (pointed to by WMDev.work) */
typedef struct WMWork {
    u32 f00;
    WMStatus *st;          /* 0x04 */
    u32 pad08;
    u32 f0c;
    void *recv;            /* 0x10 receive buffer (0x100 bytes) */
    u16 dma;               /* 0x14 */
    u16 h16;
    WMCb cbTable[0x2c];    /* 0x18 per-command callbacks */
    WMCb cbInd;            /* 0xc8 */
    WMCb indCb[16];        /* 0xcc */
    u32 indArg[16];        /* 0x10c */
    u32 bitmap;            /* 0x14c */
    u16 h150;
} WMWork;

/* indication / callback argument block (0x44 bytes) */
typedef struct WMInd {
    u16 id;     /* 0x00 */
    u16 h2;
    u16 h4;
    u16 h6;
    u32 w8;
    u32 wc;
    u16 h10;
    u16 h12;
    u8 mac[6];  /* 0x14 */
    u16 h1a;
    u32 w1c;
    u16 h20;
    u16 h22;
    u8 data[0x18]; /* 0x24 */
    u16 h3c;
    u16 pad3e;
    u16 h40;
    u16 h42;
} WMInd;

/* ARM9 global (data_020c06e0) */
typedef struct WMDev {
    u16 h00;
    u16 pad02;
    WMWork *work;          /* 0x04 */
    OSMessageQueue freeSlots; /* 0x08 */
    void *freeSlotMsgs[10]; /* 0x28 */
    WMInd ind;             /* 0x50 */
} WMDev;
extern WMDev data_020c06e0;
