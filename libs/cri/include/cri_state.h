#ifndef CRI_STATE_H
#define CRI_STATE_H

typedef struct CriLock {
    int pad0;
    int f4;
    volatile int cnt;
} CriLock;
typedef struct CriShutdown {
    void (*done)(int);               /* 0x00 */
    int arg4;
    void (*pre)(int);                /* 0x08 */
    int pad0c;
    int state;                       /* 0x10 */
    int doneArg;                     /* 0x14 */
} CriShutdown;
typedef struct CriHook {         /* 0x022160e4 */
    void (*post)(int);           /* 0x00 */
    int preArg;                  /* 0x04 */
    void (*pre)(int);            /* 0x08 */
    int postArg;                 /* 0x0c */
} CriHook;
typedef struct PlObj {
    short s0, s2;
    int pad[4];
    int i14;
} PlObj;
typedef struct Ch {
    signed char used;
    unsigned char flags;
    signed char nch, ncnt, b4;
    unsigned char b5, b6;
    signed char b7;
    int pad8;
    short s0c, s0e;
    int *src[2];          /* 0x10 */
    short s18;
    short s1a[2];
    short pad1e;
    PlObj *pl[2];         /* 0x20 */
    short *buf;           /* 0x28 */
    unsigned short s2c, s2e, s30, s32;
} Ch;
typedef struct ChGlob {
    Ch ch[4];
    short *tmp;           /* 0xd0 */
    int n;                /* 0xd4 */
    unsigned char ids[8]; /* 0xd8 */
    unsigned char use[8]; /* 0xe0 */
    void (*cb)(unsigned char *); /* 0xe8 */
} ChGlob;
typedef struct CriLockCtl {
    int pad0, pad4;
    volatile int cnt;
    int active;
    int unused10[3];
} CriLockCtl;
#endif
