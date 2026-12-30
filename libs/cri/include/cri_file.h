#ifndef CRI_FILE_H
#define CRI_FILE_H

#include "cri_state.h"

typedef struct AdxOutputView {
    unsigned char pad0[0x0c];
    struct {
        int pad[1];
        unsigned char mSpreadMono;
    } *mOutput;
} AdxOutputView;

/* error callback pair registered through CriMsgSetCallback */
typedef struct CriMsgCb {
    void (*fn)(int, char *);
    int arg;
} CriMsgCb;

/* error handler registered through CriFilSetErrorCallback */
typedef struct CriErrCb {
    int arg;
    void (*fn)(int, int, int);
} CriErrCb;

typedef struct CriNameEnt {
    char name[12];
    int val;
} CriNameEnt;

/* file stream object, 0x38 bytes */
typedef struct CriFil {
    signed char used;     /* 0x00 */
    signed char state;    /* 0x01 */
    short pad2;
    int ssize;            /* 0x04 */
    int mSize;               /* 0x08 */
    int nsec;             /* 0x0c in blocks of ssize bytes, as pos and CriFilRead's count */
    int pos;              /* 0x10 */
    int mLastReadSize;              /* 0x14 */
    int cnt;              /* 0x18 */
    char name[0x14];      /* 0x1c */
    int off;              /* 0x30 */
    int len;              /* 0x34 */
} CriFil;

/* the CriFil function table returned by CriFilGetDevice */
typedef struct CriFilVt {
    void (*mAdvance)(void);
    void (*mSetCallback)(void (*)(int, int, int), int);
    int (*mGetSizeByPath)(char *);
    void *unk0c;
    CriFil *(*mOpen)(char *, int, int);
    void (*mClose)(CriFil *);
    int (*mSetPos)(CriFil *, int, int);
    int (*mGetPos)(CriFil *);
    int (*mRead)(CriFil *, int, char *);
    void *unk24;
    void (*mStopRead)(CriFil *);
    int (*mGetState)(CriFil *);
    int (*mGetBlockSize)(CriFil *);
    void (*mSetBlockSize)(CriFil *, int);
    int (*mGetLastReadSize)(CriFil *);
    void *unk3c[9];
    int (*mControl)(CriFil *, int);
    void *unk64;
} CriFilVt;

void ChSetPause(Ch *rna, int paused);
void AdxSetSpreadMono(AdxOutputView *adx, int spreadMono);
void CriMsgInit(void);
void CriMsgExit(void);
void CriMsgSetCallback(void (*fn)(int, char *), int arg);
void CriMsgSendText(char *msg);
int CriNameTableGetValue(char *name, int *out);
char *CriFilGetDevice(void);
void SndOutInitAll(void);
void SndOutNopExitAll(void);
int SndOutGetResample(SndOut *out);
SndOut *SndOutAlloc(int index, char *buffers, unsigned char channelNo, ...);
void SndOutDealloc(SndOut *out);

#endif
