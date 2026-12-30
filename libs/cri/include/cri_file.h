#ifndef CRI_FILE_H
#define CRI_FILE_H

#include "cri_state.h"

typedef struct CriFlagObj {
    unsigned char pad0[0x0c];
    struct {
        int pad[1];
        unsigned char b4;
    } *ic;
} CriFlagObj;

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
    int i8;               /* 0x08 */
    int nsec;             /* 0x0c in blocks of ssize bytes, as pos and CriFilRead's count */
    int pos;              /* 0x10 */
    int i14;              /* 0x14 */
    int cnt;              /* 0x18 */
    char name[0x14];      /* 0x1c */
    int off;              /* 0x30 */
    int len;              /* 0x34 */
} CriFil;

/* 8-slot pool entry, 0x90 bytes */
typedef struct CriFilVt {
    void (*unk00)(void);
    void (*unk04)(void (*)(int, int, int), int);
    int (*unk08)(char *);
    void *unk0c;
    CriFil *(*unk10)(char *, int, int);
    void (*unk14)(CriFil *);
    int (*unk18)(CriFil *, int, int);
    int (*unk1c)(CriFil *);
    int (*unk20)(CriFil *, int, char *);
    void *unk24;
    void (*unk28)(CriFil *);
    int (*unk2c)(CriFil *);
    int (*unk30)(CriFil *);
    void (*unk34)(CriFil *, int);
    int (*unk38)(CriFil *);
    void *unk3c[9];
    int (*unk60)(CriFil *, int);
    void *unk64;
} CriFilVt;

void func_02049150(Ch *p, int v);
void func_020491c4(CriFlagObj *p, int v);
void func_020491d0(void);
void func_02049200(void);
void CriMsgSetCallback(void (*fn)(int, char *), int arg);
void CriMsgSendText(char *msg);
int CriNameTableGetValue(char *name, int *out);
char *CriFilGetDevice(void);
void func_02049a58(void);
void func_02049aac(void);
int func_02049b18(SndOut *p);
SndOut *func_02049b20(int a, char *b, unsigned char c, ...);
void func_02049c04(SndOut *p);

#endif
